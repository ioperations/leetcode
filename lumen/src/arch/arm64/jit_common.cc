// tier1/tier2 共用的代码发布驱动器：分配、写入、绑定、icache 同步、发布入口。
// 这段代码是「平台纪律」的唯一实现点，两个 tier 不各自重写。
#if defined(LUM_JIT_NATIVE)

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../../execmem.hpp"
#include "../../jit.hpp"
#include "../../value.hpp"
#include "../../vm.hpp"
#include "assembler.hpp"

namespace lumen {

ExecMem& GetExecMem();

bool JitAvailable() {
#if defined(__aarch64__)
  return true;
#else
  return false;
#endif
}

const char* ExecMemMode() { return GetExecMem().mode(); }

bool ExecMemProbe(std::string* err, uint64_t* used_out) {
  ExecMem& m = GetExecMem();
  if (!m.Init(err)) return false;
  uint8_t* p = static_cast<uint8_t*>(m.Alloc(64));
  if (p == nullptr) {
    *err = "可执行内存分配失败";
    return false;
  }
  {
    ExecMem::WriteScope scope(&m);
    // mov w0, #42 ; ret
    const uint32_t code[2] = {0x52800540u, 0xd65f03c0u};
    std::memcpy(p, code, sizeof code);
  }
  m.Flush(p, sizeof(uint32_t) * 2);
  auto fn = reinterpret_cast<int (*)()>(p);
  const int got = fn();
  if (got != 42) {
    *err = "发射的代码返回值 " + std::to_string(got) + "（期望 42）";
    return false;
  }
  // 再验证一次「补丁式改写」：IC 单点替换 + 同步后能读到新指令
  {
    ExecMem::WriteScope scope(&m);
    const uint32_t patched = 0x52800b80u;  // mov w0, #92
    std::memcpy(p, &patched, sizeof patched);
  }
  m.Flush(p, sizeof(uint32_t));
  if (fn() != 92) {
    *err = "补丁后的指令缓存未同步";
    return false;
  }
  if (used_out != nullptr) *used_out = m.used();
  return true;
}

// 把已 Resolve 的指令字写进可执行内存，返回入口指针；同时把文本/字节留在 Proto 上供演示与交叉校验。
void* PublishCode(arm64::Assembler& a, Proto* p, bool tier2, std::string* err) {
  ExecMem& m = GetExecMem();
  if (m.used() == 0 && !m.Init(err)) return nullptr;
  void* buf = m.Alloc(a.Bytes());
  if (buf == nullptr) {
    *err = "代码区耗尽（execmem 上限 " + std::to_string(m.reserved() >> 20) + " MiB）";
    return nullptr;
  }
  {
    ExecMem::WriteScope scope(&m);
    std::memcpy(buf, a.words().data(), a.Bytes());
  }
  // 写完立刻清 icache，再让任何人执行它
  m.Flush(buf, a.Bytes());
  const std::string text = a.Text();
  const std::vector<uint32_t> words(a.words());
  if (tier2) {
    p->asm_spec = text;
    p->words_spec = words;
    p->code_bytes_spec = a.Bytes();
  } else {
    p->asm_base = text;
    p->words_base = words;
    p->code_bytes_base = a.Bytes();
  }
  return buf;
}

void JitDiscard(Proto* p) {
  if (p == nullptr) return;
  p->entry_base = nullptr;
  p->entry_spec = nullptr;
  p->tier = 0;
}

}  // namespace lumen

#endif  // LUM_JIT_NATIVE
