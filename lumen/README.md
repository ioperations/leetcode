# Lumen —— 带三级 JIT 的演示型脚本语言

一门 Lua 风味的小语言，重点是**手写的 arm64 机器码 JIT**：
解释器 → 模板法基线 JIT → 画像特化 JIT（类型守卫 / 原地降级 / 去优化 / OSR）。
不是玩具壳子：机器码是自己编码的，可执行内存是真的 `MAP_JIT`，加速比是真的测出来的。

* 语言设计 → [SPEC.md](SPEC.md)
* 架构与 JIT 设计（含实测数字与偏差原因） → [ARCHITECTURE.md](ARCHITECTURE.md)

## 构建与测试

接在仓库既有的 CMake 流程里（根 `CMakeLists.txt` 已 `add_subdirectory(lumen)`）：

```sh
cmake -S . -B cmake_build -G Ninja && cmake --build cmake_build --target lumen lumen_test -j 8
ctest --test-dir cmake_build -R lumen --output-on-failure
./cmake_build/lumen/lumen --self-test-jit          # 先确认本机可执行内存通路
```

## 五分钟体验

```sh
L=./cmake_build/lumen/lumen

# 跑程序
echo 'fn fib(n) { if n < 2 { return n }  return fib(n-1) + fib(n-2) }
print(fib(25))' > /tmp/x.lm
$L --jit=off /tmp/x.lm        # 只解释
$L --jit=spec /tmp/x.lm       # 允许特化

# 看三级阶梯各自的机器码（演示的主战场）
$L --jit=base --dump-asm lumen/bench/fib.lm | less
$L --jit=spec --dump-asm lumen/bench/fib.lm | less

# 看 JIT 是不是真的在工作（deopts/compiles 必须非零，否则是假绿）
$L --jit=spec --stats lumen/bench/loop_num.lm

# 测速表
lumen/scripts/run_bench.sh
```

想看真正生成的指令，把 dump 出来的字节交给 LLVM 反汇编（独立交叉校验）：

```sh
lumen/scripts/dump_asm.sh lumen/bench/fib.lm | \
  /opt/homebrew/opt/llvm/bin/llvm-objdump -d -triple=arm64 --no-show-raw-insn
```

## 语言速览

```lua
let a = 7
print(a + 1, a / 2, a // 2, a % 2)      -- number 是 int32 / double 双表示
print("hi" .. " there", #"abc", 2147483647 + 1)

fn fib(n) {                              -- 闭包、词法捕获
  if n < 2 { return n }
  return fib(n - 1) + fib(n - 2)
}

let v = [1, 2, 3]
for i = 0, #v - 1 { print(v[i]) }        -- for 上下界 inclusive，step 可为负
for i = 10, 0, -1 { if i == 7 { break } }
while a > 0 { a = a - 1 }

let counter = fn() {
  let c = 0
  return fn() { c = c + 1  return c }    -- c 被内层捕获 → 住在 upvalue 单元里
}
```

## 目录

```
src/
  value.hpp        NaN-box：装箱布局、守卫等价的来源
  arena.hpp/.cc    非移动竞技场 + 对象布局（偏移被 JIT 烤进立即数，全部 static_assert）
  opcodes.def      X-macro 操作码表：分派表/dump/tier1/tier2 共用同一张表
  bytecode.hpp     Proto / SiteProf / DeoptSite
  lexer.* parser.* ast.hpp
  emit.hpp/.cc     两遍式编译（符号表遍 + 发射遍）
  globals.hpp      全局槽（固定容量：扩容会让 JIT 里的基址全部失效）
  runtime.*        语义唯一定义点：helper 分「纯」与「可重入」两类
  vm_core.inc      handler 主体，被两个宿主各包含一次
  vm_switch.cc / vm_threaded.cc      switch 与直接线索化分派
  execmem.*        MAP_JIT / W^X 翻转 / icache 同步
  abi.hpp          寄存器分配与 VM 字段偏移（JIT 的 ABI 契约）
  arch/arm64/      assembler（手写编码器）+ jit_emit（tier1/tier2 统一代码生成）
  jit_stub.cc      非 arm64 平台的替身，保证 Linux CI 也能编译前端
test/              值表示 / 编码器 / 三档差分
bench/             演示用基准程序
scripts/           run_bench.sh、dump_asm.sh
```

## 平台支持

| 平台 | 前端 + 编码器测试 | JIT 实际执行 |
|---|---|---|
| macOS / arm64 | ✅ | ✅（本机验证） |
| Linux / x86-64 | ✅ | ❌ 替身返回「不可用」 |
| macOS / x86-64 | ✅ | ❌ |

x86-64 后端是刻意推迟的：编码器要重写一遍，而 tier 逻辑与帧 ABI 可以原样复用。

**CI 覆盖范围（重要）**：仓库 CI 跑在 ubuntu（x86-64），对 lumen 只覆盖前端、字节码、
编码器以及「不执行机器码」的部分——`jit_stub.cc` 会让 JIT 执行相关测试自动 skip。
**arm64 机器码执行不在 CI 覆盖范围内**：曾加过 macOS runner 作业，但该镜像报告
`pthread_jit_write_protect_supported_np() == 0`，`--self-test-jit` 必然失败，已撤回。
所以在 Apple Silicon 本地验证是必需的一步：

```sh
./cmake_build/lumen/lumen --self-test-jit     # 真的发射并执行机器码
ctest --test-dir cmake_build -R lumen         # 三档差分 + 编码器 golden + llvm-mc 回环
```

`--stats` 里 `compile_*` / `exec_*` 非零，是「差分测试不是假绿」的判据：
若两者为 0，说明三档其实全走了解释器，测试通过也毫无意义。


## 关于加速比的诚实说明

实测 fib 1.81×、数值循环 1.0–1.34×，**低于我在设计阶段承诺的 4–8×**。
原因写在 ARCHITECTURE.md 第 5 节，核心是 tier2 采用 write-through（不做寄存器分配），
换来的是 deopt 不需要栈映射、OSR 不需要搬状态——这是一个有意识的取舍，
不是没做完。剩下那部分收益的主要来源（循环携带值驻留寄存器、数组元素特化）
列在 ARCHITECTURE.md 第 8 节。
