// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*You are given an array of binary strings strs and two integers m and n.

Return the size of the largest subset of strs such that there are at most m 0's
and n 1's in the subset.

A set x is a subset of a set y if all elements of x are also elements of y.

*/

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {
class Solution {
   public:
    int FindMaxForm(vector<std::string>& strs, int m, int n) {
        vector<string> strings = {""};
        strings.insert(strings.end(), strs.begin(), strs.end());

        vector<vector<vector<int>>> arr(
            strings.size(), vector<vector<int>>(m + 1, vector<int>(n + 1)));

        for (int i = 0; i < static_cast<int>(strings.size()); i++) {
            string now = strings.at(i);
            int const zeros =
                static_cast<int>(count(now.begin(), now.end(), '0'));
            int const ones =
                static_cast<int>(count(now.begin(), now.end(), '1'));

            for (int j = 0; j <= m; j++) {
                for (int k = 0; k <= n; k++) {
                    if (i == 0 || (j == 0 && k == 0)) {
                        arr.at(i).at(j).at(k) = 0;
                    } else if (zeros <= j && ones <= k) {
                        arr.at(i).at(j).at(k) =
                            max(1 + arr.at(i - 1).at(j - zeros).at(k - ones),
                                arr.at(i - 1).at(j).at(k));
                    } else {
                        arr.at(i).at(j).at(k) = arr.at(i - 1).at(j).at(k);
                    }
                }
            }
        }

        return arr.at(strings.size() - 1).at(m).at(n);
    }
    int FindMaxFormV1(vector<std::string>& strs, int m, int n) {
        // pass
        vector<pair<int /* length of 1 */, int /* length of 0 */>> strs_count;
        strs_count.reserve(strs.size());

        for (auto const& ptr : strs) {
            // int first = std::count(ptr.begin(), ptr.end(), [](const char c) {
            // return c == '1'; });
            int const first = 0;
            int const second = static_cast<int>(ptr.size()) - first;
            strs_count.emplace_back(first, second);
        }

        return 0;
    }
};

TEST(OnesAndZeroes, t1) {
    vector<string> strs = {"10", "0001", "111001", "1", "0"};
    int const m = 5, n = 3;
    int const output = 4;
    // Explanation: The largest subset with at most 5 0's and 3 1's is {"10",
    // "0001", "1", "0"}, so the answer is 4. Other valid but smaller subsets
    // include {"0001", "1"} and {"10", "1", "0"}. {"111001"} is an invalid
    // subset because it contains 4 1's, greater than the maximum of 3. Example
    // 2:

    Solution sl;
    int const ret = sl.FindMaxForm(strs, m, n);
    EXPECT_EQ(output, ret);
}

TEST(OnesAndZeroes, t2) {
    vector<string> strs = {"10", "0", "1"};
    int const m = 1, n = 1;
    int const output = 2;
    // Explanation: The largest subset is {"0", "1"}, so the answer is 2.
    Solution sl;
    int const ret = sl.FindMaxForm(strs, m, n);
    EXPECT_EQ(output, ret);
}

}  // namespace
