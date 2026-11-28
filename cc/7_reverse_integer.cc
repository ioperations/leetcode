// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <string>
#include <utility>

#include "gtest/gtest.h"

namespace {
class Solution {
   public:
    /**
     * @brief 反转数字
     * @param @x 数字
     * @return  返回后的数字
     */
    int ReverseV1(int x) {
        if (x == -2147483648) {
            return 0;
        }
        if (x < 0) {
            return -ReverseV1(-x);
        }
        int ret = 0;
        while (x) {
            if (static_cast<double>(std::numeric_limits<int>::max() -
                                    (x % 10)) /
                    10 >=
                ret) {
                ret = ret * 10 + (x % 10);
                x /= 10;
            } else {
                return 0;
            }
        }

        return ret;
    }

    int Reverse(int x) {
        if (x < 0) {
            auto const ret = Reverse(std::to_string(std::abs(x)));
            if (OutOfRange(ret)) {
                return 0;
            }
            return -static_cast<int>(atol(ret.c_str()));
        }

        auto str = std::to_string(std::abs(x));
        auto const ret = Reverse(std::move(str));

        if (OutOfRange(ret)) {
            return 0;
        }

        return static_cast<int>(atol(ret.c_str()));
    }

   private:
    /**
     * @brief 反转字符串
     * @param @s 输入字符串
     * @return
     */
    static std::string Reverse(std::string s) {
        if (s.size() <= 1) {
            return s;
        }

        return Reverse(s.substr(1)) + s.at(0);
    }

    /**
     * @brief 确定字符串是不是会越界
     */
    static bool OutOfRange(const std::string& s) {
        const int32_t max = std::numeric_limits<int32_t>::max();
        int32_t sum = 0;
        for (const auto& ptr : s) {
            if ('0' <= ptr && ptr <= '9') {
                if ((static_cast<double>(max - (ptr - '0')) / 10) >= sum) {
                    // 怎么老是报错 说是越界
                    sum = sum * 10 + ptr - '0';
                } else {
                    return true;
                }
            } else {
                return true;
            }
        }
        return false;
    }
};

TEST(reverseV, t1) {
    Solution s;
    auto const ret = s.Reverse(100);

    EXPECT_EQ(1, ret);
}

TEST(reverseIntegerV2, t1) {
    Solution s;
    auto const ret = s.ReverseV1(100);

    EXPECT_EQ(1, ret);
}

TEST(reverseV, t2) {
    Solution s;
    auto const ret = s.Reverse(-101);

    EXPECT_EQ(-101, ret);
}

TEST(reverseIntegerV2, t2) {
    Solution s;
    auto const ret = s.ReverseV1(-101);

    EXPECT_EQ(-101, ret);
}

TEST(reverseV, t3) {
    Solution s;
    auto const ret = s.Reverse(1534236469);

    EXPECT_EQ(0, ret);
}

TEST(reverseIntegerV2, t3) {
    Solution s;
    auto const ret = s.ReverseV1(1534236469);

    EXPECT_EQ(0, ret);
}

TEST(reverseV, t4) {
    Solution s;
    auto const ret = s.Reverse(-2147483412);

    EXPECT_EQ(-2143847412, ret);
}

TEST(reverseV, t5) {
    Solution s;
    auto const ret = s.Reverse(-2147483648);

    EXPECT_EQ(0, ret);
}

TEST(reverseIntegerV2, t4) {
    Solution s;
    auto const ret = s.ReverseV1(-2147483412);

    EXPECT_EQ(-2143847412, ret);
}

TEST(reverseIntegerV2, t5) {
    Solution s;
    auto const ret = s.ReverseV1(-2147483648);

    EXPECT_EQ(0, ret);
}

}  // namespace
