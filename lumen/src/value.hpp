// Lumen 的值表示：64 位 NaN-boxing。
//
// 为什么是 NaN-boxing：JIT 里「一个值 = 一个 arm64 寄存器」，类型守卫退化成
// 对高 16 位的一次比较/折叠，这是三级阶梯里 tier2 能把 `i+1` 编成 5 条指令的前提。
// 代价（写进 SPEC）：整数只能是 int32 内联，超出即提升为 double——与 LuaJIT 同源。
#ifndef LUMEN_SRC_VALUE_HPP_
#define LUMEN_SRC_VALUE_HPP_

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>  // std::memcpy：libc++ 会间接带入，libstdc++ 不会

namespace lumen {

using Value = uint64_t;
using Handle = uint32_t;

// ── 装箱布局 ──────────────────────────────────────────────────────────────
//
//   位:  63        48 47            32 31                    0
//       [   hi16    ][ 必须为 0 ][      payload            ]
//
// double  : 原样 IEEE754 位形，占满 hi16 < 0xfff8 的空间
// 非数字  : hi16 = 0xfff8 + tag，payload = 32 位（int32 值 / 对象 handle）
//
// 不变式：任何被写进 Value 的 double 都不能落进 [0xfff8'0000…, 0xffff'…]。
// 也就是「负 qNaN」不能出现——所有产生 NaN 的运算（0/0、inf-inf、sqrt(-1)）
// 在 MkNum 里归一成正 qNaN kPosNaN（hi16 = 0x7ff8 < 0xfff8，合法数字）。
constexpr Value kNumBase = 0xfff8'0000'0000'0000ull;  // 装箱区起点；v < kNumBase ⟺ v 是 double
constexpr Value kHi16Mask = 0xffff'0000'0000'0000ull;
constexpr Value kPosNaN = 0x7ff8'0000'0000'0000ull;

constexpr Value kTagNilBool = kNumBase + (0ull << 48);  // payload 0=nil, 1=false, 2=true
constexpr Value kTagInt = kNumBase + (1ull << 48);
constexpr Value kTagStr = kNumBase + (2ull << 48);
constexpr Value kTagArr = kNumBase + (3ull << 48);
constexpr Value kTagFun = kNumBase + (4ull << 48);
constexpr Value kTagUpv = kNumBase + (5ull << 48);      // upvalue 单元（非移动，永久）
constexpr Value kTagBad = kNumBase + (7ull << 48);      // 未初始化槽位哨兵

constexpr Value kNil = kTagNilBool + 0;
constexpr Value kFalse = kTagNilBool + 1;
constexpr Value kTrue = kTagNilBool + 2;
constexpr Value kBad = kTagBad;

// 类型编号（顺序即画像直方图的桶序，见 vm.hpp 的 SiteProf）
enum Kind : uint8_t {
  kKindNum = 0,
  kKindInt = 1,
  kKindBool = 2,
  kKindNil = 3,
  kKindStr = 4,
  kKindArr = 5,
  kKindFun = 6,
  kKindUpv = 7,
  kKindBad = 8,
  kKindCount = 9
};

inline uint64_t Hi16(Value v) { return v >> 48; }

inline bool IsNum(Value v) { return v < kNumBase; }
inline bool IsInt(Value v) { return Hi16(v) == 0xfff9; }
inline bool IsNil(Value v) { return v == kNil; }
inline bool IsBool(Value v) { return v == kFalse || v == kTrue; }
inline bool IsStr(Value v) { return Hi16(v) == 0xfffa; }
inline bool IsArr(Value v) { return Hi16(v) == 0xfffb; }
inline bool IsFun(Value v) { return Hi16(v) == 0xfffc; }
inline bool IsUpv(Value v) { return Hi16(v) == 0xfffd; }
inline bool IsBad(Value v) { return v == kBad; }

inline Value MkNum(double d) {
  Value v;
  std::memcpy(&v, &d, sizeof v);
  // 负 NaN（含 -NaN 与所有 payload 落在装箱区的 NaN）归一，保护装箱空间。
  return v >= kNumBase ? kPosNaN : v;
}
inline double AsNum(Value v) {
  double d;
  std::memcpy(&d, &v, sizeof d);
  return d;
}
inline bool IsNaN(Value v) { return IsNum(v) && std::isnan(AsNum(v)); }

// int32 内联。payload 是 uint32 位形，读回时按 int32 解释。
inline Value MkInt(int32_t i) { return kTagInt | static_cast<uint32_t>(i); }
inline int32_t AsInt(Value v) { return static_cast<int32_t>(static_cast<uint32_t>(v)); }
inline Handle AsHandle(Value v) { return static_cast<Handle>(v); }
inline Value MkHandle(Value tag, Handle h) { return tag | static_cast<Value>(h); }

inline Kind KindOf(Value v) {
  if (IsNum(v)) return kKindNum;
  switch (Hi16(v)) {
    case 0xfff8:
      if (v == kNil) return kKindNil;
      return kKindBool;
    case 0xfff9: return kKindInt;
    case 0xfffa: return kKindStr;
    case 0xfffb: return kKindArr;
    case 0xfffc: return kKindFun;
    case 0xfffd: return kKindUpv;
    default: return kKindBad;
  }
}

inline const char* TypeName(Value v) {
  switch (KindOf(v)) {
    case kKindNum: return IsNaN(v) ? "nan" : "number";
    case kKindInt: return "int";
    case kKindBool: return "bool";
    case kKindNil: return "nil";
    case kKindStr: return "string";
    case kKindArr: return "array";
    case kKindFun: return "function";
    case kKindUpv: return "upval";
    default: return "bad";
  }
}

// 只有 nil 与 false 为假（Lua 语义：0 与 "" 为真）。
inline bool Truthy(Value v) { return v != kNil && v != kFalse; }

// 跨表示的数值相等：3 == 3.0。装箱值不能直接 ==，因为 int/num 位形不同。
inline bool NumEq(Value a, Value b) {
  if (IsInt(a)) {
    if (IsInt(b)) return AsInt(a) == AsInt(b);
    return static_cast<double>(AsInt(a)) == AsNum(b);
  }
  if (IsInt(b)) return AsNum(a) == static_cast<double>(AsInt(b));
  return AsNum(a) == AsNum(b);
}
inline bool NumLt(Value a, Value b) {
  if (IsInt(a)) {
    if (IsInt(b)) return AsInt(a) < AsInt(b);
    return static_cast<double>(AsInt(a)) < AsNum(b);
  }
  if (IsInt(b)) return AsNum(a) < static_cast<double>(AsInt(b));
  return AsNum(a) < AsNum(b);
}

// 双表示规范化：能塞进 int32 的整数值一律用 int32（Lua 5.3/5.4 风格，
// 同时让 JIT 的 int 快速路径命中率更高）。
inline Value NormNum(double d) {
  if (std::isfinite(d) && d >= -2147483648.0 && d <= 4294967295.0) {
    const double r = std::round(d);
    if (r == d) {
      if (r >= -2147483648.0 && r <= 2147483647.0) return MkInt(static_cast<int32_t>(r));
    }
  }
  return MkNum(d);
}

inline bool IntAdd(int32_t a, int32_t b, int32_t* out) {
  return !__builtin_add_overflow(a, b, out);
}
inline bool IntSub(int32_t a, int32_t b, int32_t* out) {
  return !__builtin_sub_overflow(a, b, out);
}
inline bool IntMul(int32_t a, int32_t b, int32_t* out) {
  return !__builtin_mul_overflow(a, b, out);
}

}  // namespace lumen

#endif  // LUMEN_SRC_VALUE_HPP_
