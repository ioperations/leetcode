// 手写 arm64 机器码编码器（只覆盖本项目真正发射的形态）。
//
// 刻意不实现的东西，都是刻意 chosen 的：
//   · 不做 TBZ/TBNZ：位域跨两个字段，是最容易编错又最难查出的指令；守卫用 cmp+cbnz 一样好。
//   · 不做通用逻辑立即数编码：0x…ffff 这类掩码全部改用 `mov w8, w0`（32 位搬运天然零扩展）
//     或寄存器形式的 and/orr，省掉一整个易错子系统。
//   · 不发 `bl`/`adrp` 去引用 C++ 符号：MAP_JIT 区与二进制的距离不可控（实测 61MB，但那是运气），
//     一律 `ldr x16,[x_vm,#kOffHelper(id)]; blr x16`。
//
// 每条指令同时记录文本，供 --dump-asm 与 llvm-mc 回环校验使用。
#ifndef LUMEN_SRC_ARCH_ARM64_ASSEMBLER_HPP_
#define LUMEN_SRC_ARCH_ARM64_ASSEMBLER_HPP_

#include <cstdint>
#include <string>
#include <vector>

namespace lumen {
namespace arm64 {

enum Reg : uint32_t {
  x0 = 0, x1, x2, x3, x4, x5, x6, x7, x8, x9, x10, x11, x12, x13, x14, x15,
  x16, x17, x18, x19, x20, x21, x22, x23, x24, x25, x26, x27, x28, x29, x30, x31, xzr = 31, sp = 31, wzr = 31
};
enum FReg : uint32_t { d0 = 0, d1, d2, d3, d4, d5, d6, d7, d8, d9, d10, d11, d12,
                      d13, d14, d15, d16, d17, d18, d19, d20, d21, d22, d23,
                      d24, d25, d26, d27, d28, d29, d30, d31 };
enum Cond : uint32_t {
  kEq = 0, kNe = 1, kCs = 2, kCc = 3, kMi = 4, kPl = 5, kVs = 6, kVc = 7,
  kHi = 8, kLs = 9, kGe = 10, kLt = 11, kGt = 12, kLe = 13, kAl = 14, kNv = 15
};
enum Shift : uint32_t { kLsl = 0, kLsr = 1, kAsr = 2, kRor = 3 };

class Assembler {
 public:
  uint32_t NewLabel() {
    labels_.push_back(kUnbound);
    return static_cast<uint32_t>(labels_.size() - 1);
  }
  void Bind(uint32_t lab) { labels_[lab] = static_cast<uint32_t>(words_.size()); }
  uint32_t OffsetOf(uint32_t lab) const { return labels_[lab]; }
  uint32_t Pc() const { return static_cast<uint32_t>(words_.size()); }

  // ── 搬移与算术 ──────────────────────────────────────────────────────
  // 用 orr xd, xzr, xn 这一支：llvm-mc 也把 mov 规范成这个形态，
  // 于是「我们的文本 → llvm-mc → 字节」能逐字节对上，回环测试才有意义。
  void Mov(Reg rd, Reg rn) { Orr(rd, xzr, rn, kLsl, 0); }
  // 32 位搬运天然零扩展：这就是「从装箱值里取 int32/handle payload」的一条指令，
  // 也是我不实现通用逻辑立即数编码的原因——不需要 and #0xffffffff。
  void Mov32(Reg rd, Reg rn) {
    EmitRaw(0x2A000000u | (31u << 5) | (rn << 16) | rd,
            "mov w" + std::to_string(rd) + ", w" + std::to_string(rn));
  }
  void Movz(Reg rd, uint32_t imm16, uint32_t hw = 0);
  void Movk(Reg rd, uint32_t imm16, uint32_t hw);
  void MovImm(Reg rd, uint64_t imm);  // movz + movk×3
  void Add(Reg rd, Reg rn, int32_t imm, uint32_t shift = 0);
  void Sub(Reg rd, Reg rn, int32_t imm, uint32_t shift = 0);
  void Adds(Reg rd, Reg rn, int32_t imm, uint32_t shift = 0);
  void Subs(Reg rd, Reg rn, int32_t imm, uint32_t shift = 0);
  void Add(Reg rd, Reg rn, Reg rm, uint32_t shift = 0, uint32_t amt = 0);
  void Sub(Reg rd, Reg rn, Reg rm, uint32_t shift = 0, uint32_t amt = 0);
  void Adds(Reg rd, Reg rn, Reg rm, uint32_t shift = 0, uint32_t amt = 0);
  void Subs(Reg rd, Reg rn, Reg rm, uint32_t shift = 0, uint32_t amt = 0);
  void Add32(Reg rd, Reg rn, Reg rm) { Emit32_(0x0B000000u, rd, rn, rm, "add"); }
  void Adds32(Reg rd, Reg rn, Reg rm) { Emit32_(0x2B000000u, rd, rn, rm, "adds"); }
  void Mul32(Reg rd, Reg rn, Reg rm) { Madd32(rd, rn, rm, wzr); }
  void Madd32(Reg rd, Reg rn, Reg rm, Reg ra);
  void Asr32(Reg rd, Reg rn, uint32_t amt);
  void Udiv32(Reg rd, Reg rn, Reg rm);
  void Sdiv32(Reg rd, Reg rn, Reg rm);
  void Msub32(Reg rd, Reg rn, Reg rm, Reg ra);
  void Orr(Reg rd, Reg rn, Reg rm, uint32_t shift = kLsl, uint32_t amt = 0);
  void Eor(Reg rd, Reg rn, Reg rm);
  void And(Reg rd, Reg rn, Reg rm);
  void Tst(Reg rn, Reg rm) { And(xzr, rn, rm); }
  void Lsr(Reg rd, Reg rn, uint32_t amt);
  void Asr(Reg rd, Reg rn, uint32_t amt);
  void Cmp(Reg rn, int32_t imm, uint32_t shift = 0) { Subs(xzr, rn, imm, shift); }
  void Cmp(Reg rn, Reg rm, uint32_t shift = kLsl, uint32_t amt = 0);
  void Subs32(Reg rd, Reg rn, Reg rm) {
    EmitRaw(0x6B000000u | (rm << 16) | (rn << 5) | rd,
            "subs w" + std::to_string(rd) + ", w" + std::to_string(rn) + ", w" + std::to_string(rm));
  }
  void Cmp32(Reg rn, Reg rm) { Subs32(xzr, rn, rm); }
  void Cmn(Reg rn, Reg rm) { Adds(xzr, rn, rm); }
  void Csel(Reg rd, Reg rn, Reg rm, Cond c) { Csinc(rd, rn, rm, c == kNe ? kEq : kNe); }
  void Csinc(Reg rd, Reg rn, Reg rm, Cond c);

  // ── 访存 ────────────────────────────────────────────────────────────
  void Ldr(Reg rt, Reg rn, int32_t off);      // 64 位
  void Str(Reg rt, Reg rn, int32_t off);
  void Ldr32(Reg rt, Reg rn, int32_t off);    // 32 位（零扩展）
  void Str32(Reg rt, Reg rn, int32_t off);
  void Ldr8u(Reg rt, Reg rn, int32_t off);
  void LdrD(FReg rt, Reg rn, int32_t off);
  void StrD(FReg rt, Reg rn, int32_t off);
  void LdrReg(Reg rt, Reg rn, Reg rm, uint32_t shift = kLsl, uint32_t amt = 0);
  void Ldp(Reg rt, Reg rt2, Reg rn, int32_t off);           // 无索引
  void Stp(Reg rt, Reg rt2, Reg rn, int32_t off);
  void StpPre(Reg rt, Reg rt2, Reg rn, int32_t off);        // 预减
  void LdpPost(Reg rt, Reg rt2, Reg rn, int32_t off);       // 后加
  void LdrSp(Reg rt, int32_t off) { Ldr(rt, sp, off); }

  // ── 浮点 ────────────────────────────────────────────────────────────
  void Fmov(Reg rd, FReg rn);   // d → x
  void Fmov(FReg rd, Reg rn);   // x → d
  void FaddD(FReg rd, FReg rn, FReg rm);
  void FsubD(FReg rd, FReg rn, FReg rm);
  void FmulD(FReg rd, FReg rn, FReg rm);
  void FdivD(FReg rd, FReg rn, FReg rm);
  void FnegD(FReg rd, FReg rn);
  void FabsD(FReg rd, FReg rn);
  void FcmpD(FReg rn, FReg rm);
  void Fcmp0D(FReg rn) { FcmpD(rn, d31); }
  void Fcvtzs(Reg rd, FReg rn);  // d → int64 截断
  void Fcvtzs32(Reg rd, FReg rn);
  void ScvtfD(FReg rd, Reg rn);  // int64 → d
  void ScvtfD32(FReg rd, Reg rn);

  // ── 控制流 ──────────────────────────────────────────────────────────
  void B(uint32_t lab);
  void B(Cond c, uint32_t lab);
  void Cbz(Reg rt, uint32_t lab);
  void Cbnz(Reg rt, uint32_t lab);
  void Cb32z(Reg rt, uint32_t lab);
  void Cb32nz(Reg rt, uint32_t lab);
  void Blr(Reg rn) { EmitRaw(0xD63F0000u | (rn << 5), "blr x" + std::to_string(rn)); }
  void Ret() { EmitRaw(0xD65F03C0u, "ret"); }
  void Nop() { EmitRaw(0xD503201Fu, "nop"); }

  // 注释只进文本，不进机器码：--dump-asm 的「这条指令是哪条字节码发的」就靠它。
  void Note(const std::string& text) { pending_note_ += text; }

  bool Resolve(std::string* err);
  const std::vector<uint32_t>& words() const { return words_; }
  std::string Text() const;
  // 单行文本（标签引用已解析成偏移），llvm-mc 回环测试喂的就是它
  std::string TextLine(size_t i) const { return i < texts_.size() ? texts_[i] : std::string(); }
  size_t Bytes() const { return words_.size() * 4; }

 private:
  static constexpr uint32_t kUnbound = 0xffffffffu;

  void EmitRaw(uint32_t w, const std::string& text) {
    words_.push_back(w);
    texts_.push_back(pending_note_.empty() ? text : text + "  ; " + pending_note_);
    pending_note_.clear();
  }
  void Emit32_(uint32_t base, Reg rd, Reg rn, Reg rm, const char* mn) {
    EmitRaw(base | (rm << 16) | (rn << 5) | rd,
            std::string(mn) + " w" + std::to_string(rd) + ", w" + std::to_string(rn) + ", w" +
                std::to_string(rm));
  }
  void LabelRef(uint32_t lab, uint32_t kind, uint32_t base_word, const std::string& head);

  std::vector<uint32_t> words_;
  std::vector<std::string> texts_;  // 与 words_ 一一对应
  std::string pending_note_;
  std::vector<uint32_t> labels_;
  struct Fixup {
    uint32_t off;
    uint32_t lab;
    uint32_t kind;  // 0=B26 1=B19 2=CB19
  };
  std::vector<Fixup> fixups_;
};

// 供测试：把一段编码后的指令字交给 llvm-mc 反汇编核对
std::string HexDumpWords(const std::vector<uint32_t>& words);

}  // namespace arm64
}  // namespace lumen

#endif  // LUMEN_SRC_ARCH_ARM64_ASSEMBLER_HPP_
