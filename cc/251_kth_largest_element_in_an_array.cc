// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given an integer array nums and an integer k, return the kth largest element
in the array.

Note that it is the kth largest element in the sorted order, not the kth
distinct element.*/

#include <queue>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    int FindKthLargest(vector<int>& nums, int k) {
        priority_queue<int> q;
        for (auto const& ptr : nums) {
            q.push(ptr);
        }

        for (int i = 0; i < k - 1; i++) {
            q.pop();
        }
        return q.top();
    }
};

TEST(KthLargestElementInAnArray, t1) {
    std::vector<int> v{3, 2, 1, 5, 6, 4};
    int const k = 2;
    Solution sl;
    int const ret = sl.FindKthLargest(v, k);
    EXPECT_EQ(5, ret);
}

TEST(KthLargestElementInAnArray, t2) {
    std::vector<int> v{3, 2, 3, 1, 2, 4, 5, 5, 6};
    int const k = 4;
    Solution sl;
    int const ret = sl.FindKthLargest(v, k);
    EXPECT_EQ(4, ret);
}

}  // namespace
