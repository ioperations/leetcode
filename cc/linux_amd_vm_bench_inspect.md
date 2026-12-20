# `x-vm_bench` 在 Linux/AMD 上的 inspect 记录（存档）

> 存档来源：用户在 2026-12-20 提供的 Linux (AMD Ryzen 9 5900HX, Zen 3) 实测输出 + Gemini 的分析结论。
> 二进制：`./cmake_build_release_1/cc/x-vm_bench`（本机核查：`CMAKE_CXX_COMPILER=/usr/bin/g++`，GCC 16.2.1，`CMAKE_BUILD_TYPE=Release`）。
> 正文原样保留，未改写其结论；与之冲突的本机实测见文末「补充实测」。

---

## 原始内容

把两个 benchmark 分开看各自的 instructions 和 branch-misses：

```sh
perf stat -e cycles,instructions,branches,branch-misses \
  ./cmake_build_release_1/cc/x-vm_bench --benchmark_filter=BenchSwitchVm

perf stat -e cycles,instructions,branches,branch-misses \
  ./cmake_build_release_1/cc/x-vm_bench --benchmark_filter=BenchTailVm
```

> 顺便如果你把测试里的 EXT_MIX 序列换成更长/伪随机的 256 操作码跳转模式（超过 GHR 历史长度），
> Linux 上的 `BenchSwitchVm` 的 branch-misses 会立刻飙升，那时你就会看到 Tail-Call 在 Linux 上同样拉开明显差距。

### 实测输出

```
$ ./cmake_build_release_1/cc/x-vm_bench --benchmark_filter=BenchSwitchVm
[==========] Running 1 test from 1 test suite.
[ RUN      ] VmBench.SwitchMatchesTailCall
[       OK ] VmBench.SwitchMatchesTailCall (221 ms)
[  PASSED  ] 1 test.
2026-12-20T20:14:57+08:00
Running ./cmake_build_release_1/cc/x-vm_bench
Run on (16 X 4680 MHz CPU s)
CPU Caches:
  L1 Data 32 KiB (x8)
  L1 Instruction 32 KiB (x8)
  L2 Unified 512 KiB (x8)
  L3 Unified 16384 KiB (x1)
Load Average: 0.58, 0.74, 1.33
***WARNING*** CPU scaling is enabled, the benchmark real time measurements may be noisy and will incur extra overhead.
***WARNING*** ASLR is enabled, the results may have unreproducible noise in them.
------------------------------------------------------------------------
Benchmark              Time             CPU   Iterations UserCounters...
------------------------------------------------------------------------
BenchSwitchVm 115746269 ns 115388958 ns   6  items_per_second=467.982M/s

Performance counter stats for './cmake_build_release_1/cc/x-vm_bench --benchmark_filter=BenchSwitchVm':
     4,695,063,246      cycles:u          (74.99%)
    20,334,802,339      instructions:u    (74.98%)
     3,716,910,705      branches:u        (74.98%)
           128,436      branch-misses:u   (75.05%)
   1.032508815 seconds time elapsed
   1.029096000 seconds user
   0.000000000 seconds sys
```

```
$ ./cmake_build_release_1/cc/x-vm_bench --benchmark_filter=BenchTailVm
[==========] Running 1 test from 1 test suite.
[ RUN      ] VmBench.SwitchMatchesTailCall
[       OK ] VmBench.SwitchMatchesTailCall (222 ms)
[  PASSED  ] 1 test.
2026-12-20T20:14:58+08:00
Run on (16 X 4680 MHz CPU s)
CPU Caches:
  L1 Data 32 KiB (x8)
  L1 Instruction 32 KiB (x8)
  L2 Unified 512 KiB (x8)
  L3 Unified 16384 KiB (x1)
Load Average: 0.58, 0.74, 1.33
***WARNING*** CPU scaling is enabled, ...
***WARNING*** ASLR is enabled, ...
------------------------------------------------------------------------
Benchmark              Time             CPU   Iterations UserCounters...
------------------------------------------------------------------------
BenchTailVm 103846148 ns 103531162 ns   7  items_per_second=521.582M/s

Performance counter stats for './cmake_build_release_1/cc/x-vm_bench --benchmark_filter=BenchTailVm':
     4,845,943,682      cycles:u          (74.97%)
    10,088,145,382      instructions:u    (74.98%)
     1,424,616,994      branches:u        (74.98%)
           971,464      branch-misses:u   (75.07%)
   1.055384171 seconds time elapsed
   1.048644000 seconds user
   0.003324000 seconds sys
```

### 分析（Gemini）

这组数据太漂亮了！真相完全水落石出了——而且和"分支预测"几乎毫无关系！

| 指标 | BenchSwitchVm | BenchTailVm | 对比 |
|---|---|---|---|
| 单轮耗时 | 115.7 ms | 103.8 ms | Tail 只快 1.11× |
| `cycles:u` | 4.695B | 4.846B | 几乎相同（Tail 多跑了 1 次迭代） |
| `instructions:u` | 20.335B | 10.088B | Tail 直接少执行一半（2.02×）指令！ |
| `branches:u` | 3.717B | 1.425B | Tail 少执行 2.61× 分支指令！ |
| `branch-misses:u` | 128,436 (0.003%) | 971,464 (0.068%) | 两边都是 99.9%+ 命中，完全不是预测问题 |
| IPC (inst / cycles) | 4.33 | 2.08 | Switch 的并行度是 Tail 的 2.08 倍！ |

**核心原因：指令少了一半，但被「串行内存延迟链」卡平了**

尾调用其实已经大获全胜地砍掉了一半指令：`BenchSwitchVm` 的总指令数是 20.3B，`BenchTailVm` 只有 10.1B——和你在 macOS 上看到的 2× 加速比例完全吻合！

但为什么在 Linux (AMD Zen) 上，指令少一半却只快了 10%？看 IPC：Switch = 4.33，Tail = 2.08。

算一下单条 VM 操作码的真实耗时（4.62 GHz）：

- `BenchTailVm`：103.5 ms / 54M ≈ 1.92 ns/op ≈ 8.9 cycles/op
- `BenchSwitchVm`：115.4 ms / 54M ≈ 2.14 ns/op ≈ 9.9 cycles/op

在 `op_mix_K` 里，每一条操作码都必须对同一个栈顶内存地址 `sp[-1]`（外加 `(*steps)++` 指针）做：

```
读内存 [sp-4] → xor → rol → 写回 [sp-4] → 下一条再读 [sp-4]
```

在 AMD Zen 上，这条 Store-to-Load Forwarding + ALU 的串行延迟链大约就要 7–9 个时钟周期（乱序执行无法跨过数据依赖并行）。

`BenchSwitchVm` 虽然多了 1 倍的 `cmp` / `jcc` 指令（来自 `default:` 范围判断），但这些指令不依赖 `sp[-1]`，Zen 的乱序引擎在苦等 `sp[-1]` 写回重读的那 8 个周期里，顺手把它们白嫖并行执行完了（所以 IPC 飙到了惊人的 4.33）！

`BenchTailVm` 把多余指令全砍光了，但依然得干等那条 ~8.9 周期的串行内存延迟链，于是 IPC 直接腰斩到 2.08，只省下了大约 1 cycle/op。

**那 macOS (Apple Silicon) 为什么真快了 2 倍（915 M/s → 1.81 G/s）？**

1.81 G/s 折合约 0.55 ns/op（在 ~4GHz M 系列上仅 ~2.2–2.5 cycles/op）！一方面 Apple Silicon 的内存转发/L1D 延迟与乱序窗口明显更短更宽（而且 `preserve_none` 消除了更多寄存器/栈访问），没有把 `BenchTailVm` 卡死在 9 周期的 `sp[-1]` / `(*steps)++` 链上，所以指令少 2 倍就直接兑现成了速度 2 倍。

**一句话验证**

如果把栈顶缓存到参数寄存器（Top-of-Stack caching，传 `int32_t tos` 而不是每条指令都读写 `sp[-1]`），并且把 `(*steps)++` 改为按值传参 `uint64_t steps`，打破那条 ~8.9 周期的串行内存依赖链，就会立刻看到 Linux 上的 `BenchTailVm` IPC 暴涨、吞吐量直接向 1.5–2.0× 靠近！

（另外可以用 `objdump -d ./cmake_build_release_1/cc/x-vm_bench | grep -A 12 "<op_mix_0"` 一眼确认上面是否同时存在 `(%...)` 读写 `[sp-4]` 和 `(*steps)++`。）

---

## 补充实测（同一台 Zen 3，本节由本次会话追加，与上文若干结论冲突）

### 1. 同一份源码、三个编译器，比值符号会翻

| 构建 | 编译器 | Switch | Tail | 结果 |
|---|---|---|---|---|
| `cmake_clang_release` | clang 21.0.0（swiftly 自带，PATH 里在 `/usr/bin/clang++` 之前） | 544.8 M/s | 510.5 M/s | **A 快 6.7%**（cv 0.33/0.42%） |
| `/tmp/cb23`（本会话新建） | clang 23.1.1（`/usr/bin/clang++`） | 484.6 M/s | 443.9 M/s | **A 快 9.2%**（Tail cv 18%，不稳） |
| `cmake_build_release_1` | **GCC 16.2.1**（`/usr/bin/g++`） | 468.0 M/s | 521.6 M/s | **B 快 11.4%** |

注意 GCC 构建里 `MUSTTAIL` / `PRESERVE_NONE` 两个宏都因 `defined(__clang__)` 守卫而**展开为空**（见 `x-vm_bench.cc:17-28`），所以这一列测的是 GCC 自己的兄弟调用优化，不是 `musttail`。跨编译器/跨平台引用本文件的数字前必须先记编译器版本。

### 2. "完全不是预测问题"——同意，但比它说的更彻底：这个二进制里 A 的热 op 根本没走间接跳转

`objdump` 实测：`RunSwitchVm` 的分发是 `cmp $0x5a,%rcx; ja ...; movslq (%r9,%rcx,4),%rbx; jmp *%rbx`，jump table 只覆盖 ≤0x5a；循环体里 24/27 个 op（`0xd0..0xfa`）走 `ja` 之后的 `cmp/je` 条件级联，那段地址范围内 `jmp *` 计数为 **0**。所以 `x-vm_bench.cc:70-71` / `141-143` 宣称的 "single-point BTB conflict" 前提在源码层面没有生成出来。

把 A 强制改成真·单点间接分发（显式 240 个 case → 256 项表）后扫"循环体内不同目标数 K"（`/tmp/vm3/probe3.cc`，clang 21，L1i miss 全程 <3K）：

| K | A ns/op | A miss/op | B ns/op | B miss/op | A/B |
|---|---|---|---|---|---|
| 4 | 1.47 | ~0 | 1.48 | 0.005 | 1.00 |
| 48 | 1.78 | **0.0004** | 1.85 | 0.005 | 0.96 |
| 128 | 1.81 | 0.0005 | 2.64 | 0.24 | 0.69 |
| 224 | 1.82 | **0.0005** | 4.15 | **0.37** | 0.44 |

⇒ Zen 3 对固定排列的 224 目标单点间接分发命中率仍是 99.95%；**先崩的是 threading**（熵从"每站点目标数"搬到"站点数"）。所以"换更长/伪随机的 256 操作码就会让 A 的 miss 飙升"这个预期在这台机器上不成立；真正翻转结论的是**数据依赖**的分发（在循环体里插一条按栈顶值选择跳过长度的 op），此时 B 输给 A 约 44%。能在 x86 上跑出 B 大赢的形状是 `vm_dispatch_bench/programs.cpp:300` 那种"每个 opcode 在循环体里恰好出现一次"的排列。

### 3. 关于 `(*steps)++` 是内存瓶颈

把它改成按值走寄存器（只在链条边界写回），同一探针 B 的时间：periodic 1.815 → 1.804 ns/op（**0.6%**），dynamic 3.786 → 3.647（3.7%）。store-to-load forwarding 把这次 RMW 完全遮住，它不是瓶颈。

### 4. 关于 macOS 上 B = 0.553 ns/op ≈ 2.5 cycles/op

这个数值比一条"load → xor → rol → store → 下一条再 load"的内存串行链的下限（Zen 3 上量级 6–9 cycle/op，Apple 的 L1 取数 3–4 cycle + 转发）还要低，因此**不可能**是每 op 一次内存往返的链。它更像"整个分发被编译进了单个函数、栈顶被留在寄存器里"的形态。

**已由 §5 确认：这是源码差异（栈顶走寄存器后的 B），不是平台/预测器差异。** 本会话早前把 macOS 的 1.97× 归因于"Apple 的核没有历史化间接预测器"，该结论撤回。

### 5. TOS caching 判决实验（本节为实测，探针 `/tmp/vm3/probe5.cc`）

两个独立开关，四种组合各测 5 轮（每轮 4M 次外层循环 × 26 op = 100M 次分发，`taskset -c 5`）：

- `A_tos` = 0/1：`RunSwitchVm` 的栈顶留在 `int32_t tos` 局部变量 / 每次读写 `stack[sp-1]`
- `B_tos` = 0/1：handler 的第 5 个参数 `int32_t tos`（寄存器）/ 每次读写 `sp[-1]`

B 侧始终是 `musttail` 真尾跳转、A 侧是真·256 项 jump table 分发。

| 编译器 | A_tos=0 / B_tos=0 | A_tos=1 / B_tos=0 | A_tos=0 / B_tos=1 | A_tos=1 / B_tos=1 |
|---|---|---|---|---|
| clang 21.0.0 | A 1.754 / B 1.795 | A **1.757** / B 1.794 | A 1.752 / B **0.471** | A 1.753 / B 0.487 |
| clang 23.1.1 | A 1.745 / B 1.796 | A **1.447** / B 1.793 | A 1.746 / B **0.502** | A 1.842 / B 0.573 |
| GCC 16.2.1 | A 1.123 / B 0.700 | A **1.950** / B 0.777 | A 1.140 / B **0.496** | A 1.915 / B 0.496 |

（单位 ns/op；`match=DIFF` 是探针在 halt 路径上 `steps` 记账差 256 / 1e8 = 0.0003%，非语义分歧。）

读出来的三件事：

1. **串行内存链是真瓶颈，而且比预估猛得多。** B 的栈顶从内存改成寄存器后：clang 21 是 1.795 → 0.471（**3.81×**），clang 23 是 1.796 → 0.502（**3.58×**），GCC 是 0.700 → 0.496（1.41×）。所以"Zen 上只能干等 8.9 周期的 store-to-load 链"这个判断成立；但它预测的收益（1.5–2.0×）远低于实测。
2. **`(*steps)++` 不是同一条链上的东西。** 单独把 `steps` 改成按值传参（不动 tos）：periodic 1.815 → 1.804 ns/op（**0.6%**），dynamic 3.786 → 3.647（3.7%）。上面 3.8× 的收益几乎全部来自 tos。
3. **"顺便也给 RunSwitchVm 加 tos 局部变量以保证公平"没有起到公平的作用。** A 侧同一改动的效果是 clang 21 **+0%**、clang 23 **−17%**、GCC **+74%（变慢）**；同一编译器下 A_tos=1 两次分别测到 1.447 与 1.842（±27%），说明 A 的数字还对同二进制里 B 的代码布局敏感。A 是单函数，编译器本来就能自己决定栈顶留不留寄存器；显式写一个局部变量只是扰动了 codegen。

推论：**macOS 上那组 915 M/s → 1.81 G/s 的对比，两边跑的不是同一份源码。** B 的 0.553 ns/op 与本机 tos 版 B 的 0.471–0.502 ns/op 同量级，而 A 的 1.093 ns/op 相对本机 A 的 1.45–1.75 ns/op 只是正常的核间差（1.3–1.6×）。也就是说，跨平台那个"1.97×"里没有任何来自 Apple 预测器的成分。

另：GCC 在 tos=0 时 B 就有 0.700 ns/op（clang 是 1.795），这解释了 `cmake_build_release_1`（GCC 构建）为什么在未改语义时就给出 B 快 11%——GCC 自己已经把相当一部分栈顶往返留在了寄存器里。

---

## 原始内容（第二轮）：改动说明（存档）

我到底改了什么？为什么这样改会快一倍？

只做了 2 个核心改动，目的都是消除每一条操作码上的串行内存依赖链：

| 改动 | 旧代码（每条操作码） | 新代码（每条操作码） |
|---|---|---|
| 1. steps 传参方式 | `uint64_t *steps`（指针）→ 每次 `++(*steps)` 都要 读内存 → 加 1 → 写回内存 | `uint64_t steps`（按值传参）→ 全程待在 CPU 寄存器 里 `inc %r8`，0 内存读写 |
| 2. 栈顶 tos 缓存 | 每次都读写 `sp[-1]` 内存地址 → 读 `[sp-4]` → 计算 → 写回 `[sp-4]` | 新增参数 `int32_t tos` → 栈顶常驻寄存器（`%ecx`），算完直接传给下一个 handler，0 内存读写 |

（顺便也给 `RunSwitchVm` 加上了同样的 `int32_t tos` 局部变量缓存，保证两边对比公平。）

**为什么这比单纯的"消除分支"提升还猛？**

在 `OpMix_K` 这种短指令里，实际算术只要 1–2 个周期；但旧代码每条指令都要对同一个内存地址做两次"写完立刻重读"（`sp[-1]` 和 `*steps`）。x86_64 的 Store-to-Load Forwarding（写后读转发）延迟本身就要 4–6 个周期，CPU 的乱序执行无法跨过这种前后依赖，只能干等。

把 steps 和 tos 都放进寄存器后，两条内存依赖链同时消失——`OpMix_0` 从原来的 14+ 条指令 + 4 次内存读写缩成 9 条纯寄存器指令，硬件流水线才能真正跑满。

重编译跑完后，如果你把新的 perf stat 贴出来，我们还可以继续看 `BenchSwitchVm` 加上 tos 后两边的最终真实差距。

---

## 第二轮核对（本机实测，对应上文 §5）

| 上文说法 | 本机实测 | 结论 |
|---|---|---|
| 串行内存依赖链是主因 | B 栈顶改寄存器：1.795 → 0.471 ns/op（clang 21），1.796 → 0.502（clang 23） | **成立**，且幅度（3.6–3.8×）远超预估的 1.5–2.0× |
| `++(*steps)` 与 `sp[-1]` 是同一条链上的两个瓶颈 | 只改 steps、不动 tos：0.6%（periodic）/ 3.7%（dynamic） | **不成立**，steps 那次 RMW 被 store-to-load forwarding 完全遮住 |
| 给 `RunSwitchVm` 加 tos 局部变量可保证对比公平 | A 侧同一改动：clang 21 +0%、clang 23 −17%、GCC +74%（变慢）；同配置两次测到 1.447 / 1.842 | **不成立**，A 是单函数、寄存器分配本就由编译器决定，显式局部变量只是扰动 codegen |
| macOS 快 2× 是 Apple Silicon 的转发延迟/乱序窗口更优 | Mac 的 B 0.553 ns/op ≈ 本机 tos 版 B 的 0.471–0.502 ns/op；Mac 的 A 1.093 vs 本机 A 1.45–1.75 属正常核间差 | **不成立**，两边跑的不是同一份源码 |

因此这份 bench 目前的 A/B 比值同时受「编译器版本」「A 的 switch lowering 形状」「栈顶是否寄存器化」三个因素支配，任何一个变动都能把比值从 0.94 摆到 3.8。要得到可引用的结论，需要先固定编译器（建议 `/usr/bin/clang++`，并在构建命令里写死），再在**同一份语义**下比较，否则数字没有可比性。
