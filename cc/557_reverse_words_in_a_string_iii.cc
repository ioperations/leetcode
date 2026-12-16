// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/* Given a string s, reverse the order of characters in each word within a
   sentence while still preserving whitespace and initial word order.

*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <stack>
#include <string>
#include <utility>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    string ReverseWordsV1(string s) {
        // TWO POINTER
        // O(1) SPACE
        // IN ONE PASS
        // O(N) TIME
        int current = 0;
        int left = 0;
        int right = 0;
        int const n = static_cast<int>(s.size());
        while (current < n) {
            while (right < n && s[right] != ' ') right++;
            current = right + 1;
            right--;
            while (left < right) {
                swap(s[left], s[right]);
                left++;
                right--;
            }
            left = current;
            right = current;
        }
        return s;
    }
    string ReverseWords(const string& s) {
        // pass
        string ret;
        stack<char> stack;

        int const size = static_cast<int>(s.size());

        for (int i = 0; i < size; i++) {
            if (s[i] == ' ') {
                while (stack.size()) {
                    ret += stack.top();
                    stack.pop();
                }
                ret += ' ';
                continue;
            }
            stack.push(s[i]);
        }
        while (stack.size()) {
            ret += stack.top();
            stack.pop();
        }

        return ret;
    }
};

TEST(ReverseWordsInAStringIii, t1) {
    string const s = "Let's take LeetCode contest";
    string const output = "s'teL ekat edoCteeL tsetnoc";
    Solution sl;
    auto const ret = sl.ReverseWords(s);
    EXPECT_EQ(output, ret);
}

TEST(ReverseWordsInAStringIii, t2) {
    string const s = "God Ding";
    string const output = "doG gniD";
    Solution sl;
    auto const ret = sl.ReverseWords(s);
    EXPECT_EQ(output, ret);
}

static void BenchMarkStack(benchmark::State& state) {
    string const s = "Let's take LeetCode contest";
    Solution sl;
    string const output = "s'teL ekat edoCteeL tsetnoc";
    for (auto&& _ : state) {
        auto const ret = sl.ReverseWords(s);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchMarkStack);

static void BenchMarkTwoPointer(benchmark::State& state) {
    string const s = "Let's take LeetCode contest";
    Solution sl;
    string const output = "s'teL ekat edoCteeL tsetnoc";
    for (auto&& _ : state) {
        auto const ret = sl.ReverseWordsV1(s);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchMarkTwoPointer);

}  // namespace
