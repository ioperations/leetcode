#include "abi.hpp"

#include "emit.hpp"

#include <cstdio>
#include <cstdlib>

namespace lumen {

static_assert(kOffHelpers == 0, "helper 表在 JitView 开头");
// ldr/str 的无符号扩展寻址是 12 位 × 8 字节 = 0..2040，越界就得换别的寻址形态。
static_assert(kOffStackEnd + 8 <= 2040, "JitView 太大：lds 立即数装不下");
static_assert(kOffStats + kStatCount * 8u <= 2040, "统计计数器超出了 ldr 立即数范围");
static_assert(kHelperCount <= 32, "helper id 位宽");

void VerifyAbiLayout() {
  // JitView 必须是 Vm 的第一个字段——JIT 里所有 ldr 都以 x_vm + 常量偏移的形式写。
  // 用运行期检查而不是 offsetof：Vm 含 unique_ptr，不是 standard-layout。
  Vm probe;
  if (&probe.jv != reinterpret_cast<JitView*>(&probe) || kOffArenaBase >= 2040u) {
    std::fprintf(stderr, "lumen: 致命 ABI 漂移，JIT 偏移不再可信\n");
    std::abort();
  }
}

}  // namespace lumen
