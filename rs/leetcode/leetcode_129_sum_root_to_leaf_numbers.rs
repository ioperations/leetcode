// You are given the root of a binary tree containing digits from 0 to 9 only.
// Each root-to-leaf path in the tree represents a number.
// For example, the root-to-leaf path 1 -> 2 -> 3 represents the number 123.
// Return the total sum of all root-to-leaf numbers. Test cases are generated so
// that the answer will fit in a 32-bit integer. A leaf node is a node with no
// children.

use super::leetcode_binary_tree::TreeNode;
use std::cell::RefCell;
use std::rc::Rc;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn sum_numbers(root: &Option<Rc<RefCell<TreeNode<i32>>>>) -> i32 {
        type Rn = Rc<RefCell<TreeNode<i32>>>;
        fn calculate(root: Option<&Rn>, pre: i32) -> i32 {
            let Some(node) = root else {
                return 0;
            };
            let node = node.borrow();
            let current = pre + node.val;
            if node.left.is_none() && node.right.is_none() {
                return current;
            }
            let next = current * 10;
            calculate(node.left.as_ref(), next)
                + calculate(node.right.as_ref(), next)
        }
        calculate(root.as_ref(), 0)
    }
}

#[cfg(test)]
mod test {
    use super::*;
    use crate::leetcode::leetcode_binary_tree::build_binary_tree;

    fn build_root(values: &[i32]) -> Option<Rc<RefCell<TreeNode<i32>>>> {
        let values = values.iter().copied().map(Some).collect::<Vec<_>>();
        build_binary_tree(&values)
    }

    #[test]
    fn case0_test() {
        let root = build_root(&[1]);
        let ret = Solution::sum_numbers(&root);
        assert_eq!(ret, 1);
        // Explanation:
        // The root-to-leaf path 1->2 represents the number 12.
        // The root-to-leaf path 1->3 represents the number 13.
        // Therefore, sum = 12 + 13 = 25.
    }

    #[test]
    fn case1_test() {
        let root = build_root(&[1, 2, 3]);
        let ret = Solution::sum_numbers(&root);
        assert_eq!(ret, 25);
        // Explanation:
        // The root-to-leaf path 1->2 represents the number 12.
        // The root-to-leaf path 1->3 represents the number 13.
        // Therefore, sum = 12 + 13 = 25.
    }

    #[test]
    fn case2_test() {
        let root = build_root(&[4, 9, 0, 5, 1]);
        let ret = Solution::sum_numbers(&root);
        assert_eq!(ret, 1026);
        // Explanation:
        // The root-to-leaf path 4->9->5 represents the number 495.
        // The root-to-leaf path 4->9->1 represents the number 491.
        // The root-to-leaf path 4->0 represents the number 40.
        // Therefore, sum = 495 + 491 + 40 = 1026.
    }
}
