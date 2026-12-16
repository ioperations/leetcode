// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/// 这个题目考验的是对 编译器 的 表达式 执行的过程
/// 中缀表达式 转为 后缀表达式
#include <cctype>
#include <stack>
#include <string>

#include "gtest/gtest.h"

using namespace std;

namespace {

int pos = 0;  // NOLINT cppcoreguidelines-avoid-non-const-global-variables

// Combines num with the top of the value stack using the pending operator flag.
void ApplyFlag(stack<int>& stk, char flag, int num) {
    switch (flag) {
        case '+': {
            stk.push(num);
            break;
        }
        case '-': {
            stk.push(-num);
            break;
        }
        case '*': {
            stk.top() *= num;
            break;
        }
        case '/': {
            // the problem guarantees valid expressions; the guard just
            // keeps the division total for malformed input
            if (num != 0) {
                stk.top() /= num;
            }
            break;
        }
    }
}

int Result(const string& data) {
    int num = 0;
    char flag = '+';
    stack<int> stk;
    int const len = static_cast<int>(data.length());
    while (pos < len) {
        if (data[pos] == '(') {
            ++pos;
            num = Result(data);
        }
        while (pos < len && isdigit(static_cast<unsigned char>(data[pos]))) {
            num = num * 10 + data[pos] - '0';
            ++pos;
        }
        ApplyFlag(stk, flag, num);
        num = 0;
        if (pos < len) {
            flag = data[pos];
        }
        if (pos < len && data[pos] == ')') {
            ++pos;
            break;
        }
        ++pos;
    }
    int sum = 0;
    while (!stk.empty()) {
        sum += stk.top();
        stk.pop();
    }
    return sum;
}

TEST(XNiukeHj54V2, t2) {
    pos = 0;
    const char* s = "400+5";
    int const ret = Result(s);
    EXPECT_EQ(405, ret);
}

TEST(XNiukeHj54V2, t3) {
    pos = 0;
    const char* s = "4*(2+5)";
    int const ret = Result(s);
    EXPECT_EQ(28, ret);
}

TEST(XNiukeHj54V2, t4) {
    pos = 0;
    const char* s = "4*(2+(5-7))";
    int const ret = Result(s);
    EXPECT_EQ(0, ret);
}

TEST(XNiukeHj54V2, t5) {
    pos = 0;
    const char* s = "(2+(5-7))*(-4)";
    int const ret = Result(s);
    EXPECT_EQ(0, ret);
}
}  // namespace
