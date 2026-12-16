// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given an integer array nums and an integer k, return the k most frequent
 * elements. You may return the answer in any order.*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <algorithm>
#include <map>
#include <queue>
#include <unordered_map>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

namespace {
class Solution {
   public:
    std::vector<int> TopKFrequent(std::vector<int>& nums, int k) {
        std::vector<int> ret;

        std::sort(nums.begin(), nums.end());
        std::map<int, int> map;
        for (auto const ptr : nums) {
            map[ptr]++;
        }

        struct Cmp {
            bool operator()(std::pair<int, int>& a, std::pair<int, int>& b) {
                return a.second < b.second;
            }
        };

        std::priority_queue<std::pair<int, int>,
                            std::vector<std::pair<int, int>>, Cmp>
            q;
        for (auto const& ptr : map) {
            q.emplace(ptr);
        }

        for (int i = 0; i < k; i++) {
            ret.push_back(q.top().first);
            q.pop();
        }
        return ret;
    }
    std::vector<int> TopKFrequentV1(std::vector<int>& nums, int k) {
        std::unordered_map<int, int> mp;
        std::priority_queue<std::pair<int, int>> pq;
        std::vector<int> ans;
        for (int const i : nums) {
            ++mp[i];
        }
        for (auto const it : mp) {
            pq.emplace(it.second, it.first);
        }

        while (k--) {
            ans.push_back(pq.top().second);
            pq.pop();
            if (!pq.empty()) {
                continue;
            }
        }
        return ans;
    }
};

TEST(TopKFrequentElements, t1) {
    std::vector<int> nums = {1, 1, 1, 2, 2, 3};
    int const k = 2;
    std::vector<int> const output = {1, 2};

    Solution sl;
    auto const ret = sl.TopKFrequent(nums, k);

    EXPECT_EQ(output, ret);
}

TEST(TopKFrequentElementsV2, t1) {
    std::vector<int> nums = {1, 1, 1, 2, 2, 3};
    int const k = 2;
    std::vector<int> const output = {1, 2};

    Solution sl;
    auto const ret = sl.TopKFrequentV1(nums, k);

    EXPECT_EQ(output, ret);
}

TEST(TopKFrequentElements, t2) {
    std::vector<int> nums = {1};
    int const k = 1;
    std::vector<int> const output = {1};

    Solution sl;
    auto const ret = sl.TopKFrequent(nums, k);

    EXPECT_EQ(output, ret);
}

TEST(TopKFrequentElementsV2, t2) {
    std::vector<int> nums = {1};
    int const k = 1;
    std::vector<int> const output = {1};

    Solution sl;
    auto const ret = sl.TopKFrequentV1(nums, k);

    EXPECT_EQ(output, ret);
}

static void BenchMarkV0(benchmark::State& state) {
    for (auto&& _ : state) {
        std::vector<int> nums = {
            1,   1,   1,   2,   2,   3,   4,   5,   6,   7,   8,   9,   10,
            11,  12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,
            24,  25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35,  36,
            37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,  48,  49,
            50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,
            63,  64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,
            76,  77,  78,  79,  80,  81,  82,  83,  84,  85,  86,  87,  88,
            89,  90,  91,  92,  93,  94,  95,  96,  97,  98,  99,  100, 101,
            102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114,
            115, 116, 117, 118, 119, 120, 121, 122, 123};
        int const k = 2;
        std::vector<int> const output = {1, 2};

        Solution sl;
        auto const ret = sl.TopKFrequent(nums, k);

        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchMarkV0);

static void BenchMarkV1(benchmark::State& state) {
    for (auto&& _ : state) {
        std::vector<int> nums = {
            1,   1,   1,   2,   2,   3,   4,   5,   6,   7,   8,   9,   10,
            11,  12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,
            24,  25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35,  36,
            37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,  48,  49,
            50,  51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61,  62,
            63,  64,  65,  66,  67,  68,  69,  70,  71,  72,  73,  74,  75,
            76,  77,  78,  79,  80,  81,  82,  83,  84,  85,  86,  87,  88,
            89,  90,  91,  92,  93,  94,  95,  96,  97,  98,  99,  100, 101,
            102, 103, 104, 105, 106, 107, 108, 109, 110, 111, 112, 113, 114,
            115, 116, 117, 118, 119, 120, 121, 122, 123};
        int const k = 2;
        std::vector<int> const output = {1, 2};

        Solution sl;
        auto const ret = sl.TopKFrequentV1(nums, k);

        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchMarkV1);

}  // namespace
