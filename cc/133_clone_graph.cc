// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*Given a reference of a node in a connected undirected graph.
Return a deep copy (clone) of the graph.
Each node in the graph contains a value (int) and a list (List[Node]) of its
neighbors.
class Node {
    public int val;
    public List<Node> neighbors;
}
Test case format:
For simplicity, each node's value is the same as the node's index (1-indexed).
For example, the first node with val == 1, the second node with val == 2, and so
on. The graph is represented in the test case using an adjacency list.
An adjacency list is a collection of unordered lists used to represent a finite
graph. Each list describes the set of neighbors of a node in the graph.
The given node will always be the first node with val = 1. You must return the
copy of the given node as a reference to the cloned graph.
*/

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <queue>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

// Definition for a Node.
namespace {
class Node {
   public:
    int m_val;
    vector<Node*> m_neighbors;
    Node() : m_val(0), m_neighbors() {}
    explicit Node(int my_val) : m_val(my_val), m_neighbors() {}
    Node(int my_val, vector<Node*> my_neighbors)
        : m_val(my_val), m_neighbors(std::move(my_neighbors)) {}
};

class Solution {
   public:
    // DFS clone keyed by node value (values are unique per problem statement).
    Node* CloneGraph(Node* node) {
        // node is nullptr then graph is empty
        if (node == nullptr) return nullptr;

        // return node object from track if already created
        if (const auto tracked = m_track.find(node->m_val);
            tracked != m_track.end()) {
            return tracked->second;
        }

        // create new node from node value and remember it before recursing so
        // that cycles terminate
        auto* cloned = new Node(node->m_val);
        m_track[node->m_val] = cloned;

        // add neighbor node objects of current node in to new node's neighbor
        // from DFS call
        for (Node* const neighbor : node->m_neighbors) {
            cloned->m_neighbors.push_back(CloneGraph(neighbor));
        }

        // return new node object
        return cloned;
    }

    // BFS clone keyed by the original node pointer. The clones are owned by
    // shared_ptrs held in m_visited, so the returned raw pointer stays valid
    // only while the Solution object lives.
    Node* CloneGraphV2(Node* node) {
        if (node == nullptr) {
            return nullptr;
        }

        m_visited.clear();
        queue<Node*> q;
        q.push(node);
        m_visited[node] = make_shared<Node>(node->m_val);

        while (!q.empty()) {
            Node* const current = q.front();
            q.pop();

            for (Node* const neighbor : current->m_neighbors) {
                if (m_visited.find(neighbor) == m_visited.end()) {
                    m_visited[neighbor] = make_shared<Node>(neighbor->m_val);
                    q.push(neighbor);
                }
                m_visited[current]->m_neighbors.push_back(
                    m_visited[neighbor].get());
            }
        }

        return m_visited[node].get();
    }

   private:
    unordered_map<int, Node*> m_track;
    unordered_map<Node*, shared_ptr<Node>> m_visited;
};

// Returns the node with value v, creating (and registering) it on demand.
Node* GetOrInsert(std::map<int, Node*>& nodes, int v) {
    Node*& slot = nodes[v];
    if (slot == nullptr) {
        slot = new Node(v);
    }
    return slot;
}

Node* BuildNode(const vector<vector<int>>& adj_list) {
    std::map<int, Node*> nodes;
    int count = 1;
    for (const auto& neighbors : adj_list) {
        for (const int neighbor : neighbors) {
            Node* const to_insert = GetOrInsert(nodes, neighbor);
            Node* const to_be_insert = GetOrInsert(nodes, count);
            to_be_insert->m_neighbors.push_back(to_insert);
        }
        count++;
    }
    if (!nodes.empty()) {
        return nodes[1];
    }
    return nullptr;
}

void FreeGraph(Node* node) {
    if (node == nullptr) {
        return;
    }

    std::function<void(Node*, std::map<int, Node*>&)> impl =
        [&](Node* curr, std::map<int, Node*>& waiting) {
            if (waiting.find(curr->m_val) != waiting.end()) {
                return;
            }
            waiting[curr->m_val] = curr;

            for (Node* const neighbor : curr->m_neighbors) {
                impl(neighbor, waiting);
            }
        };

    std::map<int, Node*> visited;
    impl(node, visited);

    for (const auto& entry : visited) {
        delete entry.second;
    }
}

void CheckEqual(const Node* node, const vector<vector<int>>& adj_list) {
    if (node == nullptr && adj_list.empty()) return;
    if (node == nullptr) {
        EXPECT_FALSE(adj_list.empty());
        return;
    }
    if (adj_list.empty()) {
        ADD_FAILURE() << "cloned graph is non-empty but adj_list is empty";
        return;
    }

    std::map<int, std::vector<int>> cloned_adj;
    std::queue<const Node*> q;
    std::set<int> visited;

    q.push(node);
    visited.insert(node->m_val);

    while (!q.empty()) {
        const Node* const curr = q.front();
        q.pop();

        std::vector<int> neighbors;
        for (const Node* n : curr->m_neighbors) {
            neighbors.push_back(n->m_val);
            if (visited.find(n->m_val) == visited.end()) {
                q.push(n);
                visited.insert(n->m_val);
            }
        }
        cloned_adj[curr->m_val] = neighbors;
    }

    EXPECT_EQ(adj_list.size(), cloned_adj.size());
    for (size_t i = 0; i < adj_list.size(); i++) {
        const auto it = cloned_adj.find(static_cast<int>(i) + 1);
        if (it == cloned_adj.end()) {
            ADD_FAILURE() << "missing node " << i + 1 << " in cloned graph";
            continue;
        }
        std::vector<int> expected = adj_list[i];
        std::sort(it->second.begin(), it->second.end());
        std::sort(expected.begin(), expected.end());
        EXPECT_EQ(expected, it->second);
    }
}

TEST(CloneGraph, t1) {
    vector<vector<int>> const adj_list = {{2, 4}, {1, 3}, {2, 4}, {1, 3}};
    Node* node = BuildNode(adj_list);
    Solution sl;
    auto* ret = sl.CloneGraph(node);
    CheckEqual(ret, adj_list);
    FreeGraph(node);
    FreeGraph(ret);
    // Explanation: There are 4 nodes in the graph.
    // 1st node (val = 1)'s neighbors are 2nd node (val = 2) and 4th node (val =
    // 4). 2nd node (val = 2)'s neighbors are 1st node (val = 1) and 3rd node
    // (val = 3). 3rd node (val = 3)'s neighbors are 2nd node (val = 2) and 4th
    // node (val = 4). 4th node (val = 4)'s neighbors are 1st node (val = 1) and
    // 3rd node (val = 3).
}

TEST(CloneGraph, t2) {
    vector<vector<int>> const adj_list = {{}};
    Node* node = BuildNode(adj_list);
    Solution sl;
    auto* ret = sl.CloneGraph(node);
    CheckEqual(ret, adj_list);
    FreeGraph(node);
    FreeGraph(ret);
    /*Note that the input contains one empty list. The graph consists of only
     * one node with val = 1 and it does not have any neighbors*/
}

TEST(CloneGraph, t3) {
    vector<vector<int>> const adj_list = {};
    Node* node = BuildNode(adj_list);
    Solution sl;
    auto* ret = sl.CloneGraph(node);
    CheckEqual(ret, adj_list);
    FreeGraph(node);
    FreeGraph(ret);
    /*This an empty graph, it does not have any nodes.*/
}

TEST(CloneGraphV2, t1) {
    vector<vector<int>> const adj_list = {{2, 4}, {1, 3}, {2, 4}, {1, 3}};
    Node* node = BuildNode(adj_list);
    Solution sl;
    auto const* ret = sl.CloneGraphV2(node);
    CheckEqual(ret, adj_list);
    FreeGraph(node);
    // Note: CloneGraphV2 uses shared_ptr, so ret is auto-managed, don't
    // FreeGraph(ret)
}

TEST(CloneGraphV2, t2) {
    vector<vector<int>> const adj_list = {{}};
    Node* node = BuildNode(adj_list);
    Solution sl;
    auto const* ret = sl.CloneGraphV2(node);
    CheckEqual(ret, adj_list);
    FreeGraph(node);
}

TEST(CloneGraphV2, t3) {
    vector<vector<int>> const adj_list = {};
    Node* node = BuildNode(adj_list);
    Solution sl;
    auto const* ret = sl.CloneGraphV2(node);
    CheckEqual(ret, adj_list);
    FreeGraph(node);
}

}  // namespace
