// Given the root of a binary tree, flatten the tree into a "linked list":
//
// The "linked list" should use the same TreeNode class where the right child
// pointer points to the next node in the list and the left child pointer is
// always null. The "linked list" should be in the same order as a pre-order
// traversal of the binary tree

use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn flatten<T>(root: &mut Option<Rc<RefCell<TreeNode<T>>>>)
    where
        T: Copy,
    {
        let mut vals: Vec<T> = Vec::new();
        Self::read(root, &mut vals);
        Self::build(root, &vals);
    }

    #[allow(unused)]
    pub fn build<T>(root: &mut Option<Rc<RefCell<TreeNode<T>>>>, vals: &[T])
    where
        T: Clone + Copy,
    {
        let Some((&val, rest)) = vals.split_first() else {
            return;
        };

        let node = if let Some(node) = root.as_ref() {
            node.borrow_mut().val = val;
            node.clone()
        } else {
            let node = Rc::new(RefCell::new(TreeNode::new(val)));
            *root = Some(node.clone());
            node
        };
        let mut node = node.borrow_mut();
        node.left = None;
        Self::build(&mut node.right, rest);
    }

    #[allow(unused)]
    pub fn read<T>(root: &Option<Rc<RefCell<TreeNode<T>>>>, vals: &mut Vec<T>)
    where
        T: Copy,
    {
        if let Some(root) = root {
            let node = root.borrow();
            vals.push(node.val);
            Self::read(&node.left, vals);
            Self::read(&node.right, vals);
        }
    }

    #[allow(unused)]
    pub fn pre_order<T>(
        root: &Option<Rc<RefCell<TreeNode<T>>>>,
    ) -> Vec<Option<T>>
    where
        T: Copy,
    {
        let mut v = vec![];
        Self::pre_order_v1(root, &mut v);
        v
    }

    #[allow(unused)]
    pub fn pre_order_v1<T>(
        root: &Option<Rc<RefCell<TreeNode<T>>>>,
        v: &mut Vec<Option<T>>,
    ) where
        T: Copy,
    {
        if let Some(root) = root {
            let node = root.borrow();
            v.push(Some(node.val));
            Self::pre_order_v1(&node.left, v);
            Self::pre_order_v1(&node.right, v);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::{build_binary_tree, right_expect};
    use super::*;

    #[test]
    fn case1_test() {
        let t = [Some(1), Some(2), Some(5), Some(3), Some(4), Some(6)];
        let mut tr = build_binary_tree(&t);
        let expected = Solution::pre_order(&build_binary_tree(&t));

        Solution::flatten(&mut tr);
        right_expect(&tr, &expected);
    }

    #[test]
    fn case2_test() {
        let t: [Option<i32>; 0] = [];
        let mut tr = build_binary_tree(&t);
        let expected = Solution::pre_order(&build_binary_tree(&t));

        Solution::flatten(&mut tr);
        right_expect(&tr, &expected);
    }

    #[test]
    fn case3_test() {
        let t = [Some(0)];
        let mut tr = build_binary_tree(&t);
        let expected = Solution::pre_order(&build_binary_tree(&t));

        Solution::flatten(&mut tr);
        right_expect(&tr, &expected);
    }
}
