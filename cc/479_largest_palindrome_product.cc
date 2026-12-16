// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
Given an integer n, return the largest palindromic integer that can be
represented as the product of two n-digits integers. Since the answer can be
very large, return it modulo 1337.

*/
#include <string>

#include "gtest/gtest.h"

namespace {
class Solution {
   public:
    [[nodiscard]]
    bool IsPalindrome(unsigned long val) const {
        if ((val % 10) != 9) return false;
        std::string s = std::to_string(val);
        int left = 0;
        int right = static_cast<int>(s.length()) - 1;
        while (left < right) {
            if (s[left++] != s[right--]) return false;
        }
        return true;
    }
    struct SearchState {
        unsigned long m_candidate = 0;
        unsigned long m_max_offset = 0;
    };

    [[nodiscard]]
    int LargestPalindrome(int n) const {
        if (n == 1) return 9;
        unsigned long n_digits = 1;
        while (n--) n_digits *= 10;
        SearchState st;
        long i = 0;
        for (i = 1; i < static_cast<int>(n_digits); i += 2) {
            // int cnt = 0;
            FindFirstPalindrome(i, n_digits, st);

            if (st.m_candidate) break;
        }
        RefinePalindrome(i, n_digits, st);
        return static_cast<int>(st.m_candidate % 1337);
    }

    // 在第一个因子 (n_digits - i) 固定的情况下寻找首个回文乘积
    void FindFirstPalindrome(long i, unsigned long n_digits,
                             SearchState& st) const {
        long j = 0;
        if (!((n_digits - i) % 11)) {
            unsigned long start = 0;
            for (j = 1, start = (n_digits - i) * (n_digits - j); j <= i;
                 j += 2) {
                // cnt++;
                const unsigned long val = start;  //(n_digits-i)*(n_digits-j);
                if (IsPalindrome(val)) {
                    st.m_candidate = val;
                    st.m_max_offset = n_digits - val / (n_digits - 1);
                    break;
                }
                start -= ((n_digits - i) << 1);
            }
        } else {
            unsigned long start = 0;
            j = static_cast<long>(n_digits - n_digits / 11 * 11);
            if (!(j & 1)) j += 11;
            start = (n_digits - i) * (n_digits - j);
            const int step = static_cast<int>((n_digits - i) * 22);
            for (; j <= i + 11; j += 22) {
                // cnt++;
                const unsigned long val = start;  //(n_digits-i)*(n_digits-j);
                start -= step;
                if (IsPalindrome(val)) {
                    st.m_candidate = val;
                    st.m_max_offset = n_digits - val / (n_digits - 1);
                    break;
                }
            }
        }
    }

    // 用已知的 max_offset 继续收紧搜索范围，直到 i 超过 max_offset
    void RefinePalindrome(long i, unsigned long n_digits,
                          SearchState& st) const {
        for (; i <= static_cast<int>(st.m_max_offset); i += 2) {
            for (long j = 1; j <= i; j += 2) {
                const unsigned long val = (n_digits - i) * (n_digits - j);
                if (val <= st.m_candidate) break;
                if (IsPalindrome(val)) {
                    st.m_candidate = val;
                    st.m_max_offset = n_digits - val / (n_digits - 1);
                    break;
                }
            }
        }
    }
    [[nodiscard]]
    bool IsPalindrome(const std::string& s) const {
        int const n = static_cast<int>(s.size());

        int left = 0;
        int right = 0;
        if (n % 2 == 0) {
            left = n / 2 - 1;
            right = n / 2;
        } else {
            left = n / 2 - 1;
            right = n / 2 + 1;
        }

        while (left >= 0) {
            if (s[left] == s[right]) {
                left--;
                right++;

            } else {
                return false;
            }
        }
        if (left < 0) {
            return true;
        }
        return false;
    }
};

TEST(T, t1) {
    // Explanation: 99 x 91 = 9009, 9009 % 1337 = 987
    Solution const s;
    const bool ret = s.IsPalindrome("9009");
    EXPECT_EQ(true, ret);
}

TEST(T, t2) {
    // Explanation: 99 x 91 = 9009, 9009 % 1337 = 987
    Solution const s;
    const bool ret = s.IsPalindrome("000");
    EXPECT_EQ(true, ret);
}

TEST(LargestPalindromeProduct, t1) {
    const int n = 2;
    const int expected = 987;
    // Explanation: 99 x 91 = 9009, 9009 % 1337 = 987
    Solution const s;
    const int ret = s.LargestPalindrome(n);
    EXPECT_EQ(expected, ret);
}

TEST(LargestPalindromeProduct, t2) {
    const int n = 1;
    const int expected = 9;
    Solution const s;
    const int ret = s.LargestPalindrome(n);
    EXPECT_EQ(expected, ret);
}

}  // namespace
