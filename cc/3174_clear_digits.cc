// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
 * You are given a string s.
 * Your task is to remove all digits by doing this operation repeatedly:
 *
 * Delete the first digit and the closest non-digit character to its left.
 * Return the resulting string after removing all digits.
 *
 */

#include <cstddef>
#include <string>
#include <vector>

using namespace std;

namespace {
class Solution {
   public:
    string ClearDigits(const string& s) {
        auto const size = s.size();
        vector<bool> exists(size, true);
        for (size_t i = 0; i < size; i++) {
            if ('0' <= s.at(i) && s.at(i) <= '9') {
                exists.at(i) = false;
                for (int j = static_cast<int>(i) - 1; j >= 0; j--) {
                    if (exists.at(j)) {
                        exists.at(j) = false;
                        break;
                    }
                }
            }
        }
        string ret;
        for (size_t i = 0; i < size; i++) {
            if (exists.at(i)) {
                ret += s.at(i);
            }
        }
        return ret;
    }
};
}  // namespace

#include <gtest/gtest.h>

TEST(T0, t1) {
    std::string const s = "abc";

    std::string const output = "abc";
    Solution sl;
    auto const ret = sl.ClearDigits(s);
    EXPECT_EQ(output, ret);

    // Explanation:
    // There is no digit in the string.
}

TEST(T0, t2) {
    std::string const s = "cb34";

    std::string const output = "";
    Solution sl;
    auto const ret = sl.ClearDigits(s);
    EXPECT_EQ(output, ret);
    /*
     * First, we apply the operation on s[2], and s becomes "c4".
     * Then we apply the operation on s[1], and s becomes "".
     */
}

int main(int argc, char* argv[]) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
