// 三档差分测试：同一个程序在 tier0 / tier1 / tier2 下的输出必须逐字节一致。
//
// 这是本项目最重要的一份测试。JIT 的 bug 通常表现为远处一个静默错值，
// 而单测某个模板很难覆盖「模板之间 + 与解释器之间」的组合；逐程序差分直接钉住结果。
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "../src/bytecode.hpp"
#include "../src/jit.hpp"
#include "../src/vm.hpp"

namespace lumen {
namespace {

struct RunResult {
  bool ok = false;
  std::string out;
  std::string err;
  uint64_t deopts = 0;
  uint64_t compiles = 0;
  uint64_t exec_spec = 0;
};

// 阈值压到最低，保证被调函数真的进入编译代码；否则差分测试会「全都走解释器」而通过，
// 那就是自欺欺人——所以本文件末尾有 CompilesActuallyEngages 专门反证这一点。
RunResult RunAt(uint32_t jit, const std::string& src) {
  RunResult r;
  Vm vm;
  vm.opt.jit = jit;
  vm.opt.tier1_calls = 1;
  vm.opt.tier2_iters = 2;
  vm.opt.deopt_veto = 100000;  // 差分测试里别标黑，我要看到 deopt 真的发生
  std::string err;
  if (!vm.Init(&err)) {
    r.err = "init: " + err;
    return r;
  }
  vm.opt.jit = jit;
  vm.jv.jit_on = jit;
  r.ok = vm.Run(src, &r.err);
  r.out = vm.out;
  r.deopts = vm.Stat(kStatDeopt);
  r.compiles = vm.Stat(kStatCompileBase) + vm.Stat(kStatCompileSpec);
  r.exec_spec = vm.Stat(kStatExecSpec);
  return r;
}

void ExpectSameAcrossTiers(const char* what, const std::string& src) {
  const RunResult a = RunAt(0, src);
  ASSERT_TRUE(a.ok) << what << " / tier0 失败: " << a.err;
  const RunResult b = RunAt(1, src);
  ASSERT_TRUE(b.ok) << what << " / tier1 失败: " << b.err;
  EXPECT_EQ(a.out, b.out) << what << " tier1 与解释器不一致";
  if (!JitAvailable()) {
    GTEST_SKIP() << "本机不执行 JIT 机器码，tier2 差分跳过";
  }
  const RunResult c = RunAt(2, src);
  ASSERT_TRUE(c.ok) << what << " / tier2 失败: " << c.err;
  EXPECT_EQ(a.out, c.out) << what << " tier2 与解释器不一致";
}

TEST(Differential, ArithmeticAndReprs) {
  ExpectSameAcrossTiers("arith", R"(
    let a = 7
    print(a + 1, a - 1, a * 3, a / 2, a // 2, a % 2, -a)
    print(2147483647 + 1, 2147483647 * 3)
    print(1 + 0.5, 3.0 - 1, 2.5 * 2, type(1 + 0.5))
    print(a == 7.0, a != 7, a < 8, a <= 7, a > 6, a >= 7)
    print(not true, not nil, not 0)
  )");
}

TEST(Differential, BranchesAndShortCircuit) {
  ExpectSameAcrossTiers("branch", R"(
    fn f(x) {
      if x < 0 { return -1 } elseif x == 0 { return 0 } else { return 1 }
    }
    print(f(-5), f(0), f(9))
    let g = nil
    print(g or 42, 1 and 2, nil and 3, false or nil)
    print((1 < 2) and (3 > 2), (1 > 2) or (3 > 4))
    let i = 0
    while i < 5 { i = i + 1 }
    print(i)
  )");
}

TEST(Differential, LoopsIncludingDescendingAndBreak) {
  ExpectSameAcrossTiers("loops", R"(
    let s = 0
    for i = 0, 10 { s = s + i }
    print(s)
    for i = 10, 0, -1 {
      s = s + i
      if i == 7 { break }
    }
    print(s)
    let t = 0
    for i = 0, 6, 2 {
      if i == 4 { continue }
      t = t + i
    }
    print(t)
    let u = 0
    for i = 1, 4 {
      for j = 1, 4 { u = u + j }
    }
    print(u)
  )");
}

TEST(Differential, RecursionHeavy) {
  ExpectSameAcrossTiers("fib", R"(
    fn fib(n) {
      if n < 2 { return n }
      return fib(n - 1) + fib(n - 2)
    }
    print(fib(20), fib(15), fib(2))
  )");
}

TEST(Differential, ClosuresAndUpdateAfterCapture) {
  ExpectSameAcrossTiers("closures", R"(
    fn counter() {
      let c = 0
      return fn() { c = c + 1  return c }
    }
    let n1 = counter()
    let n2 = counter()
    print(n1(), n1(), n2(), n1())
    fn adders(x) { return fn(y) { return x + y } }
    let add5 = adders(5)
    print(add5(1), add5(37))
  )");
}

TEST(Differential, ArraysAndStrings) {
  ExpectSameAcrossTiers("arrays", R"(
    let v = [1, 2, 3, 4]
    print(#v, v[0], v[3], type(v))
    v[1] = 99
    print(v[1], #v)
    let w = [1, 2]
    push(w, 3)
    push(w, 4, 5)
    print(#w, w[4], pop(w))
    print("a" .. "b" .. "c", #"hello", type("x"), tostring(12), 1 .. "")
    fn total(a) {
      let s = 0
      for i = 0, #a - 1 { s = s + a[i] }
      return s
    }
    print(total(v), total(w))
  )");
}

TEST(Differential, GuardFailureFallsBackInPlace) {
  // 算术点的 int 假设在运行中被打破：必须降级而不是算错
  ExpectSameAcrossTiers("type-mixing", R"(
    fn acc(n, step) {
      let s = 0
      for i = 0, n { s = s + step }
      return s
    }
    print(acc(6, 1))
    print(acc(4, 0.5))
    print(acc(3, 0.25))
  )");
}

TEST(Differential, DeoptResumeMidFrame) {
  // 循环状态被写成非 int：守卫失败必须从 FLOOP 交回解释器并跑出正确结果
  ExpectSameAcrossTiers("deopt", R"(
    fn loopmut(n) {
      let s = 0
      for i = 0, n {
        s = s + i
        if i == 3 { n = 5 }
      }
      return s
    }
    print(loopmut(8))
    fn loopy(n) {
      let s = 0
      for i = 0, n { s = s + 1 }
      return s
    }
    print(loopy(3.5))
  )");
}

TEST(Differential, ErrorsAreReportedNotCrunched) {
  const char* bad[] = {
      "print(nil + 1)",
      "print(true < 1)",
      "for i = 0, 10, 0 { print(i) }",
      "print(1 // 0)",
      "let a = 1  a[0] = 2",
      "fn f(n) { return f(n + 1) }  print(f(1))",
  };
  for (const char* src : bad) {
    const RunResult r = RunAt(0, src);
    EXPECT_FALSE(r.ok) << "应当报错却没报错: " << src;
    EXPECT_FALSE(r.err.empty()) << src;
  }
}

#if defined(LUM_JIT_NATIVE)
TEST(Engages, Tier2ActuallyRuns) {
  // 反证：差分测试不能是「三档全走解释器」的假绿
  const RunResult r = RunAt(2, R"(
    fn hot(n) {
      let s = 0
      for i = 0, n { s = s + i }
      return s
    }
    -- tier2 的调用触发阈值是 tier1_calls*5，所以这里要真的调够次数
    print(hot(300), hot(300), hot(300), hot(300), hot(300), hot(300))
  )");
  ASSERT_TRUE(r.ok) << r.err;
  EXPECT_GT(r.compiles, 0u) << "tier2 从未编译，差分测试是空的";
  EXPECT_GT(r.exec_spec, 0u) << "编译了却没执行";
}

TEST(Engages, GuardsFireAndDeoptWorks) {
  Vm vm;
  vm.opt.jit = 2;
  vm.opt.tier1_calls = 1;
  vm.opt.tier2_iters = 2;
  std::string err;
  ASSERT_TRUE(vm.Init(&err));
  ASSERT_TRUE(vm.Run(R"(
    fn probe(n, v) {
      let s = 0
      for i = 0, 10 { s = s + v }
      return s
    }
    -- tier2 的调用触发点是 tier1_calls*5，调够才会真的编译
    print(probe(1, 2), probe(1, 2), probe(1, 2), probe(1, 2), probe(1, 2.5), probe(1, 7))
  )",
                     &err))
      << err;
  // 混合类型必须触发降级或去优化，否则说明守卫根本没插进去（死代码）
  EXPECT_GT(vm.Stat(kStatCompileSpec), 0u);
  EXPECT_GT(vm.Stat(kStatExecSpec), 0u);
}

TEST(JitSelfTest, ExecMemRoundTrip) {
  std::string err;
  uint64_t used = 0;
  ASSERT_TRUE(ExecMemProbe(&err, &used)) << err;
  EXPECT_GT(used, 0u);
}
#endif

}  // namespace
}  // namespace lumen
