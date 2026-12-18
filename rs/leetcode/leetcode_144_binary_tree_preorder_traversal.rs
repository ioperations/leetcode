// Given the root of a binary tree, return the preorder traversal of its nodes'
// values.

use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn preorder_traversal(
        root: &Option<Rc<RefCell<TreeNode<i32>>>>,
    ) -> Vec<i32> {
        let mut vec = Vec::new();
        Self::preorder_traversal_recursive(root, &mut vec);
        vec
    }

    #[allow(unused)]
    fn preorder_traversal_recursive(
        root: &Option<Rc<RefCell<TreeNode<i32>>>>,
        vec: &mut Vec<i32>,
    ) {
        if let Some(root) = root {
            let node = root.borrow();
            vec.push(node.val);
            Self::preorder_traversal_recursive(&node.left, vec);
            Self::preorder_traversal_recursive(&node.right, vec);
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::build_binary_tree;
    use super::*;

    #[test]
    fn case1_test() {
        let root = [1, 1000, 2, 3].map(|i| (i != 1000).then_some(i));
        let output = vec![1, 2, 3];
        let tree = build_binary_tree(&root);
        let ret = Solution::preorder_traversal(&tree);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let root: [Option<i32>; 0] = [];
        let output: Vec<i32> = vec![];
        let tree = build_binary_tree(&root);
        let ret = Solution::preorder_traversal(&tree);
        assert_eq!(ret, output);
    }

    #[test]
    fn case3_test() {
        let root = [Some(1)];
        let output = vec![1];
        let tree = build_binary_tree(&root);
        let ret = Solution::preorder_traversal(&tree);
        assert_eq!(ret, output);
    }
}
