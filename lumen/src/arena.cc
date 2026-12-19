#include <string>
#include "arena.hpp"

#include <sys/mman.h>

#include <cerrno>
#include <cstdlib>
#include <cstring>

#include "value.hpp"

namespace lumen {
namespace {
constexpr size_t kAlign = 8;
constexpr Handle kHandleMax = 0xffff'fff8u;  // 32 位 payload，8 对齐

size_t RoundUp(size_t n) { return (n + kAlign - 1) & ~(kAlign - 1); }

// FNV-1a：够快、够散，且不引入依赖。
uint32_t HashBytes(const char* p, size_t n) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; i++) {
    h = (h ^ static_cast<uint8_t>(p[i])) * 16777619u;
  }
  return h | 1u;  // 保证非 0，便于把 hash==0 当「未算」
}
}  // namespace

bool Arena::Init() {
  static const size_t kTry[] = {4ull << 30, 1ull << 30, 256ull << 20, 32ull << 20, 4ull << 20};
  for (size_t sz : kTry) {
    void* p = mmap(nullptr, sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
    if (p != MAP_FAILED) {
      base_ = static_cast<uint8_t*>(p);
      reserved_ = sz;
      used_ = 0;
      return true;
    }
  }
  return false;
}

void Arena::Destroy() {
  if (base_ != nullptr) {
    munmap(base_, reserved_);
    base_ = nullptr;
    reserved_ = 0;
    used_ = 0;
  }
  interned_.clear();
}

Handle Arena::Alloc(ObjKind kind, size_t total_bytes) {
  const size_t need = RoundUp(total_bytes < sizeof(ObjHdr) ? sizeof(ObjHdr) : total_bytes);
  if (used_ + need > reserved_ || used_ + need > static_cast<size_t>(kHandleMax)) {
    return kBadHandle;  // 演示用竞技场不增长：耗尽即显式失败，绝不移动已有对象
  }
  uint8_t* p = base_ + used_;
  std::memset(p, 0, need);
  auto* hdr = reinterpret_cast<ObjHdr*>(p);
  hdr->size = static_cast<uint32_t>(need);
  hdr->kind = static_cast<uint8_t>(kind);
  alloc_count_++;
  Handle h = static_cast<Handle>(used_);
  used_ += need;
  return h;
}

Handle Arena::MkStr(const char* data, size_t n) {
  Handle h = Alloc(kObjStr, kStrDataOff + n + 1);
  if (h == kBadHandle) return h;
  StrObj* s = As<StrObj>(h);
  s->len = static_cast<uint32_t>(n);
  s->hdr.hash = HashBytes(data, n);
  char* dst = reinterpret_cast<char*>(base_ + h + kStrDataOff);
  if (n != 0) std::memcpy(dst, data, n);
  dst[n] = '\0';
  return h;
}

Handle Arena::InternBytes(const char* data, size_t n) {
  std::string key(data, n);
  auto it = interned_.find(key);
  if (it != interned_.end()) return it->second;
  Handle h = MkStr(data, n);
  if (h != kBadHandle) interned_.emplace(std::move(key), h);
  return h;
}

Handle Arena::MkArr(uint32_t cap) {
  if (cap == 0) cap = 4;
  const Handle h = Alloc(kObjArr, sizeof(ArrObj));
  if (h == kBadHandle) return h;
  const Handle blk = Alloc(kObjBlk, kObjHdrSize + static_cast<size_t>(cap) * sizeof(Value));
  if (blk == kBadHandle) return kBadHandle;
  ArrObj* a = As<ArrObj>(h);
  a->len = 0;
  a->cap = cap;
  a->elem = kElemEmpty;
  a->data = blk;
  Value* v = reinterpret_cast<Value*>(base_ + blk + kObjHdrSize);
  for (uint32_t i = 0; i < cap; i++) v[i] = kNil;
  return h;
}

// 增长 = 新元素块 + 拷贝 + 改 data 指针。旧元素块被放弃（非移动竞技价的代价）。
bool Arena::ArrReserve(Handle h, uint32_t need) {
  ArrObj* a = As<ArrObj>(h);
  if (a->cap >= need) return true;
  uint32_t cap = a->cap < 8 ? 8 : a->cap;
  while (cap < need) cap *= 2;
  const Handle blk = Alloc(kObjBlk, kObjHdrSize + static_cast<size_t>(cap) * sizeof(Value));
  if (blk == kBadHandle) return false;
  Value* dst = reinterpret_cast<Value*>(base_ + blk + kObjHdrSize);
  const Value* src = reinterpret_cast<const Value*>(base_ + a->data + kObjHdrSize);
  for (uint32_t i = 0; i < cap; i++) dst[i] = kNil;
  std::memcpy(dst, src, static_cast<size_t>(a->len) * sizeof(Value));
  a->data = blk;
  a->cap = cap;
  return true;
}

Handle Arena::MkFun(void* fn, const char* name, bool is_c, uint32_t nup) {
  const Handle h = Alloc(kObjFun, kFunUpvalOff + static_cast<size_t>(nup) * sizeof(Handle));
  if (h == kBadHandle) return h;
  FunObj* f = As<FunObj>(h);
  f->fn = fn;
  f->name = const_cast<char*>(name != nullptr ? name : "?");
  f->nup = nup;
  f->is_c = is_c ? 1u : 0u;
  Handle* ups = reinterpret_cast<Handle*>(base_ + h + kFunUpvalOff);
  for (uint32_t i = 0; i < nup; i++) ups[i] = kBadHandle;
  return h;
}

Handle Arena::MkUpv(Value v) {
  Handle h = Alloc(kObjUpv, sizeof(UpvObj));
  if (h == kBadHandle) return h;
  As<UpvObj>(h)->v = v;
  return h;
}

}  // namespace lumen
