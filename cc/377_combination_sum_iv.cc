// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {
class Solution {
   private:
    int Combination(vector<int>& nums, int target, vector<int>& dp) {
        if (target == 0) return 1;
        if (target < 0) return 0;

        if (dp.at(target) != -1) return dp.at(target);
        int ans = 0;
        for (int i = 0; i < static_cast<int>(nums.size()); i++) {
            ans += Combination(nums, target - nums.at(i), dp);
        }

        return dp.at(target) = ans;
    }

   public:
    int CombinationSum4(vector<int>& nums, int target) {
        vector<int> dp(1001, -1);
        return Combination(nums, target, dp);
    }
    int m_ans = 0;

    int CombinationSum4V1(vector<int>& nums, int tar) {
        if (nums.empty()) return 0;

        vector<unsigned int> dp(tar + 1, 0);
        dp.at(0) = 1;

        for (int i = 1; i < tar + 1; i++) {
            for (auto const num : nums) {
                if (i - num >= 0) dp.at(i) = dp.at(i) + dp.at(i - num);
            }
        }
        return static_cast<int>(dp.at(tar));
    }

   public:
    int CombinationSum4V2(vector<int>& nums, int tar) {
        return Backtrack(nums, tar, 0);
    }

   private:
    int Backtrack(const vector<int>& nums, int tar, int index) {
        if (index >= static_cast<int>(nums.size())) return 0;
        if (tar == 0) return 1;

        int ans = 0;

        for (int i = 0; i < static_cast<int>(nums.size()); i++) {
            if (tar - nums.at(i) >= 0) {
                tar -= nums.at(i);

                ans += Backtrack(nums, tar, i);

                tar += nums.at(i);
            }
        }

        return ans;
    }
};

TEST(CombinationSumIv, t1) {
    vector<int> nums = {1, 2, 3};
    int const target = 4;
    Solution sl;
    /*
        The possible combination ways are:
        (1, 1, 1, 1)
        (1, 1, 2)
        (1, 2, 1)
        (1, 3)
        (2, 1, 1)
        (2, 2)
        (3, 1)
        Note that different sequences are counted as different combinations.
    */

    int const ret = sl.CombinationSum4(nums, target);
    EXPECT_EQ(7, ret);
}

TEST(CombinationSumIv, t2) {
    vector<int> nums = {9};
    int const target = 3;
    Solution sl;

    int const ret = sl.CombinationSum4(nums, target);
    EXPECT_EQ(0, ret);
}

TEST(CombinationSumIvV2, t1) {
    vector<int> nums = {1, 2, 3};
    int const target = 4;
    Solution sl;
    /*
        The possible combination ways are:
        (1, 1, 1, 1)
        (1, 1, 2)
        (1, 2, 1)
        (1, 3)
        (2, 1, 1)
        (2, 2)
        (3, 1)
        Note that different sequences are counted as different combinations.
    */

    int const ret = sl.CombinationSum4V1(nums, target);
    EXPECT_EQ(7, ret);
}

TEST(CombinationSumIvV2, t2) {
    vector<int> nums = {9};
    int const target = 3;
    Solution sl;

    int const ret = sl.CombinationSum4V1(nums, target);
    EXPECT_EQ(0, ret);
}

TEST(CombinationSumIvV3, t1) {
    vector<int> nums = {1, 2, 3};
    int const target = 4;
    Solution sl;
    /*
        The possible combination ways are:
        (1, 1, 1, 1)
        (1, 1, 2)
        (1, 2, 1)
        (1, 3)
        (2, 1, 1)
        (2, 2)
        (3, 1)
        Note that different sequences are counted as different combinations.
    */

    int const ret = sl.CombinationSum4V2(nums, target);
    EXPECT_EQ(7, ret);
}

TEST(CombinationSumIvV3, t2) {
    vector<int> nums = {9};
    int const target = 3;
    Solution sl;

    int const ret = sl.CombinationSum4V2(nums, target);
    EXPECT_EQ(0, ret);
}

}  // namespace
