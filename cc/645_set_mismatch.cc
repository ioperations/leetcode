// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
You have a set of integers s, which originally contains all the numbers from 1
to n. Unfortunately, due to some error, one of the numbers in s got duplicated
to another number in the set, which results in repetition of one number and loss
of another number.

You are given an integer array nums representing the data status of this set
after the error.

Find the number that occurs twice and the number that is missing and return them
in the form of an array.
*/

#include <cstddef>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    vector<int> FindErrorNums(vector<int>& nums) {
        std::size_t const n = nums.size();
        vector<int> arr(n + 1, 0);
        vector<int> vec;

        for (auto const i : nums) {
            arr.at(i)++;
        }

        for (std::size_t i = 1; i < n + 1; i++) {
            if (arr.at(i) > 1) vec.push_back(static_cast<int>(i));
        }
        for (std::size_t i = 1; i < n + 1; i++) {
            if (arr.at(i) == 0) vec.push_back(static_cast<int>(i));
        }
        return vec;
    }
};

TEST(setV, t1) {
    vector<int> nums = {1, 2, 2, 4};
    vector<int> const output = {2, 3};

    Solution sl;
    auto const ret = sl.FindErrorNums(nums);
    EXPECT_EQ(output, ret);
}

TEST(setV, t2) {
    vector<int> nums = {1, 1};

    vector<int> const output = {1, 2};
    Solution sl;
    auto const ret = sl.FindErrorNums(nums);
    EXPECT_EQ(output, ret);
}

}  // namespace
