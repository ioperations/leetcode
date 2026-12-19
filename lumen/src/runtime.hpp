#ifndef LUMEN_SRC_RUNTIME_HPP_
#define LUMEN_SRC_RUNTIME_HPP_

#include <cstdint>
#include <string>

#include "arena.hpp"
#include "value.hpp"
#include "vm.hpp"

namespace lumen {

// 装箱值 helper：只做算术/分配/判型，绝不建帧、绝不回调 VM。
// 统一 5 参签名，JIT 只需按位置准备 x0-x4（用不到的传 0），代码生成器里不出现分支。
Value HAdd(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HSub(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HMul(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HDiv(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HIDiv(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HMod(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HPow(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HNeg(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HNot(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HEq(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HLt(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HLe(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HStrCat(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HTruthy(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HToString(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HNewArr(Value a, Value b, Value c, Vm* vm, uint32_t aux);   // a = 容量提示
Value HAreRead(Value a, Value b, Value c, Vm* vm, uint32_t aux);  // a = arr, b = idx
Value HAreWrite(Value a, Value b, Value c, Vm* vm, uint32_t aux);  // a = arr, b = idx, c = val
Value HAsize(Value a, Value b, Value c, Vm* vm, uint32_t aux);
Value HGetUpval(Value a, Value b, Value c, Vm* vm, uint32_t aux);  // a = 闭包, aux = 下标
Value HSetUpval(Value a, Value b, Value c, Vm* vm, uint32_t aux);  // a = 闭包, b = 新值, aux = 下标
Value HMkCell(Value a, Value b, Value c, Vm* vm, uint32_t aux);    // a = 槽现值 → 单元 handle

// 帧 helper：可重入 VM。调用前 JIT 必须已把活跃值写回帧槽（write-through 纪律）。
Value LumCall(Vm* vm, Value* frame, uint32_t nargs, uint32_t line);
Value LumClosure(Vm* vm, Value* frame, uint32_t packed, uint32_t line);  // packed = proto|nup<<16
Value LumResume(Vm* vm, Value* frame, uint32_t site, uint32_t line);
// 循环控制：解释器与 tier1 都调这里，保证三档的循环语义只有一个定义点。
// 返回 0 = 落到下一条指令；返回 1 = 跳到该指令的 bx。
// 算术/比较点的类型画像：tier2 只看这个决定要不要插内联快速路径。
void ProfileBinOps(Proto* p, uint32_t pc, Value a, Value b);
Value LumFprep(Vm* vm, Value* frame, uint32_t base, uint32_t target);
Value LumFloop(Vm* vm, Value* frame, uint32_t base, uint32_t pc);

// tier2 特化失败时的数组慢路径（也是解释器的实现）
Value ArrayRead(Vm* vm, Value arr, Value idx, uint32_t line);
Value ArrayWriteSlow(Vm* vm, Value arr, Value idx, Value val, uint32_t line, Handle* out_new_handle);

// 数字/字符串转字符串（SPEC 里的格式化规则在这里）
std::string NumToString(double d);
bool ToNumAny(Value v, double* out);
// 常量串（已驻留）
Value StrConst(Vm* vm, const char* s);

}  // namespace lumen

#endif  // LUMEN_SRC_RUNTIME_HPP_
