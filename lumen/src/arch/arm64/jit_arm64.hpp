// arm64 JIT 内部共用声明。
#ifndef LUMEN_SRC_ARCH_ARM64_JIT_ARM64_HPP_
#define LUMEN_SRC_ARCH_ARM64_JIT_ARM64_HPP_

#include <string>

#include "../../bytecode.hpp"
#include "../../execmem.hpp"
#include "../../vm.hpp"
#include "assembler.hpp"

namespace lumen {

ExecMem& GetExecMem();
// 发射完成 → 写入可执行内存 → icache 同步 → 返回入口。tier2=true 时记到 Proto 的 spec 槽。
void* PublishCode(arm64::Assembler& a, Proto* p, bool tier2, std::string* err);

}  // namespace lumen

#endif  // LUMEN_SRC_ARCH_ARM64_JIT_ARM64_HPP_
