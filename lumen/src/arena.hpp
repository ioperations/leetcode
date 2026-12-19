// 非移动竞技场：对象永远待在原地，这是 tier2 敢于把指针/偏移烤进机器码的前提。
//
// handle = 对象相对竞技场基址的 32 位偏移（8 对齐 → 可寻址 4 GiB）。
// 之所以用 handle 而不是裸指针：NaN-box 只有 32 位 payload 可用（见 value.hpp），
// 顺带换来「解引用 = and + add 两条指令」和「指针永远有效」这两件好事。
#ifndef LUMEN_SRC_ARENA_HPP_
#define LUMEN_SRC_ARENA_HPP_

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>

#include "value.hpp"

namespace lumen {

// 对象头固定 16 字节，所有分配 8 字节对齐。
struct ObjHdr {
  uint32_t size;    // 本对象总长（含头）
  uint8_t kind;     // ObjKind
  uint8_t marked;   // 留给未来 GC；当前恒 0
  uint16_t aux;     // 调试用（原型编号等）
  uint32_t hash;    // 字符串缓存哈希
  uint32_t pad;
};

enum ObjKind : uint8_t {
  kObjStr = 1,
  kObjArr = 2,
  kObjFun = 3,
  kObjUpv = 4,
  kObjBlk = 5   // 裸数据块（数组元素区）
};

// 数组元素画像不变式（tier2 的 elem 守卫依赖它）：
//   kElemInt   → [0,len) 每个槽都是 int 装箱值（可用 32 位 load 直取 payload）
//   kElemNum   → 每个槽都是 double（可直接 ldr d，连标签都不用看）
//   kElemMixed → 无保证，只能逐元素判型或走 helper
//   kElemEmpty → 从未写入（读出来是 nil）
// 写入非该类别的值时降级为 kElemMixed（降级是单向的，除非显式 reset）。
enum ElemKind : uint8_t { kElemEmpty = 0, kElemInt = 1, kElemNum = 2, kElemMixed = 3 };

struct StrObj {
  ObjHdr hdr;        //  0..15
  uint32_t len;      // 16
  uint32_t reserved; // 20
  // 字符串数据从偏移 24 开始，尾部补 '\0'
};

// 元素**不内联**在对象里，而是另开一块并由 data handle 指过去。
// 理由不是性能而是正确性：增长时如果换对象，任何持有旧 handle 的变量/闭包/帧槽
// 全部失效，而内建函数（如 push）根本没有办法把新 handle 写回调用方的槽。
// 换成内部指针后，数组 handle 终身不变，增长只是改一个字段。
struct ArrObj {
  ObjHdr hdr;        //  0..15
  uint32_t len;      // 16
  uint32_t cap;      // 20
  Handle data;       // 24  元素块 handle（Value[cap]，8 对齐）
  uint8_t elem;      // 28  ElemKind
  uint8_t frozen;    // 29  保留
  uint16_t pad;      // 30
  uint32_t pad2;     // 32
  uint32_t pad3;     // 36
};

struct FunObj {
  ObjHdr hdr;         //  0..15
  void* fn;           // 16  Proto* 或内建 C 函数指针
  void* name;         // 24  const char*
  uint32_t nup;       // 32
  uint32_t is_c;      // 36  1 = 内建 C 函数
  uint32_t reserved0; // 40
  uint32_t reserved1; // 44
  // upvalue handle[] 从偏移 48 开始
};

struct UpvObj {
  ObjHdr hdr;  // 16
  Value v;     // 24
};

// 这些偏移是被 JIT 直接烤进 ldr/str 立即数的，改一个字段就得改代码生成——所以钉死。
constexpr uint32_t kStrDataOff = 24;
// 数组字段的偏移（JIT 用）
constexpr uint32_t kArrLenOff = 16;
constexpr uint32_t kArrCapOff = 20;
constexpr uint32_t kArrDataFldOff = 24;
constexpr uint32_t kArrElemOff = 28;
constexpr uint32_t kFunUpvalOff = 48;
constexpr uint32_t kUpvValOff = 16;
constexpr uint32_t kObjHdrSize = 16;
constexpr Handle kBadHandle = 0xffff'ffffu;  // 分配失败的显式哨兵

static_assert(sizeof(ObjHdr) == kObjHdrSize, "object header must be 16 bytes");
static_assert(sizeof(StrObj) == kStrDataOff, "StrObj size == data offset");
static_assert(offsetof(StrObj, len) == 16, "StrObj::len");
static_assert(offsetof(StrObj, hdr) + sizeof(ObjHdr) == 16, "StrObj hdr size");
static_assert(sizeof(ArrObj) == 40, "ArrObj size");
static_assert(offsetof(ArrObj, len) == kArrLenOff, "ArrObj::len");
static_assert(offsetof(ArrObj, cap) == kArrCapOff, "ArrObj::cap");
static_assert(offsetof(ArrObj, data) == kArrDataFldOff, "ArrObj::data");
static_assert(offsetof(ArrObj, elem) == kArrElemOff, "ArrObj::elem");
static_assert(sizeof(FunObj) == kFunUpvalOff, "FunObj size == upval array offset");
static_assert(offsetof(FunObj, fn) == 16, "FunObj::fn");
static_assert(offsetof(FunObj, name) == 24, "FunObj::name");
static_assert(offsetof(FunObj, nup) == 32, "FunObj::nup");
static_assert(offsetof(FunObj, is_c) == 36, "FunObj::is_c");
static_assert(sizeof(UpvObj) == 24, "UpvObj size");
static_assert(offsetof(UpvObj, v) == kUpvValOff, "UpvObj::v");

class Arena {
 public:
  // 先按 4 GiB 预留；系统不答应就逐级退让（handle 仍为 32 位，只是可用上限变小）。
  bool Init();
  void Destroy();

  // total_bytes 是**对象总长（含 16 字节头）**。
// 故意不接受「载荷长度」：头/体分开传是这类越界写的温床——结构体自己的固定字段
// 一旦漏算，就会安静地写进下一个对象的领地。这里只有一种传法，且 sizeof 可断言。
  Handle Alloc(ObjKind kind, size_t total_bytes);
  void* Ptr(Handle h) const { return base_ + h; }
  template <class T>
  T* As(Handle h) const {
    return reinterpret_cast<T*>(base_ + h);
  }
  // 从任意 arena 内指针反推 handle（只在分配后立刻用）
  Handle ToHandle(const void* p) const {
    return static_cast<Handle>(static_cast<const uint8_t*>(p) - base_);
  }

  Handle MkStr(const char* data, size_t n);
  Handle MkStr(const std::string& s) { return MkStr(s.data(), s.size()); }
  // 驻留：同内容同一 handle → JIT 里字符串相等退化成 handle 相等
  Handle InternBytes(const char* data, size_t n);

  Handle MkArr(uint32_t cap);
  // 扩容：另开元素块、拷贝、把 ArrObj::data 改过去。**数组 handle 不变**。
  bool ArrReserve(Handle h, uint32_t need);
  Handle MkFun(void* fn, const char* name, bool is_c, uint32_t nup);
  Handle MkUpv(Value v);

  size_t used() const { return used_; }
  size_t reserved() const { return reserved_; }
  uint8_t* base() const { return base_; }
  bool ok() const { return base_ != nullptr; }
  uint64_t alloc_count() const { return alloc_count_; }

 private:
  Handle InternRaw(Handle h);

  uint8_t* base_ = nullptr;
  size_t reserved_ = 0;
  size_t used_ = 0;
  uint64_t alloc_count_ = 0;
  std::unordered_map<std::string, Handle> interned_;
};

}  // namespace lumen

#endif  // LUMEN_SRC_ARENA_HPP_
