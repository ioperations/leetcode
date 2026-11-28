// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
    Bob is standing at cell (0, 0), and he wants to reach destination: (row,
    column). He can only travel right and down. You are going to help Bob by
    providing instructions for him to reach destination.

    The instructions are represented as a string, where each character is
   either:

    'H', meaning move horizontally (go right), or
    'V', meaning move vertically (go down).
    Multiple instructions will lead Bob to destination. For example, if
   destination is (2, 3), both "HHHVV" and "HVHVH" are valid instructions.

    However, Bob is very picky. Bob has a lucky number k, and he wants the kth
    lexicographically smallest instructions that will lead him to destination. k
   is 1-indexed.

    Given an integer array destination and an integer k, return the kth
    lexicographically smallest instructions that will take Bob to destination.
*/

#include <array>
#include <string>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

const int mxn = 15 + 2;
namespace {
class Solution {
   public:
    int m_n{}, m_m{};

    std::array<std::array<int, mxn>, mxn> m_dp{};

    int Go(int x, int y) {
        if (x == m_n && y == m_m) return 1;
        if (x < 0 || x > m_n || y < 0 || y > m_m) return 0;
        int& ans = m_dp.at(x).at(y);
        if (ans != -1) return ans;
        ans = Go(x + 1, y) + Go(x, y + 1);
        return ans;
    }

    string m_way;
    void Build(int x, int y, int k) {
        if (x == m_n && y == m_m) return;
        if (x < 0 || x > m_n || y < 0 || y > m_m) return;
        if (k <= Go(x, y + 1)) {
            m_way.push_back('H');
            Build(x, y + 1, k);
        } else {
            k -= Go(x, y + 1);
            m_way.push_back('V');
            Build(x + 1, y, k);
        }
    }

   public:
    string KthSmallestPath(vector<int>& destination, int k) {
        m_n = destination.at(0);
        m_m = destination.at(1);
        for (auto& row : m_dp) {
            row.fill(-1);
        }
        Go(0, 0);
        Build(0, 0, k);
        return m_way;
    }
};

TEST(KthSmallestInstructions, t1) {
    std::vector<int> destination = {2, 3};
    int const k = 1;
    string const output = "HHHVV";
    // Explanation: All the instructions that reach (2, 3) in lexicographic
    // order are as follows:
    // ["HHHVV", "HHVHV", "HHVVH", "HVHHV", "HVHVH", "HVVHH", "VHHHV", "VHHVH",
    // "VHVHH", "VVHHH"]

    Solution sl;
    auto const ret = sl.KthSmallestPath(destination, k);
    EXPECT_EQ(output, ret);
}

TEST(KthSmallestInstructions, t2) {
    std::vector<int> destination = {2, 3};
    int const k = 2;
    string const output = "HHVHV";

    Solution sl;
    auto const ret = sl.KthSmallestPath(destination, k);
    EXPECT_EQ(output, ret);
}

TEST(KthSmallestInstructions, t3) {
    std::vector<int> destination = {2, 3};
    int const k = 3;
    string const output = "HHVVH";

    Solution sl;
    auto const ret = sl.KthSmallestPath(destination, k);
    EXPECT_EQ(output, ret);
}

}  // namespace
