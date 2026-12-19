#ifndef LUMEN_SRC_LEXER_HPP_
#define LUMEN_SRC_LEXER_HPP_

#include <cstdint>
#include <string>
#include <vector>

namespace lumen {

// 注释形态：`--` 到行尾（Lua 原生）、`/* */` 可嵌套。
// 故意不用 `//` 做行注释——它要留给整除运算符 `a // b`。

enum TokKind : uint8_t {
  kTkEof = 0,
  kTkIdent,
  kTkInt,     // 整数字面量（可能是 long long，由发射器裁成 int32 或 double）
  kTkNum,     // 浮点字面量
  kTkStr,
  // 关键字
  kTkLet, kTkFn, kTkIf, kTkElseif, kTkElse, kTkWhile, kTkFor, kTkReturn,
  kTkBreak, kTkContinue, kTkTrue, kTkFalse, kTkNil, kTkAnd, kTkOr, kTkNot,
  // 运算符
  kTkAssign, kTkEq, kTkNe, kTkLt, kTkLe, kTkGt, kTkGe,
  kTkAdd, kTkSub, kTkMul, kTkDiv, kTkIdiv, kTkMod, kTkPow, kTkConcat,
  kTkLParen, kTkRParen, kTkLBrace, kTkRBrace, kTkLBracket, kTkRBracket,
  kTkComma, kTkSemi, kTkColon, kTkHash,
  kTkCount
};

struct Token {
  TokKind kind = kTkEof;
  uint32_t line = 1;
  uint32_t col = 1;
  int64_t ival = 0;
  double dval = 0.0;
  std::string text;   // 标识符名 / 字符串内容（已解转义）
  bool big_int = false;  // 整数字面量超出 int32
};

const char* TokName(TokKind k);

// 一次性吐完所有 token（错误带行列）。对演示语言而言换来的是解析器可以随意 peek，
// 且错误信息能指出确切位置。
bool Lex(const std::string& src, std::vector<Token>* out, std::string* err);

}  // namespace lumen

#endif  // LUMEN_SRC_LEXER_HPP_
