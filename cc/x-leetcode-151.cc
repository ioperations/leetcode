// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

#include <cstddef>
#include <functional>
#include <string>

#include "gtest/gtest.h"

namespace {

class Solution {
   public:
    std::string ReverseWords(std::string const& str) {
        std::function<std::string(std::string)> recursive_fun =
            [&recursive_fun](std::string s) -> std::string {
            std::string ret{};
            if (s.size() == 0) {
                ret = "";
            } else {
                size_t i = 0;
                bool novalue = true;
                for (; i < s.size(); ++i) {
                    if (s[i] == ' ') {
                        if (!novalue) {
                            break;
                        }
                    } else {
                        novalue = false;
                    }
                }

                if (novalue) {
                    return "";
                }

                size_t j = 0;
                // jump the very first space
                for (; j != i; j++) {
                    if (s[j] != ' ') {
                        break;
                    }
                }
                auto const di = static_cast<std::ptrdiff_t>(i);
                auto const dj = static_cast<std::ptrdiff_t>(j);
                ret = recursive_fun(std::string(s.begin() + di, s.end())) +
                      " " + std::string(s.begin() + dj, s.begin() + di);
            }
            return ret;
        };
        std::string ret = recursive_fun(str);
        return {ret.begin() + 1, ret.end()};
    }
};

TEST(xleetcodeV2, t2) {
    const std::string s(" hello world ");
    Solution slu;
    const std::string ret = slu.ReverseWords(s);
    EXPECT_EQ(std::string("world hello"), ret);
}

TEST(xleetcodeV2, t3) {
    std::string const s("a good  example");
    Solution slu;
    std::string const ret = slu.ReverseWords(s);
    EXPECT_EQ(std::string("example good a"), ret);
}

TEST(xleetcodeV2, t4) {
    std::string const s("the sky is blue");
    Solution slu;
    std::string const ret = slu.ReverseWords(s);
    EXPECT_EQ(std::string("blue is sky the"), ret);
}
TEST(xleetcodeV2, t5) {
    std::string const s(" Bob  Loves Alice ");
    Solution slu;
    std::string const ret = slu.ReverseWords(s);
    EXPECT_EQ(std::string("Alice Loves Bob"), ret);
}
TEST(xleetcodeV2, t6) {
    std::string const s("Alice does not even like bob");
    Solution slu;
    std::string const ret = slu.ReverseWords(s);
    EXPECT_EQ(std::string("bob like even not does Alice"), ret);
}
}  // namespace
