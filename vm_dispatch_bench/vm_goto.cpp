// Implementation C -- optional third data point: classic computed-goto ("direct
// threaded") dispatch, one goto per instruction inside a single function.
//
// This is the technique Implementation B is in the lineage of, and it is also the
// documented fallback if [[clang::musttail]] were unavailable. It is *not* a
// tail call: it stays inside one function, so the compiler keeps the interpreter
// state in registers without any ABI considerations, but it also gives the
// compiler one giant function to schedule and inline into.
//
// GNU labels-as-values is an extension, so the pedantic warnings are turned off
// for this file only.
#include "vm_common.hpp"

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wgnu-label-as-value"
#elif defined(__GNUC__)
#pragma GCC diagnostic ignored "-Wpedantic"
#endif

namespace vm {
namespace {

#define DISPATCH()            \
  do {                        \
    goto *s_labels[ip->op];   \
  } while (0)
#define L(name) L_##name :
// The macro parameter is deliberately not called `status`: it would be
// substituted inside `st.status` as well.
#define TRAPV(code)   \
  do {                \
    st.status = code; \
    goto finish;      \
  } while (0)

}  // namespace

void RunGoto(VmState &st) {
  const Instr *ip = st.code;
  int64_t *sp = st.stack;
  int64_t *mem = st.mem;
  int64_t *cp = st.callstk;

  // The jump table can only be built from inside the function it jumps around
  // in, so it is a function-static filled on first use (one-time, not per
  // instruction).
  static void *s_labels[OP_NUM_OPCODES];
  if (s_labels[0] == nullptr) {
#define VM_LABEL(name, value) s_labels[value] = &&L_##name;
    VM_REAL_OPCODES(VM_LABEL)
#undef VM_LABEL
#define RESERVED_OP(n) s_labels[n] = &&L_rsvd_##n;
#include "reserved.def"
#undef RESERVED_OP
  }

  DISPATCH();

  L(OP_NOP)
  ++ip;
  DISPATCH();
  L(OP_PUSH)
  *sp++ = ip->imm;
  ++ip;
  DISPATCH();
  L(OP_POP)
  --sp;
  ++ip;
  DISPATCH();
  L(OP_DUP)
  sp[0] = sp[-1];
  ++sp;
  ++ip;
  DISPATCH();
  L(OP_SWAP) {
    const int64_t t = sp[-1];
    sp[-1] = sp[-2];
    sp[-2] = t;
    ++ip;
    DISPATCH();
  }
  L(OP_ADD)
  sp[-2] += sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_SUB)
  sp[-2] -= sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_MUL)
  sp[-2] *= sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_DIV) {
    const int64_t b = sp[-1];
    if (b == 0) {
      TRAPV(kTrapBadArith);
    }
    sp[-2] /= b;
    --sp;
    ++ip;
    DISPATCH();
  }
  L(OP_MOD) {
    const int64_t b = sp[-1];
    if (b == 0) {
      TRAPV(kTrapBadArith);
    }
    sp[-2] %= b;
    --sp;
    ++ip;
    DISPATCH();
  }
  L(OP_NEG)
  sp[-1] = -sp[-1];
  ++ip;
  DISPATCH();
  L(OP_NOT)
  sp[-1] = ~sp[-1];
  ++ip;
  DISPATCH();
  L(OP_AND)
  sp[-2] &= sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_OR)
  sp[-2] |= sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_XOR)
  sp[-2] ^= sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_SHL)
  sp[-2] <<= (sp[-1] & 63);
  --sp;
  ++ip;
  DISPATCH();
  L(OP_SHR)
  sp[-2] >>= (sp[-1] & 63);
  --sp;
  ++ip;
  DISPATCH();
  L(OP_LT)
  sp[-2] = sp[-2] < sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_GT)
  sp[-2] = sp[-2] > sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_EQ)
  sp[-2] = sp[-2] == sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_LE)
  sp[-2] = sp[-2] <= sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_GE)
  sp[-2] = sp[-2] >= sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_NE)
  sp[-2] = sp[-2] != sp[-1];
  --sp;
  ++ip;
  DISPATCH();
  L(OP_JMP)
  ip += ip->imm;
  DISPATCH();
  L(OP_JZ) {
    const int64_t imm = ip->imm;
    ip += (*--sp == 0) ? imm : 1;
    DISPATCH();
  }
  L(OP_JNZ) {
    const int64_t imm = ip->imm;
    ip += (*--sp != 0) ? imm : 1;
    DISPATCH();
  }
  L(OP_LOAD)
  *sp++ = mem[ip->imm];
  ++ip;
  DISPATCH();
  L(OP_STORE)
  mem[ip->imm] = *--sp;
  ++ip;
  DISPATCH();
  L(OP_INC)
  ++sp[-1];
  ++ip;
  DISPATCH();
  L(OP_DEC)
  --sp[-1];
  ++ip;
  DISPATCH();
  L(OP_CALL) {
    if (cp - st.callstk >= kCallCap) {
      TRAPV(kTrapCallStack);
    }
    const int64_t target = ip->imm;
    *cp++ = static_cast<int64_t>(ip + 1 - st.code);
    ip += target;
    DISPATCH();
  }
  L(OP_RET) {
    if (cp == st.callstk) {
      TRAPV(kTrapCallStack);
    }
    ip = st.code + *--cp;
    DISPATCH();
  }
  L(OP_LOADI) {
    const int64_t idx = *--sp;
    if (static_cast<uint64_t>(idx) >= static_cast<uint64_t>(kMemCap)) {
      TRAPV(kTrapMemBounds);
    }
    *sp = mem[idx];
    ++sp;
    ++ip;
    DISPATCH();
  }
  L(OP_STOREI) {
    const int64_t idx = *--sp;
    const int64_t v = *--sp;
    if (static_cast<uint64_t>(idx) >= static_cast<uint64_t>(kMemCap)) {
      TRAPV(kTrapMemBounds);
    }
    mem[idx] = v;
    ++ip;
    DISPATCH();
  }
  L(OP_HALT)
  st.status = kHalted;
  goto finish;

#define RESERVED_OP(n) \
  L_rsvd_##n : ++ip;   \
  DISPATCH();
#include "reserved.def"
#undef RESERVED_OP

finish:
  st.sp_off = static_cast<long>(sp - st.stack);
  st.cp_off = static_cast<long>(cp - st.callstk);
  st.ip_off = static_cast<long>(ip - st.code);
  return;
#undef DISPATCH
#undef L
#undef TRAPV
}

}  // namespace vm
