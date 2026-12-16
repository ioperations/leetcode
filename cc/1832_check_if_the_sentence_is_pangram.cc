// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*A pangram is a sentence where every letter of the English alphabet appears at
least once.

Given a string sentence containing only lowercase English letters, return true
if sentence is a pangram, or false otherwise.

*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <set>
#include <string>

#include "gtest/gtest.h"

namespace {

class Solution {
   public:
    bool CheckIfPangram(std::string& sentence) const {
        std::set<char> const s(sentence.begin(), sentence.end());
        constexpr int k_alphabet_size = 26;
        return s.size() == k_alphabet_size;
    }
    bool CheckIfPangramV2(std::string& sentence) const {
        constexpr int k_alphabet_size = 26;
        int const max = (1 << k_alphabet_size) - 1;
        int temp = 0;
        for (auto const& ptr : sentence) {
            temp |= 1 << (ptr - 'a');
            if (temp == max) {
                return true;
            }
        }
        return false;
    }
};

TEST(CheckIfTheSentenceIsPangram, t1) {
    std::string sentence = "thequickbrownfoxjumpsoverthelazydog";
    bool const output = true;
    // Explanation: sentence contains at least one of every letter of the
    // English alphabet.
    Solution const sl;
    bool const ret = sl.CheckIfPangram(sentence);
    EXPECT_EQ(output, ret);
}

TEST(CheckIfTheSentenceIsPangram, t2) {
    std::string sentence = "leetcode";
    bool const output = false;
    Solution const sl;
    bool const ret = sl.CheckIfPangram(sentence);
    EXPECT_EQ(output, ret);
}

TEST(CheckIfTheSentenceIsPangramV2, t1) {
    std::string sentence = "thequickbrownfoxjumpsoverthelazydog";
    bool const output = true;
    // Explanation: sentence contains at least one of every letter of the
    // English alphabet.
    Solution const sl;
    bool const ret = sl.CheckIfPangramV2(sentence);
    EXPECT_EQ(output, ret);
}

TEST(CheckIfTheSentenceIsPangramV2, t2) {
    std::string sentence = "leetcode";
    bool const output = false;
    Solution const sl;
    bool const ret = sl.CheckIfPangramV2(sentence);
    EXPECT_EQ(output, ret);
}

static void BenchMarkV1(benchmark::State& state) {
    std::string sentence = "thequickbrownfoxjumpsoverthelazydog";
    for (auto&& _ : state) {
        bool const output = true;
        // Explanation: sentence contains at least one of every letter of the
        // English alphabet.
        Solution const sl;
        bool const ret = sl.CheckIfPangram(sentence);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchMarkV1);

static void BenchMarkV2(benchmark::State& state) {
    std::string sentence = "thequickbrownfoxjumpsoverthelazydog";
    for (auto&& _ : state) {
        bool const output = true;
        // Explanation: sentence contains at least one of every letter of the
        // English alphabet.
        Solution const sl;
        bool const ret = sl.CheckIfPangramV2(sentence);
        EXPECT_EQ(output, ret);
    }
}
BENCHMARK(BenchMarkV2);

}  // namespace
