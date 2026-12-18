use super::leetcode_binary_tree::TreeNode;
use std::{cell::RefCell, rc::Rc};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    fn is_same_tree<T>(
        p: Option<&Rc<RefCell<TreeNode<T>>>>,
        q: Option<&Rc<RefCell<TreeNode<T>>>>,
    ) -> bool
    where
        T: PartialEq,
    {
        match (p, q) {
            (None, None) => true,
            (Some(p), Some(q)) => {
                let p = p.borrow();
                let q = q.borrow();
                p.val == q.val
                    && Self::is_same_tree(p.left.as_ref(), q.left.as_ref())
                    && Self::is_same_tree(p.right.as_ref(), q.right.as_ref())
            }
            _ => false,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::super::leetcode_binary_tree::build_binary_tree;
    use super::*;

    #[test]
    fn case1_test() {
        let p = [Some(1), Some(2), Some(3)];
        let q = [Some(1), Some(2), Some(3)];
        let tree1 = build_binary_tree(&p);
        let tree2 = build_binary_tree(&q);
        let ret = Solution::is_same_tree(tree1.as_ref(), tree2.as_ref());
        assert!(ret);
    }

    #[test]
    fn case2_test() {
        let p = [Some(1), Some(2)];
        let q = [Some(1), Some(2)];
        let tree1 = build_binary_tree(&p);
        let tree2 = build_binary_tree(&q);
        let ret = Solution::is_same_tree(tree1.as_ref(), tree2.as_ref());
        assert!(ret);
    }

    #[test]
    fn case3_test() {
        let p = [Some(1), Some(2), Some(1)];
        let q = [Some(1), Some(1), Some(2)];
        let tree1 = build_binary_tree(&p);
        let tree2 = build_binary_tree(&q);
        let ret = Solution::is_same_tree(tree1.as_ref(), tree2.as_ref());
        assert!(!ret);
    }
}
