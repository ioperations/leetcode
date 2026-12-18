// Given the head of a linked list, we repeatedly delete consecutive sequences
// of nodes that sum to 0 until there are no such sequences. After doing so,
// return the head of the final linked list.  You may return any such answer.
//
// (Note that in the examples below, all sequences are serializations of
// ListNode objects.)

use super::leetcode_linklist::{ListNode, build_list_from_vec, list_into_vec};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn remove_zero_sum_sublists(
        head: &Option<Box<ListNode<i32>>>,
    ) -> Option<Box<ListNode<i32>>> {
        use std::collections::HashMap;

        let v = list_into_vec(head);
        let mut partial_sum = Vec::with_capacity(v.len() + 1);
        partial_sum.push(0);

        let mut map = HashMap::<i32, i32>::new();
        let mut sum = 0;
        map.insert(0, 1);
        for &x in &v {
            sum += x;
            partial_sum.push(sum);
            *map.entry(sum).or_default() += 1;
        }

        for (&key, &val) in &map {
            if val > 1 {
                let Some(lo) = partial_sum.iter().position(|&x| x == key)
                else {
                    continue;
                };
                let Some(hi) = partial_sum.iter().rposition(|&x| x == key)
                else {
                    continue;
                };
                if hi > lo {
                    for x in &mut partial_sum[lo + 1..=hi] {
                        *x = i32::MAX;
                    }
                }
            }
        }

        let ans = v
            .iter()
            .enumerate()
            .filter(|&(i, _)| partial_sum[i + 1] != i32::MAX)
            .map(|(_, &x)| x)
            .collect::<Vec<_>>();
        build_list_from_vec(&ans)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let head = [1, 2, -3, 3, 1];
        let output1 = vec![3, 1];
        let output2 = vec![1, 2, 1];
        let head = build_list_from_vec(&head);
        let ret = Solution::remove_zero_sum_sublists(&head);
        let ret = list_into_vec(&ret);
        assert!(ret == output1 || ret == output2);
        // Note: The answer [1,2,1] would also be accepted.
    }

    #[test]
    fn case2_test() {
        let head = [1, 2, 3, -3, 4];
        let output = vec![1, 2, 4];
        let head = build_list_from_vec(&head);
        let ret = Solution::remove_zero_sum_sublists(&head);
        let ret = list_into_vec(&ret);
        assert_eq!(ret, output);
    }

    #[test]
    fn case3_test() {
        let head = [1, 2, 3, -3, -2];
        let output = vec![1];
        let head = build_list_from_vec(&head);
        let ret = Solution::remove_zero_sum_sublists(&head);
        let ret = list_into_vec(&ret);
        assert_eq!(ret, output);
    }
}
