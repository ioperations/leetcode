#ifndef LUMEN_SRC_PARSER_HPP_
#define LUMEN_SRC_PARSER_HPP_

#include <string>
#include <vector>

#include "ast.hpp"
#include "lexer.hpp"

namespace lumen {

// 递归下降 + 优先级爬升（binding power）。错误带行列。
bool Parse(const std::vector<Token>& toks, AstPool* pool, Program* out, std::string* err);

}  // namespace lumen

#endif  // LUMEN_SRC_PARSER_HPP_
