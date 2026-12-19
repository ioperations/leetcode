#include <string>
#include "emit.hpp"

#include <algorithm>
#include <cstdio>

namespace lumen {
namespace {
std::string At(uint32_t line, const std::string& msg) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "行 %u: ", line);
  return std::string(buf) + msg;
}
}  // namespace

Proto* Compiler::NewProto(SymFunc* parent, const std::string& name) {
  auto p = std::make_unique<Proto>();
  p->id = static_cast<uint32_t>(m_protos.size());
  p->name = name;
  Proto* raw = p.get();
  m_protos.push_back(std::move(p));

  auto f = std::make_unique<SymFunc>();
  f->p = raw;
  f->parent = parent;
  SymFunc* fr = f.get();
  m_funcs.push_back(std::move(f));
  m_sym.emplace(raw, fr);
  if (parent != nullptr) parent->p->protos.push_back(raw);
  return raw;
}

void Compiler::PushScope(SymFunc* f) {
  f->marks.emplace_back(f->locals.size(), f->next_slot);
}

void Compiler::PopScope(SymFunc* f) {
  if (f->marks.empty()) return;
  const auto [n, slot] = f->marks.back();
  f->marks.pop_back();
  f->locals.resize(n);
  f->next_slot = slot;  // 块退出后槽位复用；res_slot 存的是帧槽而非 locals 下标，故安全
}

uint32_t Compiler::Declare(SymFunc* f, const std::string& name, const Stmt* decl) {
  const uint32_t slot = f->next_slot++;
  f->locals.push_back(SymLocal{name, slot, false, decl});
  if (slot >= f->p->slot_names.size()) f->p->slot_names.resize(slot + 1, std::string("?"));
  f->p->slot_names[slot] = name;
  if (f->next_slot > f->slot_high_water) f->slot_high_water = f->next_slot;
  return slot;
}

Compiler::SymLocal* Compiler::FindLocal(SymFunc* f, const std::string& name, SymFunc** owner,
                                       uint32_t* idx) {
  for (size_t i = f->locals.size(); i > 0; i--) {
    if (f->locals[i - 1].name == name) {
      *owner = f;
      *idx = static_cast<uint32_t>(i - 1);
      return &f->locals[i - 1];
    }
  }
  return nullptr;
}

uint32_t Compiler::PushUp(Proto* p, uint8_t from_local, uint8_t index) {
  for (size_t i = 0; i < p->ups.size(); i++) {
    if (p->ups[i].from_local == from_local && p->ups[i].index == index) {
      return static_cast<uint32_t>(i);
    }
  }
  p->ups.push_back(UpDesc{from_local, index});
  return static_cast<uint32_t>(p->ups.size() - 1);
}

// 为 cur 添加指向 (owner, local_idx) 的 upvalue，返回下标。跨两层以上时先让中间层持有它。
uint32_t Compiler::AddUp(SymFunc* cur, SymFunc* owner, uint32_t local_idx) {
  SymLocal& l = owner->locals[local_idx];
  l.captured = true;
  if (std::find(owner->captured_slots.begin(), owner->captured_slots.end(), l.slot) ==
      owner->captured_slots.end()) {
    owner->captured_slots.push_back(l.slot);
  }
  if (l.decl != nullptr) const_cast<Stmt*>(l.decl)->captured = true;
  if (cur->parent == owner) {
    return PushUp(cur->p, 1, static_cast<uint8_t>(l.slot));
  }
  const uint32_t mid = AddUp(cur->parent, owner, local_idx);
  return PushUp(cur->p, 0, static_cast<uint8_t>(mid));
}

bool Compiler::ResolveName(Expr* e, SymFunc* f) {
  SymFunc* owner = nullptr;
  uint32_t idx = 0;
  if (SymLocal* l = FindLocal(f, e->text, &owner, &idx)) {
    if (owner == f) {
      e->res = kResLocal;
      e->res_slot = l->slot;
      return true;
    }
    e->res = kResUpval;
    e->res_slot = AddUp(f, owner, idx);
    return true;
  }
  for (SymFunc* g = f->parent; g != nullptr; g = g->parent) {
    SymFunc* o2 = nullptr;
    uint32_t i2 = 0;
    if (FindLocal(g, e->text, &o2, &i2) == nullptr) continue;
    e->res = kResUpval;
    e->res_slot = AddUp(f, o2, i2);
    return true;
  }
  const uint32_t id = m_globals->Intern(e->text);
  if (id == GlobalTable::kBadId) {
    m_err = At(e->line, "全局名数量超出容量");
    return false;
  }
  e->res = kResGlobal;
  e->res_slot = id;
  return true;
}

// 登记子函数的槽基线：槽 0 是闭包本身，槽 1..n 是参数。
Compiler::SymFunc* Compiler::BeginFuncBody(SymFunc* parent, const std::string& name,
                                           const std::vector<std::string>& params,
                                           const Block* body, uint32_t line, uint32_t* out_idx) {
  Proto* cp = NewProto(parent, name);
  SymFunc* cf = m_sym[cp];
  cf->p->nparams = static_cast<uint32_t>(params.size());
  cf->p->line_defined = line;
  cf->block = body;
  // 槽 0 是闭包本身，它**不是分配出来的**：直接登记，不推进 next_slot。
  // （曾经用 Declare() 登记它，导致参数从槽 1 起错位到槽 2，调用方放在 frame[1]
  //   的实参永远读不到——报「读取未赋值的局部变量」。)
  cf->next_slot = 1;
  cf->locals.push_back(SymLocal{"(closure)", 0, false, nullptr});
  if (cf->next_slot > cf->slot_high_water) cf->slot_high_water = cf->next_slot;
  for (const std::string& pn : params) Declare(cf, pn, nullptr);
  if (out_idx != nullptr) *out_idx = static_cast<uint32_t>(parent->p->protos.size() - 1);
  return cf;
}

bool Compiler::ResolveExpr(Expr* e, SymFunc* f) {
  if (e == nullptr) return true;
  switch (e->kind) {
    case EKind::Ident: return ResolveName(e, f);
    case EKind::Fun: {
      uint32_t idx = 0;
      SymFunc* cf = BeginFuncBody(f, e->text.empty() ? ("fn@" + std::to_string(e->line)) : e->text,
                                 e->params, e->body, e->line, &idx);
      e->proto_idx = idx;
      PushScope(cf);
      const bool ok = ResolveBlock(e->body, cf);
      PopScope(cf);
      FinishFunc(cf);
      return ok;
    }
    case EKind::Unary:
    case EKind::Binary:
    case EKind::Logic:
    case EKind::Call:
    case EKind::Index:
    case EKind::ArrayLit:
      for (Expr* k : e->args) {
        if (!ResolveExpr(k, f)) return false;
      }
      return true;
    default: return true;
  }
}

bool Compiler::ResolveStmt(Stmt* s, SymFunc* f) {
  m_line = s->line;
  switch (s->kind) {
    case StmtKind::Let: {
      if (!ResolveExpr(s->e, f)) return false;
      s->slot = Declare(f, s->name, s);
      return true;
    }
    case StmtKind::FnDecl: {
      uint32_t idx = 0;
      SymFunc* cf = BeginFuncBody(f, s->name, s->params, s->b, s->line, &idx);
      s->proto_idx = idx;
      PushScope(cf);
      const bool ok = ResolveBlock(s->b, cf);
      PopScope(cf);
      FinishFunc(cf);
      if (!ok) return false;
      if (f->p->id == 0) {
        // 顶层函数声明绑定到全局；否则是当前帧的一个普通局部
        const uint32_t id = m_globals->Intern(s->name);
        if (id == GlobalTable::kBadId) {
          m_err = At(s->line, "全局名数量超出容量");
          return false;
        }
        s->bind_global = true;
        s->slot = id;
      } else {
        s->slot = Declare(f, s->name, s);
      }
      return true;
    }
    case StmtKind::Assign: {
      if (!ResolveExpr(s->e, f)) return false;
      return ResolveExpr(s->e2, f);
    }
    case StmtKind::ExprStmt: return ResolveExpr(s->e, f);
    case StmtKind::If: {
      for (const IfArm& a : s->arms) {
        if (!ResolveExpr(a.cond, f)) return false;
        PushScope(f);
        const bool ok = ResolveBlock(a.body, f);
        PopScope(f);
        if (!ok) return false;
      }
      if (s->b2 != nullptr) {
        PushScope(f);
        const bool ok = ResolveBlock(s->b2, f);
        PopScope(f);
        if (!ok) return false;
      }
      return true;
    }
    case StmtKind::While: {
      if (!ResolveExpr(s->e, f)) return false;
      PushScope(f);
      const bool ok = ResolveBlock(s->b, f);
      PopScope(f);
      return ok;
    }
    case StmtKind::ForNum: {
      if (!ResolveExpr(s->e, f)) return false;
      if (!ResolveExpr(s->e2, f)) return false;
      if (!ResolveExpr(s->e3, f)) return false;
      // 4 个连续隐藏槽：idx / limit / step / 可见循环变量
      const uint32_t base = f->next_slot;
      f->next_slot += 4;
      if (f->next_slot > f->slot_high_water) f->slot_high_water = f->next_slot;
      f->locals.push_back(SymLocal{s->name, base + 3, false, s});
      s->slot = base;
      PushScope(f);
      const bool ok = ResolveBlock(s->b, f);
      PopScope(f);
      return ok;
    }
    case StmtKind::Return: return ResolveExpr(s->e, f);
    case StmtKind::Break:
    case StmtKind::Continue: return true;
    case StmtKind::BlockStmt: {
      PushScope(f);
      const bool ok = ResolveBlock(s->b, f);
      PopScope(f);
      return ok;
    }
  }
  return true;
}

bool Compiler::ResolveBlock(Block* b, SymFunc* f) {
  if (b == nullptr) return true;
  for (Stmt* s : b->stmts) {
    if (!ResolveStmt(s, f)) return false;
  }
  return true;
}

void Compiler::FinishFunc(SymFunc* f) {
  Proto* p = f->p;
  p->nlocals = f->slot_high_water - 1 - p->nparams;
  const uint32_t nfixed = p->nfixed();
  p->cell_slot.assign(nfixed, 0);
  if (p->slot_names.size() < nfixed) p->slot_names.resize(nfixed, std::string("?"));
  for (uint32_t slot : f->captured_slots) {
    if (slot < nfixed) p->cell_slot[slot] = 1;  // 槽里永远住一个 upvalue 单元
  }
}

// ── pass 2：发射 ──────────────────────────────────────────────────────────

void Compiler::EmitPure(uint32_t line, Op op, int a, int bx, SymFunc* f) {
  Proto* p = f->p;
  const Instr ins = MkInst(op, a, bx);
  p->code.push_back(ins);
  p->line.push_back(line);
  // rdelta[i] = 执行指令 i **之前**的栈深度：跳转落点与函数入口都用它恢复 R。
  p->rdelta.push_back(f->depth);
  f->depth = static_cast<uint32_t>(static_cast<int32_t>(f->depth) + StackDelta(ins, *p));
  if (f->depth > p->maxstack) p->maxstack = f->depth;
}

void Compiler::Emit(const Expr* e, Op op, int a, int bx, SymFunc* f) {
  EmitPure(e != nullptr ? e->line : m_line, op, a, bx, f);
}

int Compiler::AddConst(Proto* p, Value v) {
  for (size_t i = 0; i < p->k.size(); i++) {
    if (p->k[i] == v) return static_cast<int>(i);
  }
  p->k.push_back(v);
  return static_cast<int>(p->k.size() - 1);
}

bool Compiler::EmitExpr(const Expr* e, SymFunc* f) {
  if (e == nullptr) {
    EmitPure(m_line, kOp_NIL, 0, 0, f);
    return true;
  }
  switch (e->kind) {
    case EKind::Int: {
      if (e->big_int) {
        Emit(e, kOp_KNUM, 0, AddConst(f->p, MkNum(static_cast<double>(e->ival))), f);
      } else {
        Emit(e, kOp_KINT, 0, AddConst(f->p, MkInt(static_cast<int32_t>(e->ival))), f);
      }
      return true;
    }
    case EKind::Num: return Emit(e, kOp_KNUM, 0, AddConst(f->p, MkNum(e->dval)), f), true;
    case EKind::Str: {
      const Handle h = m_arena->InternBytes(e->text.data(), e->text.size());
      if (h == kBadHandle) {
        m_err = At(e->line, "常量字符串分配失败（竞技场耗尽）");
        return false;
      }
      return Emit(e, kOp_KSTR, 0, AddConst(f->p, MkHandle(kTagStr, h)), f), true;
    }
    case EKind::Bool: Emit(e, e->bval ? kOp_TRUE : kOp_FALSE, 0, 0, f); return true;
    case EKind::Nil: Emit(e, kOp_NIL, 0, 0, f); return true;
    case EKind::Ident: {
      switch (e->res) {
        case kResLocal: Emit(e, kOp_GETLOCAL, static_cast<int>(e->res_slot), 0, f); return true;
        case kResUpval: Emit(e, kOp_GETUPVAL, static_cast<int>(e->res_slot), 0, f); return true;
        case kResGlobal: Emit(e, kOp_GETGLOBAL, 0, static_cast<int>(e->res_slot), f); return true;
        default:
          m_err = At(e->line, "内部错误：未解析的名字 " + e->text);
          return false;
      }
    }
    case EKind::ArrayLit: {
      Emit(e, kOp_NEWARR, static_cast<int>(e->args.size() == 0 ? 4 : e->args.size()), 0, f);
      // AWRITE 消费 [arr, idx, val] 并压回 arr，所以句柄一直坐在栈底，不需要 DUP/ROT
      for (size_t i = 0; i < e->args.size(); i++) {
        EmitPure(e->line, kOp_KINT, 0, AddConst(f->p, MkInt(static_cast<int32_t>(i))), f);
        if (!EmitExpr(e->args[i], f)) return false;
        EmitPure(e->line, kOp_AWRITE, 0, 0, f);
      }
      return true;
    }
    case EKind::Unary: {
      if (!EmitExpr(e->args[0], f)) return false;
      Emit(e, e->op, 0, 0, f);
      return true;
    }
    case EKind::Logic: {
      // a and b：a 假则 a 就是结果，所以跳转**不弹栈**，只在继续求 b 的那条路上弹。
      // 两条路径落到 Lend 时栈深一致——这正是把 JZ/JZP 分成两类的原因。
      if (!EmitExpr(e->args[0], f)) return false;
      EmitPure(e->line, e->bval ? kOp_JZ : kOp_JNZ, 0, 0, f);
      const uint32_t jz = static_cast<uint32_t>(f->p->code.size() - 1);
      EmitPure(e->line, kOp_POP, 0, 0, f);
      if (!EmitExpr(e->args[1], f)) return false;
      f->p->code[jz].bx = static_cast<uint16_t>(f->p->code.size());  // Lend：两条路径栈深一致
      return true;
    }
    case EKind::Binary: {
      if (e->is_ne) {
        // a != b ⟺ !(a == b)
        if (!EmitExpr(e->args[0], f)) return false;
        if (!EmitExpr(e->args[1], f)) return false;
        Emit(e, e->op, 0, 0, f);
        EmitPure(e->line, kOp_NOT, 0, 0, f);
        return true;
      }
      if (!EmitExpr(e->args[0], f)) return false;
      if (!EmitExpr(e->args[1], f)) return false;
      Emit(e, e->op, 0, 0, f);
      // is_gt/is_ge 的操作数已在解析期交换过，取反即得
      if (e->is_gt || e->is_ge) EmitPure(e->line, kOp_NOT, 0, 0, f);
      return true;
    }
    case EKind::Index: {
      if (!EmitExpr(e->args[0], f)) return false;
      if (!EmitExpr(e->args[1], f)) return false;
      Emit(e, kOp_AREAD, 0, 0, f);
      return true;
    }
    case EKind::Call: {
      if (!EmitExpr(e->args[0], f)) return false;
      for (size_t i = 1; i < e->args.size(); i++) {
        if (!EmitExpr(e->args[i], f)) return false;
      }
      Emit(e, kOp_CALL, static_cast<int>(e->args.size() - 1), 0, f);
      return true;
    }
    case EKind::Fun: return EmitClosure(e, e->proto_idx, e->line, f);
  }
  return true;
}

// 子 proto 的每个 upvalue 都要在 MKCLOSURE 之前压栈。
// from_local=1 → GETSLOT（裸读帧槽，拿到的就是 upvalue 单元 handle 本身，不是它的值）
// from_local=0 → GETUPVAL（透传本帧持有的单元 handle）
bool Compiler::EmitClosure(const Expr* e, uint32_t proto_idx, uint32_t line, SymFunc* f) {
  Proto* cp = f->p->protos[proto_idx];
  for (const UpDesc& u : cp->ups) {
    EmitPure(line, u.from_local != 0 ? kOp_GETSLOT : kOp_GETUPVAL, u.index, 0, f);
  }
  EmitPure(line, kOp_MKCLOSURE, 0, static_cast<int>(proto_idx), f);
  if (e == nullptr) {
    // fn 声明语句：值留在栈上由调用方落位
  }
  return true;
}

bool Compiler::EmitAssign(const Stmt* s, SymFunc* f) {
  const Expr* target = s->e2;
  if (target->kind == EKind::Ident) {
    if (!EmitExpr(s->e, f)) return false;  // 先算右值
    switch (target->res) {
      case kResLocal:
        EmitPure(s->line, kOp_SETLOCAL, static_cast<int>(target->res_slot), 0, f);
        return true;
      case kResUpval:
        EmitPure(s->line, kOp_SETUPVAL, static_cast<int>(target->res_slot), 0, f);
        return true;
      case kResGlobal:
        EmitPure(s->line, kOp_SETGLOBAL, 0, static_cast<int>(target->res_slot), f);
        return true;
      default:
        m_err = At(s->line, "内部错误：赋值目标未解析");
        return false;
    }
  }
  if (target->kind == EKind::Index) {
    // 语句式赋值：按 AWRITE 需要的顺序 [arr, idx, val] 依次发射，零重排
    if (!EmitExpr(target->args[0], f)) return false;
    if (!EmitExpr(target->args[1], f)) return false;
    if (!EmitExpr(s->e, f)) return false;
    EmitPure(s->line, kOp_AWRITE, 0, 0, f);
    EmitPure(s->line, kOp_POP, 0, 0, f);
    return true;
  }
  m_err = At(s->line, "赋值目标只能是变量名或索引");
  return false;
}

bool Compiler::EmitStmt(const Stmt* s, SymFunc* f) {
  m_line = s->line;
  switch (s->kind) {
    case StmtKind::Let: {
      if (!EmitExpr(s->e, f)) return false;
      EmitPure(s->line, kOp_SETLOCAL, static_cast<int>(s->slot), 0, f);
      return true;
    }
    case StmtKind::FnDecl: {
      if (!EmitClosure(nullptr, s->proto_idx, s->line, f)) return false;
      if (s->bind_global) {
        EmitPure(s->line, kOp_SETGLOBAL, 0, static_cast<int>(s->slot), f);
      } else {
        EmitPure(s->line, kOp_SETLOCAL, static_cast<int>(s->slot), 0, f);
      }
      return true;
    }
    case StmtKind::Assign: return EmitAssign(s, f);
    case StmtKind::ExprStmt: {
      if (!EmitExpr(s->e, f)) return false;
      EmitPure(s->line, kOp_POP, 0, 0, f);
      return true;
    }
    case StmtKind::If: {
      std::vector<uint32_t> jumps;
      for (const IfArm& a : s->arms) {
        if (!EmitExpr(a.cond, f)) return false;
        EmitPure(a.cond->line, kOp_JZP, 0, 0, f);  // 弹栈跳转：两条路径深度一致
        const uint32_t jz = static_cast<uint32_t>(f->p->code.size() - 1);
        PushScope(f);
        if (!EmitBlock(a.body, f)) return false;
        PopScope(f);
        EmitPure(s->line, kOp_JMP, 0, 0, f);
        jumps.push_back(static_cast<uint32_t>(f->p->code.size() - 1));
        f->p->code[jz].bx = static_cast<uint16_t>(f->p->code.size());  // else 落点
      }
      if (s->b2 != nullptr) {
        PushScope(f);
        if (!EmitBlock(s->b2, f)) return false;
        PopScope(f);
      }
      for (uint32_t j : jumps) f->p->code[j].bx = static_cast<uint16_t>(f->p->code.size());
      return true;
    }
    case StmtKind::While: {
      const uint32_t head = static_cast<uint32_t>(f->p->code.size());
      if (!EmitExpr(s->e, f)) return false;
      EmitPure(s->e->line, kOp_JZP, 0, 0, f);
      const uint32_t jz = static_cast<uint32_t>(f->p->code.size() - 1);
      f->breaks.emplace_back();
      f->continues.emplace_back();
      PushScope(f);
      if (!EmitBlock(s->b, f)) return false;
      PopScope(f);
      EmitPure(s->line, kOp_JMP, 0, static_cast<int>(head), f);
      f->p->code[jz].bx = static_cast<uint16_t>(f->p->code.size());
      for (uint32_t b : f->breaks.back()) {
        f->p->code[b].bx = static_cast<uint16_t>(f->p->code.size());
      }
      for (uint32_t c : f->continues.back()) {
        f->p->code[c].bx = static_cast<uint16_t>(head);
      }
      f->breaks.pop_back();
      f->continues.pop_back();
      return true;
    }
    case StmtKind::ForNum: {
      const uint32_t base = s->slot;
      if (!EmitExpr(s->e, f)) return false;
      EmitPure(s->line, kOp_SETLOCAL, static_cast<int>(base), 0, f);
      if (!EmitExpr(s->e2, f)) return false;
      EmitPure(s->line, kOp_SETLOCAL, static_cast<int>(base + 1), 0, f);
      if (s->e3 != nullptr) {
        if (!EmitExpr(s->e3, f)) return false;
      } else {
        EmitPure(s->line, kOp_KINT, 0, AddConst(f->p, MkInt(1)), f);
      }
      EmitPure(s->line, kOp_SETLOCAL, static_cast<int>(base + 2), 0, f);
      EmitPure(s->line, kOp_FPREP, static_cast<int>(base), 0, f);
      const uint32_t fprep = static_cast<uint32_t>(f->p->code.size() - 1);
      if (base + 3 < f->p->cell_slot.size() && f->p->cell_slot[base + 3] != 0) {
        EmitPure(s->line, kOp_MKCELL, static_cast<int>(base + 3), 0, f);
      }
      const uint32_t body_start = static_cast<uint32_t>(f->p->code.size());
      f->breaks.emplace_back();
      f->continues.emplace_back();
      PushScope(f);
      const bool body_ok = EmitBlock(s->b, f);
      PopScope(f);
      if (!body_ok) return false;
      EmitPure(s->line, kOp_FLOOP, static_cast<int>(base), static_cast<int>(body_start), f);
      const uint32_t fl = static_cast<uint32_t>(f->p->code.size() - 1);
      f->p->code[fprep].bx = static_cast<uint16_t>(fl + 1);  // 空循环直接落到循环后
      for (uint32_t b : f->breaks.back()) {
        f->p->code[b].bx = static_cast<uint16_t>(fl + 1);
      }
      for (uint32_t c : f->continues.back()) {
        f->p->code[c].bx = static_cast<uint16_t>(fl);  // continue 必须先推进计数器
      }
      f->breaks.pop_back();
      f->continues.pop_back();
      return true;
    }
    case StmtKind::Return: {
      if (!EmitExpr(s->e, f)) return false;
      EmitPure(s->line, kOp_RET, 0, 0, f);
      return true;
    }
    case StmtKind::Break: {
      if (f->breaks.empty()) {
        m_err = At(s->line, "break 不在循环内");
        return false;
      }
      EmitPure(s->line, kOp_JMP, 0, 0, f);
      f->breaks.back().push_back(static_cast<uint32_t>(f->p->code.size() - 1));
      return true;
    }
    case StmtKind::Continue: {
      if (f->continues.empty()) {
        m_err = At(s->line, "continue 不在循环内");
        return false;
      }
      EmitPure(s->line, kOp_JMP, 0, 0, f);
      f->continues.back().push_back(static_cast<uint32_t>(f->p->code.size() - 1));
      return true;
    }
    case StmtKind::BlockStmt: {
      PushScope(f);
      const bool ok = EmitBlock(s->b, f);
      PopScope(f);
      return ok;
    }
  }
  return true;
}

bool Compiler::EmitBlock(const Block* b, SymFunc* f) {
  if (b == nullptr) return true;
  for (const Stmt* s : b->stmts) {
    if (!EmitStmt(s, f)) return false;
  }
  return true;
}

bool Compiler::EmitFunc(SymFunc* f) {
  f->depth = 0;
  // 单元槽在序言里就装好单元：这样「先创建闭包、后赋值」的写法也能看到后续写入。
  // 否则闭包会抓到一个尚未装箱的裸槽，之后的赋值就追不上了。
  for (size_t slot = 0; slot < f->p->cell_slot.size(); slot++) {
    if (f->p->cell_slot[slot] != 0) {
      EmitPure(f->p->line_defined, kOp_MKCELL, static_cast<int>(slot), 0, f);
    }
  }
  PushScope(f);
  const bool ok = EmitBlock(f->block, f);
  PopScope(f);
  if (!ok) return false;
  EmitPure(f->p->line_defined, kOp_NIL, 0, 0, f);
  EmitPure(f->p->line_defined, kOp_RET, 0, 0, f);
  // 尾部哨兵：跳到 code.size() 也是合法的落点（空循环等），需要一个 pre-depth
  f->p->rdelta.push_back(f->depth);
  f->p->prof.assign(f->p->code.size() + 1, SiteProf{});
  return true;
}

bool Compiler::Compile(const Program& prog, Proto** main_proto, std::string* err) {
  m_err.clear();
  SymFunc* main = BeginFuncBody(nullptr, "main", {}, prog.main, 0, nullptr);
  PushScope(main);
  if (!ResolveBlock(prog.main, main)) {
    *err = m_err;
    return false;
  }
  PopScope(main);
  FinishFunc(main);
  *main_proto = main->p;

  for (auto& sf : m_funcs) {
    if (!EmitFunc(sf.get())) {
      *err = m_err;
      return false;
    }
    const std::string bad = ValidateProto(*sf->p);
    if (!bad.empty()) {
      *err = "原型 " + sf->p->name + " 自洽性检查失败：" + bad;
      return false;
    }
  }
  return true;
}

}  // namespace lumen
