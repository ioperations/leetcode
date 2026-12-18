use super::leetcode_binary_tree::TreeNode;
use std::collections::VecDeque;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    fn average_of_levels(root: Option<Rc<RefCell<TreeNode<i32>>>>) -> Vec<f64> {
        let mut result = Vec::new();
        let mut queue = VecDeque::new();

        if let Some(root) = root {
            queue.push_back(root);
        }

        while !queue.is_empty() {
            let count = queue.len();
            let mut sum = 0.0_f64;

            for _ in 0..count {
                let Some(node) = queue.pop_front() else {
                    break;
                };
                let mut node = node.borrow_mut();
                sum += f64::from(node.val);
                if let Some(left) = node.left.take() {
                    queue.push_back(left);
                }
                if let Some(right) = node.right.take() {
                    queue.push_back(right);
                }
            }

            result.push(sum / count as f64);
        }

        result
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::build_binary_tree;

    use super::*;

    fn assert_close(expected: &[f64], actual: &[f64]) {
        assert_eq!(expected.len(), actual.len());
        for (expected, actual) in expected.iter().zip(actual) {
            assert!((expected - actual).abs() < f64::EPSILON);
        }
    }

    #[test]
    fn case1_test() {
        let r1 =
            vec![Some(3), Some(9), Some(20), None, None, Some(15), Some(7)];
        let t1 = build_binary_tree(&r1);
        let output = [3.00000, 14.50000, 11.00000];
        let ret = Solution::average_of_levels(t1);
        assert_close(&output, &ret);
    }

    #[test]
    fn case2_test() {
        let r1 = vec![Some(3), Some(9), Some(20), Some(15), Some(7)];
        let t1 = build_binary_tree(&r1);
        let output = [3.00000, 14.50000, 11.00000];
        let ret = Solution::average_of_levels(t1);
        assert_close(&output, &ret);
    }

    #[test]
    fn case3_test() {
        let r1 =
            vec![Some(3), Some(9), Some(20), None, None, Some(15), Some(7)];
        let t1 = build_binary_tree(&r1);
        let output = [3.00000, 14.50000, 11.00000];
        let ret = Solution::average_of_levels(t1);
        assert_close(&output, &ret);
    }
}
