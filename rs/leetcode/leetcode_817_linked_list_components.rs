// You are given the head of a linked list containing unique integer values and
// an integer array nums that is a subset of the linked list values. Return the
// number of connected components in nums where two values are connected if they
// appear consecutively in the linked list.

use super::leetcode_linklist::ListNode;
use std::collections::HashSet;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn num_components(
        head: &Option<Box<ListNode<i32>>>,
        nums: &[i32],
    ) -> i32 {
        let nums: HashSet<_> = nums.iter().copied().collect();
        let mut count = 0;
        let mut prev_in_nums = false;
        let mut node = head.as_ref();

        while let Some(n) = node {
            let in_nums = nums.contains(&n.val);
            if in_nums && !prev_in_nums {
                count += 1;
            }
            prev_in_nums = in_nums;
            node = n.next.as_ref();
        }
        count
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_linklist::build_list_from_vec;
    use super::*;

    #[test]
    fn case1_test() {
        let head = [0, 1, 2, 3];
        let nums = [0, 1, 3];
        let output = 2;
        // Explanation: 0 and 1 are connected, so [0, 1] and [3] are the two
        // connected components.
        let link_list = build_list_from_vec(&head);
        let ret = Solution::num_components(&link_list, &nums);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let head = [0, 1, 2, 3, 4];
        let nums = [0, 3, 1, 4];
        let output = 2;
        // 0 and 1 are connected, 3 and 4 are connected, so [0, 1] and [3, 4]
        // are the two connected components.
        let link_list = build_list_from_vec(&head);

        let ret = Solution::num_components(&link_list, &nums);
        assert_eq!(ret, output);
    }
}
