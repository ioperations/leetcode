// NaN-box 的边界值全表。这个文件是「值表示」的地基测试：
// 这里错了，JIT 的守卫折叠就整体失去意义（而症状往往是远处的静默错值）。
#include <gtest/gtest.h>

#include "../src/arena.hpp"
#include "../src/value.hpp"

namespace lumen {
namespace {

TEST(Value, NumIsNumber) {
  EXPECT_TRUE(IsNum(MkNum(1.5)));
  EXPECT_TRUE(IsNum(MkNum(0.0)));
  EXPECT_TRUE(IsNum(MkNum(-0.0)));
  EXPECT_TRUE(IsNum(MkNum(INFINITY)));
  EXPECT_TRUE(IsNum(MkNum(-INFINITY)));
  EXPECT_TRUE(IsNum(MkNum(1e300)));
}

TEST(Value, IntIsBoxed) {
  EXPECT_TRUE(IsInt(MkInt(0)));
  EXPECT_TRUE(IsInt(MkInt(-1)));
  EXPECT_TRUE(IsInt(MkInt(2147483647)));
  EXPECT_TRUE(IsInt(MkInt(-2147483647 - 1)));
  EXPECT_FALSE(IsNum(MkInt(0)));
}

// 装箱空间不被任何合法 double 侵占——这条是整个 JIT 守卫的前提。
TEST(Value, DoublesNeverCollideWithBoxSpace) {
  const double probes[] = {0.0,   -0.0,   1.0,    -1.0,   1e308, -1e308,
                           1e-308, INFINITY, -INFINITY, std::nan(""), -std::nan("")};
  for (double d : probes) {
    const Value v = MkNum(d);
    EXPECT_LT(v, kNumBase) << "double " << d << " 侵入了装箱区";
  }
  // 负 NaN 必须被归一，否则 hi16 落进 [0xfff8,0xffff]，会被误认成装箱值
  EXPECT_EQ(MkNum(-std::nan("")), kPosNaN);
  EXPECT_TRUE(IsNum(MkNum(std::nan(""))));
}

TEST(Value, TagRoundTrips) {
  for (int32_t i : {0, 1, -1, 42, 2147483647, -2147483647 - 1, 65536, -65536}) {
    ASSERT_TRUE(IsInt(MkInt(i)));
    ASSERT_EQ(AsInt(MkInt(i)), i);
    // int 的 bits[47:32] 必须为零：守卫折叠靠这一点把 payload 挤掉
    EXPECT_EQ((MkInt(i) & 0x0000ffff00000000ull), 0u) << "i=" << i;
  }
}

TEST(Value, GuardFoldIsExact) {
  // (v ^ kTagInt) >> 32 == 0  ⟺  v 是 int32。快速路径的守卫完全依赖这条等价式。
  const Value ints[] = {MkInt(0), MkInt(-7), MkInt(2147483647)};
  for (Value v : ints) {
    EXPECT_EQ(((v ^ kTagInt) >> 32), 0u) << std::hex << v;
  }
  const Value nonints[] = {kNil, kTrue, kFalse, MkNum(1.0), MkNum(-2.5), MkNum(1e300),
                           MkNum(std::nan("")), kBad, MkHandle(kTagStr, 0x1234)};
  for (Value v : nonints) {
    EXPECT_NE(((v ^ kTagInt) >> 32), 0u) << std::hex << v;
  }
}

TEST(Value, Truthiness) {
  EXPECT_FALSE(Truthy(kNil));
  EXPECT_FALSE(Truthy(kFalse));
  // Lua 语义：0 和空串为真
  EXPECT_TRUE(Truthy(MkInt(0)));
  EXPECT_TRUE(Truthy(MkNum(0.0)));
  EXPECT_TRUE(Truthy(kTrue));
  // falsy ⟺ (v - kNumBase) <= 1，JIT 里就是这条无符号比较
  for (Value v : {kNil, kFalse}) {
    EXPECT_LE((v - kNumBase), 1u) << std::hex << v;
  }
  for (Value v : {kTrue, MkInt(0), MkNum(3.5), kBad, MkHandle(kTagArr, 8)}) {
    EXPECT_GT((v - kNumBase), 1u) << std::hex << v;
  }
}

TEST(Value, NumericEqualityAcrossReprs) {
  EXPECT_TRUE(NumEq(MkInt(3), MkNum(3.0)));
  EXPECT_TRUE(NumEq(MkNum(3.0), MkInt(3)));
  EXPECT_FALSE(NumEq(MkNum(std::nan("")), MkNum(std::nan(""))));
}

TEST(Value, IntOverflowDetection) {
  int32_t out = 0;
  EXPECT_FALSE(IntAdd(2147483647, 1, &out));
  EXPECT_TRUE(IntAdd(2147483646, 1, &out));
  EXPECT_EQ(out, 2147483647);
  EXPECT_FALSE(IntMul(100000, 100000, &out));
  EXPECT_FALSE(IntSub(-2147483647 - 1, 1, &out));
}

TEST(Arena, HandlesAreFlatAndAligned) {
  Arena a;
  ASSERT_TRUE(a.Init());
  const Handle s = a.MkStr("hello", 5);
  ASSERT_NE(s, kBadHandle);
  const StrObj* o = a.As<StrObj>(s);
  EXPECT_EQ(o->len, 5u);
  EXPECT_STREQ(reinterpret_cast<const char*>(a.base() + s + kStrDataOff), "hello");
  // handle 必须落在 32 位里，且 8 对齐（装箱 payload 只放得下这样的值）
  EXPECT_EQ(s & 7u, 0u);
  EXPECT_LT(static_cast<uint64_t>(s), 1ull << 32);

  const Handle i1 = a.InternBytes("dup", 3);
  const Handle i2 = a.InternBytes("dup", 3);
  EXPECT_EQ(i1, i2) << "驻留失败：字符串相等退化成 handle 相等是 JIT 的关键便利";
  const Handle i3 = a.InternBytes("dup2", 4);
  EXPECT_NE(i1, i3);
}

TEST(Arena, ArrayGrowthKeepsHandle) {
  Arena a;
  ASSERT_TRUE(a.Init());
  const Handle h = a.MkArr(2);
  ArrObj* o = a.As<ArrObj>(h);
  o->len = 2;
  Value* v = reinterpret_cast<Value*>(a.base() + o->data + kObjHdrSize);
  v[0] = MkInt(1);
  v[1] = MkInt(2);
  const Handle old_data = o->data;  // 必须在扩容前取：o 指向的对象会被就地改
  ASSERT_TRUE(a.ArrReserve(h, 10));
  ArrObj* o2 = a.As<ArrObj>(h);
  EXPECT_NE(o2->data, old_data) << "元素块应当换址";
  EXPECT_GE(o2->cap, 10u);  // 按 2 的幂增长
  const Value* v2 = reinterpret_cast<const Value*>(a.base() + o2->data + kObjHdrSize);
  EXPECT_EQ(v2[0], MkInt(1));
  EXPECT_EQ(v2[1], MkInt(2));
  // 数组 handle 终身不变：这是内建函数能原地扩容的前提
  EXPECT_EQ(a.As<ArrObj>(h), o2);
}

TEST(Arena, ObjectOffsetsMatchAbi) {
  Arena a;
  ASSERT_TRUE(a.Init());
  const Handle u = a.MkUpv(MkInt(7));
  EXPECT_EQ(a.As<UpvObj>(u)->v, MkInt(7));
  static_assert(kUpvValOff == 16, "upvalue 单元的值偏移被 JIT 直接烤进 ldr");
  static_assert(kArrElemOff == 28, "元素画像偏移被 JIT 直接烤进 ldrb");
  static_assert(kFunUpvalOff == 48, "upvalue 数组偏移");
}

}  // namespace
}  // namespace lumen
