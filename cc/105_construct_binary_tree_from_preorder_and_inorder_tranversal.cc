// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given two integer arrays preorder and inorder where preorder is the preorder
 * traversal of a binary tree and inorder is the inorder traversal of the same
 * tree, construct and return the binary tree.*/

//* Definition for a binary tree node.
#include <cstddef>
#include <unordered_map>
#include <vector>

#include "datastruct_base.hh"
#include "gtest/gtest.h"

using namespace Tree;
using namespace std;
namespace {

// Inclusive index range [lo, hi] of a traversal sub-array.
struct IndexRange {
    int lo = 0;
    int hi = 0;
};

class Solution {
   public:
    template <typename T>
    TreeNode<T>* Build(vector<T>& preorder, IndexRange p_range,
                       unordered_map<int, int>& inorder_map,
                       IndexRange i_range) {
        if (p_range.lo > p_range.hi || i_range.lo > i_range.hi) return nullptr;

        auto* root = new TreeNode(preorder[static_cast<size_t>(p_range.lo)]);
        int const i_root = inorder_map[root->val];
        int const nums_left = i_root - i_range.lo;

        root->left =
            Build(preorder, {p_range.lo + 1, p_range.lo + nums_left},
                  inorder_map, {i_range.lo, i_root - 1});
        root->right =
            Build(preorder, {p_range.lo + 1 + nums_left, p_range.hi},
                  inorder_map, {i_root + 1, i_range.hi});

        return root;
    }
    template <typename T>
    TreeNode<T>* BuildTree(vector<T>& preorder, vector<T>& inorder) {
        unordered_map<int, int> inorder_map;
        for (int i = 0; i < static_cast<int>(inorder.size()); i++) {
            inorder_map[inorder[static_cast<size_t>(i)]] = i;
        }

        return Build(preorder, {0, static_cast<int>(preorder.size()) - 1},
                     inorder_map, {0, static_cast<int>(inorder.size()) - 1});
    }
};

using namespace std;

TEST(ConstructBinaryTreeFromPreorderAndInorderTranversal, t1) {
    vector<int> preorder = {3, 9, 20, 15, 7}, inorder = {9, 3, 15, 20, 7};
    Solution sl;
    auto* node = sl.BuildTree(preorder, inorder);
    std::vector<int> ret;
    BfsSearch(node, ret);

    FreeTreeNode(node);
    vector<int> const output = {3, 9, 20, 15, 7};
    EXPECT_EQ(output, ret);
}

TEST(ConstructBinaryTreeFromPreorderAndInorderTranversal, t2) {
    vector<int> preorder = {-1}, inorder = {-1};
    Solution sl;
    auto* node = sl.BuildTree(preorder, inorder);
    std::vector<int> ret;
    BfsSearch(node, ret);

    FreeTreeNode(node);
    vector<int> const output = {-1};
    EXPECT_EQ(output, ret);
}

}  // namespace