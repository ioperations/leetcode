// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given a sorted integer array arr, two integers k and x, return the k closest
integers to x in the array. The result should also be sorted in ascending order.

An integer a is closer to x than an integer b if:

|a - x| < |b - x|, or
|a - x| == |b - x| and a < b*/
#include <algorithm>
#include <cstdlib>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    vector<int> FindClosestElements(vector<int>& arr, int k, int x) {
        auto const iter = lower_bound(arr.begin(), arr.end(), x);
        int j = static_cast<int>(iter - arr.begin());
        int i = j - 1;
        vector<int> ans;
        int const n = static_cast<int>(arr.size());

        while (i >= 0 && j < n && static_cast<int>(ans.size()) < k) {
            if (abs(x - arr.at(i)) <= abs(x - arr.at(j))) {
                ans.push_back(arr.at(i));
                i--;
            } else {
                ans.push_back(arr.at(j));
                j++;
            }
        }

        while (i >= 0 && ans.size() < k) {
            ans.push_back(arr.at(i));
            i--;
        }

        while (j < n && static_cast<int>(ans.size()) < k) {
            ans.push_back(arr[j]);
            j++;
        }
        sort(ans.begin(), ans.end());
        return ans;
    }
};

TEST(FindKClosestElements, t1) {
    vector<int> arr = {1, 2, 3, 4, 5};
    int const k = 4, x = 3;
    vector<int> const output = {1, 2, 3, 4};
    Solution sl;
    auto const ret = sl.FindClosestElements(arr, k, x);
    EXPECT_EQ(output, ret);
};

TEST(FindKClosestElements, t2) {
    vector<int> arr = {1, 2, 3, 4, 5};
    int const k = 4, x = -1;
    vector<int> const output = {1, 2, 3, 4};
    Solution sl;
    auto const ret = sl.FindClosestElements(arr, k, x);
    EXPECT_EQ(output, ret);
};
}  // namespace
