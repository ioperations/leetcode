#ifndef LUMEN_SRC_AST_HPP_
#define LUMEN_SRC_AST_HPP_

#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <vector>

#include "bytecode.hpp"

namespace lumen {

// 名字解析结果（语义分析 pass 填给发射器用）
enum ResWhere : uint8_t {
  kResNone = 0,
  kResLocal = 1,   // 帧内固定槽，直接读写
  kResCell = 2,    // 帧内固定槽，但槽里是 upvalue 单元 handle（被内层函数捕获）
  kResUpval = 3,   // 闭包 upvalue
  kResGlobal = 4,  // 全局槽
};

enum class EKind : uint8_t { Int, Num, Str, Bool, Nil, Ident, ArrayLit, Unary, Binary, Logic, Call, Index, Fun };

struct Block;

struct Expr {
  EKind kind;
  uint32_t line;
  int64_t ival = 0;      // kEInt
  double dval = 0.0;     // kENum
  bool big_int = false;  // 整数字面量超出 int32 → 折成 double
  bool bval = false;     // kEBool；Logic 节点里 = 是否 and
  std::string text;      // 标识符名
  Op op = kOp_NIL;       // Unary/Binary 对应的 opcode
  bool is_ne = false;    // `a != b`：由 EQ + NOT 合成
  bool is_ge = false;    // `a >= b`：由 LE + NOT 合成（交换操作数）
  bool is_gt = false;    // `a > b` ：由 LT + NOT 合成（交换操作数）
  std::vector<Expr*> args;
  // EKind::Fun 用
  std::vector<std::string> params;
  Block* body = nullptr;
  uint32_t proto_idx = 0;  // 符号表遍登记：在父 Proto::protos 里的下标
  ResWhere res = kResNone;
  uint32_t res_slot = 0;
};

enum class StmtKind : uint8_t { Let, FnDecl, Assign, ExprStmt, If, While, ForNum, Return, Break, Continue, BlockStmt };

struct Block;
struct IfArm {
  Expr* cond;
  Block* body;
};

struct Stmt {
  StmtKind kind;
  uint32_t line;
  // 符号表遍填：声明处分配的槽号 / 是否被内层函数捕获
  uint32_t slot = 0;
  bool captured = false;
  bool bind_global = false;  // 顶层 fn 声明绑到全局槽（slot 里存的是全局 id）
  uint32_t proto_idx = 0;    // FnDecl 的子原型下标
  std::string name;
  std::vector<std::string> params;
  Expr* e = nullptr;    // 主表达式（赋值右值 / 条件 / 初值）
  Expr* e2 = nullptr;   // 上界 / 赋值目标
  Expr* e3 = nullptr;   // 步长
  Block* b = nullptr;   // 主体
  Block* b2 = nullptr;  // else 分支
  std::vector<IfArm> arms;
  std::vector<Stmt*> stmts;  // BlockStmt / 块内语句
};

struct Block {
  std::vector<Stmt*> stmts;
};

struct Program {
  Block* main = nullptr;
  std::string source;
};

// 节点全部由 pool 持有，地址稳定，AST 可以裸指针传。
class AstPool {
 public:
  Expr* NewExpr(EKind k, uint32_t line) {
    m_exprs.emplace_back();
    Expr* e = &m_exprs.back();
    e->kind = k;
    e->line = line;
    return e;
  }
  Stmt* NewStmt(StmtKind k, uint32_t line) {
    m_stmts.emplace_back();
    Stmt* s = &m_stmts.back();
    s->kind = k;
    s->line = line;
    return s;
  }
  Block* NewBlock() {
    m_blocks.push_back(Block{});
    return &m_blocks.back();
  }

 private:
  std::deque<Expr> m_exprs;
  std::deque<Stmt> m_stmts;
  std::deque<Block> m_blocks;
};

// 调试打印（--dump-ast）
std::string DumpAst(const Block* b, int indent = 0);

}  // namespace lumen

#endif  // LUMEN_SRC_AST_HPP_
