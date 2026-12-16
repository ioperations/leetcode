// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*You are given an integer array nums that is sorted in non-decreasing order.

Determine if it is possible to split nums into one or more subsequences such
that both of the following conditions are true:

Each subsequence is a consecutive increasing sequence (i.e. each integer is
exactly one more than the previous integer). All subsequences have a length of 3
or more. Return true if you can split nums according to the above conditions, or
false otherwise.

A subsequence of an array is a new array that is formed from the original array
by deleting some (can be none) of the elements without disturbing the relative
positions of the remaining elements. (i.e., [1,3,5] is a subsequence of
[1,2,3,4,5] while [1,3,2] is not).*/

#include <functional>
#include <queue>
#include <unordered_map>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
class Solution {
   public:
    bool IsPossible(vector<int>& nums) {
        SplitState st;
        for (int const& num : nums) {
            st.m_pq.push(num);
            st.m_um[num]++;
        }
        while (!st.m_pq.empty()) {
            if (st.m_count == 0) {
                st.m_prev = st.m_pq.top();
                st.m_pq.pop();
                st.m_count++;
            } else if (st.m_pq.top() == st.m_prev + 1) {
                if (!ExtendSequence(st)) return false;
            } else if (st.m_pq.top() == st.m_prev) {
                if (!MoveDuplicate(st)) return false;
            } else if (st.m_pq.top() > st.m_prev + 1) {
                if (!SealSequence(st)) return false;
            }
        }
        if (st.m_count > 0 && st.m_count <= 2) return false;
        return true;
    }

   private:
    struct SplitState {
        priority_queue<int, vector<int>, greater<>> m_pq;
        unordered_map<int, int> m_um;
        queue<int> m_q;
        int m_count = 0;
        int m_prev = 0;
    };

    static void DrainBack(SplitState& st) {
        while (!st.m_q.empty()) {
            st.m_pq.push(st.m_q.front());
            st.m_q.pop();
        }
    }

    static bool ExtendSequence(SplitState& st) {
        if (st.m_um[st.m_pq.top()] >= st.m_um[st.m_prev]) {
            st.m_um[st.m_prev]--;
            st.m_pq.pop();
            st.m_prev += 1;
            st.m_count++;
        } else {
            st.m_um[st.m_prev]--;
            if (st.m_count <= 2) return false;
            DrainBack(st);
            st.m_count = 0;
        }
        return true;
    }

    static bool MoveDuplicate(SplitState& st) {
        st.m_q.push(st.m_pq.top());
        st.m_pq.pop();
        if (st.m_pq.empty()) {
            if (st.m_count <= 2) return false;
            DrainBack(st);
            st.m_count = 0;
        }
        return true;
    }

    static bool SealSequence(SplitState& st) {
        if (st.m_count <= 2) return false;

        DrainBack(st);
        st.m_count = 0;
        return true;
    }
};

TEST(SplitArrayIntoConsecutiveSubsequence, t1) {
    vector<int> nums = {1, 2, 3, 3, 4, 5};
    bool const output = true;
    Solution sl;
    bool const ret = sl.IsPossible(nums);
    /*nums can be split into the following subsequences:
    [1,2,3,3,4,5] --> 1, 2, 3
    [1,2,3,3,4,5] --> 3, 4, 5*/
    EXPECT_EQ(output, ret);
}

TEST(SplitArrayIntoConsecutiveSubsequence, t2) {
    vector<int> nums = {1, 2, 3, 3, 4, 4, 5, 5};
    bool const output = true;
    Solution sl;
    bool const ret = sl.IsPossible(nums);
    /* nums can be split into the following subsequences:
    [1,2,3,3,4,4,5,5] --> 1, 2, 3, 4, 5
    [1,2,3,3,4,4,5,5] --> 3, 4, 5*/
    EXPECT_EQ(output, ret);
}
TEST(SplitArrayIntoConsecutiveSubsequence, t3) {
    vector<int> nums = {1, 2, 3, 4, 4, 5};
    bool const output = false;
    Solution sl;
    bool const ret = sl.IsPossible(nums);
    /*It is impossible to split nums into consecutive increasing subsequences of
     * length 3 or more.*/
    EXPECT_EQ(output, ret);
}

}  // namespace
