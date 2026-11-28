// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Given head, the head of a linked list, determine if the linked list has a cycle
in it.

There is a cycle in a linked list if there is some node in the list that can be
reached again by continuously following the next pointer. Internally, pos is
used to denote the index of the node that tail's next pointer is connected to.
Note that pos is not passed as a parameter.

Return true if there is a cycle in the linked list. Otherwise, return false
*/
//* Definition for singly-linked list.
#include <vector>

#include "datastruct_base.hh"
#include "gtest/gtest.h"

using ListNode = List::ListNode<int>;
using List::ConstructList;
using List::FreeList;

namespace {
class Solution {
   public:
    bool HasCycle(ListNode* head) {
        // pass
        if (head == nullptr) {
            return false;
        }

        ListNode const* fast = head;
        ListNode const* slow = head;

        while (fast->next != nullptr && fast->next->next != nullptr) {
            fast = fast->next->next;
            slow = slow->next;

            if (fast == slow) {
                return true;
            }
        }
        return false;
    }
};

TEST(Memleak, t1) {
    ListNode* head = ConstructList(std::vector<int>{3, 2, 0, -4});

    FreeList(head);
}

TEST(LinkedListCycle, t1) {
    /*
             ___       ___         ___       ___
            | 3 |---->| 2 |------>| 0 |---->|-4 |------|
            |___|     |___|       |___|     |___|      |
                       /\                              |
                       ||                              |
                       |-------------------------------|
    */

    ListNode* head = ConstructList(std::vector<int>{3, 2, 0, -4});
    ASSERT_NE(nullptr, head);

    ListNode* it = head;
    ListNode* it2 = head;

    ASSERT_NE(nullptr, it);
    it = it->next;

    while (it2->next != nullptr) {
        it2 = it2->next;
    }

    it2->next = it;

    Solution s;
    bool const ret = s.HasCycle(head);
    EXPECT_EQ(true, ret);

    it2->next = nullptr;

    FreeList(head);
}

TEST(LinkedListCycle, t2) {
    /*
         ___       ___
        | 1 |---->| 2 |------|
        |___|     |___|      |
         /\                  |
         ||                  |
         |-------------------|
    */

    ListNode* head = ConstructList(std::vector<int>{1, 2});
    ASSERT_NE(nullptr, head);

    ListNode* it = head;
    ListNode* it2 = head;

    ASSERT_NE(nullptr, it2);
    while (it2->next != nullptr) {
        it2 = it2->next;
    }

    it2->next = it;

    Solution s;
    bool const ret = s.HasCycle(head);
    EXPECT_EQ(true, ret);

    it2->next = nullptr;

    FreeList(head);
}

TEST(LinkedListCycle, t3) {
    /*
         ___
        | 1 |
        |___|

    */

    ListNode* head = ConstructList(std::vector<int>{1});

    Solution s;
    bool const ret = s.HasCycle(head);
    EXPECT_EQ(false, ret);

    FreeList(head);
}

TEST(LinkedListCycle, t4) {
    ListNode* head = ConstructList(std::vector<int>{});

    Solution s;
    bool const ret = s.HasCycle(head);
    EXPECT_EQ(false, ret);

    FreeList(head);
}

}  // namespace
