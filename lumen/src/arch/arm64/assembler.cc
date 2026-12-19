#include <string>
#include "assembler.hpp"

#include <cctype>
#include <cstdio>

namespace lumen {
namespace arm64 {
namespace {
const char* CondName(uint32_t c) {
  static const char* kNames[] = {"eq", "ne", "cs", "cc", "mi", "pl", "vs", "vc",
                                 "hi", "ls", "ge", "lt", "gt", "le", "al", "nv"};
  return kNames[c & 15u];
}
const char* ShiftName(uint32_t s) {
  static const char* kNames[] = {"lsl", "lsr", "asr", "ror"};
  return kNames[s & 3u];
}

std::string Rx(uint32_t r) { return r == 31 ? "xzr" : "x" + std::to_string(r); }
std::string Rw(uint32_t r) { return r == 31 ? "wzr" : "w" + std::to_string(r); }
std::string Dx(uint32_t r) { return "d" + std::to_string(r); }
// 地址操作数里的 31 是 sp，不是 xzr：字段相同但语义完全不同。
std::string Ax(uint32_t r) { return r == 31 ? "sp" : "x" + std::to_string(r); }
}  // namespace

void Assembler::Movz(Reg rd, uint32_t imm16, uint32_t hw) {
  EmitRaw(0xD2800000u | (hw << 21) | ((imm16 & 0xffffu) << 5) | rd,
          "movz " + Rx(rd) + ", #" + std::to_string(imm16) +
              (hw != 0u ? ", lsl #" + std::to_string(hw * 16) : ""));
}

void Assembler::Movk(Reg rd, uint32_t imm16, uint32_t hw) {
  EmitRaw(0xF2800000u | (hw << 21) | ((imm16 & 0xffffu) << 5) | rd,
          "movk " + Rx(rd) + ", #" + std::to_string(imm16) +
              (hw != 0u ? ", lsl #" + std::to_string(hw * 16) : ""));
}

void Assembler::MovImm(Reg rd, uint64_t imm) {
  Movz(rd, static_cast<uint32_t>(imm & 0xffffu), 0);
  for (uint32_t hw = 1; hw < 4; hw++) {
    const uint32_t part = static_cast<uint32_t>((imm >> (hw * 16)) & 0xffffu);
    if (part != 0u) Movk(rd, part, hw);
  }
}

void Assembler::Add(Reg rd, Reg rn, int32_t imm, uint32_t shift) {
  EmitRaw(0x91000000u | (shift << 22) | ((imm & 0xfff) << 10) | (rn << 5) | rd,
          "add " + Rx(rd) + ", " + Rx(rn) + ", #" + std::to_string(imm) +
              (shift != 0u ? ", lsl #12" : ""));
}
void Assembler::Sub(Reg rd, Reg rn, int32_t imm, uint32_t shift) {
  EmitRaw(0xD1000000u | (shift << 22) | ((imm & 0xfff) << 10) | (rn << 5) | rd,
          "sub " + Rx(rd) + ", " + Rx(rn) + ", #" + std::to_string(imm) +
              (shift != 0u ? ", lsl #12" : ""));
}
void Assembler::Adds(Reg rd, Reg rn, int32_t imm, uint32_t shift) {
  EmitRaw(0xB1000000u | (shift << 22) | ((imm & 0xfff) << 10) | (rn << 5) | rd,
          "adds " + Rx(rd) + ", " + Rx(rn) + ", #" + std::to_string(imm) +
              (shift != 0u ? ", lsl #12" : ""));
}
void Assembler::Subs(Reg rd, Reg rn, int32_t imm, uint32_t shift) {
  EmitRaw(0xF1000000u | (shift << 22) | ((imm & 0xfff) << 10) | (rn << 5) | rd,
          "subs " + Rx(rd) + ", " + Rx(rn) + ", #" + std::to_string(imm) +
              (shift != 0u ? ", lsl #12" : ""));
}

void Assembler::Add(Reg rd, Reg rn, Reg rm, uint32_t shift, uint32_t amt) {
  EmitRaw(0x8B000000u | (shift << 22) | (amt << 10) | (rm << 16) | (rn << 5) | rd,
          "add " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm) +
              (amt != 0u ? std::string(", ") + ShiftName(shift) + " #" + std::to_string(amt) : ""));
}
void Assembler::Sub(Reg rd, Reg rn, Reg rm, uint32_t shift, uint32_t amt) {
  EmitRaw(0xCB000000u | (shift << 22) | (amt << 10) | (rm << 16) | (rn << 5) | rd,
          "sub " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm) +
              (amt != 0u ? std::string(", ") + ShiftName(shift) + " #" + std::to_string(amt) : ""));
}
void Assembler::Adds(Reg rd, Reg rn, Reg rm, uint32_t shift, uint32_t amt) {
  EmitRaw(0xAB000000u | (shift << 22) | (amt << 10) | (rm << 16) | (rn << 5) | rd,
          "adds " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm) +
              (amt != 0u ? std::string(", ") + ShiftName(shift) + " #" + std::to_string(amt) : ""));
}
void Assembler::Subs(Reg rd, Reg rn, Reg rm, uint32_t shift, uint32_t amt) {
  EmitRaw(0xEB000000u | (shift << 22) | (amt << 10) | (rm << 16) | (rn << 5) | rd,
          "subs " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm) +
              (amt != 0u ? std::string(", ") + ShiftName(shift) + " #" + std::to_string(amt) : ""));
}

void Assembler::Cmp(Reg rn, Reg rm, uint32_t shift, uint32_t amt) {
  Subs(xzr, rn, rm, shift, amt);
}

void Assembler::Madd32(Reg rd, Reg rn, Reg rm, Reg ra) {
  EmitRaw(0x1B000000u | (rm << 16) | (ra << 10) | (rn << 5) | rd,
          (ra == xzr ? "mul " : "madd ") + Rw(rd) + ", " + Rw(rn) + ", " + Rw(rm) +
              (ra == xzr ? "" : ", " + Rw(ra)));
}
void Assembler::Msub32(Reg rd, Reg rn, Reg rm, Reg ra) {
  EmitRaw(0x1B200000u | (rm << 16) | (ra << 10) | (rn << 5) | rd,
          "msub " + Rw(rd) + ", " + Rw(rn) + ", " + Rw(rm) + ", " + Rw(ra));
}
void Assembler::Sdiv32(Reg rd, Reg rn, Reg rm) {
  EmitRaw(0x1AC00C00u | (rm << 16) | (rn << 5) | rd,
          "sdiv " + Rw(rd) + ", " + Rw(rn) + ", " + Rw(rm));
}
void Assembler::Udiv32(Reg rd, Reg rn, Reg rm) {
  EmitRaw(0x1AC00800u | (rm << 16) | (rn << 5) | rd,
          "udiv " + Rw(rd) + ", " + Rw(rn) + ", " + Rw(rm));
}
void Assembler::Asr32(Reg rd, Reg rn, uint32_t amt) {
  EmitRaw(0x5300FC00u | ((amt & 31u) << 16) | (rn << 5) | rd,
          "asr " + Rw(rd) + ", " + Rw(rn) + ", #" + std::to_string(amt));
}

void Assembler::Orr(Reg rd, Reg rn, Reg rm, uint32_t shift, uint32_t amt) {
  EmitRaw(0xAA000000u | (shift << 22) | (amt << 10) | (rm << 16) | (rn << 5) | rd,
          "orr " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm) +
              (amt != 0u ? std::string(", ") + ShiftName(shift) + " #" + std::to_string(amt) : ""));
}
void Assembler::Eor(Reg rd, Reg rn, Reg rm) {
  EmitRaw(0xCA000000u | (rm << 16) | (rn << 5) | rd,
          "eor " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm));
}
void Assembler::And(Reg rd, Reg rn, Reg rm) {
  EmitRaw(0x8A000000u | (rm << 16) | (rn << 5) | rd,
          "and " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm));
}
void Assembler::Lsr(Reg rd, Reg rn, uint32_t amt) {
  EmitRaw(0xD340FC00u | ((amt & 63u) << 16) | (rn << 5) | rd,
          "lsr " + Rx(rd) + ", " + Rx(rn) + ", #" + std::to_string(amt));
}
void Assembler::Asr(Reg rd, Reg rn, uint32_t amt) {
  EmitRaw(0x9340FC00u | ((amt & 63u) << 16) | (rn << 5) | rd,
          "asr " + Rx(rd) + ", " + Rx(rn) + ", #" + std::to_string(amt));
}
void Assembler::Csinc(Reg rd, Reg rn, Reg rm, Cond c) {
  EmitRaw(0x9A800000u | (rm << 16) | ((c & 15u) << 12) | (rn << 5) | rd,
          "csinc " + Rx(rd) + ", " + Rx(rn) + ", " + Rx(rm) + ", " + CondName(c));
}

void Assembler::Ldr(Reg rt, Reg rn, int32_t off) {
  EmitRaw(0xF9400000u | (((off >> 3) & 0xfff) << 10) | (rn << 5) | rt,
          "ldr " + Rx(rt) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::Str(Reg rt, Reg rn, int32_t off) {
  EmitRaw(0xF9000000u | (((off >> 3) & 0xfff) << 10) | (rn << 5) | rt,
          "str " + Rx(rt) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::Ldr32(Reg rt, Reg rn, int32_t off) {
  EmitRaw(0xB9400000u | (((off >> 2) & 0xfff) << 10) | (rn << 5) | rt,
          "ldr " + Rw(rt) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::Str32(Reg rt, Reg rn, int32_t off) {
  EmitRaw(0xB9000000u | (((off >> 2) & 0xfff) << 10) | (rn << 5) | rt,
          "str " + Rw(rt) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::Ldr8u(Reg rt, Reg rn, int32_t off) {
  EmitRaw(0x39400000u | ((off & 0xfff) << 10) | (rn << 5) | rt,
          "ldrb " + Rx(rt) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::LdrD(FReg rt, Reg rn, int32_t off) {
  EmitRaw(0xFD400000u | (((off >> 3) & 0xfff) << 10) | (rn << 5) | rt,
          "ldr " + Dx(rt) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::StrD(FReg rt, Reg rn, int32_t off) {
  EmitRaw(0xFD000000u | (((off >> 3) & 0xfff) << 10) | (rn << 5) | rt,
          "str " + Dx(rt) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::LdrReg(Reg rt, Reg rn, Reg rm, uint32_t shift, uint32_t amt) {
  EmitRaw(0xF8600800u | (rm << 16) | (shift << 10) | (rn << 5) | rt,
          "ldr " + Rx(rt) + ", [" + Ax(rn) + ", " + Rx(rm) + "]");
}
void Assembler::Ldp(Reg rt, Reg rt2, Reg rn, int32_t off) {
  EmitRaw(0xA9400000u | (((off >> 3) & 0x7f) << 15) | (rt2 << 10) | (rn << 5) | rt,
          "ldp " + Rx(rt) + ", " + Rx(rt2) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::Stp(Reg rt, Reg rt2, Reg rn, int32_t off) {
  EmitRaw(0xA9000000u | (((off >> 3) & 0x7f) << 15) | (rt2 << 10) | (rn << 5) | rt,
          "stp " + Rx(rt) + ", " + Rx(rt2) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]");
}
void Assembler::StpPre(Reg rt, Reg rt2, Reg rn, int32_t off) {
  // 字段：imm7 = bits 21:15（÷8 的有符号偏移），Rt2 = bits 14:10
  EmitRaw(0xA9800000u | (((off >> 3) & 0x7f) << 15) | (rt2 << 10) | (rn << 5) | rt,
          "stp " + Rx(rt) + ", " + Rx(rt2) + ", [" + Ax(rn) + ", #" + std::to_string(off) + "]!");
}
void Assembler::LdpPost(Reg rt, Reg rt2, Reg rn, int32_t off) {
  EmitRaw(0xA8C00000u | (((off >> 3) & 0x7f) << 15) | (rt2 << 10) | (rn << 5) | rt,
          "ldp " + Rx(rt) + ", " + Rx(rt2) + ", [" + Ax(rn) + "], #" + std::to_string(off));
}

void Assembler::Fmov(Reg rd, FReg rn) {
  EmitRaw(0x9E770000u | (rn << 5) | rd, "fmov " + Rx(rd) + ", " + Dx(rn));
}
void Assembler::Fmov(FReg rd, Reg rn) {
  EmitRaw(0x9E670000u | (rn << 5) | rd, "fmov " + Dx(rd) + ", " + Rx(rn));
}
void Assembler::FaddD(FReg rd, FReg rn, FReg rm) {
  EmitRaw(0x1E602800u | (rm << 16) | (rn << 5) | rd,
          "fadd " + Dx(rd) + ", " + Dx(rn) + ", " + Dx(rm));
}
void Assembler::FsubD(FReg rd, FReg rn, FReg rm) {
  EmitRaw(0x1E603800u | (rm << 16) | (rn << 5) | rd,
          "fsub " + Dx(rd) + ", " + Dx(rn) + ", " + Dx(rm));
}
void Assembler::FmulD(FReg rd, FReg rn, FReg rm) {
  EmitRaw(0x1E600800u | (rm << 16) | (rn << 5) | rd,
          "fmul " + Dx(rd) + ", " + Dx(rn) + ", " + Dx(rm));
}
void Assembler::FdivD(FReg rd, FReg rn, FReg rm) {
  EmitRaw(0x1E601800u | (rm << 16) | (rn << 5) | rd,
          "fdiv " + Dx(rd) + ", " + Dx(rn) + ", " + Dx(rm));
}
void Assembler::FnegD(FReg rd, FReg rn) {
  EmitRaw(0x1E614000u | (rn << 5) | rd, "fneg " + Dx(rd) + ", " + Dx(rn));
}
void Assembler::FabsD(FReg rd, FReg rn) {
  EmitRaw(0x1E60C000u | (rn << 5) | rd, "fabs " + Dx(rd) + ", " + Dx(rn));
}
void Assembler::FcmpD(FReg rn, FReg rm) {
  EmitRaw(0x1E612000u | (rm << 16) | (rn << 5), "fcmp " + Dx(rn) + ", " + Dx(rm));
}
void Assembler::Fcvtzs(Reg rd, FReg rn) {
  EmitRaw(0x9E780000u | (rn << 5) | rd, "fcvtzs " + Rx(rd) + ", " + Dx(rn));
}
void Assembler::Fcvtzs32(Reg rd, FReg rn) {
  EmitRaw(0x1E780000u | (rn << 5) | rd, "fcvtzs " + Rw(rd) + ", " + Dx(rn));
}
void Assembler::ScvtfD(FReg rd, Reg rn) {
  EmitRaw(0x9E620000u | (rn << 5) | rd, "scvtf " + Dx(rd) + ", " + Rx(rn));
}
void Assembler::ScvtfD32(FReg rd, Reg rn) {
  EmitRaw(0x1E620000u | (rn << 5) | rd, "scvtf " + Dx(rd) + ", " + Rw(rn));
}

// 占位指令字先带上「除立即数以外的所有位」，Resolve 只填 delta 字段，
// 这样 Rt / sf / 条件码不会在补丁阶段丢失。
void Assembler::LabelRef(uint32_t lab, uint32_t kind, uint32_t base_word,
                         const std::string& head) {
  fixups_.push_back(Fixup{static_cast<uint32_t>(words_.size()), lab, kind});
  EmitRaw(base_word, head + " @L" + std::to_string(lab));
}

void Assembler::B(uint32_t lab) { LabelRef(lab, 0, 0x14000000u, "b"); }
void Assembler::B(Cond c, uint32_t lab) {
  LabelRef(lab, 1, (c & 15u), std::string("b.") + CondName(c));
}
void Assembler::Cbz(Reg rt, uint32_t lab) { LabelRef(lab, 2, 0xB4000000u | (rt & 0x1fu), "cbz " + Rx(rt) + ","); }
void Assembler::Cbnz(Reg rt, uint32_t lab) { LabelRef(lab, 2, 0xB5000000u | (rt & 0x1fu), "cbnz " + Rx(rt) + ","); }
void Assembler::Cb32z(Reg rt, uint32_t lab) { LabelRef(lab, 2, 0x34000000u | (rt & 0x1fu), "cbz " + Rw(rt) + ","); }
void Assembler::Cb32nz(Reg rt, uint32_t lab) { LabelRef(lab, 2, 0x35000000u | (rt & 0x1fu), "cbnz " + Rw(rt) + ","); }

bool Assembler::Resolve(std::string* err) {
  for (const Fixup& fx : fixups_) {
    const uint32_t here = fx.off;
    const int64_t target = static_cast<int64_t>(labels_[fx.lab]);
    if (target < 0 || labels_[fx.lab] == kUnbound) {
      *err = "标签未绑定";
      return false;
    }
    const int64_t delta = target - static_cast<int64_t>(here);
    uint32_t w = words_[here];
    if (fx.kind == 0) {  // B: imm26
      if (delta < -67108864 || delta > 67108863) {
        *err = "b 超出 ±128MB";
        return false;
      }
      w = 0x14000000u | (static_cast<uint32_t>(delta) & 0x3ffffffu);
    } else if (fx.kind == 1) {  // B.cond: imm19<<5
      const uint32_t cond = w & 0xfu;
      if (delta < -262144 || delta > 262143) {
        *err = "b.cond 超出 ±1MB";
        return false;
      }
      w = 0x54000000u | ((static_cast<uint32_t>(delta) & 0x7ffffu) << 5) | cond;
    } else {  // CBZ/CBNZ: 保留 31:24 与 Rt，填 imm19
      const uint32_t top = w & 0xFF000000u;
      const uint32_t rt = w & 0x1fu;
      if (delta < -262144 || delta > 262143) {
        *err = "cbz 超出 ±1MB";
        return false;
      }
      w = top | ((static_cast<uint32_t>(delta) & 0x7ffffu) << 5) | rt;
    }
    words_[here] = w;
  }
  return true;
}

std::string Assembler::Text() const {
  // 标签引用在 Resolve 之前以 @L<n> 占位；这里按最终偏移展开，便于阅读与 diff。
  std::string out;
  char line[96];
  std::vector<std::string> resolved = texts_;
  for (std::string& s : resolved) {
    size_t pos = 0;
    while ((pos = s.find("@L", pos)) != std::string::npos) {
      size_t end = pos + 2;
      while (end < s.size() && std::isdigit(static_cast<unsigned char>(s[end]))) end++;
      const uint32_t lab = static_cast<uint32_t>(std::stoul(s.substr(pos + 2, end - pos - 2)));
      std::snprintf(line, sizeof line, "0x%x", lab < labels_.size() ? labels_[lab] : 0xffffu);
      s.replace(pos, end - pos, line);
      pos += 4;
    }
  }
  for (size_t i = 0; i < words_.size(); i++) {
    std::snprintf(line, sizeof line, "%04zx  %08x  ", i * 4, words_[i]);
    out += line;
    out += resolved[i];
    out += "\n";
  }
  if (!pending_note_.empty()) out += "        ; " + pending_note_ + "\n";
  return out;
}

std::string HexDumpWords(const std::vector<uint32_t>& words) {
  std::string out;
  char buf[16];
  for (uint32_t w : words) {
    std::snprintf(buf, sizeof buf, "%08x\n", w);
    out += buf;
  }
  return out;
}

}  // namespace arm64
}  // namespace lumen
