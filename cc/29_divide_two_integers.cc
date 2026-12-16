// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
    Given two integers dividend and divisor, divide two integers without using
    multiplication, division, and mod operator.

    The integer division should truncate toward zero, which means losing its
    fractional part. For example, 8.345 would be truncated to 8, and -2.7335
    would be truncated to -2.

    Return the quotient after dividing dividend by divisor.

   Note: Assume we are dealing with an environment that could only store
   integers within the 32-bit signed integer range: [−231, 231 − 1]. For this
   problem, if the quotient is strictly greater than 231 - 1, then return 231 -
   1, and if the quotient is strictly less than -231, then return -231.

*/
#include <climits>
#include <cstdlib>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    int Divide(int d1, int b1) {
        // -2^31 <= dividend, divisor <= 2^31 - 1
        // divisor != 0
        long long ans = 0, h = 0, d = 0, b = 0;
        d = d1;
        b = b1;
        int f = 0;
        if (d < 0 && b < 0) {
            d = abs(d);
            b = abs(b);
        } else if (d < 0) {
            d = abs(d);
            f = 1;
        } else if (b < 0) {
            f = 1;
            b = abs(b);
        }

        DivideOut(d, b, ans);

        if (f == 1) {
            h = ans;
            ans -= h;
            ans -= h;
        }

        if (ans > INT_MAX) return INT_MAX;
        if (ans < INT_MIN) return INT_MIN;
        return static_cast<int>(ans);
    }

   private:
    // Subtracts b from d as often as possible, counting the quotients into ans.
    // For large d a chunk of b (at least 1000 wide) is subtracted first, and
    // the chunk count is folded into ans afterwards.
    static void DivideOut(long long& d, long long b, long long& ans) {
        if (d > 1000) {
            int c = 0;
            long long b2 = 0;
            while (b2 < 1000) {
                b2 += b;
                c++;
            }
            while (d >= b2) {
                d -= b2;
                ans++;
            }
            long long const h = ans;
            c--;
            while (c--) ans += h;
        }

        while (d >= b) {
            d -= b;
            ans++;
        }
    }
};

TEST(DivideTwoIntegers, t1) {
    int const dividend = 10, divisor = 3;
    int const output = 3;
    // Explanation: 10/3 = 3.33333.. which is truncated to 3.
    Solution sls;
    int const ret = sls.Divide(dividend, divisor);
    EXPECT_EQ(output, ret);
}

TEST(DivideTwoIntegers, t2) {
    int const dividend = 7, divisor = -3;
    int const output = -2;
    // Explanation: 7/-3 = -2.33333.. which is truncated to -2.
    Solution sls;
    int const ret = sls.Divide(dividend, divisor);
    EXPECT_EQ(output, ret);
}

}  // namespace
