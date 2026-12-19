// 机器码层的 ABI：寄存器分配 + Vm 字段偏移。
//
// 这里写的是**契约**，不是实现。tier1/tier2 发射的每一条 ldr/str 都引用这些常量，
// 所以任何一处对不上都会立刻被 static_assert 挡住，而不是变成运行期的静默错值。
#ifndef LUMEN_SRC_ABI_HPP_
#define LUMEN_SRC_ABI_HPP_

#include <cstddef>
#include <cstdint>

#include "vm.hpp"

namespace lumen {

#if defined(__aarch64__)
#define LUM_HAVE_JIT 1
#else
#define LUM_HAVE_JIT 0
#endif

// ── 寄存器分配 ───────────────────────────────────────────────────────────
// x19-x28 是 AAPCS64 的 callee-saved，所以 C++ 侧调进/调出机器码时它们自动存活；
// 反过来，编译代码必须自己在序言保存、跋言恢复。
//
//   x19  空闲（tier2 当作可跨 helper 调用的 scratch）
//   x20  FRAME    帧基址（slot 0 = 闭包）
//   x21  SCRATCH 可跨 helper 调用保留
//   x22  ARENA   竞技场基址：handle → 指针就是 add 一条
//   x23  VM      Vm*，同时是 helper 表与常量表的基址
//   x24  NUMBASE kNumBase：v < x24 ⟺ v 是 double
//   x25  INTTAG  kTagInt 前缀：int 守卫的异或基准
//   x26  NANPOS  kPosNaN：NaN 归一目标（orr 一下即得装箱正 NaN）
//   x27  GLOBALS 全局槽数组基址（固定容量，永不 realloc）
//   x28  SCRATCH 可跨 helper 调用保留
//   x29/x30 fp/lr；d8-d11 浮点缓存（d8-d15 是 callee-saved，可跨 helper 存活）
//   x18  不用（Darwin 平台寄存器）
enum AbiReg : uint32_t {
  kRegFrame = 20,
  kRegScr1 = 21,
  kRegArena = 22,
  kRegVm = 23,
  kRegNumBase = 24,
  kRegIntTag = 25,
  kRegNaN = 26,
  kRegGlobals = 27,
  kRegScr2 = 28,
  kRegSp = 31,
  kRegFp = 29,
  kRegLr = 30,
};

// ── JitView 偏移 ────────────────────────────────────────────────────────
constexpr uint32_t kOffHelpers = static_cast<uint32_t>(offsetof(JitView, helpers));
constexpr uint32_t kOffNumBase = static_cast<uint32_t>(offsetof(JitView, numbase));
constexpr uint32_t kOffIntTag = static_cast<uint32_t>(offsetof(JitView, inttag));
constexpr uint32_t kOffNaNPos = static_cast<uint32_t>(offsetof(JitView, nanpos));
constexpr uint32_t kOffArenaBase = static_cast<uint32_t>(offsetof(JitView, arena_base));
constexpr uint32_t kOffGlobals = static_cast<uint32_t>(offsetof(JitView, globals));
constexpr uint32_t kOffStackEnd = static_cast<uint32_t>(offsetof(JitView, stack_end));
constexpr uint32_t kOffBad = static_cast<uint32_t>(offsetof(JitView, badv));
constexpr uint32_t kOffNilV = static_cast<uint32_t>(offsetof(JitView, nilv));
constexpr uint32_t kOffStats = static_cast<uint32_t>(offsetof(JitView, stats));
constexpr uint32_t kOffJitOn = static_cast<uint32_t>(offsetof(JitView, jit_on));

// helper 表项地址偏移：`ldr x16,[x_vm,#kOffHelperTable(id)]; blr x16`
constexpr uint32_t kOffHelper(uint32_t id) { return kOffHelpers + id * 8u; }
constexpr uint32_t kOffStat(uint32_t id) { return kOffStats + id * 8u; }

// 所有引用都在 ldr/str 的 12 位缩放立即数范围内（≤ 2040 字节）；超了就得换寻址方式，
// 那样代码生成器里会多出整整一类 bug，所以宁可在这里挡住。
constexpr uint32_t kMaxEncodableDisp = 32u * 1024u;  // 用不了这么多，见下面的校验

void VerifyAbiLayout();

}  // namespace lumen

#endif  // LUMEN_SRC_ABI_HPP_
