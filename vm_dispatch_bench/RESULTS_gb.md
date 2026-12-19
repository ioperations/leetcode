# Google Benchmark results — switch vs tail-call threading

This is the same measurement as `RESULTS.md`, with the timing redone on
**Google Benchmark** instead of the custom `clock_gettime` harness. Nothing about
what is measured changed: the three interpreters (`vm_switch.cpp`,
`vm_tailcall.cpp`, `vm_goto.cpp`), the shared 256-opcode VM (`vm_common.hpp`), the
six bytecode programs (`programs.cpp`) and the correctness gate are untouched. The
gate now exists in two copies — inline in `bench.cpp` and, for the new driver, in
`gate.hpp` — and `run_gb.sh` diffs the state hashes they emit so they cannot drift;
one extra anchor assertion was added to both (see *Gate*).

**Headline, from the framework's own `median` aggregates over 11 repetitions:**

| build | A ns/instr | B ns/instr | C ns/instr | **B vs A** | B wins | best / worst |
|---|---|---|---|---|---|---|
| `-O2` | 1.401 | 0.997 | 1.220 | **1.405×** | 6 / 6 | `opcode_scan` 3.47× / `branch_heavy` 1.03× |
| `-O3` | 1.109 | 0.955 | 1.225 | **1.161×** | 5 / 6 | `opcode_scan` 1.66× / `fib_iter` 0.76× |

The custom harness (`RESULTS.md`) reported 1.431× and 1.172×. **The framework
agrees to within 3% on the aggregate**, and the two per-program disagreements are
explained below — one of them is a real finding about the earlier numbers.

## How Google Benchmark was obtained

No vendoring and no network were needed:

- **Used:** the system package — `/usr/include/benchmark/benchmark.h`,
  `/usr/lib/libbenchmark.so.1.9.5`, `pkg-config --modversion benchmark` → `1.9.5`.
  The Makefile asks pkg-config first and falls back to a bare `-lbenchmark`:
  ```make
  GB_CFLAGS := $(shell pkg-config --cflags benchmark 2>/dev/null)
  GB_LIBS   := $(shell pkg-config --libs benchmark 2>/dev/null || echo -lbenchmark)
  ```
- The repo's own CMake fetch for `cc/` is a source copy at
  `/home/tablinux/Github/leetcode.rs/cmake_build/_deps/gbench-src` (this worktree
  has no `cmake_build/`, it exists in the main checkout). If the system package
  had been missing, the fallback would be
  `cmake -S . -B cmake_build && ninja -C cmake_build` and then link against
  `cmake_build/_deps/gbench-build`, or `add_subdirectory` the fetched source.

`-lbenchmark` only (not `-lbenchmark_main`): the driver supplies its own `main` so
it can run the gate and register benchmarks after the programs are built.

## Commands

```sh
cd /home/tablinux/orca/workspaces/leetcode.rs/vm-dispatch-bench/vm_dispatch_bench
make bench_gb                                   # clang++ -std=c++17 -O3 -Wall -Wextra -Wpedantic -DNDEBUG -lbenchmark
make OPT=-O2 bench_gb                           # same driver at -O2
make check                                      # custom driver's gate, still works unchanged

taskset -c 5 ./vm_dispatch_bench_gb --benchmark_repetitions=11 --benchmark_min_time=0.2s \
  --benchmark_enable_random_interleaving=true --benchmark_counters_tabular=true \
  --benchmark_out=gb_O3.json --benchmark_out_format=json          # console goes to gb_O3.txt

./run_gb.sh 11 0.2s 5                           # the whole thing: -O2 and -O3, both binaries,
                                               # gate cross-check, JSON + console + aggregate
python3 aggregate_gb.py gb_O2.json gb_O3.json   # tables from the framework medians
```

`run_gb.sh` builds both optimization levels, runs each with 11 repetitions at
`--benchmark_min_time=0.2s` (≈30-150 interpreter runs per repetition), enables
`--benchmark_enable_random_interleaving=true` so repetitions of A, B and C are
shuffled across time (frequency drift therefore hits all three), pins with
`taskset -c 5`, captures console (`gb_O{2,3}.txt`) and JSON (`gb_O{2,3}.json`), and
prints the aggregate. Framework-reported environment: 16 CPUs @ 4680 MHz,
L1d/L1i 32 KiB ×8, L2 512 KiB ×8, L3 16 MiB ×1; the framework printed load average
0.83 / 0.75 / 0.60 at the start of the `-O3` run.

## What the driver registers

24 benchmarks, one per (implementation × program) plus one bookkeeping baseline:
`BM_Switch_<prog>`, `BM_Tailcall_<prog>`, `BM_Goto_<prog>`, `BM_Reset_<prog>`.
Each iteration restores the VM state from the gate's certified initial state and
runs one whole program, then sets:

- `state.SetItemsProcessed(insns × iterations)` → `items_per_second` (M instr/s)
- `state.SetLabel(program blurb)`
- `state.counters["ns_per_instr"]` and `["insns"]` (plain `kDefaults` counters, so
  the console shows ns per bytecode instruction directly next to the framework's
  own `real_time`/`cpu_time`/`iterations`)

Because the state restore sits inside the timed loop, `BM_Reset_<prog>` measures it:
**1024-1055 ns per iteration**, i.e. 0.02-0.11% of an interpreter run (947 µs-4.6 ms)
and identical for A, B and C, so it cannot explain any ratio here.

Each timed benchmark also re-checks its own final `sp/ip/cp` offsets and result
value against the gate's recorded state and calls
`state.SkipWithError()` on a mismatch — a measurement can only be reported if it
computed the right answer.

## Gate

`gate.hpp` runs A, B and C from identical initial state on identical bytecode and
compares the complete observable state (status, stack depth, call depth, final pc,
all 4096 operand-stack slots, all 4096 memory slots) plus a FNV-1a hash. The two
closed-form anchors are now both asserted: `countdown_sum` against N(N+1)/2 and
`call_square_sum` against N(N+1)(2N+1)/6. (That second assertion is the one
substantive change to the gate: `bench.cpp` previously checked only
`countdown_sum` and the Σi² case was verified by hand.)

`run_gb.sh` extracts the state hashes from `./vm_dispatch_bench --verify` and from
the Google-Benchmark driver's own gate output and diffs them; the last run reported
`gate cross-check: harness hashes == google-benchmark driver hashes` at both
optimization levels, so the two gate implementations cannot drift unnoticed.

## Results (Google Benchmark, median of 11 repetitions)

### `-O2` — `gb_summary_O2.md`

| program | insns | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B M instr/s | B cv | B rep range |
|---|---|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 1.198 | 1.021 | 1.112 | 1.173× | 1.077× | 979 | 9.45% | 0.89..1.15 |
| fib_iter | 2,604,006 | 1.783 | 1.637 | 1.755 | 1.089× | 1.016× | 611 | 5.24% | 1.49..1.74 |
| array_sum | 1,599,126 | 1.230 | 0.886 | 1.214 | 1.388× | 1.013× | 1,128 | 6.09% | 0.76..0.97 |
| branch_heavy | 2,610,008 | 1.396 | 1.350 | 1.240 | 1.034× | 1.126× | 741 | 4.68% | 1.21..1.42 |
| call_square_sum | 2,160,008 | 1.206 | 0.997 | 1.133 | 1.209× | 1.065× | 1,003 | 3.93% | 0.91..1.05 |
| opcode_scan | 1,912,006 | 1.708 | 0.493 | 0.993 | **3.468×** | 1.720× | 2,030 | 1.72% | 0.48..0.50 |

geometric mean: **A 1.401 → B 0.997 ns/instr, B/A = 1.405×**, C/A = 1.148×.

### `-O3` — `gb_summary_O3.md`

| program | insns | A ns/instr | B ns/instr | C ns/instr | B/A | C/A | B M instr/s | B cv | B rep range |
|---|---|---|---|---|---|---|---|---|---|
| countdown_sum | 1,500,008 | 1.067 | 0.935 | 1.101 | 1.142× | 0.970× | 1,070 | 8.04% | 0.80..1.00 |
| fib_iter | 2,604,006 | 1.214 | 1.599 | 1.798 | **0.759×** | 0.675× | 625 | 3.88% | 1.49..1.73 |
| array_sum | 1,599,126 | 1.108 | 0.902 | 1.169 | 1.228× | 0.947× | 1,109 | 8.98% | 0.75..1.00 |
| branch_heavy | 2,610,008 | 1.483 | 1.304 | 1.257 | 1.137× | 1.180× | 767 | 3.52% | 1.20..1.36 |
| call_square_sum | 2,160,008 | 1.132 | 0.926 | 1.106 | 1.224× | 1.024× | 1,081 | 6.83% | 0.88..1.12 |
| opcode_scan | 1,912,006 | 0.773 | 0.466 | 1.053 | 1.658× | 0.734× | 2,145 | 5.06% | 0.44..0.50 |

geometric mean: **A 1.109 → B 0.955 ns/instr, B/A = 1.161×**, C/A = 0.905×, B ahead
on 5 of 6.

Repeatability across three independent full sweeps of the same sources: `-O2`
1.468× (2-repetition trial), 1.373×, 1.405×; `-O3` 1.152×, 1.151×, 1.161×. The
aggregate is stable to ~±5%; individual programs with `cv` above ~7%
(`countdown_sum`, `array_sum`) are not, and their per-repetition ranges are printed
in the last column.

## Differences from the custom harness, and why

| program (`-O3`) | harness A | GB A | harness B | GB B | harness B/A | GB B/A |
|---|---|---|---|---|---|---|
| countdown_sum | 1.015 | 1.067 | 1.056 | 0.935 | 0.96x | 1.14x |
| fib_iter | 1.048 | 1.214 | 2.028 | 1.599 | 0.52x | 0.76x |
| array_sum | 0.929 | 1.108 | 0.765 | 0.902 | 1.21x | 1.23x |
| branch_heavy | 1.422 | 1.483 | 1.229 | 1.304 | 1.16x | 1.14x |
| call_square_sum | 1.017 | 1.132 | 0.922 | 0.926 | 1.10x | 1.22x |
| **opcode_scan** | **1.668** | **0.773** | 0.496 | 0.466 | **3.37x** | **1.66x** |

Most cells differ by 5-15% (different binary, different layout, noisy box). Two do not:

1. **`opcode_scan` implementation A: 1.668 vs 0.773 ns/instr — a 2.16× gap between
   two binaries of the same object code.** This is not the framework disagreeing
   with itself; it is code layout. A's `-O3` switch puts 90 indirect dispatch sites
   in one function, and on this wide-dispatch program the hot merged no-op case
   leaves one branch that has to predict ~221 targets. `perf` on `opcode_scan`,
   60 runs of 1.9 M instructions:

   | binary / build | cycles | branch-misses |
   |---|---|---|
   | harness binary, default flags | 955.8 M | 21.7 M |
   | GB binary, default flags | 669.5 M | ~5.7 M |
   | harness binary, `-falign-functions=64 -falign-jumps=32 -falign-loops=32` | 352.7 M | 4.8 M |

   Adding those alignment flags to the harness build alone moved A from 8.33 to
   3.07 cycles per bytecode instruction, i.e. onto the GB binary's level. So
   **the `3.4×` speedup for `opcode_scan` at `-O3` in `RESULTS.md` was A having an
   unlucky layout; the honest `-O3` figure is ~1.66×** (1.658× here), while at
   `-O2` — where A really does dispatch through one central indirect jump — both
   drivers agree on ~3.4-3.6×. Implementation B was 0.48-0.51 ns/instr in every
   binary and build, which is the reassuring half of the story: threading is
   layout-insensitive here because each handler's jump is its own site.
2. **`fib_iter` at `-O3` moved from 0.517× to 0.759×** (same sign: B is slower).
   Both drivers, and the `-O3`-aligned build (0.589×), agree on the direction. The
   mechanism written up in `RESULTS.md` holds: at `-O3` clang reverse-threads A's
   switch into ~90 per-transition dispatch sites that stay monomorphic, while B's
   one-site-per-opcode handlers see up to 5 successors each and mispredict ~20% of
   dispatches (29.9 M misses vs A's 0.14 M).

## Caveats

- Google Benchmark prints two warnings on this host that it cannot fix from
  inside: `CPU scaling is enabled` (amd-pstate-epp `powersave` with boost, 3.7-4.64 GHz
  in practice) and `ASLR is enabled`. Both are live here, and the second is exactly
  what makes the layout finding above hard to reproduce run to run — a
  position-independent binary's dispatch blocks land differently per execution on
  some kernels, though the effects seen here were between builds, not within one.
- `netdata` and other agent processes run on this machine (load average 0.83-1.09
  across the runs); per-program `cv` ranged 1.7-9.5% at default flags.
- `--benchmark_min_time=0.2s` with a ~2 ms body means ~30-150 iterations per
  repetition, 11 repetitions → the median is over 11 values each already an average.
  Quoted ratios under ~1.10 should be read as "no difference".
- Timings are `real_time` (wall) to match the earlier harness; `cpu_time` is within
  0.1% of it in every row, so nothing was descheduled mid-measurement.

## Files added or changed

| path | change |
|---|---|
| `.../bench_gb.cpp` | new: Google Benchmark driver (24 registered benchmarks, gate, per-iteration self-check) |
| `.../gate.hpp` | new: the correctness gate, shared by both drivers; now asserts both closed-form anchors |
| `.../run_gb.sh` | new: the sweep (`./run_gb.sh 11 0.2s 5`, optional `EXTRA=` / suffix arg) |
| `.../aggregate_gb.py` | new: folds Google Benchmark JSON aggregates into the tables above |
| `.../Makefile` | added `bench_gb` target, `GB_CFLAGS`/`GB_LIBS` via pkg-config, `EXTRA` passthrough |
| `.../bench.cpp` | one change: the `call_square_sum` closed-form anchor is now asserted too (gate output otherwise byte-identical) |
| `vm_switch.cpp`, `vm_tailcall.cpp`, `vm_goto.cpp`, `programs.cpp`, `vm_common.hpp` | unchanged from the first pass |
| `.../gb_O2.json`, `gb_O3.json`, `gb_O2.txt`, `gb_O3.txt`, `gb_summary_O2.md`, `gb_summary_O3.md`, `verify_O2.txt`, `verify_O3.txt` | raw framework output for the headline tables |
| `.../gb_O2_align.json`, `gb_O3_align.json`, `gb_summary_O2_align.md`, `gb_summary_O3_align.md`, `gb_O2_align.txt`, `gb_O3_align.txt`, `verify_O*_align.txt` | the `-falign-*` diagnostic sweep |

Nothing was committed, pushed, or posted; all files are new in the untracked
`vm_dispatch_bench/` directory.
