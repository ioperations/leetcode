// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given a binary tree where node values are digits from 1 to 9. A path in the
binary tree is said to be pseudo-palindromic if at least one permutation of the
node values in the path is a palindrome.

Return the number of pseudo-palindromic paths going from the root node to leaf
nodes.*/

#include <algorithm>
#include <optional>
#include <stack>
#include <vector>

#include "datastruct_base.hh"
#include "gtest/gtest.h"

using namespace std;
using namespace Tree;

namespace {

// Node values are digits 1..9; index 0 of the counter vector stays unused.
constexpr int kValueCount = 10;
// A path can be rearranged into a palindrome iff at most one value occurs an
// odd number of times.
constexpr int kMaxOddCounts = 1;

class Solution {
   public:
    template <typename T>
    int PseudoPalindromicPaths(TreeNode<T>* root) {
        if (root == nullptr) return 0;
        std::vector<int> counts(kValueCount, 0);
        Dfs(root, counts);
        return m_count;
    }

    template <typename T>
    int PseudoPalindromicPathsV1(TreeNode<T>* root) {
        if (root == nullptr) return 0;
        std::vector<TreeNode<T>*> path;
        std::stack<TreeNode<T>*> pending;
        pending.push(root);
        int sum = 0;
        while (!pending.empty()) {
            auto* top = pending.top();
            path.push_back(top);
            pending.pop();
            if (top->left != nullptr || top->right != nullptr) {
                if (top->left != nullptr) pending.push(top->left);
                if (top->right != nullptr) pending.push(top->right);
            } else {
                if (IsPalindromic(path)) {
                    sum++;
                }
                path.pop_back();
            }
        }

        return sum;
    }

   private:
    template <typename T>
    void Dfs(TreeNode<T>* root, std::vector<int>& counts) {
        counts.at(root->val)++;

        if (root->left == nullptr && root->right == nullptr) {
            int count_odd = 0;
            for (const int count : counts) {
                if (count % 2 == 1) {
                    count_odd++;
                }
            }
            if (count_odd <= kMaxOddCounts) {
                m_count++;
            }
        } else {
            if (root->left != nullptr) {
                Dfs(root->left, counts);
            }
            if (root->right != nullptr) {
                Dfs(root->right, counts);
            }
        }

        // undo this node's contribution when backtracking
        counts.at(root->val)--;
    }

    // NOTE: sorts its copy of the node list; called with a copy of `path` on
    // purpose (the caller's path must keep its traversal order).
    template <typename T>
    bool IsPalindromic(std::vector<TreeNode<T>*> nodes) {
        if (nodes.size() <= 1) return true;
        std::sort(nodes.begin(), nodes.end(),
                  [](const TreeNode<T>* lft, const TreeNode<T>* rht) -> bool {
                      return lft->val > rht->val;
                  });

        int last = nodes.at(0)->val;
        int count = 1;

        const int size = static_cast<int>(nodes.size());
        bool allow = true;

        for (int j = 1; j < size; j++) {
            if (nodes.at(j)->val == last) {
                count++;
                continue;
            }
            if (count % 2 == 0) {
                count = 0;
                last = nodes.at(j)->val;
            } else if (allow) {
                allow = false;
                count = 1;
                last = nodes.at(j)->val;
            } else {
                return false;
            }
        }
        return true;
    }

    int m_count = 0;
};

TEST(PseudoPalindromicPathsInABinaryTree, t1) {
    /*
                             _______
                             |     |
                             |  2  |
                             |_____|
                      _______         _______
                      |     |         |     |
                      |  3  |         |  1  |
                      |_____|         |_____|
             _______    _______    _______   _______
             |     |    |     |    |     |   |     |
             |  3  |    |  1  |    |     |   |  1  |
             |_____|    |_____|    |_____|   |_____|


    */
    std::vector<optional<int>> const root = {2, 3, 1, 3, 1, std::nullopt, 1};
    int const output = 2;
    auto* node = ConstructBinaryTree(root);
    ASSERT_NE(nullptr, node);

    // Explanation: The figure above represents the given binary tree. There are
    // three paths going from the root node to leaf nodes: the red path [2,3,3],
    // the green path [2,1,1], and the path [2,3,1]. Among these paths only red
    // path and green path are pseudo-palindromic paths since the red path
    // [2,3,3] can be rearranged in [3,2,3] (palindrome) and the green path
    // [2,1,1] can be rearranged in [1,2,1] (palindrome).
    Solution sl;
    int const ret = sl.PseudoPalindromicPaths(node);
    EXPECT_EQ(output, ret);
    FreeTreeNode(node);
}

TEST(PseudoPalindromicPathsInABinaryTree, t2) {
    std::vector<optional<int>> const root = {2,
                                             1,
                                             1,
                                             1,
                                             3,
                                             std::nullopt,
                                             std::nullopt,
                                             std::nullopt,
                                             std::nullopt,
                                             std::nullopt,
                                             1};
    /*
                             _______
                             |     |
                             |  2  |
                             |_____|
                      _______         _______
                      |     |         |     |
                      |  1  |         |  1  |
                      |_____|         |_____|
             _______    _______    _______   _______
             |     |    |     |    |     |   |     |
             |  1  |    |  3  |    |     |   |     |
             |_____|    |_____|    |_____|   |_____|

       _______ ____   _____   ____
       |     | |  |   |   |  |   |
       |     | |  |   |   |  | 1 |
       |_____| |__|   |___|  |___|

    */

    int const output = 1;
    auto* node = ConstructBinaryTree(root);
    ASSERT_NE(nullptr, node);
    // The figure above represents the given binary tree. There are three paths
    // going from the root node to leaf nodes: the green path [2,1,1], the path
    // [2,1,3,1], and the path [2,1]. Among these paths only the green path is
    // pseudo-palindromic since [2,1,1] can be rearranged in [1,2,1]
    // (palindrome).

    Solution sl;
    int const ret = sl.PseudoPalindromicPaths(node);
    EXPECT_EQ(output, ret);
    FreeTreeNode(node);
}

TEST(PseudoPalindromicPathsInABinaryTree, t3) {
    std::vector<optional<int>> const root = {9};
    int const output = 1;
    auto* node = ConstructBinaryTree(root);
    ASSERT_NE(nullptr, node);

    Solution sl;
    int const ret = sl.PseudoPalindromicPaths(node);
    EXPECT_EQ(output, ret);
    FreeTreeNode(node);
}

TEST(PseudoPalindromicPathsInABinaryTreeV2, t1) {
    /*
                             _______
                             |     |
                             |  2  |
                             |_____|
                      _______         _______
                      |     |         |     |
                      |  3  |         |  1  |
                      |_____|         |_____|
             _______    _______    _______   _______
             |     |    |     |    |     |   |     |
             |  3  |    |  1  |    |     |   |  1  |
             |_____|    |_____|    |_____|   |_____|


    */
    std::vector<optional<int>> const root = {2, 3, 1, 3, 1, std::nullopt, 1};
    int const output = 2;
    auto* node = ConstructBinaryTree(root);
    ASSERT_NE(nullptr, node);

    // Explanation: The figure above represents the given binary tree. There are
    // three paths going from the root node to leaf nodes: the red path [2,3,3],
    // the green path [2,1,1], and the path [2,3,1]. Among these paths only red
    // path and green path are pseudo-palindromic paths since the red path
    // [2,3,3] can be rearranged in [3,2,3] (palindrome) and the green path
    // [2,1,1] can be rearranged in [1,2,1] (palindrome).
    Solution sl;
    int const ret = sl.PseudoPalindromicPathsV1(node);
    EXPECT_EQ(output, ret);
    FreeTreeNode(node);
}

TEST(PseudoPalindromicPathsInABinaryTreeV2, t2) {
    std::vector<optional<int>> const root = {2,
                                             1,
                                             1,
                                             1,
                                             3,
                                             std::nullopt,
                                             std::nullopt,
                                             std::nullopt,
                                             std::nullopt,
                                             std::nullopt,
                                             1};
    /*
                             _______
                             |     |
                             |  2  |
                             |_____|
                      _______         _______
                      |     |         |     |
                      |  1  |         |  1  |
                      |_____|         |_____|
             _______    _______    _______   _______
             |     |    |     |    |     |   |     |
             |  1  |    |  3  |    |     |   |     |
             |_____|    |_____|    |_____|   |_____|

       _______ ____   _____   ____
       |     | |  |   |   |  |   |
       |     | |  |   |   |  | 1 |
       |_____| |__|   |___|  |___|

    */

    int const output = 1;
    auto* node = ConstructBinaryTree(root);
    ASSERT_NE(nullptr, node);
    // The figure above represents the given binary tree. There are three paths
    // going from the root node to leaf nodes: the green path [2,1,1], the path
    // [2,1,3,1], and the path [2,1]. Among these paths only the green path is
    // pseudo-palindromic since [2,1,1] can be rearranged in [1,2,1]
    // (palindrome).

    Solution sl;
    int const ret = sl.PseudoPalindromicPathsV1(node);
    EXPECT_EQ(output, ret);
    FreeTreeNode(node);
}

TEST(PseudoPalindromicPathsInABinaryTreeV2, t3) {
    std::vector<optional<int>> const root = {9};
    int const output = 1;
    auto* node = ConstructBinaryTree(root);
    ASSERT_NE(nullptr, node);

    Solution sl;
    int const ret = sl.PseudoPalindromicPathsV1(node);
    EXPECT_EQ(output, ret);
    FreeTreeNode(node);
}

}  // namespace
