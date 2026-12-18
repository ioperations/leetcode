// A path in a binary tree is a sequence of nodes where each pair of adjacent
// nodes in the sequence has an edge connecting them.
// A node can only appear in the sequence at most once.
// Note that the path does not need to pass through the root.
//
// The path sum of a path is the sum of the node's values in the path.
// Given the root of a binary tree, return the maximum path sum of any non-empty
// path.

use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn max_path_sum(root: Option<&Rc<RefCell<TreeNode<i32>>>>) -> i32 {
        fn helper(
            root: Option<&Rc<RefCell<TreeNode<i32>>>>,
        ) -> (Option<i32>, Option<i32>) {
            let Some(node) = root else {
                return (None, None);
            };
            let node = node.borrow();
            let (left, right) =
                (helper(node.left.as_ref()), helper(node.right.as_ref()));
            let z = node.val;
            let l = left.0.unwrap_or(0);
            let r = right.0.unwrap_or(0);
            let down = z.max(l + z).max(r + z);
            let through = z + l.max(0) + r.max(0);
            let best = left
                .1
                .into_iter()
                .chain(right.1)
                .chain([through])
                .max()
                .unwrap();
            (Some(down), Some(best))
        }
        let (a, b) = helper(root);
        a.unwrap().max(b.unwrap())
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::build_binary_tree;
    use super::*;

    #[test]
    fn case1_test() {
        let root = [1, 2, 3].map(Some);
        let output = 6;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
        // Explanation: The optimal path is 2 -> 1 -> 3 with a path sum of 2 + 1
        // + 3 = 6.
    }

    #[test]
    fn case2_test() {
        let null = -1;
        let root = [-10, 9, 20, null, null, 15, 7].map(|i| {
            if null == i {
                return None;
            }
            Some(i)
        });
        let output = 42;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
        // The optimal path is 15 -> 20 -> 7 with a path sum of 15 + 20 + 7 =
        // 42.
    }

    #[test]
    fn case3_test() {
        let null = -1;
        let root = [-3].map(|i| {
            if null == i {
                return None;
            }
            Some(i)
        });
        let output = -3;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
    }

    #[test]
    fn case4_test() {
        let null = -2;
        let root = [2, -1].map(|i| {
            if null == i {
                return None;
            }
            Some(i)
        });
        let output = 2;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
    }

    #[test]
    fn case5_test() {
        let null = -100_000;
        let root = [-1, -2, 10, -6, null, -3, -6].map(|i| {
            if null == i {
                return None;
            }
            Some(i)
        });
        let output = 10;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
    }

    #[test]
    fn case6_test() {
        let null = -100_000;
        let root = [-6, null, 3, 2].map(|i| {
            if null == i {
                return None;
            }
            Some(i)
        });
        let output = 5;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
    }

    #[test]
    fn case7_test() {
        let null = -100_000;
        let root = [-1, 5, null, 4, null, null, 2, -4].map(|i| {
            if null == i {
                return None;
            }
            Some(i)
        });
        let output = 11;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
    }

    #[test]
    fn case8_test() {
        let null = -100_000;
        let root = [-1, null, 6, null, -4].map(|i| {
            if null == i {
                return None;
            }
            Some(i)
        });
        let output = 6;
        let root = build_binary_tree(&root);
        let ret = Solution::max_path_sum(root.as_ref());
        assert_eq!(ret, output);
    }
}
