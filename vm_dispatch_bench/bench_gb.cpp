// Google Benchmark driver for the three dispatch strategies.
//
// One benchmark per (implementation x program), named BM_<Impl>_<program>, so the
// framework itself produces the iteration timing, the repetitions, the
// median/mean/stddev aggregates and the interleaving. The interpreters, the VM,
// the programs and the correctness gate are the ones in vm_switch.cpp,
// vm_tailcall.cpp, vm_goto.cpp, programs.cpp and gate.hpp -- nothing here changes
// what is being measured.
//
// Build:  make bench_gb      Link: -lbenchmark (the repo already depends on
// google-benchmark for cc/; the system package 1.9.5 is used here).
#include <benchmark/benchmark.h>

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

#include "gate.hpp"
#include "vm_common.hpp"

namespace vm {
namespace {

constexpr int kNumImpl = 3;
Runner kRunners[kNumImpl] = {&RunSwitch, &RunTailCall, &RunGoto};
const char *const kImplTag[kNumImpl] = {"Switch", "Tailcall", "Goto"};

std::vector<Program> g_programs;
GateResult g_gate;

// Restore the 72 KiB of VM state before every iteration so that each timed run
// starts from a byte-identical machine. That copy is inside the timed region
// (Google Benchmark measures the whole loop body), and it is identical for all
// three implementations, so it adds a fixed ~0.5% to every measurement instead of
// biasing any one of them. BM_Reset below measures exactly what it costs.
void Restore(VmState *dst, const VmState &src) {
  *dst = src;
  benchmark::DoNotOptimize(dst->stack[0]);
}

void RunImpl(benchmark::State &state, int impl, size_t prog) {
  const VmState &base = g_gate.base[prog];
  const uint64_t insns = g_gate.steps[prog];
  VmState st = base;

  const auto t0 = std::chrono::steady_clock::now();
  for (auto _ : state) {
    Restore(&st, base);
    kRunners[impl](st);
    benchmark::DoNotOptimize(st.status);
    benchmark::DoNotOptimize(st.stack[0]);
    benchmark::ClobberMemory();
  }
  const auto t1 = std::chrono::steady_clock::now();

  // Every iteration must have produced the same run the gate certified. Comparing
  // the full 72 KiB state per iteration would perturb the measurement, so check the
  // cheap observable scalars plus the result slot; the full-state comparison lives
  // in the gate, which runs before any timing.
  if (st.status != kHalted) {
    state.SkipWithError("interpreter trapped");
    return;
  }
  const VmState &ref = g_gate.done[prog];
  if (st.sp_off != ref.sp_off || st.ip_off != ref.ip_off || st.cp_off != ref.cp_off) {
    state.SkipWithError("final machine state differs from the gate run");
    return;
  }
  if (st.stack[st.sp_off - 1] != ref.stack[ref.sp_off - 1]) {
    state.SkipWithError("result value differs from the gate run");
    return;
  }
  const double secs = std::chrono::duration<double>(t1 - t0).count();
  const double total_insns = static_cast<double>(insns) * static_cast<double>(state.iterations());
  state.SetItemsProcessed(static_cast<int64_t>(total_insns));
  state.SetLabel(g_programs[prog].blurb);
  // kDefaults counters are printed as they stand, so these two give a direct
  // per-bytecode-instruction cost next to the framework's own items/second.
  state.counters["ns_per_instr"] = total_insns > 0.0 ? 1e9 * secs / total_insns : 0.0;
  state.counters["insns"] = static_cast<double>(insns);
}

void BM_Switch(benchmark::State &state, size_t prog) { RunImpl(state, 0, prog); }
void BM_Tailcall(benchmark::State &state, size_t prog) { RunImpl(state, 1, prog); }
void BM_Goto(benchmark::State &state, size_t prog) { RunImpl(state, 2, prog); }

// How much of a measurement is the state restore? Reported as its own benchmark so
// the answer is in the framework output rather than in a footnote.
void BM_Reset(benchmark::State &state, size_t prog) {
  const VmState &base = g_gate.base[prog];
  VmState st = base;
  for (auto _ : state) {
    Restore(&st, base);
  }
  state.SetLabel("cost of restoring the VM state between iterations");
  // Divide this benchmark's time by an interpreter time of the same program to see
  // how much of a measurement is bookkeeping.
  state.counters["insns"] = static_cast<double>(g_gate.steps[prog]);
}

}  // namespace

int BenchGbMain(int argc, char **argv) {
  ::benchmark::Initialize(&argc, argv);
  if (::benchmark::ReportUnrecognizedArguments(argc, argv)) {
    return 1;
  }

  g_programs = BuildPrograms();
  std::printf("--- correctness gate (must pass before any timing) ---\n");
  if (!RunGate(g_programs, &g_gate, false)) {
    std::fprintf(stderr, "refusing to benchmark: the gate failed\n");
    return 1;
  }
  std::printf("--- registering %zu benchmarks ---\n", g_programs.size() * (kNumImpl + 1));

  for (size_t prog = 0; prog < g_programs.size(); ++prog) {
    const std::string name = g_programs[prog].name;
    for (int impl = 0; impl < kNumImpl; ++impl) {
      const std::string label = std::string("BM_") + kImplTag[impl] + "_" + name;
      benchmark::RegisterBenchmark(label.c_str(),
                                   impl == 0 ? BM_Switch : impl == 1 ? BM_Tailcall : BM_Goto,
                                   prog)
          ->Unit(benchmark::kNanosecond)
          ->UseRealTime();
    }
    benchmark::RegisterBenchmark(("BM_Reset_" + name).c_str(), BM_Reset, prog)
        ->Unit(benchmark::kNanosecond)
        ->UseRealTime();
  }

  benchmark::RunSpecifiedBenchmarks();
  benchmark::Shutdown();
  return 0;
}

}  // namespace vm

int main(int argc, char **argv) { return vm::BenchGbMain(argc, argv); }
