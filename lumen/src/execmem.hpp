// 可执行内存：MAP_JIT / pthread_jit_write_protect_np / 指令缓存同步 的薄封装。
//
// 三条铁律（违反任何一条都是真 bug，不是风格问题）：
//  1. mmap 的 max prot **必须包含 PROT_WRITE**。MAP_JIT 翻的是动态保护，max prot 里没有 W
//     就永远写不进去——实测直接 SIGBUS。
//  2. 写完必须清指令缓存再执行。Apple Silicon 不提供 store→fetch 的自动可见性，
//     漏掉这一步得到的是随机 SIGILL 或者「跑的还是上一版代码」。
//  3. WriteScope 不可嵌套。pthread_jit_write_protect_np 是**绝对设置**且不做引用计数，
//     内层析构会把线程翻回执行态，外层还以为能写。
#ifndef LUMEN_SRC_EXECMEM_HPP_
#define LUMEN_SRC_EXECMEM_HPP_

#include <cstdint>
#include <string>
#include <vector>

namespace lumen {

class ExecMem {
 public:
  static constexpr size_t kChunk = 1u << 20;  // 1 MiB

  // 逐个策略实测：真正决定可行性的是「mmap + 写入 + 执行」能不能成，
  // 而不是 pthread_jit_write_protect_supported_np() 的说法。
  bool Init(std::string* err);
  std::string ProbeLog() const { return log_; }
  void* Alloc(size_t bytes);
  size_t used() const { return used_; }
  size_t reserved() const { return chunks_.size() * kChunk; }
  const char* mode() const { return mode_; }
  bool writable_here() const { return depth_ > 0; }

  // 写窗口。RAII，禁止嵌套。
  class WriteScope {
   public:
    explicit WriteScope(ExecMem* m);
    ~WriteScope();
    WriteScope(const WriteScope&) = delete;

   private:
    ExecMem* m_;
  };

  // 代码写完之后、第一次执行之前调用。也用于 IC 单点补丁。
  void FlushAll();
  void Flush(void* p, size_t n);
  // 原地替换一条指令（IC 补丁 / 守卫改写）。自带 icache 同步。
  void Patch32(void* slot, uint32_t word);

 private:
  struct Chunk {
    void* p;
    size_t cap;
  };
  std::vector<Chunk> chunks_;
  size_t cur_ = 0;
  size_t off_ = 0;
  size_t used_ = 0;
  int depth_ = 0;
  const char* mode_ = "uninit";
  bool flip_ = false;  // 该模式下是否用 W^X 动态翻转
  int prot_ = 0;       // 实测通过的策略，扩容时原样复用
  int flags_ = 0;
  std::string log_;
};

}  // namespace lumen

#endif  // LUMEN_SRC_EXECMEM_HPP_
