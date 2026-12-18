// Given the head of a singly linked list where elements are sorted in ascending
// order, convert it to a height-balanced
// binary search tree.

// Height-Balanced
// A height-balanced binary tree is a binary tree in which the depth of the two
// subtrees of every node never differs by more than one.

use super::leetcode_binary_tree::TreeNode;
use super::leetcode_linklist::ListNode;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn sorted_list_to_bst<T>(
        head: Option<Box<ListNode<T>>>,
    ) -> Option<Rc<RefCell<TreeNode<T>>>>
    where
        T: Copy,
    {
        // The number of nodes in head is in the range [0, 2 * 104].
        // -105 <= Node.val <= 105

        fn build<const T: bool, F>(v: &[F]) -> Option<Rc<RefCell<TreeNode<F>>>>
        where
            F: Copy,
        {
            let (&first, rest) = v.split_first()?;
            if T {
                // left tree
                let mut node = Rc::new(RefCell::new(TreeNode::new(first)));

                for &i in rest {
                    let sub = Rc::new(RefCell::new(TreeNode::new(i)));
                    sub.borrow_mut().left = Some(node);
                    node = sub;
                }
                Some(node)
            } else {
                let mut node = Rc::new(RefCell::new(TreeNode::new(first)));
                node.borrow_mut().right = build::<false, F>(rest);
                Some(node)
            }
        };

        let mut head = head;
        let mut vec = Vec::new();
        while let Some(v) = head {
            vec.push(v.val);
            head = v.next;
        }
        let len = vec.len();
        if len == 0 {
            return None;
        }

        let i = len / 2;
        let left = build::<true, T>(&vec[0..i]);
        let right = build::<false, T>(&vec[i + 1..]);
        let head = Rc::new(RefCell::new(TreeNode::new(vec[i])));
        head.borrow_mut().left = left;
        head.borrow_mut().right = right;
        Some(head)
    }
}

#[cfg(test)]
mod test {
    use super::super::leetcode_binary_tree::expect_binary_tree;
    use super::super::leetcode_binary_tree::flatten_binary_tree;
    use super::super::leetcode_linklist::build_list_from_vec;
    use super::*;

    #[test]
    fn case1_test() {
        let null = -100;
        let head = [-10, -3, 0, 5, 9];
        let output =
            [0, -3, 5, -10, null, null, 9].map(|i| (i != null).then_some(i));
        let node = build_list_from_vec(&head);
        let ret = Solution::sorted_list_to_bst(node);
        let output2 = [0, -3, 5, -10, 9].map(Some);
        expect_binary_tree(&output2, &ret);
        let ret = flatten_binary_tree(ret);
        assert_eq!(ret, output);
        // Explanation: One possible answer is [0,-3,9,-10,null,5], which
        // represents the shown height balanced BST.
    }

    #[test]
    fn case2_test() {
        let head: [i32; 0] = [];
        let output: [Option<i32>; 0] = [];
        let node = build_list_from_vec(&head);
        let ret = Solution::sorted_list_to_bst(node);
        expect_binary_tree(&output, &ret);
    }
}
