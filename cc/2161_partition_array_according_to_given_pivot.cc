// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
 * You are given a 0-indexed integer array nums and an integer pivot. Rearrange
nums such that the following conditions are satisfied:

Every element less than pivot appears before every element greater than pivot.
Every element equal to pivot appears in between the elements less than and
greater than pivot. The relative order of the elements less than pivot and the
elements greater than pivot is maintained. More formally, consider every pi, pj
where pi is the new position of the ith element and pj is the new position of
the jth element. If i < j and both elements are smaller (or larger) than pivot,
then pi < pj. Return nums after the rearrangement.

*/

#include <cstddef>
#include <vector>
using namespace std;

namespace {
class Solution {
   public:
    vector<int> PivotArray(vector<int>& nums, int pivot) {
        vector<int> left;
        vector<int> middle;
        vector<int> right;
        for (auto const& n : nums) {
            if (n < pivot) {
                left.push_back(n);
            } else if (n == pivot) {
                middle.push_back(n);
            } else {
                right.push_back(n);
            }
        }
        for (auto const& q : middle) {
            left.push_back(q);
        }

        for (auto const& q : right) {
            left.push_back(q);
        }

        return left;
    }

    vector<int> PivotArrayV2(vector<int>& nums, int pivot) {
        vector<int> result(nums.size(), 0);
        int left = 0, right = static_cast<int>(nums.size()) - 1;

        for (int i = 0, j = static_cast<int>(nums.size()) - 1;
             i < static_cast<int>(nums.size()); ++i, --j) {
            if (nums[static_cast<size_t>(i)] < pivot) {
                result[static_cast<size_t>(left)] =
                    nums[static_cast<size_t>(i)];
                left++;
            }

            if (nums[static_cast<size_t>(j)] > pivot) {
                result[static_cast<size_t>(right)] =
                    nums[static_cast<size_t>(j)];
                right--;
            }
        }

        while (left <= right) {
            result[static_cast<size_t>(left)] = pivot;
            left++;
        }

        return result;
    }
};
}  // namespace

#include <gtest/gtest.h>

TEST(T0, t1) {
    vector<int> nums = {9, 12, 5, 10, 14, 3, 10};
    int const pivot = 10;
    vector<int> const output = {9, 5, 3, 10, 10, 12, 14};
    Solution sl;
    auto ret = sl.PivotArray(nums, pivot);
    EXPECT_EQ(output, ret);

    ret = sl.PivotArrayV2(nums, pivot);
    EXPECT_EQ(output, ret);
    // Explanation:
    // The elements 9, 5, and 3 are less than the pivot so they are on the left
    // side of the array. The elements 12 and 14 are greater than the pivot so
    // they are on the right side of the array. The relative ordering of the
    // elements less than and greater than pivot is also maintained. [9, 5, 3]
    // and [12, 14] are the respective orderings.
    //
}

TEST(T0, t2) {
    vector<int> nums = {-3, 4, 3, 2};
    int const pivot = 2;
    vector<int> const output = {-3, 2, 4, 3};
    Solution sl;
    auto ret = sl.PivotArray(nums, pivot);
    EXPECT_EQ(output, ret);

    ret = sl.PivotArrayV2(nums, pivot);
    EXPECT_EQ(output, ret);
    // Explanation:
    // The element -3 is less than the pivot so it is on the left side of the
    // array.
    // The elements 4 and 3 are greater than the pivot so they are on the right
    // side of the array. The relative ordering of the elements less than and
    // greater than pivot is also maintained. [-3] and [4, 3] are the respective
    // orderings.
}

int main(int argc, char* argv[]) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
