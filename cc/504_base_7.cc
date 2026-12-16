// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Given an integer num, return a string of its base 7 representation.

*/

#include <string>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    string ConvertToBase7(int num) {
        std::string ret;
        if (num < 0) {
            return "-" + ConvertToBase7(-num);
        }
        while (num != 0) {
            int const left = num % 7;
            ret.insert(0, std::to_string(left));
            num = num / 7;
        }
        return ret;
    }
};

TEST(Base7, t1) {
    int const num = 100;
    string const output = "202";
    Solution sl;
    auto const ret = sl.ConvertToBase7(num);
    EXPECT_EQ(output, ret);
}

TEST(Base7, t2) {
    int const num = -7;
    string const output = "-10";
    Solution sl;
    auto const ret = sl.ConvertToBase7(num);
    EXPECT_EQ(output, ret);
}

}  // namespace
