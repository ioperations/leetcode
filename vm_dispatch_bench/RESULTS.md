# VM dispatch: big `switch` vs `[[clang::musttail]]` threaded dispatch

Two interpreters for **one identical stack VM**, timed on the same bytecode.

| id | file | dispatch strategy |
|---|---|---|
| **A** | `vm_switch.cpp` | the ordinary one: a `for(;;) { switch (opcode) { ... } }` with **256 cases** |
| **B** | `vm_tailcall.cpp` | the optimization: one function per opcode, each ending in a guaranteed tail **jump** to the next handler (`[[clang::musttail]]`) |
| C | `vm_goto.cpp` | optional context: computed goto / labels-as-values (`goto *table[op]`) |

**A re-measurement of everything below with Google Benchmark is in
[`RESULTS_gb.md`](RESULTS_gb.md).** It confirms the aggregate (1.405x at `-O2`,
1.161x at `-O3`) and corrects one number here: the `opcode_scan` speedup at `-O3`
was 3.4x only because implementation A got an unlucky code layout in that
particular binary; with a differently laid out binary (and with
`-falign-functions=64 -falign-jumps=32 -falign-loops=32`) A runs that program
twice as fast and the real `-O3` ratio is ~1.66x. The `-O2` ratio (~3.4-3.5x) holds
in both drivers.

**Headline (geometric mean over 6 programs, ns per VM instruction):**

| build | A | B | C | **B vs A** | B wins on |
|---|---|---|---|---|---|
| clang++ `-O2` | 1.421 ns | 0.993 ns | 1.226 ns | **1.431× faster** | 6 / 6 |
| clang++ `-O3` | 1.156 ns | 0.986 ns | 1.243 ns | **1.172× faster** | 4 / 6 |

Best single case: `opcode_scan`, a program whose loop body touches all 256 opcode
slots — **3.4–3.6× faster** with tail-call threading, at both optimization levels.
Worst case: `fib_iter` at `-O3` — B is **1.9× slower** (see *Why one program
regresses*).

## Environment

```
cpu      : AMD Ryzen 9 5900HX with Radeon Graphics (Zen 3, 8 cores / 16 threads, family 25 model 80)
kernel   : Linux 6.12.112-1-MANJARO, x86-64
compiler : clang version 23.1.1 (Target: x86_64-pc-linux-gnu)
flags    : -std=c++17 -O2|-O3 -Wall -Wextra -Wpedantic -DNDEBUG   (no sanitizers, deliberately)
pinned   : sched_setaffinity to CPU 5 (sibling CPU 4), measured 7 independent process samples
governor : amd-pstate-epp "powersave" with boost enabled -> core clock varies 3.7-4.64 GHz
           (turbo could not be disabled without root; this is the main noise source)
load     : ~0.25 1-min load average, two idle agent processes on the box
```

`perf_event_paranoid=2`, so user-space counters (`cycles:u`, `instructions:u`,
`branch-misses:u`) were available; branch-stack (LBR) sampling is **not**
supported on this CPU by this perf/kernel, which is the one mechanistic claim I
could not prove directly (noted where it matters).

## musttail probe (done first, before writing anything)

```c
static void h_b(Vm &);
static void h_a(Vm &v) { v.pc++; [[clang::musttail]] return h_b(v); }
static void h_b(Vm &v) { v.acc += v.pc; if (v.pc >= 1000000) return; [[clang::musttail]] return h_a(v); }
```

`clang++ -std=c++17 -O2` compiled it and it ran a 1,000,000-deep mutual recursion
without growing the stack, returning the correct sum. So **implementation B is real
tail-call threading, not a fallback**: every one of the 256 handlers ends in
`jmp *(%reg,%reg,8)` and the compiler emits **zero `call` instructions** in the
interpreter (`make asm`, output saved in `asm_O2.txt` / `asm_O3.txt`):

```
B vm_tailcall.cpp
  tail jumps to a handler ......... 256
  real calls in the interpreter ... 0
  functions emitted ............... 260          # 256 handlers + entry + Publish + ...
A vm_switch.cpp  (-O2)
  indirect dispatch jumps ......... 2            # one central dispatch per switch instantiation
  jump-table rows ................. 512          # 256 .long rows x 2 instantiations
A vm_switch.cpp  (-O3)
  indirect dispatch jumps ......... 95           # 90 of them inside the timed RunSwitch alone
```

The `-O3` line for A is the important one and is discussed below: at `-O3` clang
already reverse-threads the big switch, so A is not the naive "one central
indirect jump + loop back" code at that level. At `-O2` it is.

## What is being compared

Both implementations share `vm_common.hpp`: the same 256-opcode enum, the same
16-byte `Instr {uint8_t op; int64_t imm;}` encoding, the same 4096-slot operand
stack, 4096-slot data memory and 1024-slot call stack, the same relative branch
targets, and the same trap checks (divide-by-zero, call-stack overflow,
`LOADI`/`STOREI` bounds). Opcodes 0..34 do real work (NOP, PUSH, POP, DUP, SWAP,
ADD, SUB, MUL, DIV, MOD, NEG, NOT, AND, OR, XOR, SHL, SHR, LT, GT, EQ, LE, GE,
NE, JMP, JZ, JNZ, LOAD, STORE, INC, DEC, CALL, RET, HALT, plus the two
indexed-memory extensions LOADI/STOREI). Opcodes 35..255 are defined no-ops, each
with its own case label / handler function / goto label (generated from
`reserved.def`, see `gen_reserved.py`), so every dispatch table really spans 256
entries instead of being a 30-case switch.

Fairness detail that matters: in B the loop-carried state is passed **by value in
the handler parameters** (`VmState&, const Instr *ip, int64_t *sp, int64_t *mem,
int64_t *cp`) so pc, stack pointer, memory base and call-stack pointer live in
registers (`rdi/rsi/rdx/rcx/r8`) across the whole run — exactly as they do in A's
loop. Without this, B would pay an ABI round-trip per instruction and the
comparison would be meaningless. All 256 handlers share one identical signature,
which is what makes the tail call a jump.

## Correctness gate (before any timing)

`./vm_dispatch_bench --verify` runs every program on A, B and C from identical
initial state and compares the **full observable state** — status, stack depth,
call depth, final pc, all 4096 operand-stack slots and all 4096 memory slots —
plus a FNV-1a hash of it. It also checks `countdown_sum` against the closed form
N(N+1)/2 and `call_square_sum` against n(n+1)(2n+1)/6.

```
program             insns    exec'd         state hash  final state
countdown_sum          16   1500008   26d2285ddfea2bfc  ok: A==B==C, stack depth 1, result 11250075000
fib_iter               30   2604006   78dc62214cec5564  ok: A==B==C, stack depth 1, result 1346269
array_sum              27   1599126   e7b828d29de7ba79  ok: A==B==C, stack depth 1, result 8384155955
branch_heavy           45   2610008   28a626dab54afb86  ok: A==B==C, stack depth 1, result 131069
call_square_sum        24   2160008   add0bbccadaed068  ok: A==B==C, stack depth 1, result 576007200020000
opcode_scan           243   1912006   e63e6d2d2f0e16d0  ok: A==B==C, stack depth 1, result 0
```

11,250,075,000 = 150000·150001/2 ✓ and 576007200020000 = Σi² for i=1..120000 ✓,
so the VM is computing the right answers, not merely the same answers.

## Benchmark protocol

`./measure.sh 7 5 31` — 7 independent process invocations per optimization level;
inside each process, 2 warmup runs then 31 timed repetitions, **interleaved
A,B,C,A,B,C,** so frequency drift hits all three equally; median-of-repetitions
per sample, median-of-samples in the tables. Times come from
`clock_gettime(CLOCK_MONOTONIC)`. `aggregate.py` folds the CSV samples; raw
per-sample output is in `report_O2.txt` / `report_O3.txt` and
`results_O2.csv` / `results_O3.csv`.

Within one process the repetitions are tight (min/median/max usually <1.5% apart,
occasionally ~5% for B). **Across process invocations B moves by 10-25% on some
programs** (`fib_iter`: sample medians 1.51..2.10 ns/instr at `-O3`). That spread
is real and is why the tables are medians of 7 samples; treat a difference of
under ~10% as noise.

## Results

### `-O2` — A keeps one central dispatch, B threads (7 samples × 31 reps)

| program | instructions | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B sample spread |
|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 1.165 | 1.099 | 1.165 | 1.060× | 1.000× | 0.90..1.19 |
| fib_iter | 2,604,006 | 1.828 | 1.720 | 1.731 | 1.063× | 1.056× | 1.45..1.75 |
| array_sum | 1,599,126 | 1.212 | 0.831 | 1.195 | **1.458×** | 1.014× | 0.65..1.09 |
| branch_heavy | 2,610,008 | 1.425 | 1.320 | 1.267 | 1.079× | 1.125× | 1.14..1.44 |
| call_square_sum | 2,160,008 | 1.265 | 0.936 | 1.174 | **1.352×** | 1.077× | 0.79..1.04 |
| opcode_scan | 1,912,006 | 1.770 | 0.495 | 0.946 | **3.575×** | 1.872× | 0.49..0.51 |
| **geometric mean** | | **1.421** | **0.993** | 1.226 | **1.431×** | 1.159× | |

704 M instr/s (A) → 1007 M instr/s (B).

### `-O3` — A gets reverse-threaded by clang, B unchanged

| program | instructions | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B sample spread |
|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 1.015 | 1.056 | 1.228 | 0.962× | 0.827× | 0.80..1.07 |
| fib_iter | 2,604,006 | 1.048 | 2.028 | 1.710 | **0.517×** | 0.613× | 1.51..2.10 |
| array_sum | 1,599,126 | 0.929 | 0.765 | 1.196 | **1.214×** | 0.777× | 0.65..0.83 |
| branch_heavy | 2,610,008 | 1.422 | 1.229 | 1.279 | 1.157× | 1.112× | 1.20..1.35 |
| call_square_sum | 2,160,008 | 1.017 | 0.922 | 1.174 | 1.104× | 0.866× | 0.82..0.98 |
| opcode_scan | 1,912,006 | 1.668 | 0.496 | 0.978 | **3.366×** | 1.705× | 0.48..0.50 |
| **geometric mean** | | **1.156** | **0.986** | 1.243 | **1.172×** | 0.930× | |

865 M instr/s (A) → 1014 M instr/s (B). Computed-goto C sits between the two at
`-O2` (1.16× vs A) and is a net loser at `-O3` (0.93×), where A has already been
threaded by the compiler.

## Why tail-call threading wins

1. **The loop-back branch disappears.** A's interpreter body is "execute case,
   `break`, jump back to the loop head, re-fetch, indirect jump". That is two
   control transfers per instruction where B has one: the tail jump *is* the
   loop. `musttail` guarantees the frame is reused, so the jump also carries no
   prologue/epilogue and no `call`/`ret` pair (verified: 256 tail jumps, 0 calls).
2. **Dispatch is specialized per site.** A's single indirect jump must predict
   every opcode transition of the program at one address; the target is
   megamorphic and the predictor either learns a long cycle or gives up. B splits
   the same indirect branch into one site *per opcode handler*, and each site
   only ever has to predict that opcode's successors. On `opcode_scan`, where the
   stream walks all 256 slots in a fixed order, A's merged no-op cases collapse
   into one hopeless site while B has 256 essentially monomorphic ones. That is
   where the 3.6× comes from.
3. **State stays in registers, code stays small.** Each handler is a handful of
   instructions fetched as its own function, so the fetch/dispatch/execute
   sequence for the hot opcodes is dense instead of scattered through one large
   function body: A's interpreter is one function of 1.5 KB at `-O2` and 3.6 KB at
   `-O3` (`nm --size-sort`), B's hot handlers are 8-30 bytes each.
4. **Fewer retired x86 instructions per VM instruction.** From `perf`
   (`perf_O2.txt`, `perf_O3.txt`; 60 reps of each program, one implementation
   per run): `countdown_sum` retires 821.7 M instructions in A vs 713.7 M in B for
   the same 90 M VM instructions — 9.1 vs 7.9 host instructions per bytecode
   instruction, because B has no re-dispatch/re-load bookkeeping at a shared loop
   head.

The branch-miss column is the sharpest signal, and it also exposes the limit of
the technique:

| program (–O3) | A cycles | B cycles | A branch-misses | B branch-misses |
|---|---|---|---|---|
| countdown_sum | 378.6 M | 377.8 M | 15,524 | 15,962 |
| array_sum | 400.9 M | 342.0 M | 22,976 | 22,833 |
| call_square_sum | 527.1 M | 478.5 M | 15,951 | 15,891 |
| **fib_iter** | 784.1 M | 1,340.2 M | 139,761 | **29,932,709** |
| **opcode_scan** | 860.1 M | 253.9 M | **18,945,723** | 2,893,500 |

### Why one program regresses

`fib_iter` at `-O3`: B runs 14% *fewer* instructions but takes 71% more cycles,
and the entire difference is 29.9 M mispredicted dispatch jumps (~20% of its
dispatches) against A's 140 K. The mechanism is dispatch-site target
multiplicity: `fib_iter` uses only ~8 opcodes but reuses them in many different
positions, so B's single `LOAD` handler site must predict 5 different successors.
At `-O3` clang has given A *more* dispatch sites than it has opcodes (the timed
`RunSwitch` holds 90 of them for 35 real opcodes, i.e. the switch was
reverse-threaded and the dispatch tail-duplicated into copies of each case
block), so A ends up with per-transition sites that stay monomorphic where B has
per-opcode sites that do not. Evidence: at `-O2`, where A has exactly 2 dispatch sites (one central jump)
and B has 256, the same program flips to B winning (1.063×) and B's fib_iter miss
count stops mattering. In other words **the win is a branch-predictor win, and it
is earned or lost depending on how the compiler happened to carve up the switch**
— it is not a property of "tail calls are faster than switches".

Two supporting observations, both negative results worth recording:

- **`-DVM_RESTRICT`** (asserting the three `int64_t*` handler parameters are
  disjoint arrays, which they are) changed nothing measurable: B's geometric mean
  0.908 → 0.910 ns/instr, fib_iter 1.754 → 1.646 (still inside the sample spread).
  So the regression is not store-to-load-forcing/alias pessimism at the ABI
  boundary; it is prediction.
- **C (computed goto)** keeps the state in registers like B but inside one
  function. It landed between A and B at `-O2` (1.16× vs A) and behind both at
  `-O3` (0.93×), and it beat B on exactly one program (`branch_heavy` at `-O2`,
  1.267 vs 1.320 ns/instr, inside the run-to-run spread). Per-site dispatch was already
  what `-O3` gives A for free, so C's only remaining difference is code layout.

## Caveats

- One Zen 3 core, one machine, no core isolation (`isolcpus`), boost left on, and
  other agent processes idle on the box. Frequency changes between samples are
  visible in the raw files.
- Absolute numbers are ~1 ns/instruction and dominated by dispatch prediction;
  a different opcode mix or a VM with memory operand traffic (objects, GC
  barriers, big frame loads) would reorder these results.
- B loses the compiler's ability to see across instruction boundaries, so it can
  never fuse two adjacent bytecodes the way A's single-function loop can.
- `fib_iter`'s regression is measured, and its explanation is an inference from
  counters + site counts; LBR branch-pair sampling (which would nail it) is not
  available on this host.

## Reproduce

```sh
cd vm_dispatch_bench
make                 # clang++ -std=c++17 -O3 -Wall -Wextra -Wpedantic -DNDEBUG
make check           # correctness gate: A == B == C on every program
make run             # single interleaved timing run, 21 reps
./measure.sh 7 5 31  # the numbers in the tables above (writes results_O{2,3}.csv,
                     # report_O{2,3}.txt and prints the aggregate)
make asm             # dispatch-shape evidence (same output as asm_O{2,3}.txt)
./profile.sh 60      # perf counters per implementation per program (perf_O{2,3}.txt)
./vm_dispatch_bench --help

# or with Google Benchmark instead of the in-tree timing harness:
make bench_gb && ./run_gb.sh 11 0.2s 5
```

## Files

| path | what |
|---|---|
| `/home/tablinux/orca/workspaces/leetcode.rs/vm-dispatch-bench/vm_dispatch_bench/vm_common.hpp` | opcode space, VM state, runner declarations, program/assembly helpers, state comparison |
| `.../vm_switch.cpp` | implementation A (big switch) + the instruction-counting interpreter |
| `.../vm_tailcall.cpp` | implementation B (`[[clang::musttail]]` threading, 256 handlers) |
| `.../vm_goto.cpp` | implementation C (computed goto, optional context) |
| `.../programs.cpp` | the six bytecode programs |
| `.../bench.cpp` | gate + timing driver (`--verify`, `--csv`, `--solo`, `--core`, `--reps`) |
| `.../reserved.def` + `.../gen_reserved.py` | the 221 filler opcodes and how they were generated |
| `.../Makefile` | build (`make`, `make check`, `make run`, `make asm`) |
| `.../measure.sh`, `.../aggregate.py`, `.../inspect_asm.sh`, `.../profile.sh` | measurement, aggregation, asm and perf evidence |
| `.../bench_gb.cpp`, `.../gate.hpp`, `.../run_gb.sh`, `.../aggregate_gb.py` | Google Benchmark driver, shared gate, sweep and JSON aggregation (`RESULTS_gb.md`) |
| `.../results_O2.csv`, `.../results_O3.csv`, `.../report_O2.txt`, `.../report_O3.txt`, `.../perf_O2.txt`, `.../perf_O3.txt`, `.../asm_O2.txt`, `.../asm_O3.txt` | captured raw evidence for the tables above |
