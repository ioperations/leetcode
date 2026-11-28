// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Suppose Andy and Doris want to choose a restaurant for dinner, and they both
have a list of favorite restaurants represented by strings.

You need to help them find out their common interest with the least list index
sum. If there is a choice tie between answers, output all of them with no order
requirement. You could assume there always exists an answer.
*/

#include <climits>
#include <string>
#include <unordered_map>
#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {
class Solution {
   public:
    vector<string> FindRestaurant(vector<string>& list1,
                                  vector<string>& list2) const {
        unordered_map<string, int> pos;
        vector<string> ans;
        int min_sum{INT_MAX};
        for (int i = 0; i < static_cast<int>(list1.size()); i++) {
            string const& key = list1.at(i);
            pos[key] = i + 1;
        }
        for (int i = 0; i < static_cast<int>(list2.size()); i++) {
            string const& st = list2.at(i);
            if (pos[st] > 0) {
                int const sum = i + 1 + pos[st];
                if (sum < min_sum) {
                    min_sum = sum;
                    ans.clear();
                    ans.push_back(st);
                } else if (sum == min_sum) {
                    ans.push_back(st);
                }
            }
        }
        return ans;
    }
};

TEST(MinimumIndexSumOfTwoLists, t1) {
    vector<string> list1 = {"Shogun", "Tapioca Express", "Burger King", "KFC"};
    vector<string> list2 = {"Piatti", "The Grill at Torrey Pines",
                            "Hungry Hunter Steakhouse", "Shogun"};
    vector<string> const output = {"Shogun"};
    // Explanation: The only restaurant they both like is "Shogun".
    Solution const sl;
    auto const ret = sl.FindRestaurant(list1, list2);
    EXPECT_EQ(output, ret);
}

TEST(MinimumIndexSumOfTwoLists, t2) {
    vector<string> list1 = {"Shogun", "Tapioca Express", "Burger King", "KFC"};
    vector<string> list2 = {"KFC", "Shogun", "Burger King"};
    vector<string> const output = {"Shogun"};
    // The restaurant they both like and have the least index sum is "Shogun"
    // with index sum 1 (0+1).
    Solution const sl;
    auto const ret = sl.FindRestaurant(list1, list2);
    EXPECT_EQ(output, ret);
}

}  // namespace
