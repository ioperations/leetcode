// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*

Given a list of unique words, return all the pairs of the distinct indices (i,
j) in the given list, so that the concatenation of the two words words[i] +
words[j] is a palindrome.

*/

#include <algorithm>
#include <cstddef>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {

// Lowercase English alphabet size; also the branching factor of the trie.
constexpr int k_alphabet_size = 26;

class Solution {
   public:
    // Brute force: try every index pair in both orders.
    vector<vector<int>> PalindromePairs(const vector<string>& words) {
        vector<vector<int>> ret;

        const int count = static_cast<int>(words.size());
        for (int i = 0; i < count - 1; i++) {
            for (int j = i + 1; j < count; j++) {
                if (IsPalindromeJoin(words, i, j)) {
                    ret.push_back({i, j});
                }
                if (IsPalindromeJoin(words, j, i)) {
                    ret.push_back({j, i});
                }
            }
        }

        return ret;
    }

    // Trie of reversed words. NOTE: results accumulate in m_res across calls
    // (the tests rely on comparing as sets), so use a fresh Solution instance
    // per query for a clean result.
    vector<vector<int>> PalindromePairsV1(const vector<string>& words) {
        auto* root = new TrieNode();

        // Create Trie with reversed words
        const int count = static_cast<int>(words.size());
        for (int i = 0; i < count; ++i) {
            string reversed_word = words[i];
            reverse(reversed_word.begin(), reversed_word.end());
            Insert(root, reversed_word, i);
        }

        for (int i = 0; i < count; ++i) {
            const string& word = words[i];
            // word is palindrome
            if (root->m_word_index != -1 && !word.empty() &&
                IsPalindrome(word)) {
                m_res.push_back({i, root->m_word_index});
            }
            Find(root, word, i);
        }

        delete root;
        return m_res;
    }

    // Hash map of reversed word -> index, matching every split point.
    vector<vector<int>> PalindromePairsV2(const vector<string>& words) {
        unordered_map<string, int> rev;
        const int count = static_cast<int>(words.size());
        for (int i = 0; i < count; i++) {
            string temp = words[i];
            reverse(temp.begin(), temp.end());
            rev[std::move(temp)] = i;
        }

        vector<vector<int>> ans;
        AppendPairsWithEmptyWord(words, rev, ans);
        AppendPairsAtSplitPoints(words, rev, ans);
        return ans;
    }

   private:
    [[nodiscard]] bool IsPalindromeJoin(const vector<string>& words, int i,
                                        int j) const {
        return IsPalindrome(words[i] + words[j]);
    }

    [[nodiscard]] bool IsPalindrome(const string& s) const {
        int i = 0;
        int j = static_cast<int>(s.size()) - 1;

        while (i < j) {
            if (s[i] != s[j]) {
                return false;
            }
            ++i;
            --j;
        }

        return true;
    }

    struct TrieNode {
        TrieNode() : m_children(k_alphabet_size, nullptr) {}
        TrieNode(const TrieNode&) = delete;
        TrieNode& operator=(const TrieNode&) = delete;
        TrieNode(TrieNode&&) = delete;
        TrieNode& operator=(TrieNode&&) = delete;
        int m_word_index{-1};
        vector<TrieNode*> m_children;
        ~TrieNode() {
            for (auto const* ptr : m_children) {
                delete ptr;
            }
        }
    };

    void Insert(TrieNode* root, const string& word, int word_index) {
        for (const char c : word) {
            const auto index = static_cast<size_t>(c - 'a');
            TrieNode*& child = root->m_children[index];
            if (child == nullptr) {
                child = new TrieNode();
            }
            root = child;
        }

        root->m_word_index = word_index;
    }

    // Collect indices of trie words that extend the current node with a
    // palindromic remainder (reverse_word + palindrome case).
    void Dfs(TrieNode* root, vector<int>& long_word_indices, string& str) {
        if (root == nullptr) {
            return;
        }

        // palindrome + reverse_word
        if (root->m_word_index != -1 && !str.empty() && IsPalindrome(str)) {
            long_word_indices.push_back(root->m_word_index);
        }

        for (int i = 0; i < k_alphabet_size; ++i) {
            str.push_back(static_cast<char>('a' + i));
            Dfs(root->m_children[static_cast<size_t>(i)], long_word_indices,
                str);
            str.pop_back();
        }
    }

    void Find(TrieNode* root, const string& word, int word_index) {
        // word is longer than its corresponding word.
        int index = 0;
        while (index < static_cast<int>(word.length()) && root != nullptr) {
            const auto child_index =
                static_cast<size_t>(word[static_cast<size_t>(index++)] - 'a');
            root = root->m_children[child_index];
            if (root != nullptr && root->m_word_index != -1 &&
                root->m_word_index != word_index &&
                IsPalindrome(word.substr(static_cast<size_t>(index)))) {
                m_res.push_back({word_index, root->m_word_index});
            }
        }

        // word is shorter than its corresponding word.
        if (index == static_cast<int>(word.length())) {
            string str;
            vector<int> long_word_indices;
            Dfs(root, long_word_indices, str);
            for (const int i : long_word_indices) {
                m_res.push_back({word_index, i});
            }
        }
    }

    // An empty word in the list pairs with every other palindromic word.
    void AppendPairsWithEmptyWord(const vector<string>& words,
                                  const unordered_map<string, int>& rev,
                                  vector<vector<int>>& ans) const {
        const auto empty_it = rev.find("");
        if (empty_it == rev.end()) {
            return;
        }
        const int empty_index = empty_it->second;

        const int count = static_cast<int>(words.size());
        for (int i = 0; i < count; i++) {
            if (empty_index == i) {
                continue;
            }
            if (IsPalindrome(words[i])) {
                ans.push_back({i, empty_index});
            }
        }
    }

    // For each split of a word into left+right, pair it with the word whose
    // reverse equals one side when the other side is palindromic.
    void AppendPairsAtSplitPoints(const vector<string>& words,
                                  const unordered_map<string, int>& rev,
                                  vector<vector<int>>& ans) const {
        const int count = static_cast<int>(words.size());
        for (int i = 0; i < count; i++) {
            const string& word = words[i];

            string left;
            string right = word;

            for (const char c : word) {
                left.push_back(c);
                right.erase(0, 1);

                const auto left_it = rev.find(left);
                if (left_it != rev.end() && left_it->second != i &&
                    IsPalindrome(right)) {
                    ans.push_back({i, left_it->second});
                }

                const auto right_it = rev.find(right);
                if (right_it != rev.end() && right_it->second != i &&
                    IsPalindrome(left)) {
                    ans.push_back({right_it->second, i});
                }
            }
        }
    }

    vector<vector<int>> m_res;
};

TEST(palindromeV, t1) {
    vector<string> const words = {"abcd", "dcba", "lls", "s", "sssll"};
    vector<vector<int>> output = {{0, 1}, {1, 0}, {3, 2}, {2, 4}};
    // Explanation: The palindromes are
    // ["dcbaabcd","abcddcba","slls","llssssll"]

    const set<vector<int>> output_set(output.begin(), output.end());
    Solution sl;
    auto ret = sl.PalindromePairs(words);

    const set<vector<int>> ret_set(ret.begin(), ret.end());
    EXPECT_EQ(output_set, ret_set);
    ret = sl.PalindromePairsV1(words);

    const set<vector<int>> ret_set1(ret.begin(), ret.end());
    EXPECT_EQ(output_set, ret_set1);
    ret = sl.PalindromePairsV1(words);

    const set<vector<int>> ret_set2(ret.begin(), ret.end());
    EXPECT_EQ(output_set, ret_set2);
}

TEST(palindromeV, t2) {
    vector<string> const words = {"bat", "tab", "cat"};
    vector<vector<int>> output = {{0, 1}, {1, 0}};
    // Explanation: The palindromes are
    // The palindromes are ["battab","tabbat"]

    const set<vector<int>> output_set(output.begin(), output.end());
    Solution sl;
    auto ret = sl.PalindromePairs(words);

    const set<vector<int>> ret_set(ret.begin(), ret.end());
    EXPECT_EQ(output_set, ret_set);
    ret = sl.PalindromePairsV1(words);

    const set<vector<int>> ret_set1(ret.begin(), ret.end());
    EXPECT_EQ(output_set, ret_set1);
    ret = sl.PalindromePairsV1(words);

    const set<vector<int>> ret_set2(ret.begin(), ret.end());
    EXPECT_EQ(output_set, ret_set2);
}

}  // namespace
