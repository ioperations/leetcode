// Given the root of a binary tree, return the maximum width of the given tree.
//
// The maximum width of a tree is the maximum width among all levels.
//
// The width of one level is defined as the length between the end-nodes (the
// leftmost and rightmost non-null nodes), where the null nodes between the
// end-nodes that would be present in a complete binary tree extending down to
// that level are also counted into the length calculation.
//
// It is guaranteed that the answer will in the range of a 32-bit signed
// integer.
//
//

// The number of nodes in the tree is in the range [1, 3000].
// -100 <= Node.val <= 100

use super::leetcode_binary_tree::TreeNode;
use std::cell::RefCell;
use std::rc::Rc;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn width_of_binary_tree<T>(
        root: Option<Rc<RefCell<TreeNode<T>>>>,
    ) -> i32 {
        // Breadth-first scan, one `level` (heap-style `(index, node)` pairs)
        // at a time: the node at index `i` owns children at `2 * i` and
        // `2 * i + 1`, so the width of a level is the span between its first
        // and last node. Deep chains overflow `i64` indices, hence the
        // wrapping arithmetic: only differences within a single level are ever
        // observed.
        let mut level: Vec<(i64, Rc<RefCell<TreeNode<T>>>)> =
            root.into_iter().map(|node| (0_i64, node)).collect();
        let mut ret = 0_i64;

        while !level.is_empty() {
            let leftmost = level.first().expect("level is not empty").0;
            let rightmost = level.last().expect("level is not empty").0;
            ret = ret.max(rightmost.wrapping_sub(leftmost).wrapping_add(1));

            let mut children = Vec::with_capacity(level.len() * 2);
            for (idx, node) in &level {
                let base = idx.wrapping_mul(2);
                let node = node.borrow();
                if let Some(left) = &node.left {
                    children.push((base, Rc::clone(left)));
                }
                if let Some(right) = &node.right {
                    children.push((base.wrapping_add(1), Rc::clone(right)));
                }
            }
            level = children;
        }

        ret as i32
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::leetcode::leetcode_binary_tree::build_binary_tree;

    /// Marks a missing node in the level-order fixtures below.
    const NULL: i32 = -1;

    /// Builds a tree from a level-order listing, LeetCode's test-case shape.
    fn tree_of(values: &[i32]) -> Option<Rc<RefCell<TreeNode<i32>>>> {
        let options: Vec<Option<i32>> =
            values.iter().map(|&v| (v != NULL).then_some(v)).collect();

        build_binary_tree(&options)
    }

    #[test]
    fn case1_test() {
        // The maximum width exists in the third level with length 4
        // (5,3,null,9).
        let tree = tree_of(&[1, 3, 2, 5, 3, NULL, 9]);
        assert_eq!(4, Solution::width_of_binary_tree(tree));
    }

    #[test]
    fn case2_test() {
        // The maximum width exists in the fourth level with length 7
        // (6,null,null,null,null,null,7).
        let tree = tree_of(&[1, 3, 2, 5, NULL, NULL, 9, 6, NULL, 7]);
        assert_eq!(7, Solution::width_of_binary_tree(tree));
    }

    #[test]
    fn case3_test() {
        // The maximum width exists in the second level with length 2 (3,2).
        let tree = tree_of(&[1, 3, 2, 5]);
        assert_eq!(2, Solution::width_of_binary_tree(tree));
    }

    #[test]
    fn case4_test() {
        // 65 nodes spread over 33 levels, so the last level spans about 2^31
        // heap positions and the width lands just below `i32::MAX`.
        let values = [
            1, 1, 1, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1,
            NULL, NULL, 1, 1, NULL, 1, NULL, 1, NULL, 1, NULL, 1, NULL,
        ];
        let tree = tree_of(&values);
        assert_eq!(2147483645, Solution::width_of_binary_tree(tree));
    }

    #[test]
    fn case5_test() {
        // A left chain 1803 nodes long, closed by two full levels (2 nodes,
        // then 4 nodes), so the widest level holds 4 real nodes.
        let mut values = [0, NULL].repeat(1802);
        values.extend([0, 1, 2, 3, 4, 5, 6]);
        let tree = tree_of(&values);
        assert_eq!(4, Solution::width_of_binary_tree(tree));
    }
}
