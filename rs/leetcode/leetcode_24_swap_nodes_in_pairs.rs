// Definition for singly-linked list.
use super::leetcode_linklist::ListNode;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn swap_pairs<T>(
        mut head: Option<Box<ListNode<T>>>,
    ) -> Option<Box<ListNode<T>>>
    where
        T: Default,
    {
        let mut list = ListNode::new(Default::default());
        let mut tail = &mut list.next;

        while let Some(mut first) = head.take() {
            let Some(mut second) = first.next.take() else {
                *tail = Some(first);
                break;
            };
            head = second.next.take();
            first.next = None;
            second.next = Some(first);
            *tail = Some(second);
            tail = &mut tail.as_mut().unwrap().next.as_mut().unwrap().next;
        }

        list.next
    }

    #[allow(unused)]
    pub fn swap_pairs_v2<T>(
        head: Option<Box<ListNode<T>>>,
    ) -> Option<Box<ListNode<T>>> {
        Self::swap_pairs_helper(head)
    }

    pub fn swap_pairs_helper<T>(
        head: Option<Box<ListNode<T>>>,
    ) -> Option<Box<ListNode<T>>> {
        let mut first = head?;
        let Some(mut second) = first.next.take() else {
            return Some(first);
        };
        first.next = Self::swap_pairs_helper(second.next.take());
        second.next = Some(first);
        Some(second)
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_linklist::{build_list_from_vec, list_into_vec};
    use super::*;

    #[test]
    fn swap_pairs_test() {
        // head = [1,2,3,4]
        let z = build_list_from_vec(&[1, 2, 3, 4]);
        let ret = Solution::swap_pairs(z);
        let v = list_into_vec(&ret);
        assert_eq!(v, vec![2, 1, 4, 3]);
    }
}

#[cfg(test)]
mod tests_v2 {
    use super::super::leetcode_linklist::{build_list_from_vec, list_into_vec};
    use super::*;

    #[test]
    fn swap_pairs_test() {
        // head = [1,2,3,4]
        let z = build_list_from_vec(&[1, 2, 3, 4]);
        let ret = Solution::swap_pairs_v2(z);
        let v = list_into_vec(&ret);
        assert_eq!(v, vec![2, 1, 4, 3]);
    }
}
