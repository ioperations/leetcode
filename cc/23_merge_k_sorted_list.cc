// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

#include "datastruct_base.hh"
#include "gtest/gtest.h"

using namespace List;

using MyListNode = List::ListNode<int>;

namespace {

// 败者树哨兵值:表示该叶子已经耗尽 (Loser-tree sentinel: the leaf is spent)
constexpr int k_sentinel = std::numeric_limits<int>::max();

class LoserTree {
   private:
    // 以下存ls的下标
    // 败者树根节点为ls[1]
    int m_leaves_ls_st{0};
    std::vector<int> m_ls;

    // 叶节点数据;构造时会把它就地扩容到 leaves_num
    std::vector<int>* m_base;

   public:
    explicit LoserTree(std::vector<int>& nums) : m_base(&nums) {
        const int nums_size = static_cast<int>(nums.size());
        if (nums_size == 0) {
            return;
        }
        const int power_num = static_cast<int>(std::ceil(std::log2(nums_size)));
        const int leaves_num = 1 << power_num;
        m_leaves_ls_st = leaves_num;
        m_ls.resize(static_cast<std::size_t>(leaves_num) << 1, -1);
        m_base->resize(static_cast<std::size_t>(leaves_num), k_sentinel);
        // 左闭右开
        for (int i = 0; i < leaves_num; ++i) {
            m_ls.at(static_cast<std::size_t>(m_leaves_ls_st + i)) = i;
        }
        m_ls.at(0) = Build(1);
    }

    // node_idx为ls中的下标
    // 返回:winner_idx为base中的下标
    int Build(int node_idx) {
        if (node_idx >= m_leaves_ls_st) {
            return m_ls.at(node_idx);
        }
        const int lwinner_idx = Build(node_idx << 1);
        const int rwinner_idx = Build(node_idx << 1 | 1);
        // 父节点存loser
        if (m_base->at(lwinner_idx) < m_base->at(rwinner_idx)) {
            m_ls.at(node_idx) = rwinner_idx;
            return lwinner_idx;
        }
        m_ls.at(node_idx) = lwinner_idx;
        return rwinner_idx;
    }

    int GetMin() {
        const int ans{m_base->at(m_ls.at(0))};
        // modify_fa_idx为ls的下标
        const int leaves_idx{m_leaves_ls_st + m_ls.at(0)};
        m_base->at(m_ls.at(leaves_idx)) = k_sentinel;
        Sort(leaves_idx >> 1, m_ls.at(0));
        return ans;
    }

    // node_idx:ls的index
    // winner_idx:base的下标
    // 自底向上更新败者树
    void Sort(int node_idx, int winner_idx) {
        while (node_idx != 0) {
            if (m_base->at(winner_idx) > m_base->at(m_ls.at(node_idx))) {
                std::swap(m_ls.at(node_idx), winner_idx);
            }
            node_idx >>= 1;
        }
        m_ls.at(0) = winner_idx;
    }
};

}  // namespace

namespace {
class Solution {
   public:
    std::vector<int> GetLeastNumbers(std::vector<int>& arr, int k) {
        std::vector<int> ans;
        if (k > 0) {
            ans.reserve(static_cast<std::size_t>(k));
        }
        LoserTree lstree(arr);
        for (int i = 0; i < k; ++i) {
            ans.push_back(lstree.GetMin());
        }
        return ans;
    }

    static MyListNode* MergeTwoLists(MyListNode* a, MyListNode* b) {
        MyListNode head, *tail = &head;
        while (a != nullptr && b != nullptr) {
            if (a->val < b->val) {
                tail->next = a;
                a = a->next;
            } else {
                tail->next = b;
                b = b->next;
            }
            tail = tail->next;
        }
        tail->next = a != nullptr ? a : b;
        return head.next;
    }

    MyListNode* MergeKListsv1(std::vector<MyListNode*>& lists) {
        MyListNode* ans = nullptr;
        for (MyListNode* list : lists) {
            ans = MergeTwoLists(ans, list);
        }
        return ans;
    }

    struct Status {
        int m_val;
        MyListNode* m_ptr;
    };

    // 小顶堆:优先弹出 m_val 更小的 Status
    // (the old code inverted Status::operator< for the same effect)
    struct StatusGreater {
        bool operator()(const Status& lhs, const Status& rhs) const {
            return lhs.m_val > rhs.m_val;
        }
    };

    // 最小堆实现k路归并排序
    MyListNode* MergeKListsPriorityQueue(std::vector<MyListNode*>& lists) {
        // 堆改成函数内的局部变量:原来的成员变量会把一次调用的残留
        // 状态带进下一次调用(且泄漏节点所有权)
        std::priority_queue<Status, std::vector<Status>, StatusGreater> q;
        for (MyListNode* node : lists) {
            if (node != nullptr) {
                q.push({node->val, node});
            }
        }
        MyListNode head, *tail = &head;
        while (!q.empty()) {
            const Status top = q.top();
            q.pop();
            tail->next = top.m_ptr;
            tail = tail->next;
            if (tail->next != nullptr) {
                q.push({tail->next->val, tail->next});
            }
        }
        return head.next;
    }

    ///* k路归并排序 升序
    ///* 听说用最小堆,还可以用败者树
    MyListNode* MergeKLists(std::vector<MyListNode*>& lists) {
        // 我们记录每一路走到了什么位置;
        // 用一份本地副本,避免把调用方的 lists 游标全部耗尽
        std::vector<MyListNode*> cursors = lists;

        // 对于每一路我们拿出值最小的那个(node != nullptr),
        // 并将这一路的游标向右移动一格
        MyListNode head, *tail = &head;
        while (const auto chosen = FindMinCursor(cursors)) {
            MyListNode* candidate = cursors.at(*chosen);
            tail->next = candidate;
            tail = tail->next;
            cursors.at(*chosen) = candidate->next;
        }

        tail->next = nullptr;
        return head.next;
    }

   private:
    // 返回游标值最小的一路的下标(平手时取靠前的路);
    // 所有路都耗尽时返回 std::nullopt
    static std::optional<std::size_t> FindMinCursor(
        const std::vector<MyListNode*>& cursors) {
        std::optional<std::size_t> chosen;
        for (std::size_t i = 0; i < cursors.size(); ++i) {
            const MyListNode* node = cursors.at(i);
            if (node == nullptr) {
                continue;
            }
            if (!chosen.has_value() || node->val < cursors.at(*chosen)->val) {
                chosen = i;
            }
        }
        return chosen;
    }
};
}  // namespace

namespace {
TEST(Memleak, t1) {
    auto* n1 = new MyListNode(1);
    auto* n2 = new MyListNode(3);
    auto* n3 = new MyListNode(4);
    n1->next = n2;
    n2->next = n3;

    FreeList(n1);
}

TEST(Memleak, t2) {
    std::vector<int> const list1{1, 4, 5};

    MyListNode* n1 = ConstructList(list1);
    FreeList(n1);
}

TEST(Memleak, t3) {
    std::vector<int> const list1{1, 4, 5};

    MyListNode* n1 = ConstructList<int>(list1);
    FreeList(n1);
}

TEST(MergeKSortedListV2, t11) {
    /// Input: lists = [[1,4,5],[1,3,4],[2,6]]
    /// Output: [1,1,2,3,4,4,5,6]
    std::vector<int> const list1{1, 4, 5};
    std::vector<int> const list2{1, 3, 4};
    std::vector<int> const list3{2, 6};

    MyListNode* n1 = ConstructList(list1);
    MyListNode* n2 = ConstructList(list2);
    MyListNode* n3 = ConstructList(list3);

    std::vector<MyListNode*> merge_list{n1, n2, n3};

    Solution s;
    // 1->1->2->3->4->4->5->6
    auto* ret = s.MergeKListsv1(merge_list);

    FreeList(ret);
}

void ExpectEqList(MyListNode const* list, std::vector<int> const& elements) {
    int count = 0;
    MyListNode const* ptr = list;
    while (ptr != nullptr) {
        ASSERT_LT(static_cast<std::size_t>(count), elements.size())
            << "actual list is longer than expected";
        EXPECT_EQ(elements.at(static_cast<std::size_t>(count)), ptr->val);
        ptr = ptr->next;
        count++;
    }
    EXPECT_EQ(static_cast<std::size_t>(count), elements.size())
        << "actual list is shorter than expected";
}

TEST(MergeKSortedListV2, priorityQueue) {
    /// Input: lists = [[1,4,5],[1,3,4],[2,6]]
    /// Output: [1,1,2,3,4,4,5,6]
    std::vector<int> const list1{1, 4, 5};
    std::vector<int> const list2{1, 3, 4};
    std::vector<int> const list3{2, 6};

    MyListNode* n1 = ConstructList(list1);
    MyListNode* n2 = ConstructList(list2);
    MyListNode* n3 = ConstructList(list3);

    std::vector<MyListNode*> merge_list{n1, n2, n3};

    Solution s;
    // 1->1->2->3->4->4->5->6
    auto* ret = s.MergeKListsPriorityQueue(merge_list);

    std::vector<int> const expected{1, 1, 2, 3, 4, 4, 5, 6};
    ExpectEqList(ret, expected);
    FreeList(ret);
}

TEST(MergeKSortedListV2, priorityQueueReusable) {
    // 队列改为局部变量后,同一个 Solution 可以再次调用
    std::vector<int> const list1{1, 4};
    std::vector<int> const list2{2, 3};

    std::vector<MyListNode*> merge_list{ConstructList(list1),
                                        ConstructList(list2)};

    Solution s;
    auto* ret1 = s.MergeKListsPriorityQueue(merge_list);
    std::vector<int> const expected{1, 2, 3, 4};
    ExpectEqList(ret1, expected);
    FreeList(ret1);

    merge_list.at(0) = ConstructList(list1);
    merge_list.at(1) = ConstructList(list2);
    auto* ret2 = s.MergeKListsPriorityQueue(merge_list);
    ExpectEqList(ret2, expected);
    FreeList(ret2);
}

TEST(MergeKSortedListV2, null) {
    /// Input: lists = [[1,4,5],[1,3,4],[2,6]]
    /// Output: [1,1,2,3,4,4,5,6]

    std::vector<MyListNode*> merge_list{};

    Solution s;
    auto* ret = s.MergeKLists(merge_list);

    EXPECT_EQ(nullptr, ret);
    // FreeListList(ret);
}

TEST(MergeKSortedListV2, null2) {
    /// Input: lists = [[1,4,5],[1,3,4],[2,6]]
    /// Output: [1,1,2,3,4,4,5,6]
    std::vector<int> const list1{};

    MyListNode* n1 = ConstructList(list1);
    std::vector<MyListNode*> merge_list{n1};

    Solution s;
    auto* ret = s.MergeKLists(merge_list);

    EXPECT_EQ(nullptr, ret);

    FreeList(n1);
}

TEST(MergeKSortedListV2, nonEmpty) {
    std::vector<int> const list1{1, 4, 5};
    std::vector<int> const list2{1, 3, 4};
    std::vector<int> const list3{2, 6};

    MyListNode* n1 = ConstructList(list1);
    MyListNode* n2 = ConstructList(list2);
    MyListNode* n3 = ConstructList(list3);

    std::vector<MyListNode*> merge_list{n1, n2, n3};

    Solution s;
    auto* ret = s.MergeKLists(merge_list);

    std::vector<int> const expected{1, 1, 2, 3, 4, 4, 5, 6};
    ExpectEqList(ret, expected);
    FreeList(ret);
}

TEST(MergeKSortedListV2, someEmpty) {
    std::vector<int> const list1{};
    std::vector<int> const list2{5, 6, 7};

    MyListNode* n1 = ConstructList(list1);
    MyListNode* n2 = ConstructList(list2);

    std::vector<MyListNode*> merge_list{n1, nullptr, n2};

    Solution s;
    auto* ret = s.MergeKLists(merge_list);

    std::vector<int> const expected{5, 6, 7};
    ExpectEqList(ret, expected);
    FreeList(ret);
}

}  // namespace
