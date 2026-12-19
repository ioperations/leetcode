// 内建库。它们都是**普通全局闭包**，不设语法特权——这样 GETGLOBAL + 调用点内联缓存
// 才是真的在被演示，而不是被「特殊形式」绕过去。
#include <string>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "arena.hpp"
#include "runtime.hpp"
#include "vm.hpp"

namespace lumen {
namespace {

Value BPrint(Vm* vm, const Value* args, uint32_t nargs) {
  for (uint32_t i = 0; i < nargs; i++) {
    if (i != 0u) vm->out.push_back(' ');
    const Value s = vm->ToString(args[i]);
    if (s == kBad) return kBad;
    const StrObj* o = vm->arena.As<StrObj>(AsHandle(s));
    vm->out.append(reinterpret_cast<const char*>(vm->arena.base() + AsHandle(s) + kStrDataOff),
                   o->len);
  }
  vm->out.push_back('\n');
  return kNil;
}

Value BType(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs < 1) return StrConst(vm, "nil");
  return StrConst(vm, TypeName(args[0]));
}

Value BToString(Vm* vm, const Value* args, uint32_t nargs) {
  return nargs >= 1 ? vm->ToString(args[0]) : kNil;
}

Value BToNum(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs < 1) return kNil;
  const Value v = args[0];
  if (IsNum(v) || IsInt(v)) return v;
  if (IsBool(v)) return MkInt(v == kTrue ? 1 : 0);
  if (!IsStr(v)) return kNil;
  const StrObj* o = vm->arena.As<StrObj>(AsHandle(v));
  const char* p = reinterpret_cast<const char*>(vm->arena.base() + AsHandle(v) + kStrDataOff);
  std::string s(p, o->len);
  char* end = nullptr;
  const long long i = std::strtoll(s.c_str(), &end, 10);
  if (end != nullptr && *end == '\0' && s.find_first_of(".eExX") == std::string::npos) {
    if (i >= -2147483648ll && i <= 2147483647ll) return MkInt(static_cast<int32_t>(i));
    return MkNum(static_cast<double>(i));
  }
  const double d = std::strtod(s.c_str(), &end);
  if (end == nullptr || *end != '\0' || end == s.c_str()) return kNil;
  return MkNum(d);
}

Value BLen(Vm* vm, const Value* args, uint32_t nargs) {
  return nargs >= 1 ? HAsize(args[0], 0, 0, vm, 0) : kBad;
}

// 数组 handle 终身不变，所以这里可以放心扩容——内建函数拿不到调用方的槽，
// 只能靠「原地改对象」来产生副作用。
Value BPush(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs < 1 || !IsArr(args[0])) {
    vm->Fail(vm->error_line, "push 需要一个数组作为第一个参数");
    return kBad;
  }
  Handle h = AsHandle(args[0]);
  ArrObj* a = vm->arena.As<ArrObj>(h);
  for (uint32_t i = 1; i < nargs; i++) {
    if (!vm->arena.ArrReserve(h, a->len + 1)) {
      vm->Fail(vm->error_line, "竞技场耗尽（push）");
      return kBad;
    }
    a = vm->arena.As<ArrObj>(h);
    Value* slots = reinterpret_cast<Value*>(vm->arena.base() + a->data + kObjHdrSize);
    const Value v = args[i];
    slots[a->len++] = v;
    if (a->elem == kElemEmpty) {
      a->elem = IsInt(v) ? kElemInt : (IsNum(v) ? kElemNum : kElemMixed);
    } else if (a->elem == kElemInt && !IsInt(v)) {
      a->elem = kElemMixed;
    } else if (a->elem == kElemNum && !IsNum(v)) {
      a->elem = kElemMixed;
    }
  }
  return args[0];
}

Value BPop(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs < 1 || !IsArr(args[0])) return kNil;
  ArrObj* a = vm->arena.As<ArrObj>(AsHandle(args[0]));
  if (a->len == 0u) return kNil;
  const Value* slots = reinterpret_cast<const Value*>(vm->arena.base() + a->data + kObjHdrSize);
  a->elem = kElemMixed;  // 长度变化后画像不再可靠
  return slots[--a->len];
}

Value BGet(Vm* vm, const Value* args, uint32_t nargs) {
  return nargs >= 2 ? ArrayRead(vm, args[0], args[1], vm->error_line) : kNil;
}

Value BSet(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs < 3) return kBad;
  Handle nh = 0;
  return ArrayWriteSlow(vm, args[0], args[1], args[2], vm->error_line, &nh);
}

Value NumUnary(Vm* vm, const Value* args, uint32_t nargs, int mode) {
  double d = 0.0;
  if (nargs < 1 || !ToNumAny(args[0], &d)) {
    vm->Fail(vm->error_line, "数学函数需要数字参数");
    return kBad;
  }
  switch (mode) {
    case 0: return NormNum(std::floor(d));
    case 1: return NormNum(std::ceil(d));
    case 2: return NormNum(std::fabs(d));
    case 3: return MkNum(std::sqrt(d));  // sqrt(-1) → NaN，正是 NaN 归一规则的用武之地
    case 4: return MkNum(std::log(d));
    default: return kBad;
  }
}

Value BFloor(Vm* vm, const Value* a, uint32_t n) { return NumUnary(vm, a, n, 0); }
Value BCeil(Vm* vm, const Value* a, uint32_t n) { return NumUnary(vm, a, n, 1); }
Value BAbs(Vm* vm, const Value* a, uint32_t n) { return NumUnary(vm, a, n, 2); }
Value BSqrt(Vm* vm, const Value* a, uint32_t n) { return NumUnary(vm, a, n, 3); }
Value BLn(Vm* vm, const Value* a, uint32_t n) { return NumUnary(vm, a, n, 4); }

Value BMin(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs == 0) return kNil;
  Value best = args[0];
  for (uint32_t i = 1; i < nargs; i++) {
    const Value c = HLt(args[i], best, 0, vm, 0);
    if (c == kBad) return kBad;
    if (c == kTrue) best = args[i];
  }
  return best;
}

Value BMax(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs == 0) return kNil;
  Value best = args[0];
  for (uint32_t i = 1; i < nargs; i++) {
    const Value c = HLt(best, args[i], 0, vm, 0);
    if (c == kBad) return kBad;
    if (c == kTrue) best = args[i];
  }
  return best;
}

Value BError(Vm* vm, const Value* args, uint32_t nargs) {
  std::string msg = "error()";
  if (nargs >= 1) {
    const Value s = vm->ToString(args[0]);
    if (s != kBad) {
      const StrObj* o = vm->arena.As<StrObj>(AsHandle(s));
      msg = std::string(reinterpret_cast<const char*>(
                            vm->arena.base() + AsHandle(s) + kStrDataOff), o->len);
    }
  }
  vm->Fail(vm->error_line, msg);
  return kBad;
}

Value BAssert(Vm* vm, const Value* args, uint32_t nargs) {
  if (nargs >= 1 && Truthy(args[0])) return args[0];
  return BError(vm, args + 1, nargs > 0 ? nargs - 1 : 0);
}

}  // namespace

// 返回**装箱后的值**，不是裸 handle：让「忘记 MkHandle」这类错误在类型上就不可表示。
// （曾经返回 Handle，于是 type(v) 把 handle 当成 double 位形打成了 9.99e-321。）
Value StrConst(Vm* vm, const char* s) {
  const size_t n = std::strlen(s);
  const Handle h = vm->arena.InternBytes(s, n);
  if (h == kBadHandle) return kBad;
  return MkHandle(kTagStr, h);
}

void RegisterBuiltins(Vm* vm) {
  vm->Register("print", BPrint);
  vm->Register("type", BType);
  vm->Register("tostring", BToString);
  vm->Register("tonum", BToNum);
  vm->Register("len", BLen);
  vm->Register("push", BPush);
  vm->Register("pop", BPop);
  vm->Register("get", BGet);
  vm->Register("set", BSet);
  vm->Register("floor", BFloor);
  vm->Register("ceil", BCeil);
  vm->Register("abs", BAbs);
  vm->Register("sqrt", BSqrt);
  vm->Register("ln", BLn);
  vm->Register("min", BMin);
  vm->Register("max", BMax);
  vm->Register("error", BError);
  vm->Register("assert", BAssert);
}

}  // namespace lumen
