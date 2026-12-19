#include <string>
#include "bytecode.hpp"

#include <cstdio>

#include "arena.hpp"

namespace lumen {

const char* const kDeoptReason[] = {
    "guard:type",   "guard:intoverflow", "guard:array-elem", "guard:array-bound",
    "guard:target", "guard:global",      "stack:limit",      "helper:error",
};

int32_t StackPops(const Instr& ins, const Proto& p) {
  switch (static_cast<Op>(ins.op)) {
    case kOp_CALL: return static_cast<int32_t>(ins.a) + 1;  // +闭包槽
    case kOp_MKCLOSURE: {
      Proto* inner = ins.bx < p.protos.size() ? p.protos[ins.bx] : nullptr;
      return inner != nullptr ? static_cast<int32_t>(inner->ups.size()) : 0;
    }
    default: return Info(static_cast<Op>(ins.op)).pops;
  }
}

int32_t StackDelta(const Instr& ins, const Proto& p) {
  return -StackPops(ins, p) + Info(static_cast<Op>(ins.op)).pushes;
}

std::string ValidateProto(const Proto& p) {
  if (p.rdelta.size() != p.code.size() + 1) return "rdelta size mismatch";
  if (p.code.size() != p.line.size()) return "line size mismatch";
  int32_t depth = 0;
  for (size_t i = 0; i < p.code.size(); i++) {
    if (static_cast<uint32_t>(depth) != p.rdelta[i]) {
      return "rdelta[" + std::to_string(i) + "]=" + std::to_string(p.rdelta[i]) +
             "，但按语义应为 " + std::to_string(depth) + "（pre-depth）";
    }
    depth += StackDelta(p.code[i], p);
    if (depth < 0) return "operand stack underflow at " + std::to_string(i);
    if (static_cast<uint32_t>(depth) > p.maxstack) return "depth exceeds maxstack at " + std::to_string(i);
    if (HasFlag(static_cast<Op>(p.code[i].op), LUM_F_CONST) && p.code[i].bx >= p.k.size()) {
      return "constant index out of range at " + std::to_string(i);
    }
    if (HasFlag(static_cast<Op>(p.code[i].op), LUM_F_PROTO) && p.code[i].bx >= p.protos.size()) {
      return "proto index out of range at " + std::to_string(i);
    }
    if (HasFlag(static_cast<Op>(p.code[i].op), LUM_F_BRANCH)) {
      if (i + 1 >= p.code.size() && (p.code[i].op != kOp_JMP || p.code[i].bx >= p.code.size())) {
        // 允许最后一条是 JMP/RET，但跳转目标必须落在 code 内
      }
      if (p.code[i].bx >= p.code.size()) return "jump target out of range at " + std::to_string(i);
    }
  }
  if (depth != 0) return "stack not empty at end of proto: " + std::to_string(depth);
  if (p.rdelta.size() != p.code.size() + 1) return "rdelta 缺尾部哨兵";
  if (p.nfixed() + p.maxstack > 63) {
    return "frame too large for JIT slot offsets: " + std::to_string(p.nfixed() + p.maxstack);
  }
  return {};
}

std::string DisasmInstr(const Proto& p, size_t i) {
  const Instr& ins = p.code[i];
  const OpInfo& info = Info(static_cast<Op>(ins.op));
  char buf[160];
  std::string tail;
  switch (static_cast<Op>(ins.op)) {
    case kOp_KINT:
      if (ins.bx < p.k.size()) {
        std::snprintf(buf, sizeof buf, "%-10s %3u  ; %d", info.name, ins.bx, AsInt(p.k[ins.bx]));
        return std::string(buf);
      }
      break;
    case kOp_KNUM:
      if (ins.bx < p.k.size()) {
        std::snprintf(buf, sizeof buf, "%-10s %3u  ; %g", info.name, ins.bx, AsNum(p.k[ins.bx]));
        return std::string(buf);
      }
      break;
    case kOp_KSTR:
      if (ins.bx < p.k.size()) {
        tail = "  ; ";
        if (IsStr(p.k[ins.bx])) tail += "\"...\"";
        std::snprintf(buf, sizeof buf, "%-10s %3u%s", info.name, ins.bx, tail.c_str());
        return std::string(buf);
      }
      break;
    case kOp_JMP:
    case kOp_JZ:
    case kOp_JNZ:
      std::snprintf(buf, sizeof buf, "%-10s %3u", info.name, ins.bx);
      return std::string(buf) + "  -> " + std::to_string(ins.bx);
    case kOp_FPREP:
    case kOp_FLOOP:
      std::snprintf(buf, sizeof buf, "%-10s s%-2u %3u", info.name, ins.a, ins.bx);
      return std::string(buf) + "  -> " + std::to_string(ins.bx);
    case kOp_MKCLOSURE:
      std::snprintf(buf, sizeof buf, "%-10s %3u", info.name, ins.bx);
      if (ins.bx < p.protos.size()) {
        std::snprintf(buf, sizeof buf, "%-10s %3u  ; fn %s", info.name, ins.bx,
                      p.protos[ins.bx]->name.c_str());
      }
      return std::string(buf);
    case kOp_CALL:
      std::snprintf(buf, sizeof buf, "%-10s %3u", info.name, ins.a);
      return std::string(buf);
    default: break;
  }
  if (info.fmt == kFmtA || info.fmt == kFmtABx) {
    if (info.fmt == kFmtABx) {
      std::snprintf(buf, sizeof buf, "%-10s %3u %3u", info.name, ins.a, ins.bx);
    } else {
      std::snprintf(buf, sizeof buf, "%-10s %3u", info.name, ins.a);
    }
  } else if (info.fmt == kFmtBx) {
    std::snprintf(buf, sizeof buf, "%-10s %3u", info.name, ins.bx);
  } else {
    std::snprintf(buf, sizeof buf, "%-10s", info.name);
  }
  return std::string(buf);
}

std::string DumpProto(const Proto& p) {
  std::string out;
  out += "; proto #" + std::to_string(p.id) + " " + p.name + "  params=" +
         std::to_string(p.nparams) + " locals=" + std::to_string(p.nlocals) +
         " nfixed=" + std::to_string(p.nfixed()) + " maxstack=" + std::to_string(p.maxstack) +
         " upvals=" + std::to_string(p.ups.size()) + "\n";
  if (!p.slot_names.empty()) {
    out += "; slots:";
    for (size_t i = 0; i < p.slot_names.size(); i++) {
      out += " [" + std::to_string(i) + "]" + p.slot_names[i];
      if (i < p.cell_slot.size() && p.cell_slot[i] != 0) out += "*";
    }
    out += "   (* = upvalue 单元槽)\n";
  }
  for (size_t i = 0; i < p.code.size(); i++) {
    char head[48];
    std::snprintf(head, sizeof head, "%4zu  r%-2u  ", i, i < p.rdelta.size() ? p.rdelta[i] : 0u);
    out += head;
    out += DisasmInstr(p, i);
    out += "\n";
  }
  for (Proto* c : p.protos) out += DumpProto(*c);
  return out;
}

}  // namespace lumen
