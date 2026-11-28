// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given a n-ary tree, find its maximum depth.

The maximum depth is the number of nodes along the longest path from the root
node down to the farthest leaf node.

Nary-Tree input serialization is represented in their level order traversal,
each group of children is separated by the null value (See examples).

*/

#include <algorithm>
#include <functional>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Node {
   public:
    int m_val{};
    vector<Node*> m_children;

    Node() = default;

    explicit Node(int val) : m_val(val) {}

    Node(int val, vector<Node*> children)
        : m_val(val), m_children(std::move(children)) {}
};

class Solution {
   public:
    int MaxDepth(Node* root) {
        function<int(Node*)> fun = [&](Node* node) -> int {
            if (node == nullptr) return 0;
            int ret = 0;
            for (auto& ptr : node->m_children) {
                ret = max(ret, fun(ptr));
            }

            return ret + 1;
        };

        return fun(root);
    }
};

#define null std::nullopt

vector<Node*> ConstructTreeNode(Node* z1, vector<int> const& z) {
    for (auto const& ptr : z) {
        Node* const ptrn = new Node(ptr);
        z1->m_children.push_back(ptrn);
    }
    return z1->m_children;
}

Node* ConstructTreeNode(vector<optional<int>>& elements) {
    const Node n;
    if (elements.size() == 0) {
        return nullptr;
    }
    Node* ptr = new Node(elements.at(0).value());
    queue<Node*> q;
    q.push(ptr);

    bool continue_loop = true;
    int i = 2;
    const int size = static_cast<int>(elements.size());
    while (continue_loop) {
        vector<int> z;
        while (i < size && elements.at(i).has_value()) {
            z.push_back(elements.at(i).value());
            i++;
        }
        Node* z1 = q.front();
        const vector<Node*> ret = ConstructTreeNode(z1, z);
        for (auto& ptr : ret) {
            q.push(ptr);
        }
        q.pop();
        i++;
        if (i >= static_cast<int>(elements.size())) {
            continue_loop = false;
        }
    }

    return ptr;
}

void FreeNode(Node const* n) {
    if (n == nullptr) {
        return;
    }
    for (auto& ptr : n->m_children) {
        FreeNode(ptr);
    }
    delete n;
}

TEST(Memleak, t1) {
    vector<optional<int>> z{1, optional<int>{}, 3, 2, 4, optional<int>{}, 5, 6};
    Node const* n = ConstructTreeNode(z);
    FreeNode(n);
}

TEST(MaximumDepthOfNAryTree, t1) {
    vector<optional<int>> z{1, optional<int>{}, 3, 2, 4, optional<int>{}, 5, 6};
    Node* n = ConstructTreeNode(z);
    const int output = 3;
    Solution sl;
    const int ret = sl.MaxDepth(n);
    EXPECT_EQ(output, ret);
    FreeNode(n);
}

TEST(MaximumDepthOfNAryTree, t2) {
    vector<optional<int>> z{1,    null, 2,    3,    4,    5,    null, null, 6,
                            7,    null, 8,    null, 9,    10,   null, null, 11,
                            null, 12,   null, 13,   null, null, 14};
    Node* n = ConstructTreeNode(z);
    Solution sl;
    const int output = 5;
    const int ret = sl.MaxDepth(n);
    EXPECT_EQ(output, ret);
    FreeNode(n);
}

}  // namespace
