#ifndef LUMEN_SRC_VM_HPP_
#define LUMEN_SRC_VM_HPP_

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "arena.hpp"
#include "bytecode.hpp"
#include "globals.hpp"
#include "value.hpp"

namespace lumen {

struct Vm;
class Compiler;
struct Proto;

// 两类 helper 签名，JIT 里都只对应一条 `ldr x16,[x_vm,#..]; blr x16`：
//   装箱值 helper —— 参数是值，最多三个（覆盖 AWRITE 这类三元运算）
//   帧 helper     —— 参数是帧槽，用于 upvalue 单元数组、闭包构造、调用、deopt 续跑
using HelperFn = Value (*)(Value a, Value b, Value c, Vm* vm, uint32_t aux);
using FrameFn = Value (*)(Vm* vm, Value* frame, uint32_t a, uint32_t b);
// 内建函数（print/type/tostring/…）走普通全局槽 + C 闭包，不设语法特权。
using BuiltinFn = Value (*)(Vm* vm, const Value* args, uint32_t nargs);

enum HelperId : uint32_t {
  // ── 装箱值 helper（HelperFn）：绝不建帧、绝不回调 VM ──
  kHAdd = 0, kHSub, kHMul, kHDiv, kHIDiv, kHMod, kHPow, kHNeg, kHNot,
  kHEq, kHLt, kHLe,
  kHStrCat, kHTruthy, kHToString,
  kHNewArr, kHAreRead, kHAreWrite, kHAsize,
  kHGetUpval, kHSetUpval, kHMkCell,
  // ── 帧 helper（FrameFn）：可重入 VM，调用前 JIT 必须已把活跃值写回帧槽 ──
  kHFprep, kHFloop, kHCall, kHClosure, kHResume,
  kHelperCount
};

enum StatId : uint32_t {
  kStatSteps = 0, kStatCalls, kStatCompileBase, kStatCompileSpec, kStatCompileFail,
  kStatExecBase, kStatExecSpec, kStatDeopt, kStatGuardFail, kStatIcHit, kStatIcMiss,
  kStatIcDegrade, kStatArrSpec, kStatBlacklisted, kStatNativeCalls, kStatCount
};

extern const char* const kStatName[];

// JIT 直接按偏移访问的字段，全部集中在这里：**字段顺序就是 ABI**。
// 增删任何一项都必须同步 abi.hpp 的偏移断言（那边用 static_assert 钉死）。
struct JitView {
  void* helpers[kHelperCount];
  uint64_t numbase;   // kNumBase：v < numbase ⟺ v 是 double
  uint64_t inttag;    // kTagInt ：int32 的 hi16 前缀
  uint64_t nanpos;    // kPosNaN ：NaN 归一目标
  uint64_t nilv;
  uint64_t truev;
  uint64_t falsev;
  uint64_t badv;      // kBad：未赋值槽哨兵 / helper 失败返回
  uint8_t* arena_base;
  Value* globals;     // 固定容量数组的基址（永不 realloc）
  Value* stack_end;   // 操作数栈上界：栈不增长，越界即报错
  uint64_t stats[kStatCount];
  uint32_t jit_on;    // 0 关闭 / 1 只允许基线 / 2 允许特化
  uint32_t depth;     // 原生栈深度守卫
};

struct Options {
  uint32_t jit = 2;              // 允许的最高 tier
  uint32_t tier1_calls = 8;      // 调用次数 → 基线编译
  uint32_t tier2_iters = 12;     // 回边热度 → 特化编译
  uint32_t deopt_veto = 24;      // 单 proto 累计 deopt 超此值 → 标黑
  uint32_t site_veto = 8;        // 单点 deopt 超此值 → 该点退回通用实现
  bool dump_asm = false;
  bool dump_bc = false;
  bool dump_ast = false;
  bool stats = false;
  bool force_switch = false;     // 用 switch 分派（和线索化对照测速）
};

struct Vm {
  Vm();
  // 外联析构：成员里有 unique_ptr<Compiler>，而 Compiler 在本头文件里只是前向声明。
  // 放在这里会让每个使用 Vm 的 TU 都被迫 include emit.hpp（测试文件第一个撞上）。
  ~Vm();

  bool Init(std::string* err);

  JitView jv;  // 必须第一个字段
  Arena arena;
  GlobalTable gt;
  Options opt;

  std::string error;
  uint32_t error_line = 0;
  bool has_error = false;
  std::string out;  // print 汇聚到这里：三级差分测试逐字节比对它

  std::unique_ptr<Compiler> comp;
  std::vector<Value> stack;
  Handle main_fn = kBadHandle;  // main 的闭包 handle

  // 执行一个帧；start_pc 让 deopt 能从函数中部恢复。
  Value Execute(Proto* p, Value* frame, uint32_t start_pc);
  // 编译并运行源码。返回 false 表示有错误（见 error/error_line）。
  bool Run(const std::string& src, std::string* err);
  // 只编译（REPL / 测试用）：返回 main proto，原型由 Vm 持有的 Compiler 保管。
  Proto* Compile(const std::string& src, std::string* err);

  Value ToString(Value v);
  void Fail(uint32_t line, const std::string& msg);
  uint64_t Stat(StatId id) const { return jv.stats[id]; }
  void Bump(StatId id, uint64_t n = 1) { jv.stats[id] += n; }

  // 注册一个内建函数到全局表，返回它的闭包 handle
  Handle Register(const char* name, BuiltinFn fn);
  // 供 JIT 入口使用的调用：把 frame 处的 [闭包, 参数...] 跑起来
  Value CallFrame(Value* frame, uint32_t nargs, uint32_t line);

  Value* SlotBase(Proto* p, Value* frame) const;
};

// 内建库注册（print / type / tostring / tonum / floor / abs / sqrt / len / push …）
void RegisterBuiltins(Vm* vm);
// 填充 vm->jv.helpers[]，并校验表项齐全
void InstallHelpers(Vm* vm);

}  // namespace lumen

#endif  // LUMEN_SRC_VM_HPP_
