// Implementation A -- the ordinary stack VM: one fetch-decode-execute loop whose
// body is a single switch over the 256-entry opcode space.
//
// This is also the reference for semantics: RunSwitchT<true> additionally
// counts executed instructions and is what the driver uses to report
// "instructions executed" for every implementation (they run byte-identical
// programs and are verified to reach byte-identical final states, so the count
// is the same for all three).
#include "vm_common.hpp"

namespace vm {
namespace {

template <bool Count>
void RunSwitchT(VmState &st) {
  const Instr *ip = st.code;
  int64_t *sp = st.stack;
  int64_t *mem = st.mem;
  int64_t *cp = st.callstk;
  uint64_t steps = 0;

#define TRAP_ARITH()                 \
  do {                               \
    st.status = kTrapBadArith;       \
    goto finish;                     \
  } while (0)
#define TRAP_CALL()                  \
  do {                               \
    st.status = kTrapCallStack;      \
    goto finish;                     \
  } while (0)
#define TRAP_MEM()                   \
  do {                               \
    st.status = kTrapMemBounds;      \
    goto finish;                     \
  } while (0)

  for (;;) {
    if (Count) {
      ++steps;
    }
    switch (ip->op) {
      case OP_NOP:
        ++ip;
        break;
      case OP_PUSH:
        *sp++ = ip->imm;
        ++ip;
        break;
      case OP_POP:
        --sp;
        ++ip;
        break;
      case OP_DUP:
        sp[0] = sp[-1];
        ++sp;
        ++ip;
        break;
      case OP_SWAP: {
        const int64_t t = sp[-1];
        sp[-1] = sp[-2];
        sp[-2] = t;
        ++ip;
      } break;
      case OP_ADD:
        sp[-2] += sp[-1];
        --sp;
        ++ip;
        break;
      case OP_SUB:
        sp[-2] -= sp[-1];
        --sp;
        ++ip;
        break;
      case OP_MUL:
        sp[-2] *= sp[-1];
        --sp;
        ++ip;
        break;
      case OP_DIV: {
        const int64_t b = sp[-1];
        if (b == 0) {
          TRAP_ARITH();
        }
        sp[-2] /= b;
        --sp;
        ++ip;
      } break;
      case OP_MOD: {
        const int64_t b = sp[-1];
        if (b == 0) {
          TRAP_ARITH();
        }
        sp[-2] %= b;
        --sp;
        ++ip;
      } break;
      case OP_NEG:
        sp[-1] = -sp[-1];
        ++ip;
        break;
      case OP_NOT:
        sp[-1] = ~sp[-1];
        ++ip;
        break;
      case OP_AND:
        sp[-2] &= sp[-1];
        --sp;
        ++ip;
        break;
      case OP_OR:
        sp[-2] |= sp[-1];
        --sp;
        ++ip;
        break;
      case OP_XOR:
        sp[-2] ^= sp[-1];
        --sp;
        ++ip;
        break;
      case OP_SHL:
        sp[-2] <<= (sp[-1] & 63);
        --sp;
        ++ip;
        break;
      case OP_SHR:
        sp[-2] >>= (sp[-1] & 63);
        --sp;
        ++ip;
        break;
      case OP_LT:
        sp[-2] = sp[-2] < sp[-1];
        --sp;
        ++ip;
        break;
      case OP_GT:
        sp[-2] = sp[-2] > sp[-1];
        --sp;
        ++ip;
        break;
      case OP_EQ:
        sp[-2] = sp[-2] == sp[-1];
        --sp;
        ++ip;
        break;
      case OP_LE:
        sp[-2] = sp[-2] <= sp[-1];
        --sp;
        ++ip;
        break;
      case OP_GE:
        sp[-2] = sp[-2] >= sp[-1];
        --sp;
        ++ip;
        break;
      case OP_NE:
        sp[-2] = sp[-2] != sp[-1];
        --sp;
        ++ip;
        break;
      case OP_JMP:
        ip += ip->imm;
        break;
      case OP_JZ:
        ip += (*--sp == 0) ? ip->imm : 1;
        break;
      case OP_JNZ:
        ip += (*--sp != 0) ? ip->imm : 1;
        break;
      case OP_LOAD:
        *sp++ = mem[ip->imm];
        ++ip;
        break;
      case OP_STORE:
        mem[ip->imm] = *--sp;
        ++ip;
        break;
      case OP_INC:
        ++sp[-1];
        ++ip;
        break;
      case OP_DEC:
        --sp[-1];
        ++ip;
        break;
      case OP_CALL: {
        if (cp - st.callstk >= kCallCap) {
          TRAP_CALL();
        }
        const int64_t target = ip->imm;
        *cp++ = static_cast<int64_t>(ip + 1 - st.code);
        ip += target;
      } break;
      case OP_RET: {
        if (cp == st.callstk) {
          TRAP_CALL();
        }
        ip = st.code + *--cp;
      } break;
      case OP_LOADI: {
        const int64_t idx = *--sp;
        if (static_cast<uint64_t>(idx) >= static_cast<uint64_t>(kMemCap)) {
          TRAP_MEM();
        }
        *sp = mem[idx];
        ++sp;
        ++ip;
      } break;
      case OP_STOREI: {
        const int64_t idx = *--sp;
        const int64_t v = *--sp;
        if (static_cast<uint64_t>(idx) >= static_cast<uint64_t>(kMemCap)) {
          TRAP_MEM();
        }
        mem[idx] = v;
        ++ip;
      } break;
      case OP_HALT:
        st.status = kHalted;
        goto finish;
        // Filler slots: defined to do nothing but advance the program counter.
        // Each one is a separate case label, so the jump table has 256 entries.
#define RESERVED_OP(n) \
  case n:              \
    ++ip;              \
    break;
#include "reserved.def"
#undef RESERVED_OP
    }
  }

finish:
  st.sp_off = static_cast<long>(sp - st.stack);
  st.cp_off = static_cast<long>(cp - st.callstk);
  st.ip_off = static_cast<long>(ip - st.code);
  if (Count) {
    st.steps = steps;
  }
#undef TRAP_ARITH
#undef TRAP_CALL
#undef TRAP_MEM
}

}  // namespace

void RunSwitch(VmState &st) { RunSwitchT<false>(st); }
void RunSwitchCounting(VmState &st) { RunSwitchT<true>(st); }

}  // namespace vm
