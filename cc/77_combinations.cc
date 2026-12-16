// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given two integers n and k, return all possible combinations of k numbers out
of the range [1, n].

You may return the answer in any order.

*/

#include <cstddef>
#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {
class Solution {
   public:
    struct Ctx {
        int m_n = 0;
        vector<int> m_nums;
        vector<int> m_v;
        vector<vector<int>> m_ans;
    };

    void Fn(int i, int k, Ctx& ctx) {
        // base case
        if (i > ctx.m_n || k == 0) {
            if (k == 0) ctx.m_ans.push_back(ctx.m_v);
            return;
        }

        // pick up the element
        ctx.m_v.push_back(ctx.m_nums[static_cast<size_t>(i)]);
        Fn(i + 1, k - 1, ctx);
        ctx.m_v.pop_back();

        // dont pick up the element
        Fn(i + 1, k, ctx);
    }
    vector<vector<int>> Combine(int n, int k) {
        Ctx ctx;
        ctx.m_n = n;
        ctx.m_nums.resize(static_cast<size_t>(n) + 1, 0);
        for (int i = 1; i <= n; i++) {
            ctx.m_nums[static_cast<size_t>(i)] = i;
        }
        Fn(1, k, ctx);
        return ctx.m_ans;
    }
};

#include <set>

TEST(Combinations, t1) {
    int const n = 4;
    int const k = 2;
    vector<vector<int>> o{
        {2, 4}, {3, 4}, {2, 3}, {1, 2}, {1, 3}, {1, 4},
    };
    std::set<vector<int>> const o_set(o.begin(), o.end());
    Solution sl;
    auto ret = sl.Combine(n, k);

    set<vector<int>> const ret_set(ret.begin(), ret.end());
    EXPECT_EQ(o_set, ret_set);
}
TEST(Combinations, t2) {
    int const n = 1;
    int const k = 1;
    vector<vector<int>> o{{1}};
    std::set<vector<int>> const o_set(o.begin(), o.end());
    Solution sl;
    auto ret = sl.Combine(n, k);

    set<vector<int>> const ret_set(ret.begin(), ret.end());
    EXPECT_EQ(o_set, ret_set);
}

}  // namespace
