// Given the root of a binary tree, check whether it is a mirror of itself
// (i.e., symmetric around its center).
use std::{cell::RefCell, collections::VecDeque, rc::Rc};

use super::leetcode_binary_tree::TreeNode;

/// Builds a binary tree from level-order values, where `-1` marks a missing
/// child.
#[cfg(test)]
fn build_tree(values: &[i32]) -> Option<Rc<RefCell<TreeNode<i32>>>> {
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
    pub fn is_symmetric<T>(root: Option<Rc<RefCell<TreeNode<T>>>>) -> bool
    where
        T: Copy + std::cmp::PartialEq,
    {
        /// Flattens a tree level by level into its values, `None` for a missing
        /// child. `LEFT_TO_RIGHT` picks the child order, so that a mirrored
        /// tree flattens to the very same sequence.
        ///
        /// The tree handed in is consumed: children are taken out of each node
        /// to keep the queue moving without cloning `Rc`s.
        fn flatten_binary_tree<T, const LEFT_TO_RIGHT: bool>(
            root: Option<Rc<RefCell<TreeNode<T>>>>,
        ) -> Vec<Option<T>>
        where
            T: Copy,
        {
            let mut q = VecDeque::new();
            let mut ret = Vec::new();
            q.push_back(root);

            while let Some(node) = q.pop_front() {
                let Some(node) = node else {
                    ret.push(None);
                    continue;
                };

                let mut node = node.borrow_mut();
                ret.push(Some(node.val));
                let (left, right) = (node.left.take(), node.right.take());
                if LEFT_TO_RIGHT {
                    q.extend([left, right]);
                } else {
                    q.extend([right, left]);
                }
            }

            // The trailing gaps are only the missing children of the last
            // level; both sides may have a different amount of them.
            let last_value = ret.iter().rposition(std::option::Option::is_some);
            ret.truncate(last_value.map_or(0, |last| last + 1));

            ret
        }

        let Some(root) = root else {
            return true;
        };

        let left = flatten_binary_tree::<T, true>(
            root.as_ref().borrow_mut().left.take(),
        );
        let right = flatten_binary_tree::<T, false>(
            root.as_ref().borrow_mut().right.take(),
        );

        left == right
    }

    #[allow(unused)]
    pub fn is_symmetric_v2<T>(root: Option<Rc<RefCell<TreeNode<T>>>>) -> bool
    where
        T: Copy + std::cmp::PartialEq,
    {
        type Rn<T> = Rc<RefCell<TreeNode<T>>>;

        fn f<T>(p: Option<&Rn<T>>, q: Option<&Rn<T>>) -> bool
        where
            T: Copy + std::cmp::PartialEq,
        {
            match (p, q) {
                (None, None) => true,
                (Some(p), Some(q)) => {
                    let (p, q) = (p.borrow(), q.borrow());
                    p.val == q.val
                        && f(p.left.as_ref(), q.right.as_ref())
                        && f(p.right.as_ref(), q.left.as_ref())
                }
                _ => false,
            }
        }

        match root {
            None => true,
            Some(n) => {
                let n = n.borrow();
                f(n.left.as_ref(), n.right.as_ref())
            }
        }
    }

    // 我的实现跑题了，但看起来也是很巧妙,可以自己构造一种场景
    #[allow(unused)]
    pub fn is_symmetric_my_defination<T>(
        root: Option<Rc<RefCell<TreeNode<T>>>>,
    ) -> bool
    where
        T: Copy + std::cmp::PartialEq,
    {
        /// Returns the value that stands in for this subtree (its own root, as
        /// long as it is "symmetric") plus whether it really is.
        fn is_symmetric_internal<T>(
            root: Option<Rc<RefCell<TreeNode<T>>>>,
        ) -> (Option<T>, bool)
        where
            T: Copy + std::cmp::PartialEq,
        {
            let Some(node) = root else {
                return (None, true);
            };

            let mut node = node.borrow_mut();
            let (left_value, left_ok) = is_symmetric_internal(node.left.take());
            if !left_ok {
                return (None, false);
            }
            let (right_value, right_ok) =
                is_symmetric_internal(node.right.take());
            if !right_ok {
                return (None, false);
            }

            match (left_value, right_value) {
                (Some(left), Some(right)) if left == right => {
                    (Some(node.val), true)
                }
                (None, None) => (Some(node.val), true),
                _ => (None, false),
            }
        }

        is_symmetric_internal(root).1
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let output = true;
        let root = build_tree(&[1, 2, 2, 3, 4, 4, 3]);
        let ret = Solution::is_symmetric(root);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let output = false;
        let root = build_tree(&[1, 2, 2, -1, 3, -1, 3]);
        let ret = Solution::is_symmetric(root);
        assert_eq!(ret, output);
    }

    #[bench]
    fn bench_v1(b: &mut test::Bencher) {
        let output = false;
        // `is_symmetric` owns the tree, so every round rebuilds it.
        let values = [1, 2, 2, -1, 3, -1, 3];
        b.iter(|| {
            let root = build_tree(&values);
            let ret = Solution::is_symmetric(root);
            assert_eq!(ret, output);
        });
    }
}

#[cfg(test)]
mod tests_v2 {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let output = true;
        let root = build_tree(&[1, 2, 2, 3, 4, 4, 3]);
        let ret = Solution::is_symmetric_v2(root);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let output = false;
        let root = build_tree(&[1, 2, 2, -1, 3, -1, 3]);
        let ret = Solution::is_symmetric_v2(root);
        assert_eq!(ret, output);
    }

    #[bench]
    fn bench_v2(b: &mut test::Bencher) {
        let output = false;
        // `is_symmetric_v2` owns the tree, so every round rebuilds it.
        let values = [1, 2, 2, -1, 3, -1, 3];
        b.iter(|| {
            let root = build_tree(&values);
            let ret = Solution::is_symmetric_v2(root);
            assert_eq!(ret, output);
        });
    }
}

#[cfg(test)]
mod tests_my_defination {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let output = true;
        let root = build_tree(&[1, 2, 2, 4, 4, 3, 3]);
        let ret = Solution::is_symmetric_my_defination(root);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let output = false;
        let root = build_tree(&[1, 2, 2, -1, 3, -1, 3]);
        let ret = Solution::is_symmetric_my_defination(root);
        assert_eq!(ret, output);
    }

    #[bench]
    fn bench_my_defination(b: &mut test::Bencher) {
        let output = false;
        // `is_symmetric_my_defination` owns the tree, so it is rebuilt.
        let values = [1, 2, 2, -1, 3, -1, 3];
        b.iter(|| {
            let root = build_tree(&values);
            let ret = Solution::is_symmetric_my_defination(root);
            assert_eq!(ret, output);
        });
    }
}
