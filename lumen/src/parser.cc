#include <string>
#include "parser.hpp"

#include <cstdio>

#include "lexer.hpp"

namespace lumen {
namespace {

// (左绑定力, 右绑定力)。右结合 = 右 bp 比左 bp 小 1。
void BinPrec(TokKind k, uint8_t* lbp, uint8_t* rbp) {
  *lbp = 0;
  *rbp = 0;
  switch (k) {
    case kTkOr: *lbp = 1; *rbp = 2; break;
    case kTkAnd: *lbp = 3; *rbp = 4; break;
    case kTkEq:
    case kTkNe:
    case kTkLt:
    case kTkLe:
    case kTkGt:
    case kTkGe: *lbp = 5; *rbp = 6; break;
    case kTkConcat: *lbp = 7; *rbp = 6; break;  // 右结合
    case kTkAdd:
    case kTkSub: *lbp = 8; *rbp = 9; break;
    case kTkMul:
    case kTkDiv:
    case kTkIdiv:
    case kTkMod: *lbp = 10; *rbp = 11; break;
    case kTkPow: *lbp = 14; *rbp = 13; break;  // 右结合，且紧贴一元负号之下
    default: break;
  }
}

constexpr uint8_t kUnaryBp = 12;

struct Ctx {
  const std::vector<Token>* toks;
  AstPool* pool;
  size_t i = 0;
  bool ok = true;
  std::string err;

  const Token& Cur() const { return At(0); }
  const Token& At(size_t k) const {
    size_t j = i + k;
    return j < toks->size() ? (*toks)[j] : toks->back();
  }
  bool Is(TokKind k) const { return Cur().kind == k; }
  bool Eat(TokKind k) {
    if (Is(k)) {
      i++;
      return true;
    }
    return false;
  }
  void Bad(const Token& t, const std::string& msg) {
    if (!ok) return;
    ok = false;
    char buf[64];
    std::snprintf(buf, sizeof buf, "%u:%u: ", t.line, t.col);
    err = std::string(buf) + msg + "，此处是 " + ExpectText(t);
  }
  static std::string ExpectText(const Token& t) {
    if (t.kind == kTkIdent) return "标识符 `" + t.text + "`";
    if (t.kind == kTkEof) return "文件结尾";
    return std::string(TokName(t.kind));
  }
  bool Need(TokKind k) {
    if (Is(k)) {
      i++;
      return true;
    }
    Bad(Cur(), std::string("需要 ") + TokName(k));
    return false;
  }

  Block* ParseBlock();
  Stmt* ParseStmt();
  Expr* ParseExpr(uint8_t min_bp);
  Expr* ParseUnary();
  Expr* ParsePostfix();
  Expr* ParsePrimary();
  void ParseParams(std::vector<std::string>* out_params);
};

Expr* Ctx::ParsePrimary() {
  const Token& t = Cur();
  switch (t.kind) {
    case kTkInt: {
      Expr* e = pool->NewExpr(EKind::Int, t.line);
      e->ival = t.ival;
      e->big_int = t.big_int;
      if (t.big_int) e->dval = t.dval;
      i++;
      return e;
    }
    case kTkNum: {
      Expr* e = pool->NewExpr(EKind::Num, t.line);
      e->dval = t.dval;
      i++;
      return e;
    }
    case kTkStr: {
      Expr* e = pool->NewExpr(EKind::Str, t.line);
      e->text = t.text;
      i++;
      return e;
    }
    case kTkTrue: {
      Expr* e = pool->NewExpr(EKind::Bool, t.line);
      e->bval = true;
      i++;
      return e;
    }
    case kTkFalse: {
      Expr* e = pool->NewExpr(EKind::Bool, t.line);
      e->bval = false;
      i++;
      return e;
    }
    case kTkNil: {
      Expr* e = pool->NewExpr(EKind::Nil, t.line);
      i++;
      return e;
    }
    case kTkIdent: {
      Expr* e = pool->NewExpr(EKind::Ident, t.line);
      e->text = t.text;
      i++;
      return e;
    }
    case kTkLParen: {
      i++;
      Expr* e = ParseExpr(0);
      if (!Need(kTkRParen)) return nullptr;
      return e;
    }
    case kTkLBracket: {
      i++;
      Expr* e = pool->NewExpr(EKind::ArrayLit, t.line);
      while (!Is(kTkRBracket) && ok) {
        Expr* el = ParseExpr(0);
        if (el == nullptr) return nullptr;
        e->args.push_back(el);
        if (!Eat(kTkComma)) break;
      }
      if (!Need(kTkRBracket)) return nullptr;
      return e;
    }
    case kTkFn: {
      i++;
      Expr* e = pool->NewExpr(EKind::Fun, t.line);
      ParseParams(&e->params);
      e->body = ParseBlock();
      return e;
    }
    default:
      Bad(t, "期望表达式");
      return nullptr;
  }
}

void Ctx::ParseParams(std::vector<std::string>* out_params) {
  if (!Need(kTkLParen)) return;
  while (!Is(kTkRParen) && ok) {
    if (!Is(kTkIdent)) {
      Bad(Cur(), "期望参数名");
      return;
    }
    out_params->push_back(Cur().text);
    i++;
    if (!Eat(kTkComma)) break;
  }
  Need(kTkRParen);
}

Expr* Ctx::ParsePostfix() {
  Expr* e = ParsePrimary();
  if (e == nullptr) return nullptr;
  for (;;) {
    if (Is(kTkLParen)) {
      i++;
      Expr* call = pool->NewExpr(EKind::Call, e->line);
      call->args.push_back(e);
      while (!Is(kTkRParen) && ok) {
        Expr* a = ParseExpr(0);
        if (a == nullptr) return nullptr;
        call->args.push_back(a);
        if (!Eat(kTkComma)) break;
      }
      if (!Need(kTkRParen)) return nullptr;
      e = call;
    } else if (Is(kTkLBracket)) {
      const Token& t = Cur();
      i++;
      Expr* idx = pool->NewExpr(EKind::Index, t.line);
      idx->args.push_back(e);
      Expr* k = ParseExpr(0);
      if (k == nullptr) return nullptr;
      idx->args.push_back(k);
      if (!Need(kTkRBracket)) return nullptr;
      e = idx;
    } else {
      return e;
    }
  }
}

Expr* Ctx::ParseUnary() {
  const Token& t = Cur();
  Op op;
  if (t.kind == kTkSub) op = kOp_NEG;
  else if (t.kind == kTkNot) op = kOp_NOT;
  else if (t.kind == kTkHash) op = kOp_ASIZE;
  else return ParsePostfix();
  i++;
  Expr* e = ParseExpr(kUnaryBp);
  if (e == nullptr) return nullptr;
  Expr* u = pool->NewExpr(EKind::Unary, t.line);
  u->op = op;
  u->args.push_back(e);
  return u;
}

Expr* Ctx::ParseExpr(uint8_t min_bp) {
  Expr* lhs = ParseUnary();
  if (lhs == nullptr) return nullptr;
  for (;;) {
    uint8_t lbp = 0;
    uint8_t rbp = 0;
    BinPrec(Cur().kind, &lbp, &rbp);
    if (lbp == 0 || lbp < min_bp) return lhs;
    const Token& t = Cur();
    TokKind k = t.kind;
    i++;
    Expr* rhs = ParseExpr(rbp);
    if (rhs == nullptr) return nullptr;
    if (k == kTkAnd || k == kTkOr) {
      // 短路求值不是普通二元运算：发射期要插跳转，所以单独建模
      Expr* lw = pool->NewExpr(EKind::Logic, t.line);
      lw->bval = (k == kTkAnd);
      lw->args.push_back(lhs);
      lw->args.push_back(rhs);
      lhs = lw;
      continue;
    }
    Expr* b = pool->NewExpr(EKind::Binary, t.line);
    b->args.push_back(lhs);
    b->args.push_back(rhs);
    switch (k) {
      case kTkAdd: b->op = kOp_ADD; break;
      case kTkSub: b->op = kOp_SUB; break;
      case kTkMul: b->op = kOp_MUL; break;
      case kTkDiv: b->op = kOp_DIV; break;
      case kTkIdiv: b->op = kOp_IDIV; break;
      case kTkMod: b->op = kOp_MOD; break;
      case kTkPow: b->op = kOp_POW; break;
      case kTkConcat: b->op = kOp_STRCAT; break;
      case kTkEq: b->op = kOp_EQ; break;
      case kTkNe: b->op = kOp_EQ; b->is_ne = true; break;
      case kTkLt: b->op = kOp_LT; break;
      case kTkLe: b->op = kOp_LE; break;
      case kTkGt: b->op = kOp_LT; b->is_ge = false; b->is_gt = true; break;
      case kTkGe: b->op = kOp_LE; b->is_ge = true; break;
      default: ok = false; err = "内部错误：非二元运算符"; return nullptr;
    }
    if (b->is_gt || b->is_ge) {
      // a > b  ⟺  !(a < b)；a >= b  ⟺  !(b <= a)。交换操作数省掉两条 opcode。
      Expr* tmp = b->args[0];
      b->args[0] = b->args[1];
      b->args[1] = tmp;
    }
    lhs = b;
  }
}

Block* Ctx::ParseBlock() {
  Block* b = pool->NewBlock();
  if (!Need(kTkLBrace)) return b;
  while (!Is(kTkRBrace) && ok) {
    if (Is(kTkSemi)) {
      i++;
      continue;
    }
    Stmt* s = ParseStmt();
    if (s == nullptr) return b;
    b->stmts.push_back(s);
    while (Eat(kTkSemi)) {
    }
  }
  Need(kTkRBrace);
  return b;
}

Stmt* Ctx::ParseStmt() {
  const Token& t = Cur();
  switch (t.kind) {
    case kTkLet: {
      i++;
      Stmt* s = pool->NewStmt(StmtKind::Let, t.line);
      if (!Is(kTkIdent)) {
        Bad(Cur(), "`let` 后需要变量名");
        return nullptr;
      }
      s->name = Cur().text;
      i++;
      if (!Need(kTkAssign)) return nullptr;
      s->e = ParseExpr(0);
      return s;
    }
    case kTkFn: {
      i++;
      Stmt* s = pool->NewStmt(StmtKind::FnDecl, t.line);
      if (!Is(kTkIdent)) {
        Bad(Cur(), "`fn` 后需要函数名");
        return nullptr;
      }
      s->name = Cur().text;
      i++;
      ParseParams(&s->params);
      s->b = ParseBlock();
      return s;
    }
    case kTkIf: {
      i++;
      Stmt* s = pool->NewStmt(StmtKind::If, t.line);
      for (;;) {
        Expr* cond = ParseExpr(0);
        if (cond == nullptr) return nullptr;
        Block* body = ParseBlock();
        if (!ok) return nullptr;
        s->arms.push_back(IfArm{cond, body});
        if (Is(kTkElseif)) {
          i++;
          continue;
        }
        break;
      }
      if (Eat(kTkElse)) s->b2 = ParseBlock();
      return s;
    }
    case kTkWhile: {
      i++;
      Stmt* s = pool->NewStmt(StmtKind::While, t.line);
      s->e = ParseExpr(0);
      if (!ok) return nullptr;
      s->b = ParseBlock();
      return s;
    }
    case kTkFor: {
      i++;
      Stmt* s = pool->NewStmt(StmtKind::ForNum, t.line);
      if (!Is(kTkIdent)) {
        Bad(Cur(), "`for` 后需要循环变量名");
        return nullptr;
      }
      s->name = Cur().text;
      i++;
      if (!Need(kTkAssign)) return nullptr;
      s->e = ParseExpr(0);
      if (!Need(kTkComma)) return nullptr;
      s->e2 = ParseExpr(0);
      if (Eat(kTkComma)) s->e3 = ParseExpr(0);
      if (!ok) return nullptr;
      s->b = ParseBlock();
      return s;
    }
    case kTkReturn: {
      i++;
      Stmt* s = pool->NewStmt(StmtKind::Return, t.line);
      if (!Is(kTkRBrace) && !Is(kTkSemi) && !Is(kTkEof)) s->e = ParseExpr(0);
      return s;
    }
    case kTkBreak: {
      i++;
      return pool->NewStmt(StmtKind::Break, t.line);
    }
    case kTkContinue: {
      i++;
      return pool->NewStmt(StmtKind::Continue, t.line);
    }
    default: break;
  }
  // 表达式语句或赋值
  Expr* lhs = ParseExpr(0);
  if (lhs == nullptr) return nullptr;
  if (Is(kTkAssign)) {
    const Token& t = Cur();
    i++;
    Stmt* s = pool->NewStmt(StmtKind::Assign, t.line);
    if (lhs->kind != EKind::Ident && lhs->kind != EKind::Index) {
      Bad(t, "赋值左边只能是变量名或索引");
      return nullptr;
    }
    s->e2 = lhs;
    s->e = ParseExpr(0);
    return s;
  }
  Stmt* s = pool->NewStmt(StmtKind::ExprStmt, lhs->line);
  s->e = lhs;
  return s;
}

}  // namespace

bool Parse(const std::vector<Token>& toks, AstPool* pool, Program* out, std::string* err) {
  Ctx c;
  c.toks = &toks;
  c.pool = pool;
  out->main = pool->NewBlock();
  while (!c.Is(kTkEof) && c.ok) {
    if (c.Eat(kTkSemi)) continue;
    Stmt* s = c.ParseStmt();
    if (s == nullptr) break;
    out->main->stmts.push_back(s);
    while (c.Eat(kTkSemi)) {
    }
  }
  if (!c.ok) {
    *err = c.err;
    return false;
  }
  return true;
}

namespace {
std::string Ind(int n) { return std::string(static_cast<size_t>(n) * 2, ' '); }

std::string DumpExpr(const Expr* e);
std::string DumpStmt(const Stmt* st, int indent);

std::string DumpBlock(const Block* b, int indent) {
  std::string s = "{\n";
  for (Stmt* st : b->stmts) s += DumpStmt(st, indent + 1);
  s += Ind(indent) + "}";
  return s;
}

std::string DumpStmt(const Stmt* st, int indent) {
  std::string s = Ind(indent);
  switch (st->kind) {
    case StmtKind::Let:
      return s + "let " + st->name + " = " + DumpExpr(st->e) + "\n";
    case StmtKind::FnDecl: {
      s += "fn " + st->name + "(";
      for (size_t i = 0; i < st->params.size(); i++) s += (i ? ", " : "") + st->params[i];
      return s + ") " + DumpBlock(st->b, indent) + "\n";
    }
    case StmtKind::Assign:
      return s + "assign " + DumpExpr(st->e2) + " = " + DumpExpr(st->e) + "\n";
    case StmtKind::ExprStmt: return s + "expr " + DumpExpr(st->e) + "\n";
    case StmtKind::If: {
      s += "if";
      for (size_t i = 0; i < st->arms.size(); i++) {
        s += (i ? " elseif " : " ") + DumpExpr(st->arms[i].cond) + " " +
             DumpBlock(st->arms[i].body, indent) + "\n";
      }
      if (st->b2 != nullptr) s += Ind(indent) + "else " + DumpBlock(st->b2, indent) + "\n";
      return s;
    }
    case StmtKind::While:
      return s + "while " + DumpExpr(st->e) + " " + DumpBlock(st->b, indent) + "\n";
    case StmtKind::ForNum:
      return s + "for " + st->name + " = " + DumpExpr(st->e) + ", " + DumpExpr(st->e2) +
             (st->e3 != nullptr ? ", " + DumpExpr(st->e3) : "") + " " + DumpBlock(st->b, indent) +
             "\n";
    case StmtKind::Return:
      return s + "return" + (st->e != nullptr ? " " + DumpExpr(st->e) : "") + "\n";
    case StmtKind::Break: return s + "break\n";
    case StmtKind::Continue: return s + "continue\n";
    case StmtKind::BlockStmt: return s + "block " + DumpBlock(st->b, indent) + "\n";
  }
  return s;
}

std::string DumpExpr(const Expr* e) {
  if (e == nullptr) return "<nil>";
  char buf[64];
  switch (e->kind) {
    case EKind::Int: return std::to_string(e->ival);
    case EKind::Num:
      std::snprintf(buf, sizeof buf, "%g", e->dval);
      return buf;
    case EKind::Str: return "\"" + e->text + "\"";
    case EKind::Bool: return e->bval ? "true" : "false";
    case EKind::Nil: return "nil";
    case EKind::Ident: return e->text;
    case EKind::ArrayLit: {
      std::string s = "[";
      for (size_t i = 0; i < e->args.size(); i++) s += (i ? ", " : "") + DumpExpr(e->args[i]);
      return s + "]";
    }
    case EKind::Unary: return std::string("(") + Info(e->op).name + " " + DumpExpr(e->args[0]) + ")";
    case EKind::Logic:
      return "(" + DumpExpr(e->args[0]) + (e->bval ? " and " : " or ") + DumpExpr(e->args[1]) + ")";
    case EKind::Binary: {
      std::string s = "(" + DumpExpr(e->args[0]) + " ";
      if (e->is_ne) s += "!="; else if (e->is_gt) s += ">"; else if (e->is_ge) s += ">=";
      else s += Info(e->op).name;
      return s + " " + DumpExpr(e->args[1]) + ")";
    }
    case EKind::Call: {
      std::string s = DumpExpr(e->args[0]) + "(";
      for (size_t i = 1; i < e->args.size(); i++) s += (i > 1 ? ", " : "") + DumpExpr(e->args[i]);
      return s + ")";
    }
    case EKind::Index: return DumpExpr(e->args[0]) + "[" + DumpExpr(e->args[1]) + "]";
    case EKind::Fun: {
      std::string s = "fn(";
      for (size_t i = 0; i < e->params.size(); i++) s += (i ? ", " : "") + e->params[i];
      return s + ") " + DumpBlock(e->body, 0);
    }
  }
  return "?";
}
}  // namespace

std::string DumpAst(const Block* b, int indent) {
  return b != nullptr ? DumpBlock(b, indent) : "<empty>";
}

}  // namespace lumen
