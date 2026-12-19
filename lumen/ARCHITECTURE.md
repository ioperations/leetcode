# Lumen 架构与 JIT 设计（ARCHITECTURE）

## 1. 分层

```
   源文本
     │  lexer.cc          一次性吐完 token（错误带行列）
     ▼
   Token[]
     │  parser.cc         递归下降 + 优先级爬升 → AST
     ▼
   AST
     │  emit.cc  pass1    符号表遍：分配固定槽、解析名字、建 upvalue 链、标记被捕获的槽
     │  emit.cc  pass2    发射遍：生成字节码 + line/rdelta 表
     ▼
   Proto { code[], k[], rdelta[], prof[], cell_slot[] }
     │
     ├── tier0  vm_core.inc + vm_switch.cc / vm_threaded.cc   （同一份 handler，两种分派）
     ├── tier1  arch/arm64/jit_emit.cc  spec=false   模板法基线
     └── tier2  arch/arm64/jit_emit.cc  spec=true    画像特化 + 守卫 + 降级 + deopt
```

**为什么符号表要单独一遍**：一个局部变量是不是 upvalue 单元，取决于**后面**有没有内层
函数引用它；而发射器在更早的位置就要读写这个槽了。CPython 的 symtable/codegen 是同一理由。

**为什么 helper 只有一份实现**：`Arith/Compare/ArrayRead/...` 定义在 `runtime.cc`，
tier0 内联的是同一套规则的另一份表达，tier1/tier2 直接 `blr` 过去。三档输出的差分测试
之所以有意义，全靠语义只有一个定义点。

## 2. 值表示：NaN-boxing

```
  位:  63        48 47            32 31                    0
      [   hi16    ][ 必须为 0 ][      payload            ]
  double : 原样 IEEE754 位形，占满 hi16 < 0xfff8 的一切空间
  非数字 : hi16 = 0xfff8 + tag，payload 只有低 32 位有效
           tag 0=nil/false/true  1=int32  2=str  3=array  4=fn  5=upvalue 单元  7=bad
```

这套布局换来的三件事，JIT 全部依赖：

| 判定 | 机器码 |
|---|---|
| 是 double？ | `cmp v, x_numbase` + `b.lo`（x_numbase 常驻） |
| 是 int32？ | `eor t, v, x_inttag` + `orr acc, acc, t, lsr #32` |
| 是 falsy？ | `subs t, v, x_numbase` + `cmp t, #1` + `b.ls` |

**守卫折叠**是这里最值钱的一招。int 判定是等式（hi16 == 0xfff9），所以多个操作数的
判定可以**按位 OR 合并**：payload 被 `lsr #32` 挤掉，合法 int 贡献 0，任何非 int 贡献非 0。
于是「两个操作数都是 int」= 4 条指令 + 每块一次 `cbnz`，而不是 2×(cmp+b.ne)。
浮点判定是**不等式**，折不了——这就是两种守卫形态不同的根因，也是为什么 int 路径更便宜。

对象用 32 位 handle 指向一块一次性预留的扁平竞技场（实测本机 4 GiB 预留成功，
返回 `0x300000000`）。换来：解引用 = `and`/`mov w` + `add` 两条；以及**指针永不失效**。

## 3. 帧布局与寄存器 ABI

三档共用同一个帧布局，这是它们能在任意调用边界互相交接的前提：

```
frame[0]                闭包（也是本帧 Proto* 的来源）
frame[1 .. nparams]     实参
frame[nfixed-1] 以下     局部变量（固定槽）
frame[nfixed + d]        操作数栈深度 d 处的临时槽
```

关键决定：**机器码里不存在栈指针**。发射期用 `rdelta[pc]`（该指令执行**前**的栈深）
把每个操作数解析成 FRAME 的常量偏移，压弹栈全是编译期算术。
副作用是好的：`--dump-asm` 里 `ldr x8, [x20, #16]` 直接就是「读槽 2」。

`rdelta` 的语义必须是 **pre-depth**：跳转落点和函数入口都要「执行前深度」。
写成 post-depth 的话，每条分支都要额外记一份，deopt 重建 R 时会差一格。

```
x19 SCRATCH   x20 FRAME    x21 SCRATCH   x22 ARENA    x23 VM
x24 NUMBASE   x25 INTTAG   x26 NANPOS    x27 GLOBALS  x28 GUARDACC/SCRATCH
x29 fp   x30 lr   d8-d11 浮点缓存（AAPCS64 下 callee-saved，可跨 helper 存活）
x18 不用（Darwin 平台寄存器）
```

x19-x28 都是 callee-saved，所以「C++ 调进编译代码」和「编译代码 blr 调回 C++」
两侧自动保留这些寄存器——JIT 只需在序言存、跋言取。入口签名就是普通 C 函数
`Value(Vm*, Value*)`，**测试可以直接从 C++ 调用它**，这让代码生成可单独测。

## 4. 两个必须记住的 arm64 macOS 平台事实

1. **`MAP_JIT` 必须以 `PROT_READ|PROT_WRITE|PROT_EXEC` 建立映射。**
   `pthread_jit_write_protect_np` 改的是*动态*保护，max prot 里没有 W 就永远写不进去。
   实测用 `PROT_READ|PROT_EXEC` 映射再翻转 → **SIGBUS**。
2. **写完必须 `sys_icache_invalidate` 再执行。** Apple Silicon 不提供 store→fetch 的
   自动可见性，漏掉得到的是随机 SIGILL 或者「跑的还是上一版代码」。
   IC 补丁只改 4 个字节也要单独 flush。

还有两条关于**寻址范围**的纪律：

* 从不发 `bl` 去调 C++ 符号：`bl` 只到 ±128MB，而 MAP_JIT 区的落点不可控
  （实测离最近可执行段 61MB，但那是运气）。一律 `ldr x16,[x_vm,#kOffHelper(id)]; blr x16`。
* 从不发 `adrp` 引用二进制里的数据：改用 VM 结构里的常量/表项，偏移全部 static_assert。
  附带好处：换 helper 实现、给 helper 调用计数，都不需要重编代码。

`WriteScope` **禁止嵌套**（运行时 `__builtin_trap`）：`pthread_jit_write_protect_np`
是绝对设置且不做引用计数，内层析构会把线程翻回执行态，外层随后写入即 SIGBUS。

## 5. 三级的分工与实测

| 层 | 内容 | 触发 | 动态语义 |
|---|---|---|---|
| tier0 | 线索化（或 switch）解释器 + 画像采集 | 默认 | — |
| tier1 | 模板 JIT：一条字节码一段固定机器码，值全装箱，算术调 helper | `callee.calls >= tier1_calls` | 无需 deopt |
| tier2 | 画像特化：内联 int/double 算术、特化循环、类型守卫 | 调用够多，或回边够热（OSR） | 守卫失败可降级或 deopt |

`sumto` 这类**只被调用一次、内部有个大循环**的函数，靠调用次数永远等不到编译。
所以 tier2 为每个回边额外发一个 **OSR 入口**（序言 + 跳到该循环的机器码），
解释器在回边变热时从循环头交棒。OSR 入口必须落在**循环体开头**而不是回边指令本身——
解释器交棒前已经执行过那条 FLOOP 的「推进+判定」，从 FLOOP 进入就会推进两次、
每帧丢一格（实测：`for i=0,10` 求和少算一次）。

### 实测（Apple M 系，`-O2` 构建，端到端含编译成本）

```
fib(27)      tier0 10.6ms   tier1 6.6ms (1.60x)   tier2 5.9ms (1.81x)
loop 60k     tier0  2.4ms   tier1 2.3ms (1.03x)   tier2 2.2ms (1.10x)
loop 3e6     tier0 25.5ms   tier1 25.5ms(1.00x)   tier2 19.0ms (1.34x)
```

**这些数字低于我在计划里承诺的 4-8×，原因是设计上的，不是 bug**：

1. tier2 全程 **write-through**——值在每条指令边界都待在帧槽里，没有寄存器分配。
   每次运算都是 `ldr/操作/str`，而真正的 JIT 会把循环携带值留在寄存器里。
2. tier0 解释器本身已经把 int 快路径内联了（NaN-box + 折叠守卫的收益它拿了一半），
   所以基线不低，比值自然被压。
3. `loop 3e6` 的累加器越过 int32 → 提升成 double → int 守卫必然失败 → 走内联浮点路径。
   这是画像正确但快路径选型正确的演示，不是退化为解释器（1.34x 仍为正收益）。

**降级 ≠ 去优化**：算术点的 int 假设失败时，跳到**同一段机器码里的通用 helper 模板**继续跑，
不重建帧、不丢编译成果；deopt 只留给「帧级假设」被打破的场合（FLOOP 的类型守卫）。
这条规则大幅减少了 deopt 站点数量，也正是 `guard_fails` 与 `deopts` 在 `--stats` 里
分开计数的原因。

**反脆弱验证**：`--stats` 里 `deopts > 0` 与 `compiles > 0` 是被测试断言的
（`Engages.*`）。否则差分测试完全可能是「三档其实全走解释器」的假绿。

## 6. 内存管理：不做 GC

非移动竞技场 + 只增不减。代价是长驻程序会耗尽；收益是 JIT 里烤进机器码的偏移和
缓存的 handle 永远有效。两条相关决定：

* **数组元素不内联在对象里**，而是另开一块由 `ArrObj::data` 指过去。
  内联的话扩容必须换对象，而 `push(v, x)` 这类内建函数**拿不到调用方的槽**，
  没法把新 handle 写回去 → 静默 use-stale。换成内部指针后数组 handle 终身不变。
* VM 操作数栈是固定容量（128K 槽），越界报「栈溢出」而不是扩容——扩容会移动基址，
  使所有已编译代码里的 `x_vm` 派生偏移失效。
* 全局槽表**预分配固定容量**，永不 realloc：理由同上，`x_globals` 是函数入口时取的基址。

## 7. 测试策略

| 层 | 抓什么 |
|---|---|
| `test_value.cc` | NaN-box 边界（±0/±Inf/±NaN/INT32 端点）、守卫折叠等价式的**双向**正确性、handle 对齐与驻留 |
| `test_assembler.cc` | golden 指令字 + **把我们的汇编文本交给 llvm-mc 组装并逐字节比对** |
| `test_differential.cc` | 同一程序在 tier0/1/2 下输出逐字节相同；错误路径；deopt/compile 计数非零 |

> **CI 边界**：仓库 CI 在 ubuntu x86-64 上，只能覆盖前端、编码器与不执行机器码的部分；
> 执行 JIT 必须在本机 arm64 上验证。曾尝试 macOS runner，镜像报告
> `pthread_jit_write_protect_supported_np() == 0`，作业无法通过，已撤回。
> 也就是说 `--self-test-jit` 是**本地冒烟闸门**，不是 CI 保险。
> 附带收获：Linux 上的编译失败暴露出 `value.hpp` 缺 `<cstring>`（libc++ 会间接带入、
> libstdc++ 不会），以及 `MAP_ANON` 在 glibc 下依赖 `__USE_MISC`、不保证可用。

llvm-mc 回环不是多余的：它一次抓住了「编码错」和「文本渲染错」两类问题，
而且**已经抓到两个真 bug**——shifter 操作数缺逗号（导致 dump 贴不进任何汇编器）、
以及 `mov` 的规范形式选错导致字节对不上。只测行为的话，这两个都会留到演示当天。

## 8. 已知未完成 / 后续路线

按「性价比 / 剩余难度」排序：

1. **数组元素画像特化**（`ArrObj::elem` 已有不变式与降级逻辑，缺 JIT 侧的
   `ldrb` 守卫 + `ldr w`/`ldr d` 直取）。这是 `--jit=spec` 下 `array_sum` 还没有优势的原因。
2. **调用点内联缓存**：画像里 `last` 字段已在记录，缺「守卫闭包身份 + 直接 `blr` 入口」。
3. **循环携带值的寄存器驻留**：需要给 deopt 站点加 spill 列表（现在 `spill_mask_lo` 恒 0）。
   这是把 1.3x 变成 4x+ 的主要一步，也是 write-through 决策的反面。
4. 循环守卫提升到循环头 + 回边重查（多数剩余收益在此）。
5. 真正的 GC、协程、多返回值、metatable、trace JIT —— 各自都是独立工程。
