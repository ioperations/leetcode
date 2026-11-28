// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Given two strings s and t, return true if t is an anagram of s, and false
otherwise.

An Anagram is a word or phrase formed by rearranging the letters of a different
word or phrase, typically using all the original letters exactly once.

*/
#include <algorithm>
#include <string>
#include <utility>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    [[nodiscard]] bool IsAnagram(string s, string t) const {
        sort(s.begin(), s.end());
        sort(t.begin(), t.end());
        return s == t;
    }
};

TEST(validV, t1) {
    string s = "anagram", t = "nagaram";
    bool const output = true;
    Solution const sl;
    bool const ret = sl.IsAnagram(std::move(s), std::move(t));
    EXPECT_EQ(output, ret);
}

TEST(validV, t2) {
    string s = "rat", t = "car";
    bool const output = false;
    Solution const sl;
    bool const ret = sl.IsAnagram(std::move(s), std::move(t));
    EXPECT_EQ(output, ret);
}

}  // namespace
