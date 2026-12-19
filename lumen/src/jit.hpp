// JIT 层对外接口。非 arm64 平台上这些函数依然存在（只是不执行），
// 这样前端 + 编码器 + --dump-asm 在 x86-64 CI 上照样能测。
#ifndef LUMEN_SRC_JIT_HPP_
#define LUMEN_SRC_JIT_HPP_

#include <cstdint>
#include <string>

#include "bytecode.hpp"
#include "value.hpp"
#include "vm.hpp"

namespace lumen {

// 编译代码的入口签名：与 AAPCS64 完全一致，所以测试可以直接从 C++ 调它。
using EntryFn = Value (*)(Vm*, Value*);

bool JitAvailable();                        // 本机是否能执行 JIT 出的机器码
bool JitCompileBaseline(Vm* vm, Proto* p);  // tier1：模板法，无假设
bool JitCompileSpecialize(Vm* vm, Proto* p);  // tier2：画像特化 + 守卫 + deopt
// OSR-lite：从循环头进入已编译代码跑完这一帧。entered=false 表示没有该循环的入口。
Value JitEnterOsr(Vm* vm, Proto* p, Value* frame, uint32_t loop_pc, bool* entered);
void JitDiscard(Proto* p);

// 可执行内存自检（阶段 0 的正式版）：真的发射并执行 `mov w0,#42; ret`。
bool ExecMemProbe(std::string* err, uint64_t* used_out);
const char* ExecMemMode();

}  // namespace lumen

#endif  // LUMEN_SRC_JIT_HPP_
