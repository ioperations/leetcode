// Given the root of a binary tree, return the length of the longest path,
// where each node in the path has the same value. This path may or may not pass
// through the root. The length of the path between two nodes is represented by
// the number of edges between them.

use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn longest_univalue_path<T>(
        root: &Option<Rc<RefCell<TreeNode<T>>>>,
    ) -> i32
    where
        T: PartialEq + Copy,
    {
        fn helper<T>(
            root: &Option<Rc<RefCell<TreeNode<T>>>>,
        ) -> (Option<(T, i32)>, Option<i32>)
        where
            T: PartialEq + Copy,
        {
            // 第一个元素返回 (某个数字, 数字出现的次数) ,
            // 还能参与上层路径的建设
            // 第二个元素返回 本root下面能提供的最长长度的路径的值，
            // 不准备参与上层路径的建设了
            let Some(n) = root else {
                return (None, None);
            };
            let n = n.borrow();
            let root_val = n.val;

            let (continue_construction_left, stop_construction_left) =
                helper(&n.left);
            let (continue_construction_right, stop_construction_right) =
                helper(&n.right);

            let matching = |node: Option<(T, i32)>| {
                node.filter(|&(value, _)| value == root_val)
                    .map(|(_, count)| count)
            };
            let left_same = matching(continue_construction_left);
            let right_same = matching(continue_construction_right);

            let continue_number =
                1 + left_same.unwrap_or(0).max(right_same.unwrap_or(0));
            let through = 1 + left_same.unwrap_or(0) + right_same.unwrap_or(0);
            let stop_number = through.max(
                stop_construction_left
                    .max(stop_construction_right)
                    .unwrap_or(0),
            );

            (Some((root_val, continue_number)), Some(stop_number))
        }

        match helper(root) {
            (Some((_, continue_number)), Some(stop_number)) => {
                continue_number.max(stop_number) - 1
            }
            _ => 0,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::build_binary_tree;
    use super::*;

    #[test]
    fn case1_test() {
        let null = 100;
        let root = [5, 4, 5, 1, 1, null, 5].map(|i| (i != null).then_some(i));
        let output = 2;
        let root = build_binary_tree(&root);
        let ret = Solution::longest_univalue_path(&root);
        assert_eq!(ret, output);
        // Explanation: The shown image shows that the longest path of the same
        // value (i.e. 5).
    }

    #[test]
    fn case2_test() {
        let null = 100;
        let root = [1, 4, 5, 4, 4, null, 5].map(|i| (i != null).then_some(i));
        let output = 2;
        let root = build_binary_tree(&root);
        let ret = Solution::longest_univalue_path(&root);
        assert_eq!(ret, output);
        // The shown image shows that the longest path of the same value (i.e.
        // 4).
    }

    #[test]
    fn case3_test() {
        let null = 100;
        let root = [1, 2, 2, 2, 2].map(|i| (i != null).then_some(i));
        let output = 2;
        let root = build_binary_tree(&root);
        let ret = Solution::longest_univalue_path(&root);
        assert_eq!(ret, output);
        // The shown image shows that the longest path of the same value (i.e.
        // 4).
    }
}
