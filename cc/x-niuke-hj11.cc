// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
#include <string>
#include <string_view>

#include "gtest/gtest.h"

namespace {

std::string ReturnS(std::string_view s, int len) {
    if (len == 0) {
        return "";
    }

    return ReturnS(s.substr(1), len - 1) + s[0];
}

TEST(XNiukeHjv2, t2) {
    std::string const s = "1516000";
    std::string const rets = ReturnS(s.c_str(), static_cast<int>(s.size()));
    EXPECT_EQ(std::string("0006151"), rets);
}

}  // namespace
