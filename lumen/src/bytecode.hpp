// 字节码容器：Instr / Proto / 类型画像槽。
//
// 栈式 ISA + 绝对跳转下标 + 每指令 rdelta（操作数栈深度）表。
// rdelta 是栈式方案能负担 deopt 的关键：tier2 守卫失败时只要 pc，解释器就能按
// R = frame + (nfixed + rdelta[pc]) 重建栈指针，不需要在机器码里维护真实 R。
#ifndef LUMEN_SRC_BYTECODE_HPP_
#define LUMEN_SRC_BYTECODE_HPP_

#include <cstdint>
#include <string>
#include <vector>

#include "value.hpp"

namespace lumen {

enum Op : uint8_t {
#define X(name, pops, pushes, fmt, flags) kOp_##name,
#include "opcodes.def"
#undef X
  kOpCount
};

enum OpFmt : uint8_t { kFmtNone = 0, kFmtA = 1, kFmtBx = 2, kFmtABx = 3 };

struct OpInfo {
  const char* name;
  uint8_t pops;     // 静态部分；CALL/MKCLOSURE 的动态部分见 StackDelta
  uint8_t pushes;
  uint8_t fmt;
  uint32_t flags;
};

inline constexpr OpInfo kOpTable[] = {
#define X(name, pops, pushes, fmt, flags) {#name, pops, pushes, fmt, flags},
#include "opcodes.def"
#undef X
};

static_assert(sizeof(kOpTable) / sizeof(kOpTable[0]) == kOpCount, "opcode table size mismatch");

inline const OpInfo& Info(Op op) { return kOpTable[op]; }
inline bool HasFlag(Op op, uint32_t f) { return (kOpTable[op].flags & f) != 0u; }

// 定宽 32 位指令：与 arm64 指令同宽，pc 在两个世界里都是 +4，dump 读起来对齐。
struct Instr {
  uint8_t op;
  uint8_t a;
  uint16_t bx;
};
static_assert(sizeof(Instr) == 4, "instruction must be 4 bytes");

inline Instr MkInst(Op op, int a = 0, int bx = 0) {
  return Instr{static_cast<uint8_t>(op), static_cast<uint8_t>(a), static_cast<uint16_t>(bx)};
}

// upvalue 描述：来自外层函数的局部槽，或外层自己的 upvalue（透传）。
struct UpDesc {
  uint8_t from_local;  // 1 = 父帧固定槽；0 = 父帧 upvalue
  uint8_t index;
};

// 每指令点反馈。布局被 JIT 直接读取 → 偏移钉死。
struct SiteProf {
  uint32_t exec;      //  0 执行次数（回边点即循环热度，tier2 触发器）
  uint32_t kinds;     //  4 出现过的 Kind 位图
  uint32_t int_cnt;   //  8 算术点：两侧都是 int 的次数
  uint32_t num_cnt;   // 12 算术点：数值但含 double 的次数
  uint32_t other_cnt; // 16 非数值次数（守卫失败的先兆）
  uint32_t deopts;    // 20 该点 deopt 次数（超阈值即标黑）
  uint32_t ic_state;  // 24 0=空 1=mono 2=poly 3=mega（IC 降级，不去优化）
  uint32_t pad;       // 28
  uint64_t last;      // 32 CALL/AREAD/GETGLOBAL：上次看到的值（闭包 handle / elem 画像）
};
static_assert(sizeof(SiteProf) == 40, "SiteProf layout is JIT-visible");
static_assert(offsetof(SiteProf, exec) == 0, "SiteProf::exec");
static_assert(offsetof(SiteProf, kinds) == 4, "SiteProf::kinds");
static_assert(offsetof(SiteProf, int_cnt) == 8, "SiteProf::int_cnt");
static_assert(offsetof(SiteProf, num_cnt) == 12, "SiteProf::num_cnt");
static_assert(offsetof(SiteProf, other_cnt) == 16, "SiteProf::other_cnt");
static_assert(offsetof(SiteProf, deopts) == 20, "SiteProf::deopts");
static_assert(offsetof(SiteProf, ic_state) == 24, "SiteProf::ic_state");
static_assert(offsetof(SiteProf, last) == 32, "SiteProf::last");

// tier2 的 deopt 站点：栈式方案需要显式回写当时仍存活的操作数栈槽，其余交给 rdelta。
struct DeoptSite {
  uint32_t code_off;  // 机器码内偏移（stub 入口）
  uint32_t pc;        // 恢复执行时的字节码下标
  uint32_t rdepth;    // 该点操作数栈深度（= rdelta[pc]）
  uint16_t spill_mask_lo;  // 需要回写的临时槽（相对 nfixed 的位图，低 16 个）
  uint16_t reason;    // 诊断字符串编号，见 kDeoptReason[]
  uint32_t fires;
};

extern const char* const kDeoptReason[];
enum DeoptReason : uint16_t {
  kDeoptGuardType = 0,   // 类型守卫失败
  kDeoptIntOverflow,     // int32 溢出提升
  kDeoptArrKind,         // 数组元素画像降级
  kDeoptArrBound,        // 越界 / 非数组
  kDeoptCallTarget,      // 调用点 IC 目标变了
  kDeoptGlobalChanged,   // 全局槽值类型变了
  kDeoptStackLimit,      // 原生栈不足，转解释器
  kDeoptHelperFail,      // helper 返回错误
  kDeoptCount
};

struct Proto {
  uint32_t id = 0;
  std::string name = "main";
  std::vector<Instr> code;
  std::vector<Value> k;              // 常量池（已装箱）
  std::vector<uint32_t> line;        // 与 code 等长
  std::vector<uint32_t> rdelta;      // 与 code 等长：执行该指令**之后**的栈深度
  std::vector<Proto*> protos;        // 嵌套原型（地址稳定，Closure 直接引用）
  std::vector<UpDesc> ups;
  std::vector<std::string> slot_names;  // 调试/deopt 用，长度 = nfixed
  std::vector<uint8_t> cell_slot;       // 1 = 该固定槽存 upvalue 单元 handle

  uint32_t nparams = 0;
  uint32_t nlocals = 0;             // 不含闭包槽与参数
  uint32_t maxstack = 0;            // 临时槽峰值
  uint32_t line_defined = 0;

  // 帧布局：[0]=闭包 [1..nparams]=参数 [.. nfixed)=局部 [nfixed, nfixed+maxstack)=临时
  uint32_t nfixed() const { return 1 + nparams + nlocals; }
  uint32_t frameslots() const { return nfixed() + maxstack; }

  // ── 运行期状态（JIT 可见）──
  std::vector<SiteProf> prof;   // 与 code 等长
  uint64_t calls = 0;
  uint64_t backedges = 0;
  uint32_t tier = 0;            // 0 解释 / 1 基线 / 2 特化
  bool banned = false;          // deopt 风暴后不再特化
  void* entry_base = nullptr;   // tier1 入口
  void* entry_spec = nullptr;   // tier2 入口
  std::vector<DeoptSite> deopts;
  uint64_t code_bytes_base = 0;
  uint64_t code_bytes_spec = 0;

  // OSR-lite：tier2 为每个循环头额外发一个入口（序言 + 跳到该循环的代码偏移），
  // 解释器在回边变热时从循环头交棒给机器码。没有它，只被调用一次的顶层循环
  // 永远等不到第二次进入编译代码的机会。
  struct OsrEntry {
    uint32_t pc;
    uint32_t off;  // 相对 entry_spec 的字节偏移
  };
  std::vector<OsrEntry> osr;

  // 演示与交叉校验用：每次编译留下的汇编文本与指令字。
  std::string asm_base;
  std::string asm_spec;
  std::vector<uint32_t> words_base;
  std::vector<uint32_t> words_spec;
  Proto* parent = nullptr;
};

// 一条指令对操作数栈的净影响（含动态部分）。
int32_t StackDelta(const Instr& ins, const Proto& p);
// 该指令弹掉的个数（tier1 用于「取操作数后先把 R 降回去」的免费回收点）。
int32_t StackPops(const Instr& ins, const Proto& p);
// 校验整个原型的 rdelta 表自洽且落在 [0, maxstack] 内；返回错误描述或空串。
std::string ValidateProto(const Proto& p);
std::string DisasmInstr(const Proto& p, size_t i);
std::string DumpProto(const Proto& p);

}  // namespace lumen

#endif  // LUMEN_SRC_BYTECODE_HPP_
