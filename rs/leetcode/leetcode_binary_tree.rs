use std::{cell::RefCell, collections::VecDeque, rc::Rc};

/// Definition for a binary tree node.
#[derive(Debug)]
pub struct TreeNode<T> {
    pub val: T,
    pub left: Option<Rc<RefCell<TreeNode<T>>>>,
    pub right: Option<Rc<RefCell<TreeNode<T>>>>,
}

impl<T> TreeNode<T> {
    #[inline]
    pub fn new(val: T) -> Self {
        TreeNode {
            val,
            left: None,
            right: None,
        }
    }
}

/// build binary tree from &[T]
#[allow(unused)]
#[tracing::instrument(level = "debug", skip_all)]
pub fn build_binary_tree<T>(
    input: &[Option<T>],
) -> Option<Rc<RefCell<TreeNode<T>>>>
where
    T: Copy,
{
    // debug!("build_binay_tree called!");
    let size = input.len();
    if size == 0 {
        return None;
    }

    let mut queue: VecDeque<Rc<RefCell<TreeNode<T>>>> = VecDeque::new();
    let root = Rc::new(RefCell::new(TreeNode::<T>::new(input[0].unwrap())));
    queue.push_back(root.clone());
    let mut i = 1;

    while i < size {
        let z1 = queue.pop_front().unwrap();

        if let Some(val) = input[i] {
            let left = Rc::new(RefCell::new(TreeNode::<T>::new(val)));
            z1.as_ref().borrow_mut().left = Some(left.clone());
            queue.push_back(left);
        } else {
            z1.as_ref().borrow_mut().left = None;
        }

        i += 1;
        if i >= size {
            break;
        }

        if let Some(val) = input[i] {
            let right = Rc::new(RefCell::new(TreeNode::<T>::new(val)));
            z1.as_ref().borrow_mut().right = Some(right.clone());
            queue.push_back(right);
        } else {
            z1.as_ref().borrow_mut().right = None;
        }
        i += 1;
    }
    Some(root)
}

/// expect binary tree equal to input
#[allow(unused)]
#[tracing::instrument(level = "debug", skip_all)]
pub fn flatten_binary_tree<T>(
    root: Option<Rc<RefCell<TreeNode<T>>>>,
) -> Vec<Option<T>>
where
    T: std::cmp::PartialEq + std::fmt::Debug + Copy,
{
    // debug!("flatten_binary_tree called!");
    let mut q: VecDeque<Option<Rc<RefCell<TreeNode<T>>>>> = VecDeque::new();
    let mut ret: Vec<Option<T>> = vec![];
    q.push_back(root);
    while let Some(n1) = q.pop_front() {
        if let Some(n) = &n1 {
            ret.push(Some(n.as_ref().borrow().val));
            q.push_back(n.as_ref().borrow_mut().left.take());
            q.push_back(n.as_ref().borrow_mut().right.take());
        } else {
            ret.push(None);
        }
    }

    ret.into_iter()
        .rev()
        .skip_while(Option::is_none)
        .collect::<Vec<Option<T>>>()
        .into_iter()
        .rev()
        .collect()
}

#[allow(unused)]
pub fn right_expect<T>(
    root: &Option<Rc<RefCell<TreeNode<T>>>>,
    vec: &[Option<T>],
) where
    T: std::fmt::Debug + std::cmp::PartialEq + Copy,
{
    if vec.is_empty() && root.is_none() {
        return;
    }

    let Some(n) = root else {
        panic!("expected a node");
    };
    let Some(first) = vec.first().copied().flatten() else {
        panic!("expected a node value");
    };
    assert_eq!(n.as_ref().borrow().val, first);
    assert!(n.as_ref().borrow_mut().left.is_none());
    right_expect(&n.as_ref().borrow_mut().right, &vec[1..]);
}

/// expect binary tree equal to input
#[allow(unused)]
pub fn expect_binary_tree<T: std::cmp::PartialEq + std::fmt::Debug + Copy>(
    input: &[Option<T>],
    root: &Option<Rc<RefCell<TreeNode<T>>>>,
) {
    // pass
    let mut i = 0;
    let size = input.len();
    if i == size {
        return;
    }

    let mut q: VecDeque<Rc<RefCell<TreeNode<T>>>> = VecDeque::new();
    q.push_back(root.as_ref().unwrap().clone());
    while let Some(n1) = q.pop_front() {
        assert_eq!(Some(n1.as_ref().borrow().val), input[i]);
        i += 1;
        if let Some(v) = &n1.as_ref().borrow().left {
            q.push_back(v.clone());
        }
        if let Some(v) = &n1.as_ref().borrow().right {
            q.push_back(v.clone());
        }
    }

    assert_eq!(i, size);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[allow(unused)]
    fn expect_vec_of_option<T>(left: &[Option<T>], right: &[Option<T>])
    where
        T: std::fmt::Debug + PartialEq,
    {
        assert_eq!(left, right);
    }

    #[test]
    fn case0_test() {
        let p = [1, 2, 3].map(Some);
        let q = [1, 2, 3].map(Some);
        let tree = build_binary_tree(&p);
        expect_binary_tree(&p, &tree);
        let tree2 = build_binary_tree(&q);
        expect_binary_tree(&q, &tree2);
        let ret = flatten_binary_tree(tree);
        expect_vec_of_option(&ret, &p);
        let ret = flatten_binary_tree(tree2);
        expect_vec_of_option(&ret, &q);
    }

    #[test]
    fn case1_test() {
        let p: Vec<Option<i32>> = vec![];
        let tree = build_binary_tree(&p);
        expect_binary_tree(&p, &tree);
        right_expect(&tree, &[]);
        let ret = flatten_binary_tree(tree);
        expect_vec_of_option(&ret, &p);
    }

    #[test]
    fn case2_test() {
        let p: Vec<Option<i32>> = vec![Some(1)];
        let tree = build_binary_tree(&p);
        expect_binary_tree(&p, &tree);
        right_expect(&tree, &[Some(1)]);
        let ret = flatten_binary_tree(tree);
        expect_vec_of_option(&ret, &p);
    }
}
