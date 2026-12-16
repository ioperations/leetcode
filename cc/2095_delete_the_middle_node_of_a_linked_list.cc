// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com

/*
 * You are given the head of a linked list. Delete the middle node, and return
 * the head of the modified linked list.
 *
 * The middle node of a linked list of size n is the ⌊n / 2⌋th node from the
 * start using 0-based indexing, where ⌊x⌋ denotes the largest integer less than
 * or equal to x.
 *
 * For n = 1, 2, 3, 4, and 5, the middle nodes are 0, 1, 1, 2, and 2,
 * respectively.
 */

#include "datastruct_base.hh"
#include "gtest/gtest.h"

// Definition for singly-linked list.
using ListNode = List::ListNode<int>;

/*
   ____       ____        ____       ____         ____
  |    |     |    |      |    |     |    |       |    |
  | 1  |---> | 2  | ---> | 3  |---> | 4  | --->  | 5  |
  |____|     |____|      |____|     |____|       |____|


   ____       ____        ____       ____         ____
  |    |     |    |      |    |     |    |       |    |
  | 1  |---> | 4  | ---> | 3  |---> | 2  | --->  | 5  |
  |____|     |____|      |____|     |____|       |____|


*/
namespace {
class Solution {
    ListNode* MiddlePrev(ListNode* head) {
        ListNode* slow = head;
        const ListNode* fast = head;
        ListNode* prev = nullptr;
        while (fast != nullptr && fast->next != nullptr) {
            prev = slow;
            slow = slow->next;
            fast = fast->next->next;
        }
        return prev;
    }

   public:
    ListNode* DeleteMiddle(ListNode* head) {
        if (head == nullptr) {
            return nullptr;
        }
        if (head->next == nullptr) {
            // single node is the middle: free it, the caller can only
            // release the returned pointer
            delete head;
            return nullptr;
        }
        ListNode* curr = MiddlePrev(head);
        /* NOTE: mem */ ListNode const* const de = curr->next;
        curr->next = curr->next->next;
        /* NOTE: mem */ delete de;
        return head;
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

using namespace std;

TEST(DeleteTheMiddleNodeOfALinkedList, t1) {
    vector<int> const head = {1, 3, 4, 7, 1, 2, 6};
    vector<int> const output = {1, 3, 4, 1, 2, 6};
    /*
     * Explanation:
     * The above figure represents the given linked list. The indices of the
     * nodes are written below. Since n = 7, node 3 with value 7 is the middle
     * node, which is marked in red. We return the new list after removing this
     * node.
     */
    auto* list = List::ConstructList(head);

    Solution sl;
    list = sl.DeleteMiddle(list);
    ExpectEqList(list, output);
    List::FreeList(list);
}

TEST(DeleteTheMiddleNodeOfALinkedList, t2) {
    vector<int> const head = {1, 2, 3, 4};
    vector<int> const output = {1, 2, 4};
    /*
     * Explanation:
     * The above figure represents the given linked list.
     * For n = 4, node 2 with value 3 is the middle node, which is marked in
     * red.
     */
    auto* list = List::ConstructList(head);

    Solution sl;
    list = sl.DeleteMiddle(list);
    ExpectEqList(list, output);
    List::FreeList(list);
}

TEST(DeleteTheMiddleNodeOfALinkedList, t3) {
    vector<int> const head = {2, 1};
    vector<int> const output = {2};
    /*
     * The above figure represents the given linked list.
     * For n = 2, node 1 with value 1 is the middle node, which is marked in
     * red. Node 0 with value 2 is the only node remaining after removing
     * node 1.
     */
    auto* list = List::ConstructList(head);

    Solution sl;
    list = sl.DeleteMiddle(list);
    ExpectEqList(list, output);
    List::FreeList(list);
}

TEST(DeleteTheMiddleNodeOfALinkedList, t4) {
    vector<int> const head = {1};
    vector<int> const output{};
    // n = 1: the only node is the middle one and must be released
    auto* list = List::ConstructList(head);

    Solution sl;
    list = sl.DeleteMiddle(list);
    ExpectEqList(list, output);
    List::FreeList(list);
}

}  // namespace
