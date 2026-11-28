// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*Given a 0-indexed n x n integer matrix grid, return the number of pairs (ri,
cj) such that row ri and column cj are equal.

A row and column pair is considered equal if they contain the same elements in
the same order (i.e., an equal array).

*/
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    string Mapping(vector<int>& row) const {
        std::string ans = "";

        for (int const j : row) ans += to_string(j) + "#";

        return ans;
    }

    int EqualPairs(vector<vector<int>>& grid) const {
        int count = 0;
        int const n = static_cast<int>(grid.size());
        unordered_map<string, int> mp;

        // mapping the rows with the help of mapping function to create keys
        for (int i = 0; i < n; i++) {
            mp[Mapping(grid.at(static_cast<size_t>(i)))]++;
        }

        for (int i = 0; i < n; i++) {
            string ans = "";

            // Traversing the matrix column wise and generating new key
            for (int j = 0; j < n; j++) {
                ans += to_string(grid.at(static_cast<size_t>(j))
                                     .at(static_cast<size_t>(i))) +
                       "#";
            }

            // adding the number of occurences of the key generated
            count += mp[ans];
        }

        return count;
    }
};

TEST(EqualRowAndColumnPairs, t1) {
    // clang-format off
    vector<vector<int>> grid = {
        {3, 2, 1},
        {1, 7, 6},
        {2, 7, 7}
    };
    // clang-format on
    int const output = 1;
    // Explanation: There is 1 equal row and column pair:
    // - (Row 2, Column 1): [2,7,7]
    Solution const sl;
    int const ret = sl.EqualPairs(grid);
    EXPECT_EQ(output, ret);
}

TEST(EqualRowAndColumnPairs, t2) {
    // clang-format off
    vector<vector<int>> grid = {
        {3, 1, 2, 2},
        {1, 4, 4, 5},
        {2, 4, 2, 2},
        {2, 4, 2, 2}
    };
    // clang-format on
    int const output = 3;
    // Explanation: There are 3 equal row and column pairs:
    // (Row 0, Column 0): [3,1,2,2]
    // (Row 2, Column 2): [2,4,2,2]
    // (Row 3, Column 2): [2,4,2,2]

    Solution const sl;
    int const ret = sl.EqualPairs(grid);
    EXPECT_EQ(output, ret);
}

}  // namespace
