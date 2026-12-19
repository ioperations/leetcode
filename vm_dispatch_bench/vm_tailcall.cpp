// Implementation B -- the same VM, but the central switch is replaced by
// threaded dispatch through guaranteed tail calls.
//
// There is no interpreter loop any more. Every opcode is its own function, and
// after doing its work the function ends with
//
//     [[clang::musttail]] return kHandlers[ip->op](st, ip, sp, mem, cp);
//
// which the compiler must turn into a tail *jump*: the current frame is reused,
// the argument values stay in their registers (rdi/rsi/rdx/rcx/r8), and control
// jumps straight into the next handler. So each instruction costs exactly one
// indirect jump, instead of "one indirect jump + one loop-back jump" that
// Implementation A pays.
//
// Two things make this legal and fast:
//   * all 256 handlers share one identical signature, which is what musttail
//     requires (same parameters, same return type, non-variadic);
//   * the hot interpreter state -- program counter, operand stack pointer, data
//     memory base, call stack pointer -- is passed *by value* in those
//     parameters, so it never has to round-trip through memory between handlers.
// A `return` from a handler only happens at HALT or a trap, and because every
// preceding transfer of control was a tail jump, the stack is exactly one frame
// deep at that point no matter how many instructions ran.
#include "vm_common.hpp"

namespace vm {
namespace {

// Every handler has literally this signature, which is what makes the tail call
// a jump: (state, program counter, operand stack top, data memory, call stack top).
// Build with -DVM_RESTRICT to promise the three int64_t* parameters point to
// disjoint arrays. Implementation A gets that fact for free (its pointers come
// from distinct members of the same struct), B has to assert it.
#ifdef VM_RESTRICT
#define PTRQUAL __restrict__
#else
#define PTRQUAL
#endif

using Handler = void (*)(VmState &, const Instr *, int64_t *PTRQUAL, int64_t *PTRQUAL,
                         int64_t *PTRQUAL);

// Most handlers touch only a subset of the state, so the parameters are marked
// maybe_unused rather than each body carrying a (void) cast.
#define HANDLER_DECL(name)                              \
  void name(VmState &st, const Instr *ip,               \
            [[maybe_unused]] int64_t *PTRQUAL sp,       \
            [[maybe_unused]] int64_t *PTRQUAL mem,      \
            [[maybe_unused]] int64_t *PTRQUAL cp)
#define HANDLER(name) HANDLER_DECL(name)

// Forward declarations, then the 256-entry handler table, then the bodies.
#define VM_DECL(name, value) HANDLER_DECL(H_##name);
VM_REAL_OPCODES(VM_DECL)
#undef VM_DECL

#define RESERVED_OP(n) HANDLER_DECL(h_rsvd_##n);
#include "reserved.def"
#undef RESERVED_OP

// musttail is a clang feature. If the compiler does not have it the handlers
// degrade to an ordinary tail return (which the optimizer usually, but not
// provably, turns into a jump) and RESULTS.md says so.
#if defined(__clang__) && defined(__has_attribute)
#if __has_attribute(musttail)
#define VM_MUSTTAIL [[clang::musttail]]
#define VM_TAIL_TECH "[[clang::musttail]] tail calls (guaranteed tail jump)"
#endif
#endif
#ifndef VM_MUSTTAIL
#define VM_MUSTTAIL
#define VM_TAIL_TECH "plain tail return (this compiler has no musttail)"
#endif

// Designated initializers keep the 221 filler entries readable; they are a C99
// spelling in C++, so the pedantic diagnostic is scoped to the table.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wc99-designator"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
constexpr Handler kHandlers[OP_NUM_OPCODES] = {
#define VM_ENTRY(name, value) [value] = &H_##name,
    VM_REAL_OPCODES(VM_ENTRY)
#undef VM_ENTRY
#define RESERVED_OP(n) [n] = &h_rsvd_##n,
#include "reserved.def"
#undef RESERVED_OP
};
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// Publish the final state and leave the interpreter. This is the only place a
// handler returns normally.
void Publish(VmState &st, const Instr *ip, int64_t *sp, int64_t *cp, int status) {
  st.status = status;
  st.sp_off = static_cast<long>(sp - st.stack);
  st.cp_off = static_cast<long>(cp - st.callstk);
  st.ip_off = static_cast<long>(ip - st.code);
}

// Fetch the next opcode and tail-jump to its handler.
#define TAIL() VM_MUSTTAIL return kHandlers[ip->op](st, ip, sp, mem, cp)
#define TRAP(status)              \
  do {                            \
    Publish(st, ip, sp, cp, status); \
    return;                       \
  } while (0)

HANDLER(H_OP_NOP) {
  ++ip;
  TAIL();
}
HANDLER(H_OP_PUSH) {
  *sp++ = ip->imm;
  ++ip;
  TAIL();
}
HANDLER(H_OP_POP) {
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_DUP) {
  sp[0] = sp[-1];
  ++sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_SWAP) {
  const int64_t t = sp[-1];
  sp[-1] = sp[-2];
  sp[-2] = t;
  ++ip;
  TAIL();
}
HANDLER(H_OP_ADD) {
  sp[-2] += sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_SUB) {
  sp[-2] -= sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_MUL) {
  sp[-2] *= sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_DIV) {
  const int64_t b = sp[-1];
  if (b == 0) {
    TRAP(kTrapBadArith);
  }
  sp[-2] /= b;
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_MOD) {
  const int64_t b = sp[-1];
  if (b == 0) {
    TRAP(kTrapBadArith);
  }
  sp[-2] %= b;
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_NEG) {
  sp[-1] = -sp[-1];
  ++ip;
  TAIL();
}
HANDLER(H_OP_NOT) {
  sp[-1] = ~sp[-1];
  ++ip;
  TAIL();
}
HANDLER(H_OP_AND) {
  sp[-2] &= sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_OR) {
  sp[-2] |= sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_XOR) {
  sp[-2] ^= sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_SHL) {
  sp[-2] <<= (sp[-1] & 63);
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_SHR) {
  sp[-2] >>= (sp[-1] & 63);
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_LT) {
  sp[-2] = sp[-2] < sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_GT) {
  sp[-2] = sp[-2] > sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_EQ) {
  sp[-2] = sp[-2] == sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_LE) {
  sp[-2] = sp[-2] <= sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_GE) {
  sp[-2] = sp[-2] >= sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_NE) {
  sp[-2] = sp[-2] != sp[-1];
  --sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_JMP) {
  ip += ip->imm;
  TAIL();
}
HANDLER(H_OP_JZ) {
  const int64_t imm = ip->imm;
  ip += (*--sp == 0) ? imm : 1;
  TAIL();
}
HANDLER(H_OP_JNZ) {
  const int64_t imm = ip->imm;
  ip += (*--sp != 0) ? imm : 1;
  TAIL();
}
HANDLER(H_OP_LOAD) {
  *sp++ = mem[ip->imm];
  ++ip;
  TAIL();
}
HANDLER(H_OP_STORE) {
  mem[ip->imm] = *--sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_INC) {
  ++sp[-1];
  ++ip;
  TAIL();
}
HANDLER(H_OP_DEC) {
  --sp[-1];
  ++ip;
  TAIL();
}
HANDLER(H_OP_CALL) {
  if (cp - st.callstk >= kCallCap) {
    TRAP(kTrapCallStack);
  }
  const int64_t target = ip->imm;
  *cp++ = static_cast<int64_t>(ip + 1 - st.code);
  ip += target;
  TAIL();
}
HANDLER(H_OP_RET) {
  if (cp == st.callstk) {
    TRAP(kTrapCallStack);
  }
  ip = st.code + *--cp;
  TAIL();
}
HANDLER(H_OP_HALT) { Publish(st, ip, sp, cp, kHalted); }
HANDLER(H_OP_LOADI) {
  const int64_t idx = *--sp;
  if (static_cast<uint64_t>(idx) >= static_cast<uint64_t>(kMemCap)) {
    TRAP(kTrapMemBounds);
  }
  *sp = mem[idx];
  ++sp;
  ++ip;
  TAIL();
}
HANDLER(H_OP_STOREI) {
  const int64_t idx = *--sp;
  const int64_t v = *--sp;
  if (static_cast<uint64_t>(idx) >= static_cast<uint64_t>(kMemCap)) {
    TRAP(kTrapMemBounds);
  }
  mem[idx] = v;
  ++ip;
  TAIL();
}

// 221 filler handlers: one function per remaining opcode slot, all reachable
// through the table, all doing nothing but advancing the program counter.
#define RESERVED_OP(n)  \
  HANDLER(h_rsvd_##n) { \
    ++ip;               \
    TAIL();             \
  }
#include "reserved.def"
#undef RESERVED_OP

#undef TAIL
#undef TRAP
#undef VM_MUSTTAIL
#undef HANDLER
#undef HANDLER_DECL

}  // namespace

const char *TailTechnique() { return VM_TAIL_TECH; }

void RunTailCall(VmState &st) {
  const Instr *ip = st.code;
  int64_t *sp = st.stack;
  int64_t *mem = st.mem;
  int64_t *cp = st.callstk;
  kHandlers[ip->op](st, ip, sp, mem, cp);
}

}  // namespace vm
