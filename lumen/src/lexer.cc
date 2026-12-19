#include <string>
#include "lexer.hpp"

#include <cctype>
#include <cerrno>
#include <cmath>
#include <cstdlib>

namespace lumen {
namespace {

struct KeywordEntry {
  const char* word;
  TokKind kind;
};

constexpr KeywordEntry kKeywords[] = {
    {"let", kTkLet},           {"fn", kTkFn},       {"if", kTkIf},
    {"elseif", kTkElseif},     {"else", kTkElse},   {"while", kTkWhile},
    {"for", kTkFor},           {"return", kTkReturn}, {"break", kTkBreak},
    {"continue", kTkContinue}, {"true", kTkTrue},   {"false", kTkFalse},
    {"nil", kTkNil},           {"and", kTkAnd},     {"or", kTkOr},
    {"not", kTkNot},
};

TokKind KeywordKind(const std::string& w) {
  for (const auto& e : kKeywords) {
    if (w == e.word) return e.kind;
  }
  return kTkIdent;
}

struct Reader {
  const char* p;
  const char* end;
  uint32_t line = 1;
  uint32_t col = 1;

  bool Eof() const { return p >= end; }
  char At(size_t k = 0) const { return p + k < end ? p[k] : '\0'; }
  char Take() {
    char c = *p++;
    if (c == '\n') {
      line++;
      col = 1;
    } else {
      col++;
    }
    return c;
  }
  bool Eat(char c) {
    if (At() == c) {
      Take();
      return true;
    }
    return false;
  }
};

bool SkipTrivia(Reader* r, std::string* err) {
  for (;;) {
    while (!r->Eof() && (r->At() == ' ' || r->At() == '\t' || r->At() == '\r' || r->At() == '\n')) {
      r->Take();
    }
    if (r->At() == '-' && r->At(1) == '-') {  // Lua 风格行注释
      while (!r->Eof() && r->At() != '\n') r->Take();
      continue;
    }
    if (r->At() == '/' && r->At(1) == '*') {
      uint32_t sl = r->line, sc = r->col;
      r->Take();
      r->Take();
      int depth = 1;
      while (depth > 0) {
        if (r->Eof()) {
          *err = "未闭合的块注释（起于 " + std::to_string(sl) + ":" + std::to_string(sc) + "）";
          return false;
        }
        if (r->At() == '/' && r->At(1) == '*') {
          r->Take();
          r->Take();
          depth++;
        } else if (r->At() == '*' && r->At(1) == '/') {
          r->Take();
          r->Take();
          depth--;
        } else {
          r->Take();
        }
      }
      continue;
    }
    return true;
  }
}

bool ReadString(Reader* r, Token* t, std::string* err) {
  uint32_t sl = r->line, sc = r->col;
  r->Take();  // 开引号
  std::string out;
  for (;;) {
    if (r->Eof() || r->At() == '\n') {
      *err = "字符串未闭合（起于 " + std::to_string(sl) + ":" + std::to_string(sc) + "）";
      return false;
    }
    char c = r->Take();
    if (c == '"') break;
    if (c != '\\') {
      out.push_back(c);
      continue;
    }
    if (r->Eof()) {
      *err = "转义序列被截断";
      return false;
    }
    char e = r->Take();
    switch (e) {
      case 'n': out.push_back('\n'); break;
      case 't': out.push_back('\t'); break;
      case 'r': out.push_back('\r'); break;
      case '0': out.push_back('\0'); break;
      case '\\': out.push_back('\\'); break;
      case '"': out.push_back('"'); break;
      case 'x': {
        int v = 0;
        for (int i = 0; i < 2; i++) {
          char h = r->At();
          if (std::isxdigit(static_cast<unsigned char>(h)) == 0) {
            *err = "非法的 \\x 转义";
            return false;
          }
          int d = std::isdigit(static_cast<unsigned char>(h)) != 0
                      ? h - '0'
                      : ((h | 0x20) - 'a' + 10);
          v = v * 16 + d;
          r->Take();
        }
        out.push_back(static_cast<char>(v));
        break;
      }
      default:
        *err = std::string("非法转义 \\") + e;
        return false;
    }
  }
  t->text = std::move(out);
  return true;
}

void ReadNumber(Reader* r, Token* t) {
  const char* start = r->p;
  if (r->At() == '0' && (r->At(1) == 'x' || r->At(1) == 'X')) {
    r->Take();
    r->Take();
    uint64_t v = 0;
    while (std::isxdigit(static_cast<unsigned char>(r->At()))) {
      int d = std::isdigit(static_cast<unsigned char>(r->At())) ? r->At() - '0'
               : (r->At() | 0x20) - 'a' + 10;
      v = v * 16 + static_cast<uint64_t>(d);
      r->Take();
    }
    t->kind = kTkInt;
    t->ival = static_cast<int64_t>(v);
    t->big_int = v > 0x7fffffffull;
    return;
  }
  bool is_float = false;
  while (std::isdigit(static_cast<unsigned char>(r->At()))) r->Take();
  if (r->At() == '.' && std::isdigit(static_cast<unsigned char>(r->At(1)))) {
    is_float = true;
    r->Take();
    while (std::isdigit(static_cast<unsigned char>(r->At()))) r->Take();
  }
  if (r->At() == 'e' || r->At() == 'E') {
    const char* save = r->p;
    r->Take();
    if (r->At() == '+' || r->At() == '-') r->Take();
    if (std::isdigit(static_cast<unsigned char>(r->At()))) {
      is_float = true;
      while (std::isdigit(static_cast<unsigned char>(r->At()))) r->Take();
    } else {
      r->p = save;  // 退回：e 属于后面的标识符
    }
  }
  std::string text(start, static_cast<size_t>(r->p - start));
  if (is_float) {
    t->kind = kTkNum;
    t->dval = std::strtod(text.c_str(), nullptr);
  } else {
    errno = 0;
    char* endp = nullptr;
    long long v = std::strtoll(text.c_str(), &endp, 10);
    t->kind = kTkInt;
    t->ival = v;
    t->big_int = (errno == ERANGE) || (v > 2147483647ll) || (v < -2147483648ll);
    if (t->big_int) {
      t->dval = static_cast<double>(v);
      if (text.size() > 15) t->dval = std::strtod(text.c_str(), nullptr);
    }
  }
}

}  // namespace

const char* TokName(TokKind k) {
  switch (k) {
    case kTkEof: return "<eof>";
    case kTkIdent: return "标识符";
    case kTkInt: return "整数";
    case kTkNum: return "小数";
    case kTkStr: return "字符串";
    case kTkLet: return "'let'";
    case kTkFn: return "'fn'";
    case kTkIf: return "'if'";
    case kTkElseif: return "'elseif'";
    case kTkElse: return "'else'";
    case kTkWhile: return "'while'";
    case kTkFor: return "'for'";
    case kTkReturn: return "'return'";
    case kTkBreak: return "'break'";
    case kTkContinue: return "'continue'";
    case kTkTrue: return "'true'";
    case kTkFalse: return "'false'";
    case kTkNil: return "'nil'";
    case kTkAnd: return "'and'/&&";
    case kTkOr: return "'or'/||";
    case kTkNot: return "'not'/!";
    case kTkAssign: return "'='";
    case kTkEq: return "'=='";
    case kTkNe: return "'!='";
    case kTkLt: return "'<'";
    case kTkLe: return "'<='";
    case kTkGt: return "'>'";
    case kTkGe: return "'>='";
    case kTkAdd: return "'+'";
    case kTkSub: return "'-'";
    case kTkMul: return "'*'";
    case kTkDiv: return "'/'";
    case kTkIdiv: return "'//'";
    case kTkMod: return "'%'";
    case kTkPow: return "'^'";
    case kTkConcat: return "'..'";
    case kTkLParen: return "'('";
    case kTkRParen: return "')'";
    case kTkLBrace: return "'{'";
    case kTkRBrace: return "'}'";
    case kTkLBracket: return "'['";
    case kTkRBracket: return "']'";
    case kTkComma: return "','";
    case kTkSemi: return "';'";
    case kTkColon: return "':'";
    case kTkHash: return "'#'";
    default: return "?";
  }
}

bool Lex(const std::string& src, std::vector<Token>* out, std::string* err) {
  Reader r{src.data(), src.data() + src.size()};
  out->clear();
  for (;;) {
    if (!SkipTrivia(&r, err)) return false;
    Token t;
    t.line = r.line;
    t.col = r.col;
    if (r.Eof()) {
      t.kind = kTkEof;
      out->push_back(std::move(t));
      return true;
    }
    char c = r.At();
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
      std::string w;
      while (std::isalnum(static_cast<unsigned char>(r.At())) || r.At() == '_') {
        w.push_back(r.Take());
      }
      t.kind = KeywordKind(w);
      t.text = std::move(w);
      out->push_back(std::move(t));
      continue;
    }
    if (std::isdigit(static_cast<unsigned char>(c))) {
      ReadNumber(&r, &t);
      out->push_back(std::move(t));
      continue;
    }
    if (c == '"') {
      if (!ReadString(&r, &t, err)) return false;
      t.kind = kTkStr;
      out->push_back(std::move(t));
      continue;
    }
    // 运算符：最长匹配优先
    TokKind k = kTkEof;
    int width = 1;
    switch (c) {
      case '=': k = r.At(1) == '=' ? kTkEq : kTkAssign; width = k == kTkEq ? 2 : 1; break;
      case '!':
        if (r.At(1) == '=') { k = kTkNe; width = 2; } else { k = kTkNot; }
        break;
      case '~':
        if (r.At(1) == '=') { k = kTkNe; width = 2; } else { *err = "不支持 '~'（异或未实现）"; return false; }
        break;
      case '<': k = r.At(1) == '=' ? kTkLe : kTkLt; width = k == kTkLe ? 2 : 1; break;
      case '>': k = r.At(1) == '=' ? kTkGe : kTkGt; width = k == kTkGe ? 2 : 1; break;
      case '+': k = kTkAdd; break;
      case '-': k = kTkSub; break;
      case '.':
        if (r.At(1) == '.') { k = kTkConcat; width = 2; } else { *err = "小数点前必须有数字"; }
        break;
      case '*': k = kTkMul; break;
      case '/':
        if (r.At(1) == '/') { k = kTkIdiv; width = 2; } else { k = kTkDiv; }
        break;
      case '%': k = kTkMod; break;
      case '^': k = kTkPow; break;
      case '(': k = kTkLParen; break;
      case ')': k = kTkRParen; break;
      case '{': k = kTkLBrace; break;
      case '}': k = kTkRBrace; break;
      case '[': k = kTkLBracket; break;
      case ']': k = kTkRBracket; break;
      case ',': k = kTkComma; break;
      case ';': k = kTkSemi; break;
      case ':': k = kTkColon; break;
      case '#': k = kTkHash; break;
      case '&':
        if (r.At(1) == '&') { k = kTkAnd; width = 2; } else { *err = "'&' 需写成 '&&' 或 'and'"; return false; }
        break;
      case '|':
        if (r.At(1) == '|') { k = kTkOr; width = 2; } else { *err = "'|' 需写成 '||' 或 'or'"; return false; }
        break;
      default:
        *err = std::string("无法识别的字符 '") + c + "'";
        break;
    }
    if (k == kTkEof) {
      *err += "（位置 " + std::to_string(r.line) + ":" + std::to_string(r.col) + "）";
      return false;
    }
    for (int i = 0; i < width; i++) r.Take();
    t.kind = k;
    out->push_back(std::move(t));
  }
}

}  // namespace lumen
