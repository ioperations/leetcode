// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Find all valid combinations of k numbers that sum up to n such that the
following conditions are true:

Only numbers 1 through 9 are used.
Each number is used at most once.
Return a list of all possible valid combinations. The list must not contain the
same combination twice, and the combinations may be returned in any order.
*/

#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    struct Limits {
        int m_k = 0;
        int m_n = 0;
    };

    vector<vector<int>> CombinationSum3(int k, int n) {
        std::vector<std::vector<int>> ans;
        Limits const limits{k, n};
        Process(ans, {}, 0, 1, limits);
        return ans;
    }

    void Process(std::vector<std::vector<int>>& ans, std::vector<int> temp,
                 int sum, int index, const Limits& limits) {
        if (sum == limits.m_n &&
            static_cast<int>(temp.size()) == limits.m_k) {
            ans.push_back(temp);
            return;
        }
        if (sum > limits.m_n || static_cast<int>(temp.size()) > limits.m_k) {
            return;
        }
        for (int i = index; i <= 9; ++i) {
            temp.push_back(i);
            Process(ans, temp, sum + i, i + 1, limits);
            temp.pop_back();
        }
    }
};

TEST(ConbinationSumIii, t1) {
    int const k = 3, n = 7;
    std::vector<vector<int>> const output = {{1, 2, 4}};

    Solution sl;
    auto const ret = sl.CombinationSum3(k, n);
    // Explanation:
    EXPECT_EQ(output, ret);

    /* 1 + 2 + 4 = 7 */
    /* There are no other valid combinations. */
}
TEST(ConbinationSumIii, t2) {
    int const k = 3, n = 9;
    std::vector<vector<int>> const output = {{1, 2, 6}, {1, 3, 5}, {2, 3, 4}};
    Solution sl;
    auto const ret = sl.CombinationSum3(k, n);
    EXPECT_EQ(output, ret);

    /* Explanation: */
    /* 1 + 2 + 6 = 9 */
    /* 1 + 3 + 5 = 9 */
    /* 2 + 3 + 4 = 9 */
    /* There are no other valid combinations. */
}

TEST(ConbinationSumIii, t3) {
    int const k = 4, n = 1;
    std::vector<vector<int>> const output = {};
    Solution sl;
    auto const ret = sl.CombinationSum3(k, n);

    EXPECT_EQ(output, ret);
    // Explanation: There are no valid combinations.
    // Using 4 different numbers in the range [1,9], the smallest sum we can get
    // is 1+2+3+4 = 10 and since 10 > 1, there are no valid combination.
}

}  // namespace
