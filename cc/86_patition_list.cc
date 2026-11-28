// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
Given the head of a linked list and a value x, partition it such that all nodes
less than x come before nodes greater than or equal to x.

You should preserve the original relative order of the nodes in each of the two
partitions.
*/

#include "datastruct_base.hh"
#include "gtest/gtest.h"

//* Definition for singly-linked list.
using ListNode = List::ListNode<int>;

namespace {
class Solution {
   public:
    ListNode* Partition(ListNode* head, int x) {
        // pass
        ListNode less;
        ListNode more;

        ListNode* less_it = &less;
        ListNode* more_it = &more;

        while (head != nullptr) {
            if (head->val < x) {
                less_it->next = head;
                less_it = less_it->next;
            } else {
                more_it->next = head;
                more_it = more_it->next;
            }
            head = head->next;
        }
        if (less_it) {
            less_it->next = more.next;
            more_it->next = nullptr;
            return less.next;
        }
        return more.next;
    }
};

#include <vector>

void ExpectEqList(ListNode const* const head,
                  const std::vector<int>& elements) {
    int i = 0;
    ListNode const* m_head = head;

    while (m_head != nullptr) {
        EXPECT_EQ(elements[i], m_head->val);
        m_head = m_head->next;
        i++;
    }
    EXPECT_EQ(elements.size(), i);
}

TEST(patitionV, t1) {
    std::vector<int> const vec = {1, 4, 3, 2, 5, 2};
    int const x = 3;

    ListNode* head = List::ConstructList(vec);
    Solution s;
    head = s.Partition(head, x);

    ExpectEqList(head, std::vector<int>{1, 2, 2, 4, 3, 5});
    List::FreeList(head);
}

TEST(patitionV, t2) {
    std::vector<int> const vec = {2, 1};
    int const x = 2;

    ListNode* head = List::ConstructList(vec);
    Solution s;
    head = s.Partition(head, x);

    ExpectEqList(head, std::vector<int>{1, 2});
    List::FreeList(head);
}

TEST(patitionV, t3) {
    std::vector<int> const vec = {2, 1};
    int const x = 0;

    ListNode* head = List::ConstructList(vec);
    Solution s;
    head = s.Partition(head, x);

    ExpectEqList(head, std::vector<int>{2, 1});
    List::FreeList(head);
}

}  // namespace
