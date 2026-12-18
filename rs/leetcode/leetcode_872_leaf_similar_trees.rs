// Consider all the leaves of a binary tree, from left to right order,
// the values of those leaves form a leaf value sequence.
// For example, in the given tree above, the leaf value sequence is (6, 7, 4, 9,
// 8).
//
// Two binary trees are considered leaf-similar if their leaf value sequence is
// the same. Return true if and only if the two given trees with head nodes
// root1 and root2 are leaf-similar.

use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, collections::VecDeque, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn leaf_similar<T>(
        root1: &Option<Rc<RefCell<TreeNode<T>>>>,
        root2: &Option<Rc<RefCell<TreeNode<T>>>>,
    ) -> bool
    where
        T: std::cmp::PartialEq + Copy,
    {
        let mut leaves1 = Vec::new();
        Self::preorder(root1, &mut leaves1);
        let mut leaves2 = Vec::new();
        Self::preorder(root2, &mut leaves2);
        leaves1 == leaves2
    }

    #[allow(unused)]
    fn preorder<T>(root: &Option<Rc<RefCell<TreeNode<T>>>>, res: &mut Vec<T>)
    where
        T: Copy,
    {
        let Some(n) = root else { return };
        let n = n.borrow();
        if n.left.is_none() && n.right.is_none() {
            res.push(n.val);
        }
        Self::preorder(&n.left, res);
        Self::preorder(&n.right, res);
    }

    #[allow(unused)]
    pub fn leaf_similar_v2<T>(
        root1: Option<Rc<RefCell<TreeNode<T>>>>,
        root2: Option<Rc<RefCell<TreeNode<T>>>>,
    ) -> bool
    where
        T: std::cmp::PartialEq + Copy,
    {
        fn helper<T>(node: Option<Rc<RefCell<TreeNode<T>>>>) -> Vec<T>
        where
            T: Copy,
        {
            let mut vecdeque = VecDeque::new();
            let mut vec = Vec::new();

            if let Some(t) = node {
                vecdeque.push_back(t);

                while let Some(n) = vecdeque.pop_front() {
                    if n.borrow().left.is_none() && n.borrow().right.is_none() {
                        vec.push(n.borrow().val);
                    } else {
                        if let Some(t) = n.borrow_mut().left.take() {
                            vecdeque.push_back(t);
                        }
                        if let Some(t) = n.borrow_mut().right.take() {
                            vecdeque.push_back(t);
                        }
                    }
                }
            }
            vec
        }
        helper(root1) == helper(root2)
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::build_binary_tree;
    use super::*;

    #[test]
    fn case1_test() {
        let null = -1;
        let root1 = [3, 5, 1, 6, 2, 9, 8, null, null, 7, 4]
            .map(|i| (i != null).then_some(i));
        let root2 = [
            3, 5, 1, 6, 7, 4, 2, null, null, null, null, null, null, 9, 8,
        ]
        .map(|i| (i != null).then_some(i));
        let output = true;
        let ret = Solution::leaf_similar(
            &build_binary_tree(&root1),
            &build_binary_tree(&root2),
        );
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let null = -1;
        let root1 = [1, 2, 3].map(Some);
        let root2 = [1, 3, 2].map(|i| (i != null).then_some(i));
        let output = false;
        let ret = Solution::leaf_similar(
            &build_binary_tree(&root1),
            &build_binary_tree(&root2),
        );
        assert_eq!(ret, output);
    }
}

#[cfg(test)]
mod tests_v2 {
    use super::super::leetcode_binary_tree::build_binary_tree;
    use super::*;

    #[test]
    fn case1_test() {
        let null = -1;
        let root1 = [3, 5, 1, 6, 2, 9, 8, null, null, 7, 4]
            .map(|i| (i != null).then_some(i));
        let root2 = [
            3, 5, 1, 6, 7, 4, 2, null, null, null, null, null, null, 9, 8,
        ]
        .map(|i| (i != null).then_some(i));
        let output = false;
        let ret = Solution::leaf_similar_v2(
            build_binary_tree(&root1),
            build_binary_tree(&root2),
        );
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let null = -1;
        let root1 = [1, 2, 3].map(Some);
        let root2 = [1, 3, 2].map(|i| (i != null).then_some(i));
        let output = false;
        let ret = Solution::leaf_similar_v2(
            build_binary_tree(&root1),
            build_binary_tree(&root2),
        );
        assert_eq!(ret, output);
    }
}
