// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
    Given a circular integer array nums (i.e., the next element of
   nums[nums.length
    - 1] is nums[0]), return the next greater number for every element in nums.

    The next greater number of a number x is the first greater number to its
    traversing-order next in the array, which means you could search circularly
   to find its next greater number. If it doesn't exist, return -1 for this
   number.


*/

#include <cstddef>
#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {
class Solution {
   public:
    vector<int> NextGreaterElements(vector<int>& nums) {
        // pass
        int const size = static_cast<int>(nums.size());
        vector<int> ret(static_cast<size_t>(size), -1);
        vector<int> copy(nums.begin(), nums.end());

        nums.insert(nums.end(), copy.begin(), copy.end());

        for (int i = 0; i < size; i++) {
            for (int j = 1; j < size; j++) {
                if (nums.at(static_cast<size_t>(i + j)) >
                    nums.at(static_cast<size_t>(i))) {
                    ret.at(static_cast<size_t>(i)) =
                        nums.at(static_cast<size_t>(i + j));
                    break;
                }
            }
        }
        return ret;
    }
};

TEST(NextGreaterElementIi, t1) {
    vector<int> nums = {1, 2, 1};
    vector<int> const output = {2, -1, 2};
    Solution sl;
    auto const ret = sl.NextGreaterElements(nums);
    EXPECT_EQ(output, ret);
    // Explanation: The first 1's next greater number is 2;
    // The number 2 can't find next greater number.
    // The second 1's next greater number needs to search circularly, which is
    // also 2.
}

TEST(NextGreaterElementIi, t2) {
    vector<int> nums = {1, 2, 3, 4, 3};
    vector<int> const output = {2, 3, 4, -1, 4};
    Solution sl;
    auto const ret = sl.NextGreaterElements(nums);
    EXPECT_EQ(output, ret);
}

}  // namespace
