// Driver: correctness gate first (all implementations must reach byte-identical
// final states on byte-identical bytecode), then interleaved timing.
#include "vm_common.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

#include <sched.h>
#include <time.h>
#include <unistd.h>

namespace vm {
namespace {

constexpr int kNumImpl = 3;
Runner kRunners[kNumImpl] = {&RunSwitch, &RunTailCall, &RunGoto};
const char *const kImplNames[kNumImpl] = {"A switch", "B tailcall", "C goto"};

double NowSecs() {
  timespec ts{};
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return static_cast<double>(ts.tv_sec) + 1e-9 * static_cast<double>(ts.tv_nsec);
}

std::string CpuModel() {
  std::string line;
  FILE *f = std::fopen("/proc/cpuinfo", "re");
  if (f == nullptr) {
    return "(unknown)";
  }
  char buf[512];
  std::string model = "(unknown)";
  while (std::fgets(buf, sizeof(buf), f) != nullptr) {
    line.assign(buf);
    if (line.rfind("model name", 0) == 0) {
      const size_t colon = line.find(':');
      if (colon != std::string::npos) {
        size_t begin = line.find_first_not_of(" \t", colon + 1);
        size_t end = line.find_last_not_of(" \t\n\r");
        model = line.substr(begin, end - begin + 1);
      }
      break;
    }
  }
  std::fclose(f);
  return model;
}

void PinToCore(int core) {
#ifdef CPU_SETSIZE
  cpu_set_t set;
  CPU_ZERO(&set);
  CPU_SET(core, &set);
  if (sched_setaffinity(0, sizeof(set), &set) != 0) {
    std::fprintf(stderr, "note: could not pin to core %d (running unpinned)\n", core);
  }
#else
  (void)core;
#endif
}

struct Row {
  std::string program;
  std::string blurb;
  uint64_t steps = 0;
  double med[kNumImpl]{};
  double min[kNumImpl]{};
  double max[kNumImpl]{};
  uint64_t hash[kNumImpl]{};
};

void PrintUsage(const char *argv0) {
  std::printf(
      "usage: %s [--reps N] [--core N] [--verify] [--list] [--filter SUBSTR] [--csv]\n"
      "  --reps N    timed repetitions per implementation (default 15)\n"
      "  --core N    pin to CPU N (default 2, use -1 to leave unpinned)\n"
      "  --verify    run the correctness gate only, no timing\n"
      "  --list      list the bytecode programs and their instruction counts\n"
      "  --csv       one machine-readable line per (sample, program, implementation)\n"
      "  --sample N  sample index stamped into --csv output\n"
      "  --solo a|b|c  run only that implementation (for perf counters; skips the gate)\n",
      argv0);
}

}  // namespace

int BenchMain(int argc, char **argv) {
  int reps = 15;
  int core = 2;
  bool verify_only = false;
  bool list_only = false;
  bool csv = false;
  int sample = 0;
  int solo = -1;  // when >=0: run only this implementation, no gate, no counting
  std::string filter;
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--reps" && i + 1 < argc) {
      reps = std::atoi(argv[++i]);
    } else if (arg == "--core" && i + 1 < argc) {
      core = std::atoi(argv[++i]);
    } else if (arg == "--filter") {
      filter = argv[++i];
    } else if (arg == "--verify") {
      verify_only = true;
    } else if (arg == "--list") {
      list_only = true;
    } else if (arg == "--csv") {
      csv = true;
    } else if (arg == "--sample" && i + 1 < argc) {
      sample = std::atoi(argv[++i]);
    } else if (arg == "--solo" && i + 1 < argc) {
      const std::string which = argv[++i];
      solo = which == "a" ? 0 : which == "b" ? 1 : which == "c" ? 2 : -1;
      if (solo < 0) {
        std::fprintf(stderr, "--solo wants a, b or c\n");
        return 2;
      }
    } else if (arg == "--help") {
      PrintUsage(argv[0]);
      return 0;
    } else {
      std::fprintf(stderr, "unknown argument: %s\n", argv[i]);
      PrintUsage(argv[0]);
      return 2;
    }
  }
  if (reps < 3) {
    reps = 3;
  }
  if (core >= 0) {
    PinToCore(core);
  }

  std::vector<Program> programs = BuildPrograms();
  if (!filter.empty()) {
    std::vector<Program> kept;
    for (Program &p : programs) {
      if (p.name.find(filter) != std::string::npos) {
        kept.push_back(std::move(p));
      }
    }
    programs.swap(kept);
  }

  if (solo >= 0) {
    std::vector<VmState> st(programs.size());
    for (size_t pi = 0; pi < programs.size(); ++pi) {
      ResetState(st[pi], programs[pi]);
      for (int r = 0; r < reps; ++r) {
        kRunners[solo](st[pi]);
      }
      std::printf("%-17s %s: %s\n", programs[pi].name.c_str(), kImplNames[solo],
                  st[pi].status == kHalted ? "halted" : "TRAPPED");
    }
    return 0;
  }

  if (!list_only && !csv) {
    std::printf("VM dispatch benchmark -- switch vs. tail-call threading\n");
    std::printf("cpu       : %s\n", CpuModel().c_str());
    std::printf("cores     : %ld visible, pinned to CPU %d\n",
                static_cast<long>(sysconf(_SC_NPROCESSORS_ONLN)), core);
#if defined(__clang__)
    std::printf("compiler  : clang++ %s\n", __VERSION__);
#elif defined(__GNUC__)
    std::printf("compiler  : g++ %s\n", __VERSION__);
#endif
#ifdef VM_BUILD_FLAGS
    std::printf("flags     : %s\n", VM_BUILD_FLAGS);
#endif
    std::printf("reps      : %d per implementation, interleaved A/B/C, median + min\n", reps);
    std::printf("impl B    : %s\n", TailTechnique());
    std::printf("impl C    : computed goto (labels-as-values), optional context\n");
    double load[3] = {0.0, 0.0, 0.0};
    if (getloadavg(load, 3) == 3) {
      std::printf("load avg  : %.2f / %.2f / %.2f (1/5/15 min) on %ld visible CPUs\n", load[0],
                  load[1], load[2], static_cast<long>(sysconf(_SC_NPROCESSORS_ONLN)));
    }
    std::printf("\n");
  }

  std::vector<VmState> base(programs.size());
  std::vector<VmState> work(kNumImpl);
  std::vector<uint64_t> steps(programs.size(), 0);
  std::vector<uint64_t> hashes(programs.size(), 0);
  std::vector<long> depths(programs.size(), 0);
  std::vector<long long> results(programs.size(), 0);
  std::vector<std::vector<double>> times(programs.size() * kNumImpl);

  // ---- correctness gate -------------------------------------------------
  for (size_t pi = 0; pi < programs.size(); ++pi) {
    ResetState(base[pi], programs[pi]);
    VmState counted = base[pi];
    RunSwitchCounting(counted);
    steps[pi] = counted.steps;
    if (programs[pi].name == "countdown_sum" || programs[pi].name == "call_square_sum") {
      // Sanity anchor: sum 1..N must be N(N+1)/2.
      const long long n = static_cast<long long>(programs[pi].code[0].imm);
      const long long got = counted.stack[counted.sp_off - 1];
      // Two programs have answers known independently of the VM.
      const long long want = programs[pi].name == "countdown_sum"
                               ? n * (n + 1) / 2
                               : n * (n + 1) * (2 * n + 1) / 6;  // call_square_sum
      if (got != want) {
        std::fprintf(stderr, "FATAL: %s computed %lld, expected %lld\n",
                     programs[pi].name.c_str(), got, want);
        return 1;
      }
    }
    for (int impl = 0; impl < kNumImpl; ++impl) {
      work[impl] = base[pi];
      kRunners[impl](work[impl]);
      if (work[impl].status != kHalted) {
        std::fprintf(stderr, "FATAL: %s trapped (status %d) in %s\n",
                     programs[pi].name.c_str(), work[impl].status, kImplNames[impl]);
        return 1;
      }
      if (impl == kNumImpl - 1) {
        hashes[pi] = StateHash(work[0]);
        depths[pi] = work[0].sp_off;
        results[pi] = work[0].sp_off > 0 ? static_cast<long long>(work[0].stack[work[0].sp_off - 1])
                                        : 0;
      }
      if (impl > 0 && !StateEqual(work[0], work[impl])) {
        std::fprintf(stderr, "FATAL: %s disagrees with %s on program %s\n",
                     kImplNames[0], kImplNames[impl], programs[pi].name.c_str());
        std::fprintf(stderr, "       A: sp=%ld ip=%ld  other: sp=%ld ip=%ld\n",
                     work[0].sp_off, work[0].ip_off, work[impl].sp_off, work[impl].ip_off);
        return 1;
      }
    }
  }

  if (list_only || verify_only) {
    std::printf("%-16s %8s %9s %18s  %s\n", "program", "insns", "exec'd", "state hash",
                "final state");
    for (size_t pi = 0; pi < programs.size(); ++pi) {
      std::printf("%-16s %8zu %9llu %18llx  ok: A==B==C, stack depth %ld, result %lld\n",
                  programs[pi].name.c_str(), programs[pi].code.size(),
                  static_cast<unsigned long long>(steps[pi]),
                  static_cast<unsigned long long>(hashes[pi]), depths[pi], results[pi]);
    }
    return 0;
  }

  // ---- timing -----------------------------------------------------------
  std::vector<Row> rows;
  for (size_t pi = 0; pi < programs.size(); ++pi) {
    Row row;
    row.program = programs[pi].name;
    row.blurb = programs[pi].blurb;
    row.steps = steps[pi];
    for (int impl = 0; impl < kNumImpl; ++impl) {
      times[pi * kNumImpl + impl].resize(static_cast<size_t>(reps));
    }
    // Warmup (also puts code and data in cache).
    for (int impl = 0; impl < kNumImpl; ++impl) {
      for (int w = 0; w < 2; ++w) {
        work[impl] = base[pi];
        kRunners[impl](work[impl]);
      }
    }
    // Interleaved repetitions so thermal/frequency drift hits all implementations alike.
    for (int r = 0; r < reps; ++r) {
      for (int impl = 0; impl < kNumImpl; ++impl) {
        work[impl] = base[pi];
        const double t0 = NowSecs();
        kRunners[impl](work[impl]);
        const double t1 = NowSecs();
        times[pi * kNumImpl + impl][static_cast<size_t>(r)] = t1 - t0;
      }
    }
    for (int impl = 0; impl < kNumImpl; ++impl) {
      std::vector<double> &v = times[pi * kNumImpl + impl];
      std::sort(v.begin(), v.end());
      row.min[impl] = v.front();
      row.med[impl] = v[v.size() / 2];
      row.max[impl] = v.back();
      row.hash[impl] = StateHash(work[impl]);
    }
    // All implementations ran the same number of reps; the hashes must match too.
    rows.push_back(std::move(row));
  }

  if (csv) {
    for (const Row &row : rows) {
      for (int impl = 0; impl < kNumImpl; ++impl) {
        std::printf("vmdb,%d,%s,%d,%llu,%.6f,%.6f,%.6f\n", sample, row.program.c_str(), impl,
                    static_cast<unsigned long long>(row.steps), row.med[impl] * 1e9,
                    row.min[impl] * 1e9, row.max[impl] * 1e9);
      }
    }
    return 0;
  }

  std::printf("%-17s %10s   %9s %9s   %9s %9s   %9s %9s\n", "program", "instrs", "A med ns",
              "A /instr", "B med ns", "B /instr", "C med ns", "C /instr");
  for (const Row &row : rows) {
    std::printf("%-17s %10llu   %9.0f %9.3f   %9.0f %9.3f   %9.0f %9.3f\n", row.program.c_str(),
                static_cast<unsigned long long>(row.steps), row.med[0] * 1e9,
                row.med[0] * 1e9 / static_cast<double>(row.steps), row.med[1] * 1e9,
                row.med[1] * 1e9 / static_cast<double>(row.steps), row.med[2] * 1e9,
                row.med[2] * 1e9 / static_cast<double>(row.steps));
  }
  std::printf("\n%-17s %9s %9s %9s   %9s %9s\n", "program", "A ns/instr", "B ns/instr",
              "C ns/instr", "B/A", "C/A");
  double geo_a = 0.0;
  double geo_b = 0.0;
  double geo_c = 0.0;
  for (const Row &row : rows) {
    const double ns = row.steps > 0 ? 1e9 / static_cast<double>(row.steps) : 0.0;
    const double a = row.med[0] * ns;
    const double b = row.med[1] * ns;
    const double c = row.med[2] * ns;
    geo_a += std::log(a);
    geo_b += std::log(b);
    geo_c += std::log(c);
    std::printf("%-17s %9.3f %9.3f %9.3f   %9.3f %9.3f\n", row.program.c_str(), a, b, c,
                row.med[0] / row.med[1], row.med[0] / row.med[2]);
  }
  const double n = static_cast<double>(rows.size());
  std::printf("geometric mean ns/instruction: A %.3f  B %.3f  C %.3f   "
              "speedup B/A %.3fx  C/A %.3fx\n",
              std::exp(geo_a / n), std::exp(geo_b / n), std::exp(geo_c / n),
              std::exp((geo_a - geo_b) / n), std::exp((geo_a - geo_c) / n));

  std::printf("\nmin / median / max spread per implementation (noise check)\n");
  for (const Row &row : rows) {
    std::printf("%-17s", row.program.c_str());
    for (int impl = 0; impl < kNumImpl; ++impl) {
      std::printf("  %s: %.3f/%.3f/%.3f ms", kImplNames[impl], row.min[impl] * 1e3,
                  row.med[impl] * 1e3, row.max[impl] * 1e3);
    }
    std::printf("\n");
  }
  std::printf("\nstate hashes per program (identical across A/B/C is the gate): \n");
  for (const Row &row : rows) {
    std::printf("%-17s", row.program.c_str());
    for (int impl = 0; impl < kNumImpl; ++impl) {
      std::printf("  %s=%016llx", kImplNames[impl],
                  static_cast<unsigned long long>(row.hash[impl]));
    }
    std::printf("%s\n", (row.hash[0] == row.hash[1] && row.hash[0] == row.hash[2]) ? "  equal"
                                                                                   : "  MISMATCH");
  }
  return 0;
}

}  // namespace vm

int main(int argc, char **argv) { return vm::BenchMain(argc, argv); }
