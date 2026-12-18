// Given the root of a binary tree, find the maximum value
//     v for which there exist different nodes a and b where
//     v = |a.val - b.val| and a is an ancestor of b.
//     A node a is an ancestor of b if either:
//     any child of a is equal to b or any child of a is an ancestor of b.

use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

#[allow(unused)]
struct MinMax {
    min: i32,
    max: i32,
    answer: i32,
}

impl Solution {
    #[allow(unused)]
    fn min_max(node_ref: &Rc<RefCell<TreeNode<i32>>>) -> MinMax {
        let node = node_ref.borrow();
        let mut result = MinMax {
            min: node.val,
            max: node.val,
            answer: 0,
        };
        for child in [node.left.as_ref(), node.right.as_ref()]
            .into_iter()
            .flatten()
        {
            let c = Self::min_max(child);
            result.answer = result
                .answer
                .max(c.answer)
                .max((node.val - c.min).abs())
                .max((node.val - c.max).abs());
            result.min = result.min.min(c.min);
            result.max = result.max.max(c.max);
        }
        result
    }
    #[allow(unused)]
    pub fn max_ancestor_diff(root: &Option<Rc<RefCell<TreeNode<i32>>>>) -> i32 {
        Self::min_max(root.as_ref().expect("bad_input")).answer
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::build_binary_tree;
    use super::*;

    #[test]
    fn case1_test() {
        let root = [8, 3, 10, 1, 6, -1, 14, -1, -1, 4, 7, 13]
            .map(|i| (i != -1).then_some(i));
        let output = 7;
        // Explanation: We have various ancestor-node differences, some of which
        // are given below : |8 - 3| = 5
        // |3 - 7| = 4
        // |8 - 1| = 7
        // |10 - 13| = 3
        // Among all possible differences, the maximum value of 7 is obtained by
        // |8 - 1| = 7.
        let root = build_binary_tree(&root);
        let ret = Solution::max_ancestor_diff(&root);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let root = [1, -1, 2, -1, 0, 3].map(|i| (i != -1).then_some(i));
        let output = 3;
        let root = build_binary_tree(&root);
        let ret = Solution::max_ancestor_diff(&root);
        assert_eq!(ret, output);
    }
}
