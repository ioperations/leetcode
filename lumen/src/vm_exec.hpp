// 解释器两个宿主共享的内部声明。
#ifndef LUMEN_SRC_VM_EXEC_HPP_
#define LUMEN_SRC_VM_EXEC_HPP_

#include <cstdint>

#include "bytecode.hpp"
#include "value.hpp"
#include "vm.hpp"

#ifndef LUM_LIKELY
#define LUM_LIKELY(x) (__builtin_expect(!!(x), 1))
#define LUM_UNLIKELY(x) (__builtin_expect(!!(x), 0))
#endif

namespace lumen {

Value VmExecuteSwitch(Vm* vm, Proto* p, Value* frame, uint32_t start_pc);
Value VmExecuteThreaded(Vm* vm, Proto* p, Value* frame, uint32_t start_pc);

// 值 → double（int32 与 double 都接受）。
bool ToNumAny(Value v, double* out);
// 循环变量槽可能被内层函数捕获 → 必须写穿到单元里。
inline void WriteLoopVar(Vm* vm, Proto* p, Value* base, uint32_t slot, Value v) {
  if (slot < p->cell_slot.size() && p->cell_slot[slot] != 0u) {
    Value cell = base[slot];
    if (IsUpv(cell)) {
      vm->arena.As<UpvObj>(AsHandle(cell))->v = v;
      return;
    }
    Value nc = HMkCell(kBad, 0, 0, vm, 0);
    if (nc != kBad) {
      base[slot] = nc;
      vm->arena.As<UpvObj>(AsHandle(nc))->v = v;
    }
    return;
  }
  base[slot] = v;
}

// 数组访存画像：记录上次看到的 elem 类别，tier2 据此决定要不要特化。
void ProfileArr(Vm* vm, Proto* p, uint32_t pc, Value arr);
// 调用点：负责 callee 的 arity 规整、tier 分派、编译触发、原生栈深度守卫。
Value VmCallFrame(Vm* vm, Value* frame, uint32_t nargs, uint32_t line);
// 回边热度：尝试编译 tier2，成功则从循环头进入（OSR-lite）。
void TrySpecialize(Vm* vm, Proto* p, uint32_t loop_pc, Value* frame, Value* out, bool* entered);

}  // namespace lumen

#endif  // LUMEN_SRC_VM_EXEC_HPP_
