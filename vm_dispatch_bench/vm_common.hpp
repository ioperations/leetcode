// Shared vocabulary for the three dispatch implementations: the 256-entry opcode
// space, the instruction format, the VM state, and the program generator.
//
// Everything that must be identical between implementations lives here so the
// only variable under measurement is *how the interpreter dispatches*.
#ifndef VM_DISPATCH_BENCH_VM_COMMON_HPP
#define VM_DISPATCH_BENCH_VM_COMMON_HPP

#include <cstdint>
#include <cstddef>
#include <cstring>
#include <string>
#include <vector>

namespace vm {

// The opcode space is 0..255. Opcodes 0..34 do real work; the remaining 221
// slots are defined no-ops. They still get their own switch case, their own
// tail-call handler and their own computed-goto label, so every dispatch
// table really spans 256 entries.
#define VM_REAL_OPCODES(X)              \
  X(OP_NOP, 0)                          \
  X(OP_PUSH, 1)                         \
  X(OP_POP, 2)                          \
  X(OP_DUP, 3)                          \
  X(OP_SWAP, 4)                         \
  X(OP_ADD, 5)                          \
  X(OP_SUB, 6)                          \
  X(OP_MUL, 7)                          \
  X(OP_DIV, 8)                          \
  X(OP_MOD, 9)                          \
  X(OP_NEG, 10)                         \
  X(OP_NOT, 11)                         \
  X(OP_AND, 12)                         \
  X(OP_OR, 13)                          \
  X(OP_XOR, 14)                         \
  X(OP_SHL, 15)                         \
  X(OP_SHR, 16)                         \
  X(OP_LT, 17)                          \
  X(OP_GT, 18)                          \
  X(OP_EQ, 19)                          \
  X(OP_LE, 20)                          \
  X(OP_GE, 21)                          \
  X(OP_NE, 22)                          \
  X(OP_JMP, 23)                         \
  X(OP_JZ, 24)                          \
  X(OP_JNZ, 25)                         \
  X(OP_LOAD, 26)                        \
  X(OP_STORE, 27)                       \
  X(OP_INC, 28)                         \
  X(OP_DEC, 29)                         \
  X(OP_CALL, 30)                        \
  X(OP_RET, 31)                         \
  X(OP_HALT, 32)                        \
  X(OP_LOADI, 33)                       \
  X(OP_STOREI, 34)

enum Opcode : int {
#define VM_ENUM(name, value) name = value,
  VM_REAL_OPCODES(VM_ENUM)
#undef VM_ENUM
      OP_NUM_REAL = 35,
  OP_NUM_OPCODES = 256,
};

// Used by the disassembler in the driver; reserved slots report as OP_RESERVED_n.
inline const char *OpcodeName(int op) {
  static const char *const names[OP_NUM_REAL] = {
#define VM_NAME(name, value) #name,
      VM_REAL_OPCODES(VM_NAME)
#undef VM_NAME
  };
  static_assert(OP_NOP == 0 && OP_STOREI == OP_NUM_REAL - 1,
                "the name table is positional: real opcodes must stay contiguous from 0");
  static thread_local std::string reserved;
  if (op < 0 || op >= OP_NUM_OPCODES) return "?";
  if (op < OP_NUM_REAL) return names[op];
  reserved = "OP_RESERVED_" + std::to_string(op);
  return reserved.c_str();
}

// One instruction. Branch targets in `imm` are *relative* offsets from the
// index of the branch itself, which keeps the hot path free of a base-address
// reload (the usual encoding in real stack VMs).
struct Instr {
  uint8_t op;
  int64_t imm;
};

constexpr int kStackCap = 4096;
constexpr int kMemCap = 4096;
constexpr int kCallCap = 1024;

// Status codes; `kTrap` means the program tried to do something impossible.
enum Status : int { kHalted = 0, kTrapBadArith = 1, kTrapCallStack = 2, kTrapMemBounds = 3 };

struct VmState {
  const Instr *code = nullptr;
  int code_len = 0;
  int64_t stack[kStackCap]{};
  int64_t mem[kMemCap]{};
  int64_t callstk[kCallCap]{};

  // Written by the interpreter when a run finishes.
  int status = kHalted;
  long sp_off = 0;   // operand stack depth at exit
  long cp_off = 0;   // call stack depth at exit
  long ip_off = 0;   // program counter at exit
  uint64_t steps = 0;  // only filled in by the counting interpreter
};

// The operand stack pointer and the program counter are passed to every
// handler *by value* so that they stay in registers across the whole run in
// all three implementations. `mem` likewise. `VmState` is only touched for
// call/return bookkeeping and to publish the final state.
using Runner = void (*)(VmState &);

void RunSwitch(VmState &st);
void RunSwitchCounting(VmState &st);
void RunTailCall(VmState &st);
const char *TailTechnique();  // what implementation B actually compiled down to
void RunGoto(VmState &st);

// ---------------------------------------------------------------- programs --

struct Program {
  std::string name;
  std::string blurb;
  std::vector<Instr> code;
  std::vector<int64_t> mem;  // initial data memory (rest is zero)
};

// A two-pass mini-assembler: labels are created before their position is
// known and patched into relative branch offsets by Finish().
class Asm {
 public:
  int NewLabel() {
    labels_.push_back(-1);
    return static_cast<int>(labels_.size()) - 1;
  }
  void Bind(int label) { labels_[label] = static_cast<int>(code_.size()); }
  void Emit(int op, int64_t imm = 0) { code_.push_back(Instr{static_cast<uint8_t>(op), imm}); }
  void EmitBr(int op, int label) {
    fixups_.push_back({static_cast<int>(code_.size()), label});
    code_.push_back(Instr{static_cast<uint8_t>(op), 0});
  }
  // Convenience: a no-op that occupies a slot for readability.
  int LabelHere() { return static_cast<int>(code_.size()); }
  const std::vector<Instr> &Finish();

 private:
  struct Fixup {
    int at;
    int label;
  };
  std::vector<Instr> code_;
  std::vector<Fixup> fixups_;
  std::vector<int> labels_;
};

std::vector<Program> BuildPrograms();

// ------------------------------------------------------------------ helpers --

inline void ResetState(VmState &st, const Program &p) {
  st.code = p.code.data();
  st.code_len = static_cast<int>(p.code.size());
  std::memset(st.stack, 0, sizeof(st.stack));
  std::memset(st.mem, 0, sizeof(st.mem));
  std::memset(st.callstk, 0, sizeof(st.callstk));
  st.cp_off = 0;
  st.status = kHalted;
  st.sp_off = 0;
  st.ip_off = 0;
  st.steps = 0;
  if (!p.mem.empty()) {
    std::memcpy(st.mem, p.mem.data(), p.mem.size() * sizeof(int64_t));
  }
}

// Everything an outside observer can distinguish about a finished run.
inline bool StateEqual(const VmState &a, const VmState &b) {
  return a.status == b.status && a.sp_off == b.sp_off && a.ip_off == b.ip_off &&
         a.cp_off == b.cp_off &&
         std::memcmp(a.stack, b.stack, sizeof(a.stack)) == 0 &&
         std::memcmp(a.mem, b.mem, sizeof(b.mem)) == 0;
}

inline uint64_t StateHash(const VmState &st) {
  uint64_t h = 1469598103934665603ull;  // FNV-1a over the observable state
  auto mix = [&h](uint64_t v) {
    for (int i = 0; i < 8; ++i) {
      h = (h ^ ((v >> (8 * i)) & 0xff)) * 1099511628211ull;
    }
  };
  mix(static_cast<uint64_t>(st.status));
  mix(static_cast<uint64_t>(st.sp_off));
  mix(static_cast<uint64_t>(st.ip_off));
  mix(static_cast<uint64_t>(st.cp_off));
  for (int i = 0; i < kStackCap; ++i) mix(static_cast<uint64_t>(st.stack[i]));
  for (int i = 0; i < kMemCap; ++i) mix(static_cast<uint64_t>(st.mem[i]));
  return h;
}

}  // namespace vm

#endif
