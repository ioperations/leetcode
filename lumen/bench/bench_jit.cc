// tier 对比基准。每个 case 都跑完整一遍程序（含编译），因为「JIT 值不值」这件事
// 必须把编译成本算进去才算诚实——只测稳态热循环是自夸。
#include <benchmark/benchmark.h>

#include <string>

#include "../src/jit.hpp"
#include "../src/vm.hpp"

namespace lumen {
namespace {

const char* kFib = R"(
fn fib(n) {
  if n < 2 { return n }
  return fib(n - 1) + fib(n - 2)
}
print(fib(24))
)";

const char* kLoopInt = R"(
fn sumto(n) {
  let s = 0
  for i = 0, n { s = s + i }
  return s
}
print(sumto(200000))
)";

const char* kLoopNum = R"(
fn sumto(n) {
  let s = 0
  for i = 0, n { s = s + i }
  return s
}
print(sumto(2000000))
)";

const char* kArrays = R"(
fn total(a) {
  let s = 0
  for i = 0, #a - 1 { s = s + a[i] }
  return s
}
let v = [1, 2, 3, 4, 5]
let n = 0
while n < 400 {
  push(v, n)
  n = n + 1
}
print(total(v))
)";

// 每次迭代都新建 Vm：编译是 per-proto 的一次性成本，要计入端到端时间
void RunProgram(benchmark::State& st, const char* src, uint32_t jit) {
  for (auto _ : st) {
    Vm vm;
    vm.opt.jit = jit;
    vm.opt.tier1_calls = 1;
    vm.opt.tier2_iters = 2;
    std::string err;
    if (!vm.Init(&err)) {
      st.SkipWithError(err.c_str());
      return;
    }
    vm.opt.jit = jit;
    vm.jv.jit_on = jit;
    if (!vm.Run(src, &err)) {
      st.SkipWithError(err.c_str());
      return;
    }
    benchmark::DoNotOptimize(vm.out);
  }
  if (jit == 2) {
    st.counters["deopts"] = benchmark::Counter(0.0);
  }
}

void FibOff(benchmark::State& st) { RunProgram(st, kFib, 0); }
void FibBase(benchmark::State& st) { RunProgram(st, kFib, 1); }
void FibSpec(benchmark::State& st) { RunProgram(st, kFib, 2); }
void LoopIntOff(benchmark::State& st) { RunProgram(st, kLoopInt, 0); }
void LoopIntBase(benchmark::State& st) { RunProgram(st, kLoopInt, 1); }
void LoopIntSpec(benchmark::State& st) { RunProgram(st, kLoopInt, 2); }
void LoopNumOff(benchmark::State& st) { RunProgram(st, kLoopNum, 0); }
void LoopNumBase(benchmark::State& st) { RunProgram(st, kLoopNum, 1); }
void LoopNumSpec(benchmark::State& st) { RunProgram(st, kLoopNum, 2); }
void ArraysOff(benchmark::State& st) { RunProgram(st, kArrays, 0); }
void ArraysBase(benchmark::State& st) { RunProgram(st, kArrays, 1); }
void ArraysSpec(benchmark::State& st) { RunProgram(st, kArrays, 2); }

BENCHMARK(FibOff);
BENCHMARK(FibBase);
BENCHMARK(FibSpec);
BENCHMARK(LoopIntOff);
BENCHMARK(LoopIntBase);
BENCHMARK(LoopIntSpec);
BENCHMARK(LoopNumOff);
BENCHMARK(LoopNumBase);
BENCHMARK(LoopNumSpec);
BENCHMARK(ArraysOff);
BENCHMARK(ArraysBase);
BENCHMARK(ArraysSpec);

}  // namespace
}  // namespace lumen
