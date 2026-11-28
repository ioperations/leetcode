// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/**/
#include "gtest/gtest.h"

// NOLINTNEXTLINE: misc-use-internal-linkage
class Solution {
   public:
    long long ColoredCells(int n) {
        long long const b = n;

        long long const g = b * b;
        long long const p = (b - 1) * (b - 1);

        return g + p;
    }
};

TEST(coloredV, t1) {
    Solution sl;
    long long const ret = sl.ColoredCells(1);
    EXPECT_EQ(1, ret);
}

TEST(coloredV, t2) {
    Solution sl;
    long long const ret = sl.ColoredCells(2);
    EXPECT_EQ(5, ret);
}

TEST(coloredV, t3) {
    Solution sl;
    long long const ret = sl.ColoredCells(3);
    EXPECT_EQ(13, ret);
}

TEST(coloredV, t4) {
    Solution sl;
    long long const ret = sl.ColoredCells(4);
    EXPECT_EQ(25, ret);
}
