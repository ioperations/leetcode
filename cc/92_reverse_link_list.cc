// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
#include <vector>

#include "datastruct_base.hh"
#include "gtest/gtest.h"

//* Definition for singly-linked list.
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
   public:
    /// 从 @left 到 @right反转链表
    ListNode* ReverseBetween(ListNode* head, int left, int right) {
        if (head == nullptr) {
            return nullptr;
        }
        // sentinel node keeps left == 1 (and the general reconnect) uniform
        ListNode dummy;
        dummy.next = head;
        ListNode* pre = &dummy;
        for (int i = 1; i < left && pre != nullptr; i++) {
            pre = pre->next;
        }
        if (pre == nullptr) {
            // window start beyond the list end: input guarantees this
            // never happens, bail out without touching any links
            return dummy.next;
        }

        // `tail` is the first node of the window; after the head-insertion
        // loop below it ends up last inside the window
        ListNode* const tail = pre->next;
        for (int k = 0; k < right - left && tail != nullptr &&
                                tail->next != nullptr;
             k++) {
            ListNode* const mv = tail->next;
            tail->next = mv->next;
            mv->next = pre->next;
            pre->next = mv;
        }
        return dummy.next;
    }

    /// 反转整个链表
    static ListNode* ReverseList(ListNode* head) {
        ListNode* prev = nullptr;
        while (head != nullptr) {
            ListNode* const next = head->next;
            head->next = prev;
            prev = head;
            head = next;
        }
        return prev;
    }
};

void ExpectEqList(ListNode const* const head,
                  const std::vector<int>& elements) {
    int i = 0;
    ListNode const* m_head = head;

    while (m_head != nullptr) {
        EXPECT_EQ(elements[i], m_head->val);
        m_head = m_head->next;
        i++;
    }
    EXPECT_EQ(static_cast<int>(elements.size()), i);
}

TEST(ReverseLinkListV2, t0) {
    // head = [1,2,3,4,5], left = 2, right = 4 Output: [1,4,3,2,5]

    ListNode* head = List::ConstructList(std::vector<int>{1, 2, 3, 4, 5});
    head = Solution::ReverseList(head);
    ExpectEqList(head, {5, 4, 3, 2, 1});

    List::FreeList(head);
}

TEST(ReverseLinkListV2, t1) {
    // , 2, 4

    ListNode* head = List::ConstructList(std::vector<int>{1, 2, 3, 4, 5});
    Solution s;
    head = s.ReverseBetween(head, 2, 4);
    ExpectEqList(head, {1, 4, 3, 2, 5});

    List::FreeList(head);
}

TEST(ReverseLinkListV2, t2) {
    // , 2, 4

    ListNode* head = List::ConstructList(std::vector<int>{5});
    Solution s;
    head = s.ReverseBetween(head, 1, 1);
    ExpectEqList(head, {5});

    List::FreeList(head);
}

TEST(ReverseLinkListV2, t3) {
    // , 2, 4

    ListNode* head = List::ConstructList(std::vector<int>{3, 5});
    Solution s;
    head = s.ReverseBetween(head, 1, 2);
    ExpectEqList(head, {5, 3});

    List::FreeList(head);
}
TEST(ReverseLinkListV2, t4) {
    // , 2, 4

    ListNode* head = List::ConstructList(std::vector<int>{1, 2, 3});
    Solution s;
    head = s.ReverseBetween(head, 3, 3);

    ExpectEqList(head, {1, 2, 3});

    List::FreeList(head);
}

}  // namespace
