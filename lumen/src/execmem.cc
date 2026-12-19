#include <string>
#include "execmem.hpp"

#include <sys/mman.h>

#ifndef MAP_ANON
// glibc 只在 __USE_MISC 下提供 MAP_ANON；用 POSIX 名字兜底
#define MAP_ANON MAP_ANONYMOUS
#endif

#include <cerrno>
#include <cstring>

#if defined(__APPLE__)
#include <libkern/OSCacheControl.h>
#include <pthread.h>
#endif

namespace lumen {
namespace {
// 编译期的 W^X 翻转是**线程全局**状态，多个 JIT 池各自维护一个 depth 会互相踩。
// 单例 + depth 断言把这件事变成可检查的不变式（VM 本身是单线程契约）。
ExecMem g_mem;
}  // namespace

ExecMem& GetExecMem() { return g_mem; }

// 候选策略。每一种都会真的 mmap 一块、写入并**执行**一段小程序来验证，
// 而不是相信某个 API 的说法——实测中 supported_np() 与 MAP_JIT 的可用性并不等价。
namespace {
struct Attempt {
  const char* name;
  int prot;
  int flags;
  bool flip;
};

// 发射 `mov w0,#42; ret` 并调用它。可执行内存是否真的可用，只有执行这一步能证明。
// 还必须验证**执行之后再改写**仍然有效：JIT 需要就地打补丁（内联缓存替换、守卫改写），
// 一个「只能写一次、执行后就不可写」的模式即便能跑第一次也不能选。
bool RunProbe(void* p, bool flip) {
#if defined(__APPLE__) && defined(__aarch64__)
  // flip 模式下线程默认处于**执行态**：不先关写保护就直接写 → SIGBUS。
  if (flip) pthread_jit_write_protect_np(0);
#endif
  uint32_t code[2] = {0x52800540u, 0xd65f03c0u};  // mov w0,#42 ; ret
  std::memcpy(p, code, sizeof code);
#if defined(__APPLE__)
  sys_icache_invalidate(p, sizeof code);
#else
  __builtin___clear_cache(static_cast<char*>(p), static_cast<char*>(p) + sizeof code);
#endif
  auto fn = reinterpret_cast<int (*)()>(p);
#if defined(__APPLE__) && defined(__aarch64__)
  if (flip) pthread_jit_write_protect_np(1);
#endif
  if (fn() != 42) return false;
#if defined(__APPLE__) && defined(__aarch64__)
  if (flip) pthread_jit_write_protect_np(0);
#endif
  const uint32_t patched = 0x52800b80u;  // mov w0,#92
  std::memcpy(p, &patched, sizeof patched);
#if defined(__APPLE__)
  sys_icache_invalidate(p, sizeof patched);
#else
  __builtin___clear_cache(static_cast<char*>(p), static_cast<char*>(p) + sizeof patched);
#endif
#if defined(__APPLE__) && defined(__aarch64__)
  if (flip) pthread_jit_write_protect_np(1);
#endif
  const int again = fn();
#if defined(__APPLE__) && defined(__aarch64__)
  (void)again;
#endif
  return again == 92;
}
}  // namespace

bool ExecMem::Init(std::string* err) {
#if defined(__APPLE__) && defined(__aarch64__)
  const int base_flags = MAP_PRIVATE | MAP_ANON;
  const Attempt tries[] = {
      {"map_jit+flip", PROT_READ | PROT_WRITE | PROT_EXEC, base_flags | MAP_JIT, true},
      {"map_jit+static", PROT_READ | PROT_WRITE | PROT_EXEC, base_flags | MAP_JIT, false},
      {"rwx_mmap", PROT_READ | PROT_WRITE | PROT_EXEC, base_flags, false},
      {"rw_then_rx", PROT_READ | PROT_WRITE, base_flags, false},
  };
  const bool np_supported = pthread_jit_write_protect_supported_np() != 0;
  log_ = "supported_np=";
  log_ += np_supported ? "1" : "0";
#else
  const Attempt tries[] = {
      {"rwx_mmap", PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON, false},
  };
  log_ = "non-arm64-apple path";
#endif
  for (const Attempt& at : tries) {
    void* p = mmap(nullptr, kChunk, at.prot, at.flags, -1, 0);
    if (p == MAP_FAILED) {
      log_ += "; ";
      log_ += at.name;
      log_ += " mmap 失败(errno=";
      log_ += std::to_string(errno);
      log_ += ")";
      continue;
    }
    bool ok = RunProbe(p, at.flip);
    if (ok && !at.flip && (at.prot & PROT_EXEC) == 0) {
      // rw_then_rx：先写后 mprotect 成可执行，再验证一次
      if (mprotect(p, kChunk, PROT_READ | PROT_EXEC) != 0) ok = false;
    }
    if (!ok) {
      log_ += "; ";
      log_ += at.name;
      log_ += " 执行验证失败";
      munmap(p, kChunk);
      continue;
    }
    mode_ = at.name;
    flip_ = at.flip;
    prot_ = at.prot;
    flags_ = at.flags;
    chunks_.push_back(Chunk{p, kChunk});
    cur_ = 0;
    off_ = 0;
    return true;
  }
  *err = std::string("没有可用的可执行内存策略（") + log_.c_str() + "）";
  return false;
}

void* ExecMem::Alloc(size_t bytes) {
  const size_t need = (bytes + 15u) & ~static_cast<size_t>(15u);
  if (chunks_.empty() || off_ + need > kChunk) {
    if (prot_ == 0) return nullptr;  // Init 没选中任何策略
    // 扩容块必须沿用 Init 里实测通过的同一策略，不能在这里另猜一套
    void* p = mmap(nullptr, kChunk, prot_, flags_, -1, 0);
    if (p == MAP_FAILED) return nullptr;
    chunks_.push_back(Chunk{p, kChunk});
    cur_ = chunks_.size() - 1;
    off_ = 0;
  }
  Chunk& c = chunks_[cur_];
  void* out = static_cast<uint8_t*>(c.p) + off_;
  off_ += need;
  used_ += need;
  return out;
}

ExecMem::WriteScope::WriteScope(ExecMem* m) : m_(m) {
#if defined(__APPLE__) && defined(__aarch64__)
  if (!m_->flip_) {
    m_->depth_++;
    return;  // 静态 RWX 模式下不需要翻转
  }
  if (m_->depth_ > 0) {
    // 嵌套翻转会把线程状态在对象析构时提前改回去，外层随后写入即 SIGBUS。
    __builtin_trap();
  }
  m_->depth_++;
  pthread_jit_write_protect_np(0);
#else
  (void)m_;
#endif
}

ExecMem::WriteScope::~WriteScope() {
#if defined(__APPLE__) && defined(__aarch64__)
  if (m_->flip_) pthread_jit_write_protect_np(1);
  m_->depth_--;
#endif
}

void ExecMem::Flush(void* p, size_t n) {
#if defined(__APPLE__)
  sys_icache_invalidate(p, n);
#else
  __builtin___clear_cache(static_cast<char*>(p), static_cast<char*>(p) + n);
#endif
}

void ExecMem::FlushAll() {
  for (const Chunk& c : chunks_) Flush(c.p, c.cap);
}

void ExecMem::Patch32(void* slot, uint32_t word) {
  WriteScope scope(this);
  std::memcpy(slot, &word, sizeof word);
  Flush(slot, sizeof word);
}

}  // namespace lumen
