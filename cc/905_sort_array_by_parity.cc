// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*

Given an integer array nums, move all the even integers at the beginning of the
array followed by all the odd integers.

Return any array that satisfies this condition.

*/

#include <queue>
#include <set>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
    struct Fun {
        bool operator()(int a, int b) {
            if (a % 2 == 0 && b % 2 == 0) {
                return false;
            }
            if (a % 2 == 0 && b % 2 != 0) {
                return false;
            }
            if (a % 2 != 0 && b % 2 == 0) {
                return true;
            }
            if (a % 2 != 0 && b % 2 != 0) {
                return false;
            }
            return false;
        }
    };

   public:
    vector<int> SortArrayByParity(vector<int>& nums) {
        priority_queue<int, std::vector<int>, Fun> q;

        for (auto const& ptr : nums) {
            q.push(ptr);
        }

        int i = 0;
        while (q.size()) {
            nums.at(i) = q.top();
            i++;
            q.pop();
        }

        return nums;
    }
};

class SolutionV2 {
   public:
    vector<int> SortArrayByParity(vector<int>& nums) {
        int const n = static_cast<int>(nums.size());

        int last_odd_index = -1;

        for (int i = 0; i < n; i++) {
            if (nums.at(i) % 2 == 0 and last_odd_index != -1) {
                swap(nums.at(last_odd_index), nums.at(i));
                last_odd_index++;
            }

            if (nums.at(i) % 2 != 0 and last_odd_index == -1) {
                last_odd_index = i;
            }
        }

        return nums;
    }
};

TEST(SortArrayByParity, t1) {
    std::vector<int> nums = {3, 1, 2, 4};
    std::set<std::vector<int>> const output = {
        {4, 2, 3, 1}, {2, 4, 1, 3}, {4, 2, 1, 3}, {2, 4, 3, 1}};
    Solution sl;
    auto const ret = sl.SortArrayByParity(nums);

    EXPECT_TRUE(output.count(ret) == true);
}

TEST(SortArrayByParityV2, t1) {
    std::vector<int> nums = {3, 1, 2, 4};
    std::set<std::vector<int>> const output = {
        {4, 2, 3, 1}, {2, 4, 1, 3}, {4, 2, 1, 3}, {2, 4, 3, 1}};
    SolutionV2 sl;
    auto const ret = sl.SortArrayByParity(nums);

    EXPECT_TRUE(output.count(ret) == true);
}

TEST(SortArrayByParity, t2) {
    std::vector<int> nums = {0};
    std::vector<int> const output = {0};
    Solution sl;
    auto const ret = sl.SortArrayByParity(nums);

    EXPECT_EQ(output, ret);
}

TEST(SortArrayByParityV2, t2) {
    std::vector<int> nums = {0};
    std::vector<int> const output = {0};
    SolutionV2 sl;
    auto const ret = sl.SortArrayByParity(nums);

    EXPECT_EQ(output, ret);
}
}  // namespace
