// Given the head of a linked list, remove the nth node from the end of the list
// and return its head.

use super::leetcode_linklist::ListNode;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    #[allow(clippy::borrow_as_ptr)]
    pub fn remove_nth_from_end<T>(
        head: Option<Box<ListNode<T>>>,
        n: i32,
    ) -> Option<Box<ListNode<T>>>
    where
        T: Copy + Default,
    {
        let mut dummy = Box::new(ListNode::<T> {
            val: T::default(),
            next: head,
        });

        unsafe {
            let mut slow = std::ptr::from_mut::<Box<ListNode<T>>>(&mut dummy);

            // miri 报错 error: Undefined Behavior
            // let mut fast = &mut dummy as *mut Box<ListNode>;
            let mut fast = std::ptr::from_ref::<Box<ListNode<T>>>(&dummy);

            for _ in 0..n {
                // fast = (*fast).next.as_mut().unwrap();
                fast = (*fast).next.as_ref().unwrap();
            }

            while (*fast).next.is_some() {
                // fast = (*fast).next.as_mut().unwrap();
                fast = (*fast).next.as_ref().unwrap();

                slow = (*slow).next.as_mut().unwrap();
            }
            (*slow).next = (*slow).next.take().unwrap().next;
        }
        dummy.next
    }

    #[allow(unused)]
    #[allow(clippy::borrow_as_ptr)]
    pub fn remove_middle_node<T>(
        head: Option<Box<ListNode<T>>>,
    ) -> Option<Box<ListNode<T>>>
    where
        T: Copy + Default,
    {
        let mut dummy = Box::new(ListNode::<T> {
            val: T::default(),
            next: head,
        });

        unsafe {
            let mut slow = std::ptr::from_mut::<Box<ListNode<T>>>(&mut dummy);
            let mut fast = std::ptr::from_ref::<Box<ListNode<T>>>(&dummy);

            while (*fast).next.is_some() {
                fast = (*fast).next.as_ref().unwrap();
                if (*fast).next.is_some() {
                    fast = (*fast).next.as_ref().unwrap();
                } else {
                    break;
                }
                slow = (*slow).next.as_mut().unwrap();
            }
            (*slow).next = (*slow).next.take().unwrap().next;
        }
        dummy.next
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_linklist::{build_list_from_vec, list_into_vec};
    use super::*;

    fn remove_nth(head: &[i32], n: i32) -> Vec<i32> {
        let root = build_list_from_vec(head);
        let root = Solution::remove_nth_from_end(root, n);
        list_into_vec(&root)
    }

    #[test]
    fn case1_test() {
        assert_eq!(remove_nth(&[1, 2, 3, 4, 5], 2), [1, 2, 3, 5]);
    }

    #[test]
    fn case2_test() {
        assert_eq!(remove_nth(&[1], 1), []);
    }

    #[test]
    fn case3_test() {
        assert_eq!(remove_nth(&[1, 2], 1), [1]);
    }
}

#[cfg(test)]
mod tests_middle_node {
    use super::super::leetcode_linklist::{build_list_from_vec, list_into_vec};
    use super::*;

    fn remove_middle(head: &[i32]) -> Vec<i32> {
        let root = build_list_from_vec(head);
        let root = Solution::remove_middle_node(root);
        list_into_vec(&root)
    }

    #[test]
    fn case1_test() {
        assert_eq!(remove_middle(&[1, 2, 3, 4, 5]), [1, 2, 4, 5]);
    }

    #[test]
    fn case2_test() {
        assert_eq!(remove_middle(&[1]), []);
    }

    #[test]
    fn case3_test() {
        assert_eq!(remove_middle(&[1, 2]), [1]);
    }
}
