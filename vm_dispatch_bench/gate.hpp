// The correctness gate, shared by both drivers.
//
// It refuses to let a measurement happen unless all three interpreters run the
// same bytecode to the same complete observable state, and unless the two
// programs with closed-form answers actually produce those answers. The
// custom-harness driver (bench.cpp) performs the same checks inline; the
// Google-Benchmark driver calls this. run_gb.sh diffs the state hashes the two
// produce, so the two copies cannot silently drift apart.
#ifndef VM_DISPATCH_BENCH_GATE_HPP
#define VM_DISPATCH_BENCH_GATE_HPP

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "vm_common.hpp"

namespace vm {

struct GateResult {
  std::vector<VmState> base;    // identical starting state for every timed run
  std::vector<VmState> done;    // the final state every implementation must reach
  std::vector<uint64_t> steps;  // VM instructions executed per program
  std::vector<uint64_t> hashes;  // hash of the observable final state
};

// Anchors: programs whose answer is known independently of the VM.
inline bool CheckAnchor(const Program &p, const VmState &st, std::string *why) {
  const long long n = static_cast<long long>(p.code[0].imm);
  const long long got = st.sp_off > 0 ? static_cast<long long>(st.stack[st.sp_off - 1]) : 0;
  if (p.name == "countdown_sum") {
    const long long want = n * (n + 1) / 2;  // sum 1..N
    if (got != want) {
      *why = p.name + ": got " + std::to_string(got) + ", expected " + std::to_string(want);
      return false;
    }
  } else if (p.name == "call_square_sum") {
    const long long want = n * (n + 1) * (2 * n + 1) / 6;  // sum of squares 1..N
    if (got != want) {
      *why = p.name + ": got " + std::to_string(got) + ", expected " + std::to_string(want);
      return false;
    }
  }
  return true;
}

inline bool RunGate(const std::vector<Program> &programs, GateResult *out, bool quiet) {
  constexpr int kNumImpl = 3;
  Runner runners[kNumImpl] = {&RunSwitch, &RunTailCall, &RunGoto};
  const char *impl_names[kNumImpl] = {"A switch", "B tailcall", "C goto"};

  out->base.clear();
  out->done.clear();
  out->steps.clear();
  out->hashes.clear();
  std::vector<VmState> work(kNumImpl);
  for (const Program &p : programs) {
    VmState initial;
    ResetState(initial, p);
    VmState counted = initial;
    RunSwitchCounting(counted);  // the interpreters are equivalent, so one counter is enough

    std::string why;
    if (!CheckAnchor(p, counted, &why)) {
      std::fprintf(stderr, "GATE FAILURE (anchor): %s\n", why.c_str());
      return false;
    }
    for (int impl = 0; impl < kNumImpl; ++impl) {
      work[impl] = initial;
      runners[impl](work[impl]);
      if (work[impl].status != kHalted) {
        std::fprintf(stderr, "GATE FAILURE: %s trapped (status %d) on %s\n", impl_names[impl],
                     work[impl].status, p.name.c_str());
        return false;
      }
      if (impl > 0 && !StateEqual(work[0], work[impl])) {
        std::fprintf(stderr, "GATE FAILURE: %s disagrees with %s on %s (A sp=%ld ip=%ld, %s sp=%ld ip=%ld)\n",
                     impl_names[0], impl_names[impl], p.name.c_str(), work[0].sp_off,
                     work[0].ip_off, impl_names[impl], work[impl].sp_off, work[impl].ip_off);
        return false;
      }
    }
    out->base.push_back(initial);
    out->done.push_back(work[0]);
    out->steps.push_back(counted.steps);
    out->hashes.push_back(StateHash(work[0]));
    if (!quiet) {
      std::printf("%-17s insns=%-4zu exec=%-8llu hash=%016llx result=%lld  A==B==C\n",
                  p.name.c_str(), p.code.size(), static_cast<unsigned long long>(counted.steps),
                  static_cast<unsigned long long>(out->hashes.back()),
                  counted.sp_off > 0 ? static_cast<long long>(counted.stack[counted.sp_off - 1])
                                     : 0);
    }
  }
  return true;
}

}  // namespace vm

#endif
