// tier0 宿主 B：直接线索化分派（computed goto）。
//
// handler 主体和 vm_switch.cc 完全同源（同一个 vm_core.inc），唯一差别是取指方式：
// 这里用「每条指令末尾 goto *lbls[op]」把分派交给间接跳转预测器，省掉 switch 的
// 跳转表基址加法与边界检查。这个文件是独立的测速载体，行为与 switch 版必须一致。
#include "runtime.hpp"
#include "vm_exec.hpp"

namespace lumen {

Value VmExecuteThreaded(Vm* vm, Proto* p, Value* frame, uint32_t start_pc) {
#define L(name) &&L_##name,
  static const void* const kLbls[] = {
#define X(name, pops, pushes, fmt, flags) L(name)
#include "opcodes.def"
#undef X
  };
#undef L

  const Instr* code = p->code.data();
  const Instr* ip = code + start_pc;
  const uint32_t nfixed = p->nfixed();
  Value* base = frame;
  Value* r = base + nfixed + p->rdelta[start_pc];
  Value result = kBad;
  Value v_scratch = 0;
  bool specialized = false;

#undef L
#define L(name) L_##name:
#define PUSH(v) (*r++ = (v))
#define POP() (*(--r))
#define TOP() (r[-1])
#define FAIL_AT(line, msg)          \
  do {                              \
    vm->Fail((line), (msg));        \
    goto finished;                  \
  } while (0)
#define NEXT_AT() goto *kLbls[ip->op]
#define NEXT()                 \
  do {                         \
    ++ip;                      \
    goto *kLbls[ip->op];       \
  } while (0)

  goto *kLbls[ip->op];

#include "vm_core.inc"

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
