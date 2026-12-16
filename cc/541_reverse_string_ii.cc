// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Given a string s and an integer k, reverse the first k characters for every 2k
characters counting from the start of the string.

If there are fewer than k characters left, reverse all of them. If there are
less than 2k but greater than or equal to k characters, then reverse the first k
characters and leave the other as original.
*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <algorithm>
#include <cstddef>
#include <stack>
#include <string>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    string ReverseStr(string s, int k) {
        // pass

        for (int i = 0; i < static_cast<int>(s.size()); i += 2 * k) {
            ReverseStr(s, i, i + k - 1);
        }

        return s;
    }

    string ReverseStrV2(std::string s, int k) {
        if (k >= static_cast<int>(s.length())) {
            reverse(s.begin(), s.end());
            return s;
        }
        int q = 0;
        for (int i = 0; i < static_cast<int>(s.length()); i += k) {
            if (q % 2 == 0) {
                if (i + k < static_cast<int>(s.length())) {
                    reverse(s.begin() + i, s.begin() + i + k);
                } else {
                    reverse(s.begin() + i, s.end());
                }
            }
            q++;
        }
        return s;
    }

    void ReverseStr(string& s, int start, int end) {
        if (start >= static_cast<int>(s.size())) {
            return;
        }
        // pass
        std::stack<char> stack;
        for (int i = start; i < (end + 1) && i < static_cast<int>(s.size());
             i++) {
            stack.push(s[static_cast<size_t>(i)]);
        }

        for (int i = start; i < end + 1 && i < static_cast<int>(s.size());
             i++) {
            s[static_cast<size_t>(i)] = stack.top();
            stack.pop();
        }
    }
};

TEST(ReverseStringIi, t1) {
    std::string const s = "abcdefg";
    int const k = 2;
    std::string const output = "bacdfeg";
    Solution sl;
    auto const ret = sl.ReverseStr(s, k);
    EXPECT_EQ(output, ret);
}

TEST(ReverseStringIiV2, t1) {
    std::string const s = "abcdefg";
    int const k = 2;
    std::string const output = "bacdfeg";
    Solution sl;
    auto const ret = sl.ReverseStrV2(s, k);
    EXPECT_EQ(output, ret);
}

TEST(ReverseStringIi, t2) {
    std::string const s = "abcd";
    int const k = 2;
    std::string const output = "bacd";
    Solution sl;
    auto const ret = sl.ReverseStr(s, k);

    EXPECT_EQ(output, ret);
}
TEST(ReverseStringIiV2, t2) {
    std::string const s = "abcd";
    int const k = 2;
    std::string const output = "bacd";
    Solution sl;
    auto const ret = sl.ReverseStrV2(s, k);

    EXPECT_EQ(output, ret);
}

static void BenchV1(benchmark::State& state) {
    std::string const s = "abcd";
    int const k = 2;
    std::string const output = "bacd";
    Solution sl;

    for (auto&& _ : state) {
        auto const ret = sl.ReverseStr(s, k);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchV1);
static void BenchV2(benchmark::State& state) {
    std::string const s = "abcd";
    int const k = 2;
    std::string const output = "bacd";
    Solution sl;

    for (auto&& _ : state) {
        auto const ret = sl.ReverseStrV2(s, k);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchV2);

}  // namespace
