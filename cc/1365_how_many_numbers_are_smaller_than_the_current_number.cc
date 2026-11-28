// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given the array nums, for each nums[i] find out how many numbers in the array
are smaller than it. That is, for each nums[i] you have to count the number of
valid j's such that j != i and nums[j] < nums[i].

Return the answer in an array.*/

#include <algorithm>
#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {
class Solution {
   public:
    vector<int> SmallerNumbersThanCurrent(vector<int>& nums) {
        vector<int> s(101, -1);
        vector<int> f = nums;
        sort(nums.begin(), nums.end());
        for (int i = 0; i < static_cast<int>(nums.size()); i++) {
            if (s.at(nums.at(i)) == -1) {
                s.at(nums.at(i)) = i;
            }
        }
        for (int& i : f) {
            i = s.at(i);
        }
        return f;
    }
};

TEST(HowManyNumbersAreSmallerThanTheCurrentNumber, t1) {
    std::vector<int> nums{8, 1, 2, 2, 3};
    std::vector<int> const output{4, 0, 1, 1, 3};
    Solution sl;
    auto const ret = sl.SmallerNumbersThanCurrent(nums);
    EXPECT_EQ(output, ret);
}

TEST(HowManyNumbersAreSmallerThanTheCurrentNumber, t2) {
    std::vector<int> nums{6, 5, 4, 8};
    std::vector<int> const output{2, 1, 0, 3};
    Solution sl;
    auto const ret = sl.SmallerNumbersThanCurrent(nums);
    EXPECT_EQ(output, ret);
}

TEST(HowManyNumbersAreSmallerThanTheCurrentNumber, t3) {
    std::vector<int> nums{7, 7, 7, 7};
    std::vector<int> const output{0, 0, 0, 0};
    Solution sl;
    auto const ret = sl.SmallerNumbersThanCurrent(nums);
    EXPECT_EQ(output, ret);
}

}  // namespace
