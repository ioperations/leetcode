// 未启用原生 JIT 的平台上的替身：接口存在、一律报告「不可用」。
// 用 LUM_JIT_NATIVE（CMake 在 arm64 上定义）而不是直接判架构——编码器与代码生成
// 在任何平台都编译，只是不执行，这样 x86-64 CI 也能跑汇编器的单元测试。
// 于是 vm.cc 不需要为架构写分支，前端/解释器/编码器测试在 x86-64 CI 上照常跑。
#if !defined(LUM_JIT_NATIVE)

#include <string>

#include "jit.hpp"

namespace lumen {

bool JitAvailable() { return false; }
bool JitCompileBaseline(Vm*, Proto*) { return false; }
bool JitCompileSpecialize(Vm*, Proto*) { return false; }
void JitDiscard(Proto* p) {
  if (p != nullptr) {
    p->entry_base = nullptr;
    p->entry_spec = nullptr;
  }
}
const char* ExecMemMode() { return "unavailable (non-arm64)"; }
bool ExecMemProbe(std::string* err, uint64_t*) {
  *err = "本平台不执行 JIT 机器码";
  return false;
}

}  // namespace lumen

#endif
