// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
You are a hiker preparing for an upcoming hike. You are given heights, a 2D
array of size rows x columns, where heights[row][col] represents the height of
cell (row, col). You are situated in the top-left cell, (0, 0), and you hope to
travel to the bottom-right cell, (rows-1, columns-1) (i.e., 0-indexed). You can
move up, down, left, or right, and you wish to find a route that requires the
minimum effort.

A route's effort is the maximum absolute difference in heights between two
consecutive cells of the route.

Return the minimum effort required to travel from the top-left cell to the
bottom-right cell.
*/

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <map>
#include <queue>
#include <set>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    struct PathCtx {
        vector<vector<int>>* m_heights = nullptr;
        std::map<std::pair<int, int>, int> m_cache;
        std::set<std::pair<int, int>> m_visiting;
        int m_m = 0;
        int m_n = 0;
    };

    int MinimumEffortPath(vector<vector<int>>& heights) {
        // pass
        /*
            rows == heights.length
            columns == heights[i].length
            1 <= rows, columns <= 100
            1 <= heights[i][j] <= 106
        */
        int const m = static_cast<int>(heights.size());
        int const n = static_cast<int>(heights[0].size());

        // int direction[]{-2, -1, 0, 1, 2};  // 左　下　初始化　上　右

        PathCtx ctx{&heights, {}, {}, m, n};
        ctx.m_cache[make_pair(m - 1, n - 1)] = 0;
        return Search(0, 0, 0, ctx);
    }

   private:
    int Search(int i, int j, int direction_t, PathCtx& ctx) {
        if (ctx.m_cache.count(make_pair(i, j))) {
            return ctx.m_cache[make_pair(i, j)];
        }
        if (ctx.m_visiting.count(make_pair(i, j))) {
            return std::numeric_limits<int>::max();
        }

        ctx.m_visiting.emplace(i, j);

        int const inf = std::numeric_limits<int>::max();
        int candidate1 = inf;
        int candidate2 = inf;
        int candidate3 = inf;
        int candidate4 = inf;
        auto const here = make_pair(i, j);

        if (i < (ctx.m_m - 1) && direction_t != 1) {
            // 向下走
            candidate1 = Relax(here, i + 1, j, -1, ctx);
        }
        if (i > 1 && direction_t != -1) {
            // 向上走
            candidate2 = Relax(here, i - 1, j, 1, ctx);
        }
        if (j < (ctx.m_n - 1) && direction_t != -2) {
            // 向右走
            candidate3 = Relax(here, i, j + 1, 2, ctx);
        }
        if (j > 1 && direction_t != 2) {
            // 向左走
            candidate4 = Relax(here, i, j - 1, -2, ctx);
        }

        int const ret =
            std::min({candidate1, candidate2, candidate3, candidate4});

        ctx.m_cache[here] = ret;
        return ret;
    }

    int Relax(const std::pair<int, int>& from, int ni, int nj, int next_dir,
              PathCtx& ctx) {
        int const z = Search(ni, nj, next_dir, ctx);
        if (z == std::numeric_limits<int>::max()) {
            return z;
        }
        auto const& heights = *ctx.m_heights;
        int const diff =
            abs(heights[ni][nj] - heights[from.first][from.second]);
        return std::max(diff, z);
    }

   public:
    bool OutBound(int x, int y, int m, int n) {
        return x < 0 || y < 0 || x >= m || y >= n;
    }

    int MinimumEffortPathV2(vector<vector<int>>& heights) {
        int const m = static_cast<int>(heights.size());
        int const n = static_cast<int>(heights[0].size());

        vector<vector<int>> dp(m + 1, vector<int>(n + 1, 0));
        // int dp[m + 1][n + 1];

        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                dp[i][j] = std::numeric_limits<int>::max();
            }
        }
        dp[0][0] = 0;

        queue<pair<int, int>> q;
        q.emplace(0, 0);
        std::array<int, 4> const x = {0, -1, 0, 1};
        std::array<int, 4> const y = {-1, 0, 1, 0};
        pair<int, int> temp;
        int px = 0, py = 0;

        while (!q.empty()) {
            temp = q.front();
            q.pop();

            for (int k = 0; k < 4; k++) {
                px = temp.first + x[k];
                py = temp.second + y[k];
                if (OutBound(px, py, m, n)) {
                    continue;
                }
                if (dp[px][py] <= dp[temp.first][temp.second]) {
                    continue;
                }

                dp[px][py] =
                    min(dp[px][py], max(dp[temp.first][temp.second],
                                        abs(heights[temp.first][temp.second] -
                                            heights[px][py])));
                q.emplace(px, py);
            }
        }

        return dp[m - 1][n - 1];
    }
};

TEST(PathWithMinimiumEffort, t1) {
    /*
         ___ ___ ___
        | 1 | 2 | 2 |
        |___|___|___|
        | 3 | 8 | 2 |
        |___|___|___|
        | 5 | 3 | 5 |
        |___|___|___|
    */
    vector<vector<int>> heights = {{1, 2, 2}, {3, 8, 2}, {5, 3, 5}};
    int const output = 2;
    // Explanation: The route of [1,3,5,3,5] has a maximum absolute difference
    // of 2 in consecutive cells.
    // This is better than the route of [1,2,2,2,5], where the maximum absolute
    // difference is 3.

    Solution s;
    int const ret = s.MinimumEffortPath(heights);
    EXPECT_EQ(output, ret);
}

TEST(PathWithMinimiumEffort, t2) {
    vector<vector<int>> heights = {{1, 2, 3}, {3, 8, 4}, {5, 3, 5}};
    int const output = 1;
    /*
        ___ ___ ___
       | 1 | 2 | 3 |
       |___|___|___|
       | 3 | 8 | 4 |
       |___|___|___|
       | 5 | 3 | 5 |
       |___|___|___|
    */

    // Explanation: The route of [1,3,5,3,5] has a maximum absolute difference
    // of 2 in consecutive cells.
    // This is better than the route of [1,2,2,2,5], where the maximum absolute
    // difference is 3.

    Solution s;
    int const ret = s.MinimumEffortPath(heights);
    EXPECT_EQ(output, ret);
}
TEST(PathWithMinimiumEffort, t3) {
    vector<vector<int>> heights = {{1, 2, 1, 1, 1},
                                   {1, 2, 1, 2, 1},
                                   {1, 2, 1, 2, 1},
                                   {1, 2, 1, 2, 1},
                                   {1, 1, 1, 2, 1}};

    /*
     ___ ___ ___ ___ ___
    | 1 | 2 | 1 | 1 | 1 |
    |___|___|___|___|___|
    | 1 | 2 | 1 | 2 | 1 |
    |___|___|___|___|___|
    | 1 | 2 | 1 | 2 | 1 |
    |___|___|___|___|___|
    | 1 | 2 | 1 | 2 | 1 |
    |___|___|___|___|___|
    | 1 | 1 | 1 | 2 | 1 |
    |___|___|___|___|___|
    */
    int const output = 0;

    Solution s;
    int const ret = s.MinimumEffortPathV2(heights);
    EXPECT_EQ(output, ret);
}

}  // namespace
