// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given an array nums. We define a running sum of an array as runningSum[i] =
sum(nums[0]…nums[i]).

Return the running sum of nums.*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <cstddef>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {

class Solution {
   public:
    vector<int> RunningSum(vector<int>& nums) const {
        int presum = 0;
        for (auto& ptr : nums) {
            ptr = ptr + presum;
            presum = ptr;
        }
        return nums;
    }
    vector<int> RunningSumV1(vector<int>& nums) const {
        for (size_t i = 1; i < nums.size(); i++) {
            nums[i] += nums[i - 1];
        }
        return nums;
    }
};

TEST(RunningSumOf1dArray, t1) {
    std::vector<int> p{1, 2, 3, 4};
    std::vector<int> const output{1, 3, 6, 10};

    Solution const sl;
    auto const ret = sl.RunningSum(p);
    EXPECT_EQ(output, ret);
}

TEST(RunningSumOf1dArray, t2) {
    std::vector<int> p{1, 1, 1, 1, 1};
    std::vector<int> const output{1, 2, 3, 4, 5};

    Solution const sl;
    auto const ret = sl.RunningSum(p);
    EXPECT_EQ(output, ret);
}

TEST(RunningSumOf1dArray, t3) {
    std::vector<int> p{3, 1, 2, 10, 1};
    std::vector<int> const output{3, 4, 6, 16, 17};

    Solution const sl;
    auto const ret = sl.RunningSum(p);
    EXPECT_EQ(output, ret);
}

static void BenchV1(benchmark::State& state) {
    for (auto&& _ : state) {
        std::vector<int> p{3, 1, 2, 10, 1};
        std::vector<int> const output{3, 4, 6, 16, 17};

        Solution const sl;
        auto const ret = sl.RunningSum(p);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchV1);

static void BenchV2(benchmark::State& state) {
    for (auto&& _ : state) {
        std::vector<int> p{3, 1, 2, 10, 1};
        std::vector<int> const output{3, 4, 6, 16, 17};

        Solution const sl;
        auto const ret = sl.RunningSumV1(p);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchV2);

}  // namespace
