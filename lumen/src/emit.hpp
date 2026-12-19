#ifndef LUMEN_SRC_EMIT_HPP_
#define LUMEN_SRC_EMIT_HPP_

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "arena.hpp"
#include "ast.hpp"
#include "bytecode.hpp"
#include "globals.hpp"

namespace lumen {

// 两遍式编译：
//   pass 1 符号表遍 —— 分配固定槽、解析名字、建立 upvalue 链、标记「被内层捕获的槽」
//   pass 2 发射遍   —— 只读 pass 1 的结果生成字节码 + rdelta/line 表
// 为什么必须两遍：局部变量是否要走 upvalue 单元，取决于**后面**有没有内层函数引用它；
// 而发射器在更早的位置就已经要读写这个槽了。CPython 的 symtable/codegen 是同一个理由。
class Compiler {
 public:
  Compiler(Arena* arena, GlobalTable* globals) : m_arena(arena), m_globals(globals) {}

  bool Compile(const Program& prog, Proto** main_proto, std::string* err);

  // 编译器持有所有 Proto（地址稳定：Closure 直接存 Proto*）
  const std::vector<std::unique_ptr<Proto>>& protos() const { return m_protos; }

 private:
  struct SymLocal {
    std::string name;
    uint32_t slot = 0;
    bool captured = false;
    const Stmt* decl = nullptr;
  };
  struct SymFunc {
    Proto* p = nullptr;
    SymFunc* parent = nullptr;
    const Block* block = nullptr;  // pass 2 用
    std::vector<SymLocal> locals;
    // 块退出会把 locals 截断，但「某槽是单元槽」必须活到 FinishFunc，
    // 所以捕获信息单独存一份（下标=帧槽）。槽名同理，直接写进 Proto。
    std::vector<uint32_t> captured_slots;
    uint32_t next_slot = 0;      // 下一个可分配固定槽
    uint32_t slot_high_water = 0;
    std::vector<std::pair<size_t, uint32_t>> marks;  // 块作用域栈
    // pass 2 复用
    uint32_t depth = 0;
    std::vector<std::vector<uint32_t>> breaks;
    std::vector<std::vector<uint32_t>> continues;
  };

  Proto* NewProto(SymFunc* parent, const std::string& name);
  bool ResolveBlock(Block* b, SymFunc* f);
  bool ResolveStmt(Stmt* s, SymFunc* f);
  bool ResolveExpr(Expr* e, SymFunc* f);
  bool ResolveName(Expr* e, SymFunc* f);
  SymLocal* FindLocal(SymFunc* f, const std::string& name, SymFunc** owner, uint32_t* idx);
  uint32_t PushUp(Proto* p, uint8_t from_local, uint8_t index);
  uint32_t AddUp(SymFunc* cur, SymFunc* owner, uint32_t local_idx);
  uint32_t Declare(SymFunc* f, const std::string& name, const Stmt* decl);
  SymFunc* BeginFuncBody(SymFunc* parent, const std::string& name,
                        const std::vector<std::string>& params, const Block* body, uint32_t line,
                        uint32_t* out_idx);
  void PushScope(SymFunc* f);
  void PopScope(SymFunc* f);
  void FinishFunc(SymFunc* f);

  bool EmitFunc(SymFunc* f);
  bool EmitBlock(const Block* b, SymFunc* f);
  bool EmitStmt(const Stmt* s, SymFunc* f);
  bool EmitExpr(const Expr* e, SymFunc* f);
  bool EmitAssign(const Stmt* s, SymFunc* f);
  bool EmitClosure(const Expr* e, uint32_t proto_idx, uint32_t line, SymFunc* f);
  void Emit(const Expr* e, Op op, int a, int bx, SymFunc* f);
  void EmitPure(uint32_t line, Op op, int a, int bx, SymFunc* f);
  int AddConst(Proto* p, Value v);

  Arena* m_arena;
  GlobalTable* m_globals;
  std::vector<std::unique_ptr<Proto>> m_protos;
  std::vector<std::unique_ptr<SymFunc>> m_funcs;
  std::unordered_map<const Proto*, SymFunc*> m_sym;
  std::string m_err;
  uint32_t m_line = 0;
};

}  // namespace lumen

#endif  // LUMEN_SRC_EMIT_HPP_
