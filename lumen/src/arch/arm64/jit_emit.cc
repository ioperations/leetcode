// tier1 + tier2 的统一代码生成器。
//
// 为什么是一个文件而不是两个：两层的差别应当**只有**「要不要按画像插入内联快速路径」。
// 分两个文件写两份模板表，迟早会漂移成两种语义，而三档输出必须逐字节一致。
// 这里 spec=false 就是基线（所有动态语义甩给 helper），spec=true 在同一条流水线上
// 插入类型守卫、内联算术、特化循环与去优化站点。
//
// tier2 的三条设计原则：
//   1. write-through：每个值在每条指令边界都待在它的帧槽里。于是 deopt 不需要栈映射——
//      状态本来就在那儿；OSR 也不需要搬状态，只要序言 + 跳到该循环的机器码。
//   2. 守卫折叠：int 守卫是「hi16 == 0xfff9」的等式，因此可以异或基准值后按位 OR 起来，
//      一个块里所有操作数合成**一次** cbnz，每操作数摊到 2 条指令。
//      浮点守卫是不等式（v < kNumBase），折叠不掉——这就是两种守卫形态不同的根因。
//   3. IC miss 不去优化，只有类型守卫失败才去优化：前者只需降级画像后继续跑。
#if defined(LUM_JIT_NATIVE)

#include <cstdio>
#include <string>
#include <vector>

#include "../../abi.hpp"
#include "../../bytecode.hpp"
#include "../../jit.hpp"
#include "../../runtime.hpp"
#include "../../value.hpp"
#include "../../vm.hpp"
#include "assembler.hpp"
#include "jit_arm64.hpp"

namespace lumen {
namespace {

using namespace lumen::arm64;

constexpr uint32_t kFrameBytes = 96;
constexpr Reg kGuardAcc = x28;  // 守卫累加器（callee-saved，跨 helper 存活）

struct Ctx {
  Vm* vm = nullptr;
  Proto* p = nullptr;
  Assembler a;
  bool spec = false;
  uint32_t nfixed = 0;
  std::vector<uint32_t> lab;
  std::vector<uint32_t> stub;   // 与 p->deopts 一一对应
  uint32_t done_ok = 0;
  uint32_t done_err = 0;
  uint32_t guard_pc = 0;        // 当前累加中的守卫属于哪个 pc

  int32_t Slot(int32_t s) const { return s * 8; }
  uint32_t Pre(uint32_t i) const { return p->rdelta[i]; }
  int32_t TopOff(uint32_t i, int32_t k) const {
    return Slot(static_cast<int32_t>(nfixed + Pre(i) - 1 - k));
  }
  int32_t PushOff(uint32_t i) const { return Slot(static_cast<int32_t>(nfixed + Pre(i))); }
};

// 值 helper：x0=a x1=b x2=c x3=VM w4=aux。
// 二元运算用 CallValue（它把 x2 清成 0）；**三元运算必须用 CallValue3**——
// 之前 AWRITE 先把自己算好的 x2=新值放进去了，结果被 CallValue 的 Mov(x2,xzr)
// 抹掉，于是 tier1 里所有数组写入都写成 0（表现为读回 0.0）。
void CallValue3(Ctx& c, uint32_t id) {
  c.a.Mov(x3, x23);
  c.a.Mov(x4, xzr);
  c.a.Ldr(x16, x23, static_cast<int32_t>(kOffHelper(id)));
  c.a.Blr(x16);
}
void CallValue(Ctx& c, uint32_t id) {
  c.a.Mov(x2, xzr);
  CallValue3(c, id);
}
// 帧 helper：x0=VM x1=FRAME x2/x3=操作数。注意 x1 由调用方算好后传入，这里不能覆盖。
void CallFrameH(Ctx& c, uint32_t id) {
  c.a.Ldr(x16, x23, static_cast<int32_t>(kOffHelper(id)));
  c.a.Mov(x0, x23);
  c.a.Blr(x16);
}
void CheckErr(Ctx& c) {
  c.a.Cmp(x0, x19);
  c.a.B(kEq, c.done_err);
}

uint32_t NewSite(Ctx& c, uint32_t pc, uint16_t reason) {
  DeoptSite ds{};
  ds.pc = pc;
  ds.rdepth = c.Pre(pc);
  ds.reason = reason;
  ds.spill_mask_lo = 0;  // write-through：没有值只存在于寄存器里，不需要回写
  ds.fires = 0;
  c.p->deopts.push_back(ds);
  const uint32_t l = c.a.NewLabel();
  c.stub.push_back(l);
  return l;
}

// 守卫折叠：把「操作数是 int32」折成累加器。int 的 payload 只在低 32 位，
// 所以 (v ^ kTagInt) >> 32 对合法 int 恒为 0，对任何非 int 必非 0。
void GuardInt(Ctx& c, Reg v) {
  c.a.Eor(x10, v, x25);
  c.a.Orr(kGuardAcc, kGuardAcc, x10, kLsr, 32);
}
void GuardBegin(Ctx& c) { c.a.Mov(kGuardAcc, xzr); }
void GuardEnd(Ctx& c, uint32_t stub) {
  c.a.Cbnz(kGuardAcc, stub);
  c.a.Mov(kGuardAcc, xzr);
}

void Prologue(Ctx& c) {
  c.a.Note("序言：保存 callee-saved，装载帧基址与装箱常量");
  c.a.StpPre(x29, x30, sp, -static_cast<int32_t>(kFrameBytes));
  c.a.Stp(x19, x20, sp, 16);
  c.a.Stp(x21, x22, sp, 32);
  c.a.Stp(x23, x24, sp, 48);
  c.a.Stp(x25, x26, sp, 64);
  c.a.Stp(x27, x28, sp, 80);
  c.a.Mov(x23, x0);  // VM
  c.a.Mov(x20, x1);  // FRAME
  c.a.Ldr(x22, x23, static_cast<int32_t>(kOffArenaBase));
  c.a.Ldr(x27, x23, static_cast<int32_t>(kOffGlobals));
  c.a.Ldr(x24, x23, static_cast<int32_t>(kOffNumBase));
  c.a.Ldr(x25, x23, static_cast<int32_t>(kOffIntTag));
  c.a.Ldr(x26, x23, static_cast<int32_t>(kOffNaNPos));
  c.a.Ldr(x19, x23, static_cast<int32_t>(kOffBad));
}

bool WantInt(const Ctx& c, uint32_t pc) {
  if (!c.spec || pc >= c.p->prof.size()) return false;
  const SiteProf& sp = c.p->prof[pc];
  // 至少 4 次全 int 观测、且从没混进过非数值，才值得为它花守卫的成本
  return sp.int_cnt >= 4u && sp.other_cnt == 0u && sp.int_cnt >= sp.num_cnt * 2u;
}

// 通用整数运算的「原地降级」路径：守卫失败或溢出时调 helper，**不去优化**。
// 装箱原值必须还留在 x8/x9 里（payload 写到 w12/w13），否则 helper 拿到的是裸数字。
void EmitArithGenericTail(Ctx& c, uint32_t i, uint32_t id) {
  c.a.Mov(x0, x8);
  c.a.Mov(x1, x9);
  CallValue(c, id);
  CheckErr(c);
  c.a.Str(x0, x20, c.TopOff(i, 1));
}

// 内联浮点算术：守卫是「v 是 double」= 无符号小于 kNumBase，不等式折不了所以逐个判。
void EmitNumArith(Ctx& c, uint32_t i, int mode, uint32_t id) {
  c.a.Ldr(x8, x20, c.TopOff(i, 1));
  c.a.Ldr(x9, x20, c.TopOff(i, 0));
  const uint32_t l_gen = c.a.NewLabel();
  const uint32_t l_done = c.a.NewLabel();
  c.a.Cmp(x8, x24);
  c.a.B(kCs, l_gen);  // >= kNumBase → 装箱值，不是 double
  c.a.Cmp(x9, x24);
  c.a.B(kCs, l_gen);
  c.a.Fmov(d8, x8);
  c.a.Fmov(d9, x9);
  if (mode == 0) c.a.FaddD(d10, d8, d9);
  else if (mode == 1) c.a.FsubD(d10, d8, d9);
  else c.a.FmulD(d10, d8, d9);
  c.a.Fmov(x10, d10);
  // NaN 归一：负 NaN 会踩进装箱区，换成正 qNaN。慢块出线，正常路径直接落进存储。
  const uint32_t l_nan = c.a.NewLabel();
  const uint32_t l_next = c.a.NewLabel();
  c.a.Cmp(x10, x24);
  c.a.B(kCs, l_nan);
  c.a.Bind(l_done);
  c.a.Str(x10, x20, c.TopOff(i, 1));
  c.a.B(l_next);
  c.a.Bind(l_nan);
  c.a.Mov(x10, x26);
  c.a.B(l_done);
  c.a.Bind(l_gen);
  EmitArithGenericTail(c, i, id);
  c.a.Bind(l_next);
}

// 内联二元整数算术：mode 0=+ 1=- 2=*
void EmitIntArith(Ctx& c, uint32_t i, int mode, uint32_t id) {
  c.a.Ldr(x8, x20, c.TopOff(i, 1));
  c.a.Ldr(x9, x20, c.TopOff(i, 0));
  const uint32_t l_gen = c.a.NewLabel();
  const uint32_t l_done = c.a.NewLabel();
  GuardBegin(c);
  GuardInt(c, x8);
  GuardInt(c, x9);
  c.a.Cbnz(kGuardAcc, l_gen);
  c.a.Mov(kGuardAcc, xzr);
  c.a.Mov32(x12, x8);  // 丢标签取 payload，保留 x8/x9 供降级用
  c.a.Mov32(x13, x9);
  if (mode == 2) {
    c.a.Mul32(x10, x12, x13);
    // arm64 的 32 位乘法不置溢出标志 → 除回来比对。乘数为 0 时 sdiv 返回 0（不 trap），
    // 比对必然失败，于是走降级路径，由 helper 给出正确的除零/浮点语义。
    c.a.Sdiv32(x11, x10, x13);
    c.a.Cmp32(x11, x12);
    c.a.B(kNe, l_gen);
  } else {
    if (mode == 0) c.a.Adds32(x10, x12, x13); else c.a.Subs32(x10, x12, x13);
    c.a.B(kVs, l_gen);  // int32 溢出：降级到 double 语义，而不是重建帧
  }
  c.a.Orr(x10, x10, x25);  // 重新装箱（w 版结果高位本就是 0）
  c.a.Str(x10, x20, c.TopOff(i, 1));
  c.a.B(l_done);
  c.a.Bind(l_gen);
  EmitArithGenericTail(c, i, id);
  c.a.Bind(l_done);
}

void EmitIntCompare(Ctx& c, uint32_t i, Op op, uint32_t id) {
  c.a.Ldr(x8, x20, c.TopOff(i, 1));
  c.a.Ldr(x9, x20, c.TopOff(i, 0));
  const uint32_t l_gen = c.a.NewLabel();
  GuardBegin(c);
  GuardInt(c, x8);
  GuardInt(c, x9);
  c.a.Cbnz(kGuardAcc, l_gen);
  c.a.Mov(kGuardAcc, xzr);
  c.a.Mov32(x12, x8);
  c.a.Mov32(x13, x9);
  c.a.Cmp32(x12, x13);
  // 条件成立的那条路装载 true。之前写成跳到 l_false 时装 true，
  // 比较结果整个取反，fib 于是沿一棵错误的递归树走——差分测试抓到的第一个静默错值。
  const Cond t = op == kOp_LT ? kLt : (op == kOp_LE ? kLe : kEq);
  const uint32_t l_true = c.a.NewLabel();
  const uint32_t l_end = c.a.NewLabel();
  c.a.B(t, l_true);
  c.a.Adds(x8, x24, 1);  // false
  c.a.Str(x8, x20, c.TopOff(i, 1));
  c.a.B(l_end);
  c.a.Bind(l_true);
  c.a.Adds(x8, x24, 2);  // true
  c.a.Str(x8, x20, c.TopOff(i, 1));
  c.a.B(l_end);  // 必须显式汇聚：降级块就接在下面，少这一条就 fallthrough 进 helper 路径
  c.a.Bind(l_gen);
  EmitArithGenericTail(c, i, id);
  c.a.Bind(l_end);
}

// 特化数值循环：计数器留在帧槽里（write-through），但整条推进+比较+回跳不再出机器码。
void EmitIntLoop(Ctx& c, uint32_t i, uint32_t stub) {
  const uint32_t b = c.p->code[i].a;
  const int32_t si = c.Slot(static_cast<int32_t>(b));
  const int32_t sl = c.Slot(static_cast<int32_t>(b + 1));
  const int32_t ss = c.Slot(static_cast<int32_t>(b + 2));
  c.a.Ldr(x8, x20, si);
  c.a.Ldr(x9, x20, ss);
  c.a.Ldr(x10, x20, sl);
  GuardBegin(c);
  GuardInt(c, x8);
  GuardInt(c, x9);
  GuardInt(c, x10);
  GuardEnd(c, stub);
  c.a.Mov32(x8, x8);
  c.a.Mov32(x9, x9);
  c.a.Mov32(x10, x10);
  c.a.Adds32(x11, x8, x9);
  c.a.B(kVs, stub);
  c.a.Orr(x12, x11, x25);
  c.a.Str(x12, x20, si);
  // 可见循环变量：单元槽要写穿
  const bool var_cell = (b + 3) < c.p->cell_slot.size() && c.p->cell_slot[b + 3] != 0u;
  if (var_cell) {
    c.a.Ldr(x13, x20, c.Slot(static_cast<int32_t>(b + 3)));
    c.a.Mov32(x14, x13);
    c.a.Add(x14, x22, x14);
    c.a.Str(x12, x14, static_cast<int32_t>(kUpvValOff));
  } else {
    c.a.Str(x12, x20, c.Slot(static_cast<int32_t>(b + 3)));
  }
  // 退出 = 落到下一条指令（线性布局里就是 lab[i+1]），不需要额外的跳板
  const uint32_t l_exit = c.lab[i + 1];
  const uint32_t l_down = c.a.NewLabel();
  const uint32_t l_again = c.a.NewLabel();
  c.a.Cmp32(x9, wzr);
  c.a.B(kLe, l_down);
  c.a.Cmp32(x11, x10);
  c.a.B(kGt, l_exit);   // 升序：越过上界就退出
  c.a.B(l_again);
  c.a.Bind(l_down);
  c.a.Cmp32(x11, x10);
  c.a.B(kLt, l_exit);   // 降序：低于下界就退出
  c.a.Bind(l_again);
  c.a.B(c.lab[c.p->code[i].bx]);
}

}  // namespace

bool JitCompile(Vm* vm, Proto* p, bool spec) {
  if (p->code.empty() || p->frameslots() > 63) return false;
  // 注意不要求「先有基线」：画像数据是解释器在 FLOOP/算术点记的，
  // 只被调用一次、靠回边变热的函数（顶层累加循环）恰恰没有基线，
  // 加这个前提会让它永远进不了 tier2。

  Ctx c;
  c.vm = vm;
  c.p = p;
  c.spec = spec;
  c.nfixed = p->nfixed();
  c.lab.resize(p->code.size() + 1);
  for (size_t i = 0; i <= p->code.size(); i++) c.lab[i] = c.a.NewLabel();
  c.done_ok = c.a.NewLabel();
  c.done_err = c.a.NewLabel();
  if (spec) p->deopts.clear();

  Prologue(c);
  c.a.B(c.lab[0]);

  // OSR 入口：解释器在回边变热时从循环头交棒进来
  std::vector<std::pair<uint32_t, uint32_t>> osr_labs;
  std::vector<uint32_t> osr_body;
  if (spec) {
    for (size_t i = 0; i < p->code.size(); i++) {
      if (!HasFlag(static_cast<Op>(p->code[i].op), LUM_F_BACKEDGE)) continue;
      const uint32_t l = c.a.NewLabel();
      // OSR 入口落在**循环体开头**，不是回边指令本身：解释器交棒前已经执行过这条
      // FLOOP 的「推进+判定」，若从 FLOOP 进入就会推进两次、每帧丢一格。
      // 键仍用回边 pc（解释器手里只有它），跳的目标换成 body 起点。
      osr_labs.emplace_back(static_cast<uint32_t>(i), l);
      osr_body.push_back(static_cast<uint32_t>(p->code[i].bx));
    }
  }
  for (size_t k = 0; k < osr_labs.size(); k++) {
    c.a.Note("OSR 入口");
    c.a.Bind(osr_labs[k].second);
    Prologue(c);
    c.a.B(c.lab[osr_body[k]]);
  }

  for (size_t i = 0; i < p->code.size(); i++) {
    const Instr& ins = p->code[i];
    const Op op = static_cast<Op>(ins.op);
    const uint32_t idx = static_cast<uint32_t>(i);
    c.a.Bind(c.lab[i]);

    // ── tier2 内联快速路径 ──
    if (spec) {
      if (WantInt(c, idx)) {
        // 算术/比较的假设失败可以在原地降级成 helper，所以**不建 deopt 站点**：
        // 去优化只留给「帧级状态假设」被打破的场合（见 FLOOP）
        const uint32_t id = op == kOp_ADD   ? kHAdd
                            : op == kOp_SUB ? kHSub
                            : op == kOp_MUL ? kHMul
                            : op == kOp_LT  ? kHLt
                            : op == kOp_LE  ? kHLe
                                            : kHEq;
        const int mode = op == kOp_ADD ? 0 : (op == kOp_SUB ? 1 : 2);
        if (op == kOp_ADD || op == kOp_SUB || op == kOp_MUL) {
          EmitIntArith(c, idx, mode, id);
          continue;
        }
        if (op == kOp_LT || op == kOp_LE || op == kOp_EQ) {
          EmitIntCompare(c, idx, op, id);
          continue;
        }
      }
      // 全是浮点观测的算术点：走 double 内联路径（累加器溢出成 double 的循环靠它救）
      if (spec && (op == kOp_ADD || op == kOp_SUB || op == kOp_MUL) &&
          idx < p->prof.size() && p->prof[idx].num_cnt >= 8u && p->prof[idx].other_cnt == 0u) {
        const uint32_t id2 = op == kOp_ADD ? kHAdd : (op == kOp_SUB ? kHSub : kHMul);
        EmitNumArith(c, idx, op == kOp_ADD ? 0 : (op == kOp_SUB ? 1 : 2), id2);
        continue;
      }
      if (op == kOp_FLOOP && idx < p->prof.size() && p->prof[idx].int_cnt >= 4u &&
          p->prof[idx].other_cnt == 0u) {
        const uint32_t st = NewSite(c, idx, kDeoptGuardType);
        EmitIntLoop(c, idx, st);
        continue;
      }
    }

    // ── 通用模板（tier1 的全部，也是 tier2 的慢路径）──
    switch (op) {
      case kOp_NIL:
        c.a.Mov(x8, x24);
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_FALSE:
        c.a.Adds(x8, x24, 1);
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_TRUE:
        c.a.Adds(x8, x24, 2);
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_KINT:
      case kOp_KNUM:
      case kOp_KSTR:
        c.a.MovImm(x8, p->k[ins.bx]);
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_GETLOCAL:
        c.a.Ldr(x8, x20, c.Slot(ins.a));
        if (ins.a < p->cell_slot.size() && p->cell_slot[ins.a] != 0u) {
          c.a.Mov32(x9, x8);
          c.a.Add(x9, x22, x9);
          c.a.Ldr(x8, x9, static_cast<int32_t>(kUpvValOff));
        }
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_GETSLOT:
        c.a.Ldr(x8, x20, c.Slot(ins.a));
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_SETLOCAL:
        c.a.Ldr(x8, x20, c.TopOff(idx, 0));
        if (ins.a < p->cell_slot.size() && p->cell_slot[ins.a] != 0u) {
          c.a.Ldr(x9, x20, c.Slot(ins.a));
          c.a.Mov32(x10, x9);
          c.a.Add(x10, x22, x10);
          c.a.Str(x8, x10, static_cast<int32_t>(kUpvValOff));
        } else {
          c.a.Str(x8, x20, c.Slot(ins.a));
        }
        break;
      case kOp_MKCELL:
        c.a.Ldr(x0, x20, c.Slot(ins.a));
        CallValue(c, kHMkCell);
        c.a.Str(x0, x20, c.Slot(ins.a));
        break;
      case kOp_GETUPVAL:
        c.a.Ldr(x8, x20, 0);
        c.a.Mov32(x9, x8);
        c.a.Add(x9, x22, x9);
        c.a.Ldr32(x10, x9, static_cast<int32_t>(kFunUpvalOff + ins.a * 4));
        c.a.Add(x10, x22, x10);
        c.a.Ldr(x8, x10, static_cast<int32_t>(kUpvValOff));
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_SETUPVAL:
        c.a.Ldr(x8, x20, c.TopOff(idx, 0));
        c.a.Ldr(x9, x20, 0);
        c.a.Mov32(x10, x9);
        c.a.Add(x10, x22, x10);
        c.a.Ldr32(x11, x10, static_cast<int32_t>(kFunUpvalOff + ins.a * 4));
        c.a.Add(x11, x22, x11);
        c.a.Str(x8, x11, static_cast<int32_t>(kUpvValOff));
        break;
      case kOp_GETGLOBAL:
        c.a.Ldr(x8, x27, static_cast<int32_t>(ins.bx * 8));
        c.a.Str(x8, x20, c.PushOff(idx));
        break;
      case kOp_SETGLOBAL:
        c.a.Ldr(x8, x20, c.TopOff(idx, 0));
        c.a.Str(x8, x27, static_cast<int32_t>(ins.bx * 8));
        break;
      case kOp_ADD:
      case kOp_SUB:
      case kOp_MUL:
      case kOp_DIV:
      case kOp_IDIV:
      case kOp_MOD:
      case kOp_POW:
      case kOp_EQ:
      case kOp_LT:
      case kOp_LE:
      case kOp_STRCAT: {
        const uint32_t id = op == kOp_ADD      ? kHAdd
                            : op == kOp_SUB    ? kHSub
                            : op == kOp_MUL    ? kHMul
                            : op == kOp_DIV    ? kHDiv
                            : op == kOp_IDIV   ? kHIDiv
                            : op == kOp_MOD    ? kHMod
                            : op == kOp_POW    ? kHPow
                            : op == kOp_EQ     ? kHEq
                            : op == kOp_LT     ? kHLt
                            : op == kOp_LE     ? kHLe
                                               : kHStrCat;
        c.a.Ldr(x0, x20, c.TopOff(idx, 1));
        c.a.Ldr(x1, x20, c.TopOff(idx, 0));
        CallValue(c, id);
        CheckErr(c);
        c.a.Str(x0, x20, c.TopOff(idx, 1));
        break;
      }
      case kOp_NEG:
      case kOp_NOT:
        c.a.Ldr(x0, x20, c.TopOff(idx, 0));
        CallValue(c, op == kOp_NEG ? kHNeg : kHNot);
        CheckErr(c);
        c.a.Str(x0, x20, c.TopOff(idx, 0));
        break;
      case kOp_JMP:
        c.a.B(c.lab[ins.bx]);
        continue;
      case kOp_JZ:
      case kOp_JNZ:
      case kOp_JZP:
      case kOp_JNZP:
        c.a.Ldr(x8, x20, c.TopOff(idx, 0));
        c.a.Subs(x9, x8, x24);
        c.a.Cmp(x9, 1);
        c.a.B((op == kOp_JNZ || op == kOp_JNZP) ? kHi : kLs, c.lab[ins.bx]);
        break;
      case kOp_FPREP:
        c.a.Mov(x1, x20);
        c.a.MovImm(x2, ins.a);
        c.a.MovImm(x3, 0);
        CallFrameH(c, kHFprep);
        CheckErr(c);
        c.a.Cbnz(x0, c.lab[ins.bx]);
        break;
      case kOp_FLOOP:
        c.a.Mov(x1, x20);
        c.a.MovImm(x2, ins.a);
        c.a.MovImm(x3, idx);
        CallFrameH(c, kHFloop);
        CheckErr(c);
        c.a.Cbnz(x0, c.lab[ins.bx]);
        break;
      case kOp_NEWARR:
        c.a.MovImm(x0, ins.a);
        CallValue(c, kHNewArr);
        CheckErr(c);
        c.a.Str(x0, x20, c.PushOff(idx));
        break;
      case kOp_AREAD:
        c.a.Ldr(x0, x20, c.TopOff(idx, 1));
        c.a.Ldr(x1, x20, c.TopOff(idx, 0));
        CallValue(c, kHAreRead);
        CheckErr(c);
        c.a.Str(x0, x20, c.TopOff(idx, 1));
        break;
      case kOp_AWRITE:
        c.a.Ldr(x0, x20, c.TopOff(idx, 2));
        c.a.Ldr(x1, x20, c.TopOff(idx, 1));
        c.a.Ldr(x2, x20, c.TopOff(idx, 0));
        CallValue3(c, kHAreWrite);  // x2 是第三个操作数，不能被清掉
        CheckErr(c);
        c.a.Str(x0, x20, c.TopOff(idx, 2));
        break;
      case kOp_ASIZE:
        c.a.Ldr(x0, x20, c.TopOff(idx, 0));
        CallValue(c, kHAsize);
        CheckErr(c);
        c.a.Str(x0, x20, c.TopOff(idx, 0));
        break;
      case kOp_MKCLOSURE: {
        const uint32_t nup = static_cast<uint32_t>(p->protos[ins.bx]->ups.size());
        c.a.Mov(x1, x20);
        c.a.MovImm(x2, (ins.bx & 0xffffu) | (nup << 16));
        c.a.MovImm(x3, c.nfixed + c.Pre(idx) - nup);
        CallFrameH(c, kHClosure);
        CheckErr(c);
        c.a.Str(x0, x20, c.Slot(static_cast<int32_t>(c.nfixed + c.Pre(idx) - nup)));
        break;
      }
      case kOp_CALL: {
        const int32_t cframe = static_cast<int32_t>(c.nfixed + c.Pre(idx) - ins.a - 1);
        c.a.Note("调用点：tier 分派与 arity 规整只在 VmCallFrame 一处实现");
        c.a.Add(x1, x20, c.Slot(cframe));
        c.a.MovImm(x2, ins.a);
        c.a.MovImm(x3, p->line[i]);
        CallFrameH(c, kHCall);
        CheckErr(c);
        c.a.Str(x0, x20, c.Slot(cframe));
        break;
      }
      case kOp_RET:
        c.a.Ldr(x0, x20, c.TopOff(idx, 0));
        c.a.B(c.done_ok);
        continue;
      case kOp_POP:
        break;
      default:
        std::fprintf(stderr, "JitCompile: 未覆盖的操作码 %s\n", Info(op).name);
        return false;
    }
  }

  c.a.Bind(c.lab[p->code.size()]);
  c.a.B(c.done_err);

  // deopt stub 区：把这一帧剩下的部分交回解释器，然后按正常返回走
  for (size_t k = 0; k < c.stub.size(); k++) {
    c.a.Bind(c.stub[k]);
    std::string note = "deopt site ";
    note += std::to_string(k);
    note += " → pc ";
    note += std::to_string(p->deopts[k].pc);
    note += " (";
    note += kDeoptReason[p->deopts[k].reason < kDeoptCount ? p->deopts[k].reason : 0];
    note += ")";
    c.a.Note(note);
    c.a.MovImm(x2, static_cast<uint32_t>(k));
    c.a.Mov(x1, x20);
    CallFrameH(c, kHResume);
    c.a.B(c.done_ok);
  }

  c.a.Bind(c.done_err);
  c.a.Mov(x0, x19);
  c.a.Bind(c.done_ok);
  c.a.Note("跋言：恢复 callee-saved");
  c.a.Ldp(x19, x20, sp, 16);
  c.a.Ldp(x21, x22, sp, 32);
  c.a.Ldp(x23, x24, sp, 48);
  c.a.Ldp(x25, x26, sp, 64);
  c.a.Ldp(x27, x28, sp, 80);
  c.a.LdpPost(x29, x30, sp, static_cast<int32_t>(kFrameBytes));
  c.a.Ret();

  std::string err;
  if (!c.a.Resolve(&err)) {
    std::fprintf(stderr, "JitCompile 汇编失败: %s\n", err.c_str());
    return false;
  }
  void* buf = PublishCode(c.a, p, spec, &err);
  if (buf == nullptr) {
    if (!err.empty()) std::fprintf(stderr, "JitCompile 发布失败: %s\n", err.c_str());
    return false;
  }
  if (spec) {
    p->entry_spec = buf;
    p->osr.clear();
    for (const auto& e : osr_labs) {
      Proto::OsrEntry oe;
      oe.pc = e.first;
      oe.off = c.a.OffsetOf(e.second) * 4u;
      p->osr.push_back(oe);
    }
    for (size_t k = 0; k < p->deopts.size(); k++) {
      p->deopts[k].code_off = c.a.OffsetOf(c.stub[k]) * 4u;
    }
    vm->Bump(kStatCompileSpec);
  } else {
    p->entry_base = buf;
    vm->Bump(kStatCompileBase);
  }
  return true;
}

bool JitCompileBaseline(Vm* vm, Proto* p) { return JitCompile(vm, p, false); }
bool JitCompileSpecialize(Vm* vm, Proto* p) { return JitCompile(vm, p, true); }

}  // namespace lumen

#endif  // LUM_JIT_NATIVE
