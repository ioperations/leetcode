// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
224. Basic Calculator
Given a string s representing a valid expression, implement a basic calculator
to evaluate it, and return the result of the evaluation.

Note: You are not allowed to use any built-in function which evaluates strings
as mathematical expressions, such as eval().
*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <cstddef>
#include <cstdint>
#include <stack>
#include <string>
#include <utility>

#include "gtest/gtest.h"

namespace {

constexpr int k_base = 10;

bool IsDigit(char c) { return c >= '0' && c <= '9'; }

// Applies the binary operation `a op b`; unknown operators yield 0.
int ApplyBinaryOp(int a, int b, char op) {
    switch (op) {
        case '+':
            return a + b;
        case '-':
            return a - b;
        case '*':
            return a * b;
        case '/':
            return a / b;
        default:
            return 0;
    }
}

// Operator precedence used by the shunting-yard pass in SolutionV3;
// anything that is not an operator (e.g. '(') has precedence 0.
int OpPrecedence(char op) {
    if (op == '+' || op == '-') {
        return 1;
    }
    if (op == '*' || op == '/') {
        return 2;
    }
    return 0;
}

class Solution {
   public:
    class Token {
       public:
        // s consists of digits, '+', '-', '(', ')', and ' '.
        enum class token_type : std::uint8_t {
            PLUS,
            MINUS,
            NUMBER,
            LEFT_PARAM,
            RIGHT_PARAM,
            EOL,
        };

        explicit Token(std::string s) : m_s(std::move(s)) { next(); }

        // Advances to the next token and leaves m_index on the last consumed
        // character, so the following call simply steps one character ahead.
        void next() {
            ++m_index;
            m_val = 0;
            while (m_index < m_s.size()) {
                const char c = m_s[m_index];
                if (c == ' ') {
                    ++m_index;
                    continue;
                }
                if (IsDigit(c)) {
                    m_cur_token = token_type::NUMBER;
                    while (m_index < m_s.size() && IsDigit(m_s[m_index])) {
                        m_val = m_val * k_base + (m_s[m_index] - '0');
                        ++m_index;
                    }
                    --m_index;  // stop on the last digit
                    return;
                }
                m_cur_token = PunctToken(c);
                return;
            }
            m_cur_token = token_type::EOL;
        }

        [[nodiscard]] token_type CurToken() const { return m_cur_token; }

        [[nodiscard]] int GetVal() const { return m_val; }

       private:
        static token_type PunctToken(char c) {
            switch (c) {
                case '+':
                    return token_type::PLUS;
                case '-':
                    return token_type::MINUS;
                case '(':
                    return token_type::LEFT_PARAM;
                case ')':
                    return token_type::RIGHT_PARAM;
                default:
                    return token_type::EOL;
            }
        }

        std::string m_s;
        int m_val{};
        std::size_t m_index{0};
        token_type m_cur_token{token_type::EOL};
    };

    // Tokenizer scaffold: it only scans the expression and always returns 0;
    // the real evaluations live in SolutionV2/SolutionV3.
    int Calculate(const std::string& s) {
        Token token(s);
        while (token.CurToken() != Token::token_type::EOL) {
            token.next();
        }
        return 0;
    }

    static int ApplyOp(int a, int b, char op) {
        return ApplyBinaryOp(a, b, op);
    }
};

class SolutionV2 {
   public:
    // One pass over the expression: '+'/'-' set the running sign, '(' pushes
    // the current result and sign onto the stack, ')' folds them back in.
    int Calculate(const std::string& s) {
        int res = 0;
        int sign = 1;
        std::stack<int> stk;
        const std::size_t n = s.size();
        for (std::size_t i = 0; i < n; ++i) {
            const char c = s[i];
            if (IsDigit(c)) {
                int num = 0;
                while (i < n && IsDigit(s[i])) {
                    num = num * k_base + (s[i] - '0');
                    ++i;
                }
                res += sign * num;
                --i;
            } else if (c == '+') {
                sign = 1;
            } else if (c == '-') {
                sign = -1;
            } else if (c == '(') {
                stk.push(res);
                stk.push(sign);
                res = 0;
                sign = 1;
            } else if (c == ')') {
                res *= stk.top();
                stk.pop();
                res += stk.top();
                stk.pop();
            }
        }
        return res;
    }
};

class SolutionV3 {
   public:
    // Shunting-yard evaluator supporting +, -, *, / and parentheses.
    int Calculate(const std::string& s) {
        std::stack<int> nums;  // operands
        std::stack<char> ops;  // operators
        const std::size_t n = s.size();
        for (std::size_t i = 0; i < n; ++i) {
            const char ch = s[i];
            if (ch == ' ') {
                continue;
            }
            if (IsDigit(ch)) {
                i = ReadNumber(s, i, nums);
            } else if (ch == '(') {
                ops.push(ch);
            } else if (ch == ')') {
                // Solve the entire bracket, then pop the left bracket.
                while (!ops.empty() && ops.top() != '(') {
                    ApplyTopOp(nums, ops);
                }
                ops.pop();
            } else {
                // Apply every pending operator whose precedence is at least
                // the precedence of ch before pushing ch.
                while (!ops.empty() &&
                       OpPrecedence(ops.top()) >= OpPrecedence(ch)) {
                    ApplyTopOp(nums, ops);
                }
                ops.push(ch);
            }
        }

        // The entire expression has been parsed; apply the remaining ops.
        while (!ops.empty()) {
            ApplyTopOp(nums, ops);
        }
        return nums.top();
    }

    static int ApplyOp(int a, int b, char op) {
        return ApplyBinaryOp(a, b, op);
    }

    static int Precedence(char op) { return OpPrecedence(op); }

   private:
    // Reads the number starting at pos, pushes it onto nums and returns the
    // index of its last digit.
    static std::size_t ReadNumber(const std::string& s, std::size_t pos,
                                  std::stack<int>& nums) {
        long num = 0;  // Long type to prevent integer overflow.
        while (pos < s.size() && IsDigit(s[pos])) {
            num = num * k_base + (s[pos] - '0');
            ++pos;
        }
        nums.push(static_cast<int>(num));
        return pos - 1;
    }

    static void ApplyTopOp(std::stack<int>& nums, std::stack<char>& ops) {
        const int num2 = nums.top();
        nums.pop();
        const int num1 = nums.top();
        nums.pop();
        const char op = ops.top();
        ops.pop();
        nums.push(ApplyBinaryOp(num1, num2, op));
    }
};

TEST(basicV, t1) {
    const std::string s = "1+1";

    SolutionV2 sl;
    const int ret = sl.Calculate(s);

    EXPECT_EQ(2, ret);
}

TEST(basicV, t2) {
    const std::string s = "2-1+2";

    SolutionV2 sl;
    const int ret = sl.Calculate(s);

    EXPECT_EQ(3, ret);
}

TEST(basicV, t3) {
    const std::string s = "(1+(4+5+2)-3)+(6+8)";

    SolutionV2 sl;
    const int ret = sl.Calculate(s);

    EXPECT_EQ(23, ret);
}

TEST(basiccalculatorV2, t1) {
    const std::string s = "1+1";

    SolutionV3 sl;
    const int ret = sl.Calculate(s);

    EXPECT_EQ(2, ret);
}

TEST(basiccalculatorV2, t2) {
    const std::string s = "2-1+2";

    SolutionV3 sl;
    const int ret = sl.Calculate(s);

    EXPECT_EQ(3, ret);
}

TEST(basiccalculatorV2, t3) {
    const std::string s = "(1+(4+5+2)-3)+(6+8)";

    SolutionV3 sl;
    const int ret = sl.Calculate(s);

    EXPECT_EQ(23, ret);
}

TEST(basiccalculatorV2, precedence) {
    // V3 is the shunting-yard variant: it honors * and /.
    SolutionV3 sl;
    EXPECT_EQ(10, sl.Calculate("2*3+4"));
    EXPECT_EQ(14, sl.Calculate("2+3*4"));
    EXPECT_EQ(4, sl.Calculate("(2+6)/2"));
}

TEST(basicScaffold, calculateScansAndReturnsZero) {
    // The tokenizer scaffold must terminate on every expression (the old
    // loop compared a stale token and never ended) and always yield 0.
    Solution sl;
    EXPECT_EQ(0, sl.Calculate(""));
    EXPECT_EQ(0, sl.Calculate(" "));
    EXPECT_EQ(0, sl.Calculate("1+1"));
    EXPECT_EQ(0, sl.Calculate("(1+(4+5+2)-3)+(6+8)"));
}

}  // namespace

namespace {
void BenchV2(benchmark::State& state) {
    for (auto&& _ : state) {
        const std::string s = "(1+(4+5+2)-3)+(6+8)";

        SolutionV2 sl;
        const int ret = sl.Calculate(s);

        EXPECT_EQ(23, ret);
    }
}
BENCHMARK(BenchV2);

void BenchV3(benchmark::State& state) {
    for (auto&& _ : state) {
        const std::string s = "(1+(4+5+2)-3)+(6+8)";

        SolutionV3 sl;
        const int ret = sl.Calculate(s);

        EXPECT_EQ(23, ret);
    }
}
BENCHMARK(BenchV3);
}  // namespace
