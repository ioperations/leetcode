// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
 * You have n  tiles, where each tile has one letter tiles[i] printed on it.
 * Return the number of possible non-empty sequences of letters you can make
 * using the letters printed on those tiles.
 *
 */

#include <cstddef>
#include <set>
#include <string>
#include <vector>

using namespace std;

namespace {
class Solution {
   public:
    int NumTilePossibilities(const string& tiles) {
        // 1 <= tiles.length <= 7
        // tiles consists of uppercase English letters.

        m_s = tiles;
        m_size = static_cast<int>(tiles.size());
        for (int i = 0; i < m_size; i++) {
            m_visiable.push_back(true);
        }

        int ret = 0;
        string s;
        Gen(s, ret);

        return ret;
    }

    void Gen(string& str, int& num, bool allow_end = false) {
        if (allow_end && m_cache.count(str) == 0) {
            num += 1;
            m_cache.emplace(str);
        }

        for (int i = 0; i < m_size; i++) {
            if (!m_visiable.at(static_cast<size_t>(i))) {
                continue;
            }

            m_visiable.at(static_cast<size_t>(i)) = false;
            str += m_s.at(static_cast<size_t>(i));

            Gen(str, num, true);

            str.erase(str.end() - 1);
            m_visiable.at(static_cast<size_t>(i)) = true;
        }
    }

    std::set<string> m_cache;
    int m_size = 0;
    string m_s;
    vector<bool> m_visiable;
};
}  // namespace

#include <gtest/gtest.h>

TEST(T0, t1) {
    string const tiles = "AAB";
    int const output = 8;
    Solution sl;
    int const ret = sl.NumTilePossibilities(tiles);
    EXPECT_EQ(output, ret);
}

TEST(T0, t2) {
    string const tiles = "AAABBC";
    int const output = 188;
    Solution sl;
    int const ret = sl.NumTilePossibilities(tiles);
    EXPECT_EQ(output, ret);
}

TEST(T0, t3) {
    string const tiles = "V";
    int const output = 1;
    Solution sl;
    int const ret = sl.NumTilePossibilities(tiles);
    EXPECT_EQ(output, ret);
}

int main(int argc, char* argv[]) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
