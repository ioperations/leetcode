// Given the root node of a binary search tree and two integers low and high,
// return the sum of values of all nodes with a value in the inclusive range
// [low, high].

use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, rc::Rc};

/// Builds a binary tree from level-order values, where `-1` marks a missing
/// child.
#[cfg(test)]
fn build_bst(values: &[i32]) -> Option<Rc<RefCell<TreeNode<i32>>>> {
    let values = values
        .iter()
        .copied()
        .map(|value| (value != -1).then_some(value))
        .collect::<Vec<_>>();

    super::leetcode_binary_tree::build_binary_tree(&values)
}

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn range_sum_bst(
        root: Option<&Rc<RefCell<TreeNode<i32>>>>,
        low: i32,
        high: i32,
    ) -> i32 {
        let Some(node) = root else {
            return 0;
        };
        let node = node.borrow();

        if high < node.val {
            Self::range_sum_bst(node.left.as_ref(), low, high)
        } else if node.val < low {
            Self::range_sum_bst(node.right.as_ref(), low, high)
        } else {
            node.val
                + Self::range_sum_bst(node.left.as_ref(), low, high)
                + Self::range_sum_bst(node.right.as_ref(), low, high)
        }
    }

    #[allow(unused)]
    pub fn range_sum_bst_v2(
        root: Option<Rc<RefCell<TreeNode<i32>>>>,
        low: i32,
        high: i32,
    ) -> i32 {
        // `Option` is an iterator over zero or one node, so seeding and
        // extending the stack need no extra branches for missing children.
        let mut stack = root.into_iter().collect::<Vec<_>>();
        let mut sum = 0;

        while let Some(node) = stack.pop() {
            let node = node.borrow();
            if (low..=high).contains(&node.val) {
                sum += node.val;
            }
            if node.val > low {
                stack.extend(node.left.clone());
            }
            if node.val < high {
                stack.extend(node.right.clone());
            }
        }

        sum
    }

    #[allow(unused)]
    pub fn range_sum_bst_v1(
        root: Option<&Rc<RefCell<TreeNode<i32>>>>,
        low: i32,
        high: i32,
    ) -> i32 {
        let Some(head) = root else {
            return 0;
        };
        let head = head.borrow();
        let head_value = head.val;

        // A node sitting exactly on a bound is counted here because the branch
        // below skips the subtree that cannot hold in-range values.
        let extra = if head_value == high || head_value == low {
            head_value
        } else {
            0
        };

        if head_value <= low {
            return extra
                + Self::range_sum_bst_v1(head.right.as_ref(), low, high);
        }
        if head_value >= high {
            return extra
                + Self::range_sum_bst_v1(head.left.as_ref(), low, high);
        }

        head_value
            + Self::range_sum_bst_v1(head.left.as_ref(), low, high)
            + Self::range_sum_bst_v1(head.right.as_ref(), low, high)
    }
}

#[cfg(test)]
mod tests_rec {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let low = 7;
        let high = 15;
        let output = 32;
        // Explanation: Nodes 7, 10, and 15 are in the range [7, 15]. 7 + 10 +
        // 15 = 32.
        let root = build_bst(&[10, 5, 15, 3, 7, -1, 18]);
        let ret = Solution::range_sum_bst(root.as_ref(), low, high);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let low = 6;
        let high = 10;
        let output = 23;
        // Nodes 6, 7, and 10 are in the range [6, 10]. 6 + 7 + 10 = 23.
        let root = build_bst(&[10, 5, 15, 3, 7, 13, 18, 1, -1, 6]);
        let ret = Solution::range_sum_bst(root.as_ref(), low, high);
        assert_eq!(ret, output);
    }

    #[bench]
    fn bench_rec(b: &mut test::Bencher) {
        let low = 6;
        let high = 10;
        let output = 23;
        // Nodes 6, 7, and 10 are in the range [6, 10]. 6 + 7 + 10 = 23.
        let values = [10, 5, 15, 3, 7, 13, 18, 1, -1, 6];
        b.iter(|| {
            let root = build_bst(&values);
            let ret = Solution::range_sum_bst(root.as_ref(), low, high);
            assert_eq!(ret, output);
        });
    }
}

#[cfg(test)]
mod tests_v1 {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let low = 7;
        let high = 15;
        let output = 32;
        // Explanation: Nodes 7, 10, and 15 are in the range [7, 15]. 7 + 10 +
        // 15 = 32.
        let root = build_bst(&[10, 5, 15, 3, 7, -1, 18]);
        let ret = Solution::range_sum_bst_v1(root.as_ref(), low, high);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let low = 6;
        let high = 10;
        let output = 23;
        // Nodes 6, 7, and 10 are in the range [6, 10]. 6 + 7 + 10 = 23.
        let root = build_bst(&[10, 5, 15, 3, 7, 13, 18, 1, -1, 6]);
        let ret = Solution::range_sum_bst_v1(root.as_ref(), low, high);
        assert_eq!(ret, output);
    }

    #[bench]
    fn bench_v1(b: &mut test::Bencher) {
        let low = 6;
        let high = 10;
        let output = 23;
        // Nodes 6, 7, and 10 are in the range [6, 10]. 6 + 7 + 10 = 23.
        let values = [10, 5, 15, 3, 7, 13, 18, 1, -1, 6];
        b.iter(|| {
            let root = build_bst(&values);
            let ret = Solution::range_sum_bst_v1(root.as_ref(), low, high);
            assert_eq!(ret, output);
        });
    }
}

#[cfg(test)]
mod tests_ite {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let low = 7;
        let high = 15;
        let output = 32;
        // Explanation: Nodes 7, 10, and 15 are in the range [7, 15]. 7 + 10 +
        // 15 = 32.
        let root = build_bst(&[10, 5, 15, 3, 7, -1, 18]);
        let ret = Solution::range_sum_bst_v2(root, low, high);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let low = 6;
        let high = 10;
        let output = 23;
        // Nodes 6, 7, and 10 are in the range [6, 10]. 6 + 7 + 10 = 23.
        let root = build_bst(&[10, 5, 15, 3, 7, 13, 18, 1, -1, 6]);
        let ret = Solution::range_sum_bst_v2(root, low, high);
        assert_eq!(ret, output);
    }

    #[bench]
    fn bench_ite(b: &mut test::Bencher) {
        // `range_sum_bst_v2` owns the tree, so every round rebuilds it.
        let low = 6;
        let high = 10;
        let output = 23;
        // Nodes 6, 7, and 10 are in the range [6, 10]. 6 + 7 + 10 = 23.
        let values = [10, 5, 15, 3, 7, 13, 18, 1, -1, 6];
        b.iter(|| {
            let root = build_bst(&values);
            let ret = Solution::range_sum_bst_v2(root, low, high);
            assert_eq!(ret, output);
        });
    }
}
