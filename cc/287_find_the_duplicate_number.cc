// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given an array of integers nums containing n + 1 integers where each integer
is in the range [1, n] inclusive.

There is only one repeated number in nums, return this repeated number.

You must solve the problem without modifying the array nums and uses only
constant extra space.*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <vector>

#include "gtest/gtest.h"

namespace {
class Solution {
   public:
    int FindDuplicate(std::vector<int>& nums) {
        int const n = static_cast<int>(nums.size());
        int min = 1, max = n - 1;
        while (min != max) {
            int const mid = (min + max) / 2;
            int count = 0;

            for (auto const k : nums) {
                if (k <= mid) {
                    count++;
                }
            }

            if (count <= mid) {
                min = mid + 1;
            } else {
                max = mid;
            }
        }
        return min;
    }
    int FindDuplicateV1(std::vector<int>& nums) {
        int slow = nums[0];
        int fast = nums[nums[0]];
        while (slow != fast) {
            slow = nums[slow];
            fast = nums[nums[fast]];
        }
        slow = 0;
        while (slow != fast) {
            slow = nums[slow];
            fast = nums[fast];
        }
        return slow;
    }
};

TEST(FindTheDuplicateNumber, t1) {
    std::vector<int> v{1, 3, 4, 2, 2};

    int const i = 2;
    Solution sll;
    int const ret = sll.FindDuplicate(v);
    EXPECT_EQ(i, ret);
}

TEST(FindTheDuplicateNumber, t2) {
    std::vector<int> v{3, 1, 3, 4, 2};

    int const i = 3;
    Solution sll;
    int const ret = sll.FindDuplicate(v);
    EXPECT_EQ(i, ret);
}

TEST(FindTheDuplicateNumberV2, t1) {
    std::vector<int> v{1, 3, 4, 2, 2};

    int const i = 2;
    Solution sll;
    int const ret = sll.FindDuplicateV1(v);
    EXPECT_EQ(i, ret);
}

TEST(FindTheDuplicateNumberV2, t2) {
    std::vector<int> v{3, 1, 3, 4, 2};

    int const i = 3;
    Solution sll;
    int const ret = sll.FindDuplicateV1(v);
    EXPECT_EQ(i, ret);
}
static void BenchMarkV0(benchmark::State& state) {
    for (auto&& _ : state) {
        std::vector<int> v{3, 1, 3, 4, 2};

        int const i = 3;
        Solution sll;
        int const ret = sll.FindDuplicate(v);
        EXPECT_EQ(i, ret);
    }
}
BENCHMARK(BenchMarkV0);

static void BenchMarkV1(benchmark::State& state) {
    for (auto&& _ : state) {
        std::vector<int> v{3, 1, 3, 4, 2};

        int const i = 3;
        Solution sll;
        int const ret = sll.FindDuplicateV1(v);
        EXPECT_EQ(i, ret);
    }
}
BENCHMARK(BenchMarkV1);

}  // namespace
