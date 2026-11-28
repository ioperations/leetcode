// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given an array of unique integers, arr, where each integer arr[i] is strictly
greater than 1.

We make a binary tree using these integers, and each number may be used for any
number of times. Each non-leaf node's value should be equal to the product of
the values of its children.

Return the number of binary trees we can make. The answer may be too large so
return the answer modulo 109 + 7.*/

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
    std::map<int, int> m_cache;

   public:
    int NumFactoredBinaryTrees(vector<int>& arr) {
        // pass
        sort(arr.begin(), arr.end());
        std::set<int> set(arr.begin(), arr.end());

        // 表示从index对应的arr的值作为顶开始，向左走，能有多少组合
        function<int(int)> fun = [&](int index) -> int {
            // pass
            if (m_cache.count(index)) return m_cache.at(index);
            int num = 1;
            for (int i = 0; i < index; i++) {
                if ((arr.at(index) % arr.at(i)) == 0 &&
                    set.count(arr.at(index) / arr.at(i))) {
                    num += fun(i) * fun(arr.at(index) / arr.at(i));
                }
            }
            return m_cache[index] = static_cast<int>(num);
        };

        int ret = 0;
        for (int i = 0; i < static_cast<int>(arr.size()); i++) {
            ret += fun(i);
        }
        return ret;
    }
    const int m_mod = 1e9 + 7;
    int V2(vector<int>& arr) {
        sort(arr.begin(), arr.end());
        int const n = static_cast<int>(arr.size());

        vector<int> dp(n, 1);

        for (int i = 1; i < n; i++) {
            int l = 0, r = i - 1;
            while (l <= r) {
                if (arr.at(l) * 1LL * arr.at(r) == arr.at(i) * 1LL) {
                    if (l != r) {
                        dp.at(i) = (dp.at(i) + (dp.at(l) * 1LL * dp.at(r) %
                                                m_mod * 2LL % m_mod)) %
                                   m_mod;
                    } else {
                        dp.at(i) =
                            (dp.at(i) + (dp.at(l) * 1LL * dp.at(r) % m_mod)) %
                            m_mod;
                    }
                    l++, r--;
                } else if (arr.at(l) * 1LL * arr.at(r) > arr.at(i) * 1LL) {
                    r--;
                } else {
                    l++;
                }
            }
        }

        int ans = 0;
        for (auto const i : dp) ans = (ans + i) % m_mod;
        return ans;
    }
};

TEST(BinaryTreeWithFactor, t1) {
    vector<int> arr = {2, 4};
    int const output = 3;
    Solution sl;
    int const ret = sl.V2(arr);
    // We can make these trees: [2], [4], [4, 2, 2]
    EXPECT_EQ(output, ret);
}

TEST(BinaryTreeWithFactor, t2) {
    vector<int> arr = {2, 4, 5, 10};
    int const output = 7;
    // We can make these trees: [2], [4], [5], [10], [4, 2, 2], [10, 2, 5], [10,
    // 5, 2].
    Solution sl;
    int const ret = sl.V2(arr);
    EXPECT_EQ(output, ret);
}

}  // namespace
