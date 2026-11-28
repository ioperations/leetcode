// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
Implement the BSTIterator class that represents an iterator over the in-order
traversal of a binary search tree (BST):

BSTIterator(TreeNode root) Initializes an object of the BSTIterator class. The
root of the BST is given as part of the constructor. The pointer should be
initialized to a non-existent number smaller than any element in the BST.
boolean hasNext() Returns true if there exists a number in the traversal to the
right of the pointer, otherwise returns false. int next() Moves the pointer to
the right, then returns the number at the pointer. Notice that by initializing
the pointer to a non-existent smallest number, the first call to next() will
return the smallest element in the BST.

You may assume that next() calls will always be valid. That is, there will be at
least a next number in the in-order traversal when next() is called.
*/

#include <stack>

#include "datastruct_base.hh"
#include "gtest/gtest.h"

using namespace Tree;

namespace {
template <typename T>
class BSTIterator {
   private:
    TreeNode<T>* m_pt;
    std::stack<TreeNode<T>*> m_s;

    void PushStack(TreeNode<T>* node) {
        while (node != nullptr) {
            m_s.push(node);
            node = node->left;
        }
    }
    // pushed the left subtree to the stack
   public:
    explicit BSTIterator(TreeNode<T>* root) : m_pt(root) { PushStack(m_pt); }

    int next() {
        TreeNode<T> const* temp = nullptr;
        temp = m_s.top();
        m_s.pop();
        PushStack(temp->right);
        return temp->val;
    }

    // We pop the top node return its value
    // then we push its right subtree to stack to continue inorder traversal

    bool hasNext() { return !m_s.empty(); }
    // if stack is empty then we have already traversed out tree
};

/**
 * Your BSTIterator object will be instantiated and called as such:
 * BSTIterator* obj = new BSTIterator(root);
 * int param_1 = obj->next();
 * bool param_2 = obj->hasNext();
 */

#include <vector>

TEST(BinarySearchTreeIterator, t1) {
    TreeNode<int>* root = ConstructTree(std::vector<int>{1, 2, 4, 5, 6});

    auto* it = new BSTIterator(root);

    EXPECT_EQ(true, it->hasNext());

    delete it;

    FreeTreeNode(root);
}

TEST(BinarySearchTreeIterator, t2) {
    TreeNode<int>* root = ConstructTree(std::vector<int>{7, 3, 15, 9, 20});

    auto* it = new BSTIterator(root);
    EXPECT_EQ(3, it->next());
    EXPECT_EQ(7, it->next());
    EXPECT_EQ(true, it->hasNext());
    EXPECT_EQ(9, it->next());
    EXPECT_EQ(true, it->hasNext());
    EXPECT_EQ(15, it->next());
    EXPECT_EQ(true, it->hasNext());
    EXPECT_EQ(20, it->next());
    EXPECT_EQ(false, it->hasNext());

    delete it;

    FreeTreeNode(root);
}
}  // namespace
