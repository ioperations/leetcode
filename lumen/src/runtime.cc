#include <string>
#include "runtime.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "bytecode.hpp"
#include "vm_exec.hpp"

namespace lumen {
namespace {

constexpr Value kErr = kBad;  // helper 用 kBad 表示「出错了」，详细消息在 vm->error

bool AsDouble(Value v, double* out) {
  if (IsNum(v)) {
    *out = AsNum(v);
    return true;
  }
  if (IsInt(v)) {
    *out = static_cast<double>(AsInt(v));
    return true;
  }
  return false;
}

// 两个操作数都是 int 时才走整数路径；否则按 double 语义（Lua 5.4 的同款规则）。
bool BothInt(Value a, Value b, int32_t* ia, int32_t* ib) {
  if (!IsInt(a) || !IsInt(b)) return false;
  *ia = AsInt(a);
  *ib = AsInt(b);
  return true;
}

const char* ShortTypeName(Value v) { return TypeName(v); }

// 统一的二元算术入口：op 名字只用于错误消息。
Value Arith(Vm* vm, Value a, Value b, const char* op, int mode) {
  int32_t ia = 0;
  int32_t ib = 0;
  if (mode != 2 && BothInt(a, b, &ia, &ib)) {
    int32_t r = 0;
    switch (mode) {
      case 0:  // +
        if (IntAdd(ia, ib, &r)) return MkInt(r);
        return MkNum(static_cast<double>(ia) + static_cast<double>(ib));
      case 1:  // -
        if (IntSub(ia, ib, &r)) return MkInt(r);
        return MkNum(static_cast<double>(ia) - static_cast<double>(ib));
      case 3:  // *
        if (IntMul(ia, ib, &r)) return MkInt(r);
        return MkNum(static_cast<double>(ia) * static_cast<double>(ib));
      default: break;
    }
  }
  double da = 0.0;
  double db = 0.0;
  if (!AsDouble(a, &da)) {
    vm->Fail(vm->error_line, std::string("不能对 ") + ShortTypeName(a) + " 做 `" + op + "`");
    return kErr;
  }
  if (!AsDouble(b, &db)) {
    vm->Fail(vm->error_line, std::string("不能对 ") + ShortTypeName(b) + " 做 `" + op + "`");
    return kErr;
  }
  switch (mode) {
    case 0: return MkNum(da + db);
    case 1: return MkNum(da - db);
    case 3: return MkNum(da * db);
    case 2:  // / 恒为浮点
      if (db == 0.0) {
        vm->Fail(vm->error_line, "除零");
        return kErr;
      }
      return MkNum(da / db);
    case 4: {  // // 截断整除
      if (db == 0.0) {
        vm->Fail(vm->error_line, "整除除零");
        return kErr;
      }
      return NormNum(std::trunc(da / db));
    }
    case 5: {  // % 跟随被除数符号（C 语义，SPEC 里标明这是与 Lua 的有意偏差）
      if (db == 0.0) {
        vm->Fail(vm->error_line, "取模除零");
        return kErr;
      }
      return NormNum(std::fmod(da, db));
    }
    case 6: return MkNum(std::pow(da, db));
    default: break;
  }
  return kErr;
}

Value Compare(Vm* vm, Value a, Value b, int mode, uint32_t line) {
  int32_t ia = 0;
  int32_t ib = 0;
  if (BothInt(a, b, &ia, &ib)) {
    if (mode == 0) return ia < ib ? kTrue : kFalse;
    if (mode == 1) return ia <= ib ? kTrue : kFalse;
    return ia == ib ? kTrue : kFalse;
  }
  double da = 0.0;
  double db = 0.0;
  if (AsDouble(a, &da) && AsDouble(b, &db)) {
    if (mode == 0) return da < db ? kTrue : kFalse;
    if (mode == 1) return da <= db ? kTrue : kFalse;
    return da == db ? kTrue : kFalse;  // NaN != NaN 自动成立
  }
  if (IsStr(a) && IsStr(b)) {
    if (mode == 2) {
      const StrObj* x = vm->arena.As<StrObj>(AsHandle(a));
      const StrObj* y = vm->arena.As<StrObj>(AsHandle(b));
      if (x->len != y->len) return kFalse;
      return std::memcmp(vm->arena.base() + AsHandle(a) + kStrDataOff,
                         vm->arena.base() + AsHandle(b) + kStrDataOff, x->len) == 0
                 ? kTrue
                 : kFalse;
    }
    const char* pa = reinterpret_cast<const char*>(vm->arena.base() + AsHandle(a) + kStrDataOff);
    const char* pb = reinterpret_cast<const char*>(vm->arena.base() + AsHandle(b) + kStrDataOff);
    const uint32_t la = vm->arena.As<StrObj>(AsHandle(a))->len;
    const uint32_t lb = vm->arena.As<StrObj>(AsHandle(b))->len;
    const size_t n = la < lb ? la : lb;
    const int c = std::memcmp(pa, pb, n);
    if (mode == 0) return c < 0 ? kTrue : kFalse;
    if (mode == 1) return (c < 0 || (c == 0 && la <= lb)) ? kTrue : kFalse;
  }
  if (mode == 2) {
    // 不同类型直接不等；同类型的对象/布尔/nil 比身份
    if (KindOf(a) != KindOf(b)) return kFalse;
    return a == b ? kTrue : kFalse;
  }
  vm->Fail(line, std::string("不能比较 ") + TypeName(a) + " 与 " + TypeName(b));
  return kErr;
}

}  // namespace

std::string NumToString(double d) {
  if (std::isnan(d)) return "nan";
  if (std::isinf(d)) return d > 0 ? "inf" : "-inf";
  char buf[40];
  if (d == std::floor(d) && std::fabs(d) < 1e15) {
    std::snprintf(buf, sizeof buf, "%.1f", d);  // 整值浮点带 .0，和 int 区分开
    return buf;
  }
  std::snprintf(buf, sizeof buf, "%.15g", d);
  return buf;
}

// ── 装箱值 helper ────────────────────────────────────────────────────────

Value HAdd(Value a, Value b, Value, Vm* vm, uint32_t) { return Arith(vm, a, b, "+", 0); }
Value HSub(Value a, Value b, Value, Vm* vm, uint32_t) { return Arith(vm, a, b, "-", 1); }
Value HMul(Value a, Value b, Value, Vm* vm, uint32_t) { return Arith(vm, a, b, "*", 3); }
Value HDiv(Value a, Value b, Value, Vm* vm, uint32_t) { return Arith(vm, a, b, "/", 2); }
Value HIDiv(Value a, Value b, Value, Vm* vm, uint32_t) { return Arith(vm, a, b, "//", 4); }
Value HMod(Value a, Value b, Value, Vm* vm, uint32_t) { return Arith(vm, a, b, "%", 5); }
Value HPow(Value a, Value b, Value, Vm* vm, uint32_t) { return Arith(vm, a, b, "^", 6); }

Value HNeg(Value a, Value, Value, Vm* vm, uint32_t) {
  if (IsInt(a)) {
    const int32_t i = AsInt(a);
    if (i != -2147483647 - 1) return MkInt(-i);
    return MkNum(-static_cast<double>(i));
  }
  double d = 0.0;
  if (AsDouble(a, &d)) return MkNum(-d);
  vm->Fail(vm->error_line, std::string("不能对 ") + TypeName(a) + " 取负");
  return kErr;
}

Value HNot(Value a, Value, Value, Vm*, uint32_t) { return Truthy(a) ? kFalse : kTrue; }
Value HTruthy(Value a, Value, Value, Vm*, uint32_t) { return Truthy(a) ? kTrue : kFalse; }
Value HEq(Value a, Value b, Value, Vm* vm, uint32_t) { return Compare(vm, a, b, 2, 0); }
Value HLt(Value a, Value b, Value, Vm* vm, uint32_t) { return Compare(vm, a, b, 0, 0); }
Value HLe(Value a, Value b, Value, Vm* vm, uint32_t) { return Compare(vm, a, b, 1, 0); }
Value HToString(Value a, Value, Value, Vm* vm, uint32_t) { return vm->ToString(a); }

Value HStrCat(Value a, Value b, Value, Vm* vm, uint32_t) {
  if (!IsStr(a) && !IsStr(b)) {
    vm->Fail(vm->error_line, "`..` 至少一侧需要是字符串");
    return kErr;
  }
  Value sa = IsStr(a) ? a : vm->ToString(a);
  Value sb = IsStr(b) ? b : vm->ToString(b);
  if (sa == kErr || sb == kErr) return kErr;
  const StrObj* x = vm->arena.As<StrObj>(AsHandle(sa));
  const StrObj* y = vm->arena.As<StrObj>(AsHandle(sb));
  const size_t n = static_cast<size_t>(x->len) + y->len;
  Handle h = vm->arena.Alloc(kObjStr, kStrDataOff + n + 1);
  if (h == kBadHandle) {
    vm->Fail(vm->error_line, "竞技场耗尽（字符串拼接）");
    return kErr;
  }
  StrObj* o = vm->arena.As<StrObj>(h);
  o->len = static_cast<uint32_t>(n);
  char* dst = reinterpret_cast<char*>(vm->arena.base() + h + kStrDataOff);
  std::memcpy(dst, vm->arena.base() + AsHandle(sa) + kStrDataOff, x->len);
  std::memcpy(dst + x->len, vm->arena.base() + AsHandle(sb) + kStrDataOff, y->len);
  dst[n] = '\0';
  return MkHandle(kTagStr, h);
}

Value HNewArr(Value a, Value, Value, Vm* vm, uint32_t) {
  uint32_t cap = IsInt(a) ? static_cast<uint32_t>(AsInt(a)) : 4;
  if (cap == 0) cap = 4;
  const Handle h = vm->arena.MkArr(cap);
  if (h == kBadHandle) {
    vm->Fail(vm->error_line, "竞技场耗尽（建数组）");
    return kErr;
  }
  return MkHandle(kTagArr, h);
}

Value ArrayRead(Vm* vm, Value arr, Value idx, uint32_t line) {
  if (!IsArr(arr)) {
    vm->Fail(line, std::string("不能索引 ") + TypeName(arr));
    return kErr;
  }
  if (!IsInt(idx)) {
    vm->Fail(line, std::string("数组下标需要是整数，收到 ") + TypeName(idx));
    return kErr;
  }
  const int32_t i = AsInt(idx);
  ArrObj* a = vm->arena.As<ArrObj>(AsHandle(arr));
  if (i < 0 || static_cast<uint32_t>(i) >= a->len) return kNil;  // 越界读返回 nil（Lua 风格）
  return reinterpret_cast<Value*>(vm->arena.base() + a->data + kObjHdrSize)[i];
}

Value HAreRead(Value a, Value b, Value, Vm* vm, uint32_t) { return ArrayRead(vm, a, b, 0); }

Value ArrayWriteSlow(Vm* vm, Value arr, Value idx, Value val, uint32_t line, Handle* out_new) {
  if (!IsArr(arr)) {
    vm->Fail(line, std::string("不能对 ") + TypeName(arr) + " 做索引赋值");
    return kErr;
  }
  if (!IsInt(idx)) {
    vm->Fail(line, std::string("数组下标需要是整数，收到 ") + TypeName(idx));
    return kErr;
  }
  const int32_t i = AsInt(idx);
  const Handle h = AsHandle(arr);
  ArrObj* a = vm->arena.As<ArrObj>(h);
  if (i < 0) {
    vm->Fail(line, "数组下标为负");
    return kErr;
  }
  if (static_cast<uint32_t>(i) >= a->cap && !vm->arena.ArrReserve(h, static_cast<uint32_t>(i) + 1)) {
    vm->Fail(line, "竞技场耗尽（数组增长）");
    return kErr;
  }
  if (out_new != nullptr) *out_new = h;
  a = vm->arena.As<ArrObj>(h);
  Value* slots = reinterpret_cast<Value*>(vm->arena.base() + a->data + kObjHdrSize);
  if (static_cast<uint32_t>(i) >= a->len) {
    for (uint32_t j = a->len; j < static_cast<uint32_t>(i); j++) slots[j] = kNil;
    a->len = static_cast<uint32_t>(i) + 1;
    // 追加 nil 空洞会破坏元素画像
    a->elem = kElemMixed;
  }
  slots[i] = val;
  // 维护画像不变式：这是 tier2 敢于「守卫 elem 一次、之后逐元素免判型」的唯一依据
  if (a->elem == kElemEmpty) {
    a->elem = IsInt(val) ? kElemInt : (IsNum(val) ? kElemNum : kElemMixed);
  } else if (a->elem == kElemInt && !IsInt(val)) {
    a->elem = kElemMixed;
  } else if (a->elem == kElemNum && !IsNum(val)) {
    a->elem = kElemMixed;
  }
  return arr;
}

Value HAreWrite(Value a, Value b, Value c, Vm* vm, uint32_t) {
  Handle nh = 0;
  return ArrayWriteSlow(vm, a, b, c, vm->error_line, &nh);
}

Value HAsize(Value a, Value, Value, Vm* vm, uint32_t) {
  if (!IsArr(a)) {
    if (IsStr(a)) return MkInt(static_cast<int32_t>(vm->arena.As<StrObj>(AsHandle(a))->len));
    vm->Fail(vm->error_line, std::string("`#` 不适用于 ") + TypeName(a));
    return kErr;
  }
  return MkInt(static_cast<int32_t>(vm->arena.As<ArrObj>(AsHandle(a))->len));
}

Value HGetUpval(Value a, Value, Value, Vm* vm, uint32_t aux) {
  if (!IsFun(a)) {
    vm->Fail(vm->error_line, "内部错误：闭包槽不是函数");
    return kErr;
  }
  FunObj* f = vm->arena.As<FunObj>(AsHandle(a));
  if (aux >= f->nup) {
    vm->Fail(vm->error_line, "内部错误：upvalue 下标越界");
    return kErr;
  }
  const Handle* ups = reinterpret_cast<const Handle*>(vm->arena.base() + AsHandle(a) + kFunUpvalOff);
  return vm->arena.As<UpvObj>(ups[aux])->v;
}

Value HSetUpval(Value a, Value b, Value, Vm* vm, uint32_t aux) {
  if (!IsFun(a)) return kErr;
  FunObj* f = vm->arena.As<FunObj>(AsHandle(a));
  if (aux >= f->nup) return kErr;
  const Handle* ups = reinterpret_cast<const Handle*>(vm->arena.base() + AsHandle(a) + kFunUpvalOff);
  vm->arena.As<UpvObj>(ups[aux])->v = b;
  return b;
}

Value HMkCell(Value a, Value, Value, Vm* vm, uint32_t) {
  // 已经是单元 → 直接沿用（保证「先建闭包后赋值」看到同一个单元）
  if (IsUpv(a)) return a;
  const Handle h = vm->arena.MkUpv(a == kBad ? kNil : a);
  if (h == kBadHandle) {
    vm->Fail(vm->error_line, "竞技场耗尽（upvalue 单元）");
    return kErr;
  }
  return MkHandle(kTagUpv, h);
}

// ── 帧 helper ────────────────────────────────────────────────────────────

Value LumCall(Vm* vm, Value* frame, uint32_t nargs, uint32_t line) {
  return vm->CallFrame(frame, nargs, line);
}

Value LumClosure(Vm* vm, Value* frame, uint32_t packed, uint32_t first_slot) {
  const uint32_t proto_idx = packed & 0xffffu;
  const uint32_t nup = packed >> 16;
  FunObj* self = vm->arena.As<FunObj>(AsHandle(frame[0]));
  if (!IsFun(frame[0]) || self->is_c != 0u) {
    vm->Fail(vm->error_line, "内部错误：MKCLOSURE 的当前闭包无效");
    return kErr;
  }
  Proto* cp = static_cast<Proto*>(self->fn);
  if (proto_idx >= cp->protos.size()) {
    vm->Fail(vm->error_line, "内部错误：子原型下标越界");
    return kErr;
  }
  Proto* inner = cp->protos[proto_idx];
  if (nup != inner->ups.size()) {
    vm->Fail(vm->error_line, "内部错误：upvalue 数量不匹配");
    return kErr;
  }
  const Handle h = vm->arena.MkFun(inner, inner->name.c_str(), false, nup);
  if (h == kBadHandle) {
    vm->Fail(vm->error_line, "竞技场耗尽（闭包）");
    return kErr;
  }
  Handle* ups = reinterpret_cast<Handle*>(vm->arena.base() + h + kFunUpvalOff);
  for (uint32_t i = 0; i < nup; i++) {
    const Value v = frame[first_slot + i];
    if (!IsUpv(v)) {
      vm->Fail(vm->error_line, "内部错误：捕获的不是单元");
      return kErr;
    }
    ups[i] = AsHandle(v);
  }
  return MkHandle(kTagFun, h);
}

namespace {
// 从帧槽 0 的闭包取出 Proto*：帧 helper 需要它来读 cell_slot / 画像表。
Proto* FrameProto(Vm* vm, Value* frame) {
  const Value cl = frame[0];
  if (!IsFun(cl)) return nullptr;
  return static_cast<Proto*>(vm->arena.As<FunObj>(AsHandle(cl))->fn);
}
}  // namespace

void ProfileBinOps(Proto* p, uint32_t pc, Value a, Value b) {
  if (pc >= p->prof.size()) return;
  SiteProf& sp = p->prof[pc];
  sp.exec++;
  const bool ai = IsInt(a);
  const bool bi = IsInt(b);
  if (ai && bi) {
    sp.int_cnt++;
  } else if ((IsNum(a) || ai) && (IsNum(b) || bi)) {
    sp.num_cnt++;
  } else {
    sp.other_cnt++;
  }
  sp.kinds |= (1u << KindOf(a)) | (1u << KindOf(b));
}

Value LumFprep(Vm* vm, Value* frame, uint32_t base, uint32_t) {
  Proto* p = FrameProto(vm, frame);
  double iv = 0.0;
  double lv = 0.0;
  double sv = 0.0;
  if (!ToNumAny(frame[base], &iv) || !ToNumAny(frame[base + 1], &lv) || !ToNumAny(frame[base + 2], &sv)) {
    vm->Fail(vm->error_line, "`for` 的初值/上界/步长需要是数字");
    return kErr;
  }
  if (sv == 0.0) {
    vm->Fail(vm->error_line, "`for` 步长为 0");
    return kErr;
  }
  frame[base] = NormNum(iv);
  frame[base + 1] = NormNum(lv);
  frame[base + 2] = NormNum(sv);
  WriteLoopVar(vm, p, frame, base + 3, frame[base]);
  return (sv > 0.0 ? iv > lv : iv < lv) ? 1 : 0;  // 1 = 一次都不执行
}

Value LumFloop(Vm* vm, Value* frame, uint32_t base, uint32_t pc) {
  Proto* p = FrameProto(vm, frame);
  if (pc < p->prof.size()) {
    p->prof[pc].exec++;  // tier1 也喂画像：否则 tier2 第一次编译时手里没有数据
  }
  p->backedges++;
  const Value iv = frame[base];
  const Value lv = frame[base + 1];
  const Value sv = frame[base + 2];
  if (LUM_LIKELY(IsInt(iv) && IsInt(lv) && IsInt(sv))) {
    const int32_t i = AsInt(iv);
    const int32_t s = AsInt(sv);
    const int32_t l = AsInt(lv);
    int32_t nx = 0;
    if (!IntAdd(i, s, &nx)) {
      vm->Fail(vm->error_line, "`for` 计数器溢出 int32");
      return kErr;
    }
    if (s > 0 ? nx <= l : nx >= l) {
      frame[base] = MkInt(nx);
      WriteLoopVar(vm, p, frame, base + 3, MkInt(nx));
      return 1;  // 跳回循环体
    }
    return 0;
  }
  double dnv = 0.0;
  double dlv = 0.0;
  double dsv = 0.0;
  if (!ToNumAny(iv, &dnv) || !ToNumAny(lv, &dlv) || !ToNumAny(sv, &dsv)) {
    vm->Fail(vm->error_line, "`for` 状态被写坏");
    return kErr;
  }
  dnv += dsv;
  if (dsv > 0.0 ? dnv <= dlv : dnv >= dlv) {
    frame[base] = MkNum(dnv);
    WriteLoopVar(vm, p, frame, base + 3, MkNum(dnv));
    return 1;
  }
  return 0;
}

Value LumResume(Vm* vm, Value* frame, uint32_t site, uint32_t) {
  FunObj* self = vm->arena.As<FunObj>(AsHandle(frame[0]));
  Proto* p = static_cast<Proto*>(self->fn);
  if (site >= p->deopts.size()) {
    vm->Fail(p->line_defined, "内部错误：deopt 站点下标越界");
    return kErr;
  }
  const DeoptSite& ds = p->deopts[site];
  p->prof[ds.pc].deopts++;
  vm->jv.stats[kStatDeopt]++;
  if (p->prof[ds.pc].deopts > vm->opt.site_veto || p->deopts.size() > 4096) {
    // 该点反复失败：下次编译时这里不再特化
    p->prof[ds.pc].ic_state = 3;
  }
  if (p->prof[ds.pc].deopts >= vm->opt.deopt_veto / 2 || p->deopts.size() > 64) {
    // 整体风暴：标黑，之后只跑基线
    p->banned = true;
    vm->jv.stats[kStatBlacklisted]++;
  }
  return vm->Execute(p, frame, ds.pc);
}

// ── helper 表 ────────────────────────────────────────────────────────────

void InstallHelpers(Vm* vm) {
  HelperFn pure[kHelperCount] = {};
  pure[kHAdd] = HAdd;
  pure[kHSub] = HSub;
  pure[kHMul] = HMul;
  pure[kHDiv] = HDiv;
  pure[kHIDiv] = HIDiv;
  pure[kHMod] = HMod;
  pure[kHPow] = HPow;
  pure[kHNeg] = HNeg;
  pure[kHNot] = HNot;
  pure[kHEq] = HEq;
  pure[kHLt] = HLt;
  pure[kHLe] = HLe;
  pure[kHStrCat] = HStrCat;
  pure[kHTruthy] = HTruthy;
  pure[kHToString] = HToString;
  pure[kHNewArr] = HNewArr;
  pure[kHAreRead] = HAreRead;
  pure[kHAreWrite] = HAreWrite;
  pure[kHAsize] = HAsize;
  pure[kHGetUpval] = HGetUpval;
  pure[kHSetUpval] = HSetUpval;
  pure[kHMkCell] = HMkCell;

  void* tbl[kHelperCount] = {};
  for (uint32_t i = 0; i <= kHMkCell; i++) tbl[i] = reinterpret_cast<void*>(pure[i]);
  // 帧 helper：id 顺序在 vm.hpp 里定义，这里逐项点名，缺项由 Init 的 nullptr 检查兜住
  tbl[kHFprep] = reinterpret_cast<void*>(&LumFprep);
  tbl[kHFloop] = reinterpret_cast<void*>(&LumFloop);
  tbl[kHCall] = reinterpret_cast<void*>(&LumCall);
  tbl[kHClosure] = reinterpret_cast<void*>(&LumClosure);
  tbl[kHResume] = reinterpret_cast<void*>(&LumResume);
  for (uint32_t i = 0; i < kHelperCount; i++) {
    vm->jv.helpers[i] = tbl[i];  // 缺项会在这里暴露为 nullptr，Init 里统一断言
  }
}

}  // namespace lumen
