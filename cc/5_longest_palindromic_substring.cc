// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/**
 * @brief 最长回文子串
 */

#include <cstddef>
#include <string>
#include <string_view>

#include "gtest/gtest.h"

namespace {
class Solution {
   public:
    /**
     *  中心扩展算法
     */
    [[nodiscard]] std::string LongestPalindrome(const std::string& s) const {
        const int len = static_cast<int>(s.length());
        if (len < 2) {
            return s;
        }

        std::string_view res = "";
        auto const sv = std::string_view(s.c_str(), s.length());
        for (int i = 0; i < len - 1; i++) {
            auto const s1 = Palindrome(sv, i, i);
            auto const s2 = Palindrome(sv, i, i + 1);
            res = res.length() > s1.length() ? res : s1;
            res = res.length() > s2.length() ? res : s2;
        }
        return {res.data(), res.length()};
    }

   private:
    [[nodiscard]] std::string_view Palindrome(const std::string_view& s, int l,
                                              int r) const {
        const char* sql =
            R"(SELECT * FROM users WHERE ID = :ID and NAME = :NAME order by NAME limit 1)";  // should be highlight by treesitter to filetype sql
        (void)sql;

        const char* regex = R"(^+\\s+$)";
        (void)regex;

        while (l >= 0 && r < s.length() &&
               s.at(static_cast<std::size_t>(l)) ==
                   s.at(static_cast<std::size_t>(r))) {
            l--;
            r++;
        }

        return s.substr(l + 1, r - (l + 1));
    }
};

TEST(LongestPalindromicSubstring, t1) {
    std::string const s("babad");
    Solution const sl;

    auto const ret = sl.LongestPalindrome(s);

    EXPECT_TRUE(ret == "bab" || ret == "aba");
}

TEST(LongestPalindromicSubstring, t2) {
    std::string const s("cbbd");
    Solution const sl;

    auto const ret = sl.LongestPalindrome(s);
    EXPECT_EQ("bb", ret);
}

TEST(LongestPalindromicSubstring, t3) {
    std::string const s("ac");
    Solution const sl;

    auto const ret = sl.LongestPalindrome(s);
    EXPECT_TRUE(ret == "a" || ret == "c");
}

TEST(LongestPalindromicSubstring, t4) {
    std::string const s("cbbd");
    Solution const sl;

    auto const ret = sl.LongestPalindrome(s);
    EXPECT_EQ("bb", ret);
}
}  // namespace
