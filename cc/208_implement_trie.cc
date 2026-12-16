// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*A trie (pronounced as "try") or prefix tree is a tree data structure used to
efficiently store and retrieve keys in a dataset of strings. There are various
applications of this data structure, such as autocomplete and spellchecker.

Implement the Trie class:

Trie() Initializes the trie object.
void insert(String word) Inserts the string word into the trie.
boolean search(String word) Returns true if the string word is in the trie
(i.e., was inserted before), and false otherwise. boolean startsWith(String
prefix) Returns true if there is a previously inserted string word that has the
prefix prefix, and false otherwise.*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <array>
#include <cstddef>
#include <map>
#include <string>

#include "gtest/gtest.h"

namespace {

class Trie {
   private:
    class TrieNode {
       public:
        std::array<TrieNode*, 26> m_child{};
        bool m_is_end{false};
    };

    TrieNode* m_root;

    static void DeleteTrieNode(TrieNode* root) {
        if (root == nullptr) {
            return;
        }
        for (TrieNode* const child : root->m_child) {
            DeleteTrieNode(child);
        }
        delete root;
    }

    TrieNode* FindNode(const std::string& word) {
        TrieNode* node = m_root;
        for (char const c : word) {
            node = node->m_child[static_cast<std::size_t>(c - 'a')];
            if (node == nullptr) {
                return nullptr;
            }
        }
        return node;
    }

   public:
    Trie() : m_root(new TrieNode()) {}
    ~Trie() { DeleteTrieNode(m_root); }
    Trie(const Trie&) = default;
    Trie& operator=(const Trie&) = default;
    Trie(Trie&&) = default;
    Trie& operator=(Trie&&) = default;

    void Insert(const std::string& word) {
        TrieNode* node = m_root;
        for (char const c : word) {
            TrieNode*& child = node->m_child[static_cast<std::size_t>(c - 'a')];
            if (child == nullptr) {
                child = new TrieNode();
            }
            node = child;
        }
        node->m_is_end = true;
    }

    bool Search(const std::string& word) {
        TrieNode const* const node = FindNode(word);
        return node != nullptr && node->m_is_end;
    }

    bool StartsWith(const std::string& prefix) {
        return FindNode(prefix) != nullptr;
    }
};

class TrieV1 {
    // 1 <= word.length, prefix.length <= 2000
    // word and prefix consist only of lowercase English letters.
    // At most 3 * 104 calls in total will be made to insert, search, and
    // startsWith.

    struct Tree {
        std::map<char, Tree> m_map;
        bool m_end{};
    };

    Tree m_root;

   public:
    void Insert(const std::string& word) {
        Tree* node = &m_root;
        for (char const c : word) {
            node = &node->m_map[c];
        }
        node->m_end = true;
    }

    bool Search(const std::string& word) {
        const Tree* node = &m_root;
        for (char const c : word) {
            auto const it = node->m_map.find(c);
            if (it == node->m_map.end()) {
                return false;
            }
            node = &it->second;
        }
        return node->m_end;
    }

    bool StartsWith(const std::string& prefix) {
        const Tree* node = &m_root;
        for (char const c : prefix) {
            auto const it = node->m_map.find(c);
            if (it == node->m_map.end()) {
                return false;
            }
            node = &it->second;
        }
        return true;
    }
};

/**
 * Your Trie object will be instantiated and called as such:
 * Trie* obj = new Trie();
 * obj->insert(word);
 * bool param_2 = obj->search(word);
 * bool param_3 = obj->startsWith(prefix);
 */

TEST(implementV, t1) {
    //    ["Trie", "insert", "search", "search", "startsWith", "insert",
    //    "search"]
    //    [[], ["apple"], ["apple"], ["app"], ["app"], ["app"], ["app"]]
    //    Output [null, null, true, false, true, null, true]

    bool ret = false;
    Trie* trie = new Trie();
    trie->Insert("apple");
    ret = trie->Search("apple");  // return True
    EXPECT_EQ(true, ret);
    ret = trie->Search("app");  // return False
    EXPECT_EQ(false, ret);
    ret = trie->StartsWith("app");  // return True
    EXPECT_EQ(true, ret);
    trie->Insert("app");
    ret = trie->Search("app");  // return True
    EXPECT_EQ(true, ret);
    delete trie;
}

TEST(implementtrieV2, t1) {
    //    ["Trie", "insert", "search", "search", "startsWith", "insert",
    //    "search"]
    //    [[], ["apple"], ["apple"], ["app"], ["app"], ["app"], ["app"]]
    //    Output [null, null, true, false, true, null, true]

    bool ret = false;
    auto* trie = new TrieV1();
    trie->Insert("apple");
    ret = trie->Search("apple");  // return True

    EXPECT_EQ(true, ret);
    ret = trie->StartsWith("purp");
    EXPECT_EQ(false, ret);
    trie->Insert("purple");

    ret = trie->Search("app");  // return False
    EXPECT_EQ(false, ret);
    ret = trie->StartsWith("app");  // return True
    EXPECT_EQ(true, ret);
    trie->Insert("app");
    ret = trie->Search("app");  // return True
    EXPECT_EQ(true, ret);
    delete trie;
}

void BenchMarkOther(benchmark::State& state) {
    for (auto&& _ : state) {
        bool ret = false;
        Trie* trie = new Trie();
        trie->Insert("apple");
        ret = trie->Search("apple");  // return True
        EXPECT_EQ(true, ret);
        ret = trie->Search("app");  // return False
        EXPECT_EQ(false, ret);
        ret = trie->StartsWith("app");  // return True
        EXPECT_EQ(true, ret);
        trie->Insert("app");
        ret = trie->Search("app");  // return True
        EXPECT_EQ(true, ret);
        delete trie;
    }
}
BENCHMARK(BenchMarkOther);

void BenchMarkMyImpl(benchmark::State& state) {
    for (auto&& _ : state) {
        bool ret = false;
        auto* trie = new TrieV1();
        trie->Insert("apple");
        ret = trie->Search("apple");  // return True
        EXPECT_EQ(true, ret);
        ret = trie->Search("app");  // return False
        EXPECT_EQ(false, ret);
        ret = trie->StartsWith("app");  // return True
        EXPECT_EQ(true, ret);
        trie->Insert("app");
        ret = trie->Search("app");  // return True
        EXPECT_EQ(true, ret);
        delete trie;
    }
}
BENCHMARK(BenchMarkMyImpl);

}  // namespace
