#include <string>
#include "vm.hpp"

#include <cstdio>
#include <cstring>

#include "abi.hpp"
#include "bytecode.hpp"
#include "emit.hpp"
#include "jit.hpp"
#include "lexer.hpp"
#include "parser.hpp"
#include "runtime.hpp"
#include "vm_exec.hpp"

namespace lumen {

const char* const kStatName[kStatCount] = {
    "steps",        "calls",        "compile_base", "compile_spec",  "compile_fail",
    "exec_base",    "exec_spec",    "deopts",       "guard_fails",   "ic_hits",
    "ic_miss",      "ic_degrade",   "arr_spec",     "blacklisted",   "native_calls",
};

Vm::Vm() = default;
// 必须显式释放：竞技场一次性预留 4 GiB 地址空间。googlebenchmark 每次迭代新建一个 Vm，
// 默认析构不 munmap 的话，跑上几百次就把地址空间/映射额度耗光，连累解释器路径报
// 「竞技场预留失败」——一个纯资源泄漏伪装成了功能 bug。
Vm::~Vm() {
  arena.Destroy();
}

bool ToNumAny(Value v, double* out) {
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

void Vm::Fail(uint32_t line, const std::string& msg) {
  if (has_error) return;  // 保留第一个错误：后面的都是级联
  has_error = true;
  error = msg;
  error_line = line;
}

Value Vm::ToString(Value v) {
  if (IsStr(v)) return v;  // 驻留过的字符串原样返回
  std::string s;
  switch (KindOf(v)) {
    case kKindInt: s = std::to_string(AsInt(v)); break;
    case kKindNum: s = NumToString(AsNum(v)); break;
    case kKindBool: s = (v == kTrue) ? "true" : "false"; break;
    case kKindNil: s = "nil"; break;
    case kKindArr: {
      char buf[32];
      std::snprintf(buf, sizeof buf, "array:%x", AsHandle(v));
      s = buf;
      break;
    }
    case kKindFun: {
      FunObj* f = arena.As<FunObj>(AsHandle(v));
      s = std::string("fn:") + (f->name != nullptr ? static_cast<const char*>(f->name) : "?");
      break;
    }
    case kKindUpv: s = "upval"; break;
    default: return kBad;
  }
  const Handle h = arena.MkStr(s.data(), s.size());
  if (h == kBadHandle) {
    Fail(error_line, "竞技场耗尽（tostring）");
    return kBad;
  }
  return MkHandle(kTagStr, h);
}

Handle Vm::Register(const char* name, BuiltinFn fn) {
  const Handle h = arena.MkFun(reinterpret_cast<void*>(fn), name, true, 0);
  const uint32_t id = gt.Intern(name);
  if (h == kBadHandle || id == GlobalTable::kBadId) return kBadHandle;
  gt.slots[id] = MkHandle(kTagFun, h);
  return h;
}

bool Vm::Init(std::string* err) {
  // jv 是裸 POD：不 memset 的话 stats/depth/jit_on 全是栈上的未初始化值，
  // --stats 会打印出几十亿的垃圾计数，看起来像「JIT 疯狂触发」而其实是没清零。
  std::memset(&jv, 0, sizeof jv);
  if (!arena.Init()) {
    *err = "竞技场预留失败";
    return false;
  }
  stack.resize(1u << 17, kNil);  // 128K 槽。栈**永不增长**：见 ARCHITECTURE.md
  jv.arena_base = arena.base();
  jv.globals = gt.slots.data();
  jv.stack_end = stack.data() + stack.size();
  jv.numbase = kNumBase;
  jv.inttag = kTagInt;
  jv.nanpos = kPosNaN;
  jv.nilv = kNil;
  jv.truev = kTrue;
  jv.falsev = kFalse;
  jv.badv = kBad;
  jv.jit_on = opt.jit;
  jv.depth = 0;
  InstallHelpers(this);
  for (uint32_t i = 0; i < kHelperCount; i++) {
    if (jv.helpers[i] == nullptr) {
      *err = "内部错误：helper 表第 " + std::to_string(i) + " 项未填";
      return false;
    }
  }
  VerifyAbiLayout();
  RegisterBuiltins(this);
  return true;
}

Value Vm::Execute(Proto* p, Value* frame, uint32_t start_pc) {
  if (opt.force_switch) return VmExecuteSwitch(this, p, frame, start_pc);
  return VmExecuteThreaded(this, p, frame, start_pc);
}

Proto* Vm::Compile(const std::string& src, std::string* err) {
  std::vector<Token> toks;
  if (!Lex(src, &toks, err)) return nullptr;
  AstPool pool;
  Program prog;
  if (!Parse(toks, &pool, &prog, err)) return nullptr;
  if (opt.dump_ast) {
    out += "=== AST ===\n" + DumpAst(prog.main) + "\n";
  }
  comp = std::make_unique<Compiler>(&arena, &gt);
  Proto* mainp = nullptr;
  if (!comp->Compile(prog, &mainp, err)) return nullptr;
  if (opt.dump_bc) {
    out += "=== BYTECODE ===\n" + DumpProto(*mainp);
  }
  // main 的闭包
  main_fn = arena.MkFun(mainp, "main", false, 0);
  if (main_fn == kBadHandle) {
    *err = "竞技场耗尽（main 闭包）";
    return nullptr;
  }
  return mainp;
}

bool Vm::Run(const std::string& src, std::string* err) {
  has_error = false;
  error.clear();
  error_line = 0;
  Proto* mainp = Compile(src, err);
  if (mainp == nullptr) return false;
  Value* frame = stack.data();
  frame[0] = MkHandle(kTagFun, main_fn);
  for (uint32_t s = 1; s < mainp->nfixed(); s++) frame[s] = kBad;
  const Value res = VmCallFrame(this, frame, 0, mainp->line_defined);
  if (has_error || res == kBad) {
    if (!has_error) {
      *err = "运行时错误（无详情）";
      return false;
    }
    *err = "错误（行 " + std::to_string(error_line) + "）：" + error;
    return false;
  }
  return true;
}

Value Vm::CallFrame(Value* frame, uint32_t nargs, uint32_t line) {
  return VmCallFrame(this, frame, nargs, line);
}

// ── 调用与分层分派 ───────────────────────────────────────────────────────

Value VmCallFrame(Vm* vm, Value* frame, uint32_t nargs, uint32_t line) {
  const Value cl = frame[0];
  if (!IsFun(cl)) {
    vm->Fail(line, std::string("不能调用 ") + TypeName(cl));
    return kBad;
  }
  FunObj* f = vm->arena.As<FunObj>(AsHandle(cl));
  if (f->is_c != 0u) {
    vm->jv.stats[kStatNativeCalls]++;
    return reinterpret_cast<BuiltinFn>(f->fn)(vm, frame + 1, nargs);
  }
  Proto* cp = static_cast<Proto*>(f->fn);
  cp->calls++;

  // arity 规整：少了补 nil；多了不搬动——被调方序言会把局部槽刷成 kBad，覆盖掉多余实参。
  for (uint32_t i = nargs; i < cp->nparams; i++) frame[1 + i] = kNil;
  for (uint32_t s = 1 + cp->nparams; s < cp->nfixed(); s++) frame[s] = kBad;

  if (frame + cp->frameslots() > vm->jv.stack_end) {
    vm->Fail(line, "操作数栈溢出（VM 栈不增长，见 ARCHITECTURE.md）");
    return kBad;
  }
  if (vm->jv.depth >= 3000) {
    vm->Fail(line, "调用太深");
    return kBad;
  }

  // 升 tier 的时机：调用次数决定 tier1，tier1 跑热了决定 tier2（循环热度另有 OSR 路径）。
  if (vm->jv.jit_on >= 1 && cp->tier == 0 && cp->calls >= vm->opt.tier1_calls) {
    if (JitCompileBaseline(vm, cp)) {
      cp->tier = 1;
    } else if (!vm->has_error) {
      cp->banned = cp->banned;  // 编译失败不改语义，只是下次再试
    }
  }
  if (vm->jv.jit_on >= 2 && cp->tier == 1 && !cp->banned &&
      cp->calls >= vm->opt.tier1_calls * 5u) {
    if (JitCompileSpecialize(vm, cp) && cp->entry_spec != nullptr) cp->tier = 2;
  }

  // 深度守卫必须覆盖所有分派路径：JIT→JIT 的直接调用同样吃原生栈，
  // 只在解释器路径上计数会让编译后的递归完全不受限。
  vm->jv.depth++;
  Value res = kBad;
#if defined(LUM_HAVE_JIT)
  if (cp->tier == 2 && cp->entry_spec != nullptr) {
    vm->jv.stats[kStatExecSpec]++;
    res = reinterpret_cast<EntryFn>(cp->entry_spec)(vm, frame);
  } else if (cp->tier >= 1 && cp->entry_base != nullptr && vm->jv.jit_on >= 1) {
    vm->jv.stats[kStatExecBase]++;
    res = reinterpret_cast<EntryFn>(cp->entry_base)(vm, frame);
  } else {
    res = vm->Execute(cp, frame, 0);
  }
  if (res == kBad && !vm->has_error) {
    // 编译代码出错时把状态交回解释器续跑一次，以获得准确的错误消息
    res = vm->Execute(cp, frame, 0);
  }
#else
  res = vm->Execute(cp, frame, 0);
#endif
  vm->jv.depth--;
  return res;
}

void ProfileArr(Vm* vm, Proto* p, uint32_t pc, Value arr) {
  if (pc >= p->prof.size() || !IsArr(arr)) return;
  SiteProf& sp = p->prof[pc];
  const ArrObj* a = vm->arena.As<ArrObj>(AsHandle(arr));
  const uint64_t kind = a->elem;
  if (sp.ic_state == 0u) {
    sp.ic_state = 1;
    sp.last = kind;
  } else if (sp.last != kind) {
    if (sp.ic_state < 3u) {
      sp.ic_state = 2;
      vm->jv.stats[kStatIcDegrade]++;
    }
  } else {
    sp.ic_state = 1;
  }
}

// 回边变热 → 编译 tier2 并从循环头交棒。这是「没有真 OSR」与「顶层循环永远不提速」
// 之间的折中：入口只多一个序言，帧布局两侧完全一致所以不需要搬迁状态。
void TrySpecialize(Vm* vm, Proto* p, uint32_t loop_pc, Value* frame, Value* out, bool* entered) {
  *entered = false;
  if (vm->jv.jit_on < 2 || p->banned) return;
  if (p->tier < 2) {
    if (!JitCompileSpecialize(vm, p) || p->entry_spec == nullptr) return;
    p->tier = 2;
  }
  bool hit = false;
  const Value v = JitEnterOsr(vm, p, frame, loop_pc, &hit);
  if (!hit) return;
  *entered = true;
  *out = v;
}

Value JitEnterOsr(Vm* vm, Proto* p, Value* frame, uint32_t loop_pc, bool* entered) {
  *entered = false;
#if defined(LUM_HAVE_JIT)
  for (const Proto::OsrEntry& e : p->osr) {
    if (e.pc != loop_pc) continue;
    auto entry = reinterpret_cast<Value (*)(Vm*, Value*, uint32_t)>(
        static_cast<uint8_t*>(p->entry_spec) + e.off);
    *entered = true;
    vm->jv.stats[kStatExecSpec]++;
    return entry(vm, frame, loop_pc);
  }
#else
  (void)vm;
  (void)p;
  (void)frame;
  (void)loop_pc;
#endif
  return kBad;
}

}  // namespace lumen
