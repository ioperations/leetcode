#include "execmem.hpp"

#include <sys/mman.h>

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

bool ExecMem::Init(std::string* err) {
#if defined(__APPLE__) && defined(__aarch64__)
  if (pthread_jit_write_protect_supported_np() == 0) {
    *err = "本机不支持 pthread_jit_write_protect_np";
    return false;
  }
  mode_ = "map_jit";
#elif defined(__APPLE__)
  mode_ = "rwx_mmap";
#else
  mode_ = "rwx_mmap";
#endif
  return true;
}

void* ExecMem::Alloc(size_t bytes) {
  const size_t need = (bytes + 15u) & ~static_cast<size_t>(15u);
  if (chunks_.empty() || off_ + need > kChunk) {
    void* p = nullptr;
#if defined(__APPLE__) && defined(__aarch64__)
    // max prot 含 W|X：动态保护由 pthread_jit_write_protect_np 负责翻转
    p = mmap(nullptr, kChunk, PROT_READ | PROT_WRITE | PROT_EXEC,
             MAP_PRIVATE | MAP_ANON | MAP_JIT, -1, 0);
    if (p == MAP_FAILED) {
      // iOS 之外一般不需要 entitlement；真被拒时退回普通 RWX 映射
      p = mmap(nullptr, kChunk, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON, -1, 0);
      if (p != MAP_FAILED) mode_ = "rwx_mmap_fallback";
    }
#else
    p = mmap(nullptr, kChunk, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANON, -1, 0);
#endif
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
  m_->depth_--;
  pthread_jit_write_protect_np(1);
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
