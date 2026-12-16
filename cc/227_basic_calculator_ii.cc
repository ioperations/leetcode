// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given a string s which represents an expression, evaluate this expression and
return its value.

The integer division should truncate toward zero.

You may assume that the given expression is always valid. All intermediate
results will be in the range of [-231, 231 - 1].

Note: You are not allowed to use any built-in function which evaluates strings
as mathematical expressions, such as eval().*/
#include <stack>
#include <string>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    int Calculate(string s) {
        int const len = RemoveSpaces(s);
        // the multiplicative pass leaves only +/- operands in `values`
        std::stack<int> values;
        std::stack<char> op;
        EvaluateTermPass(values, op, s, len);
        return FoldAdditive(values, op);
    }

   private:
    // compacts s in place, removing all spaces; returns the new length
    static int RemoveSpaces(string& s) {
        int i = 0;
        for (int j = 0; j < static_cast<int>(s.size()); j++) {
            if (s[j] != ' ') {
                s[i++] = s[j];
            }
        }
        s = s.substr(0, i);
        return i;
    }

    // reads the non-negative number starting at s[j] and leaves j on its
    // last digit so the caller's loop advances past it
    static int ParseNumber(const string& s, int& j, int len) {
        int val = 0;
        while (j < len && s[j] <= '9' and s[j] >= '0') {
            val *= 10;
            val += static_cast<int>(s[j] - '0');
            j++;
        }
        j--;
        return val;
    }

    // one pass: '*' and '/' are folded against the previous value
    // immediately, '+'/'-' operators are deferred to FoldAdditive()
    static void EvaluateTermPass(std::stack<int>& values, std::stack<char>& op,
                                 const string& s, int len) {
        for (int j = 0; j < len; j++) {
            int const ch = s[j];
            if (ch == '+' or ch == '-') {
                op.push(static_cast<char>(ch));
            } else if (ch == '/' or ch == '*') {
                int const lastval = values.top();
                values.pop();
                j++;
                int const nextval = ParseNumber(s, j, len);
                if (ch == '/') {
                    // the problem guarantees valid expressions; the guard
                    // just keeps the division total for malformed input
                    values.push(nextval != 0 ? lastval / nextval : 0);
                } else {
                    values.push(lastval * nextval);
                }
            } else {
                values.push(ParseNumber(s, j, len));
            }
        }
    }

    static int FoldAdditive(std::stack<int>& values, std::stack<char>& op) {
        int ans = 0;
        while (!op.empty()) {
            int const b = values.top();
            values.pop();
            char const ch = op.top();
            op.pop();
            if (ch == '+') {
                ans += b;
            } else {
                ans -= b;
            }
        }
        ans += values.top();
        return ans;
    }
};

TEST(BasicCalculatorIi, t1) {
    string const s = "3+2*2";
    int const output = 7;
    Solution sl;
    int const ret = sl.Calculate(s);
    EXPECT_EQ(output, ret);
}

TEST(BasicCalculatorIi, t2) {
    string const s = " 3/2 ";
    int const output = 1;
    Solution sl;
    int const ret = sl.Calculate(s);
    EXPECT_EQ(output, ret);
}

TEST(BasicCalculatorIi, t3) {
    string const s = " 3+5 / 2 ";
    int const output = 5;
    Solution sl;
    int const ret = sl.Calculate(s);
    EXPECT_EQ(output, ret);
}

}  // namespace
