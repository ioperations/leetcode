// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*International Morse Code defines a standard encoding where each letter is
mapped to a series of dots and dashes, as follows:

'a' maps to ".-",
'b' maps to "-...",
'c' maps to "-.-.", and so on.
For convenience, the full table for the 26 letters of the English alphabet is
given below:

[".-","-...","-.-.","-..",".","..-.","--.","....","..",".---","-.-",".-..","--","-.","---",".--.","--.-",".-.","...","-","..-","...-",".--","-..-","-.--","--.."]
Given an array of strings words where each word can be written as a
concatenation of the Morse code of each letter.

For example, "cab" can be written as "-.-..--...", which is the concatenation of
"-.-.", ".-", and "-...". We will call such a concatenation the transformation
of a word. Return the number of different transformations among all words we
have.*/
#include <array>
#include <cstddef>
#include <set>
#include <string>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
std::array<char const*, 26> const table = {
    {".-",   "-...", "-.-.", "-..",  ".",   "..-.", "--.",  "....", "..",
     ".---", "-.-",  ".-..", "--",   "-.",  "---",  ".--.", "--.-", ".-.",
     "...",  "-",    "..-",  "...-", ".--", "-..-", "-.--", "--.."}};

class Solution {
    std::string Convert(std::string& s) {
        string ret;
        for (auto const chars : s) {
            ret += table.at(static_cast<std::size_t>(chars - 'a'));
        }

        return ret;
    }

   public:
    int UniqueMorseRepresentations(vector<string>& words) {
        // pass
        std::set<string> set;
        for (auto& ptr : words) {
            set.insert(Convert(ptr));
        }

        return static_cast<int>(set.size());
    }
};

TEST(UniqueMorseCodeWords, t1) {
    vector<string> words = {"gin", "zen", "gig", "msg"};
    int const output = 2;
    /*
    Explanation: The transformation of each word is:
    "gin" -> "--...-."
    "zen" -> "--...-."
    "gig" -> "--...--."
    "msg" -> "--...--."
    There are 2 different transformations: "--...-." and "--...--.".
    */
    Solution sl;

    int const ret = sl.UniqueMorseRepresentations(words);
    EXPECT_EQ(output, ret);
}

TEST(UniqueMorseCodeWords, t2) {
    vector<string> words = {"a"};
    int const output = 1;
    Solution sl;

    int const ret = sl.UniqueMorseRepresentations(words);
    EXPECT_EQ(output, ret);
}
}  // namespace
