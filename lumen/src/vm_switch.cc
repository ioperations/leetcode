// tier0 宿主 A：switch 分派。
#include "runtime.hpp"
#include "vm_exec.hpp"

namespace lumen {

Value VmExecuteSwitch(Vm* vm, Proto* p, Value* frame, uint32_t start_pc) {
  const Instr* code = p->code.data();
  const Instr* ip = code + start_pc;
  const uint32_t nfixed = p->nfixed();
  Value* base = frame;
  Value* r = base + nfixed + p->rdelta[start_pc];
  Value result = kBad;
  Value v_scratch = 0;
  bool specialized = false;

#define L(name) L_##name:
#define PUSH(v) (*r++ = (v))
#define POP() (*(--r))
#define TOP() (r[-1])
#define FAIL_AT(line, msg) \
  do {                     \
    vm->Fail((line), (msg)); \
    goto finished;         \
  } while (0)
#define NEXT_AT() goto dispatch_common
// NEXT 自己推进 pc，所以分派点必须是**不再推进**的 dispatch_common。
// （曾经写成 goto dispatch，而 dispatch 里也有 ++ip —— 每条指令推进两次，
//   直接走出 code 数组。线索化宿主没有那个标签，所以只有这边崩。）
#define NEXT()  \
  do {          \
    ++ip;       \
    goto dispatch_common; \
  } while (0)

  goto dispatch_common;

#include "vm_core.inc"

dispatch_common:
  switch (ip->op) {
#define X(name, pops, pushes, fmt, flags) \
  case kOp_##name:                         \
    goto L_##name;
#include "opcodes.def"
#undef X
    default: goto bad_op;
  }
  goto bad_op;

bad_op:
  vm->Fail(start_pc, "内部错误：未知操作码");
  goto finished;

finished_osr:
  result = v_scratch;
  goto finished;

finished:
  (void)specialized;
  return result;

#undef L
#undef PUSH
#undef POP
#undef TOP
#undef FAIL_AT
#undef NEXT
#undef NEXT_AT
}

}  // namespace lumen
