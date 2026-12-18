// Definition for singly-linked list.

#[derive(PartialEq, Eq, Clone, Debug)]
pub struct ListNode {
    pub val: i32,
    pub next: Option<Box<ListNode>>,
}

impl ListNode {
    #[inline]
    fn new(val: i32) -> Self {
        ListNode { next: None, val }
    }
}
use std::{cmp::Ordering, collections::BinaryHeap};

impl Ord for ListNode {
    fn cmp(&self, other: &Self) -> Ordering {
        other.val.cmp(&self.val)
    }
}
impl PartialOrd for ListNode {
    fn partial_cmp(&self, other: &Self) -> Option<Ordering> {
        Some(self.cmp(other))
    }
}
#[allow(unused)]
struct Solution {}

impl Solution {
    #[allow(unused)]
    pub fn merge_k_lists(
        lists: Vec<Option<Box<ListNode>>>,
    ) -> Option<Box<ListNode>> {
        let mut pq: BinaryHeap<Box<ListNode>> =
            lists.into_iter().flatten().collect();

        let mut dummy = Box::new(ListNode::new(0));
        let mut tail = &mut dummy;
        while let Some(mut node) = pq.pop() {
            if let Some(next) = node.next.take() {
                pq.push(next);
            }
            tail.next = Some(node);
            tail = tail.next.as_mut().unwrap();
        }

        dummy.next
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    extern crate test;

    #[allow(unused)]
    fn build_list_iter(node: &[i32]) -> Option<Box<ListNode>> {
        node.iter()
            .rev()
            .fold(None, |next, &val| Some(Box::new(ListNode { val, next })))
    }

    #[bench]
    fn bench_build_list_iter(b: &mut test::Bencher) {
        let vec = vec![10; 100];
        b.iter(|| {
            build_list_iter(&vec);
        });
    }

    /// 将数组转换成自定义链表
    fn convert_vec_to_list(nodes: Vec<Vec<i32>>) -> Vec<Option<Box<ListNode>>> {
        nodes.iter().map(|i| build_list_iter(i)).collect()
    }

    /// 将数组转换成自定义链表
    fn convert_vec_to_list_iter(
        nodes: Vec<Vec<i32>>,
    ) -> Vec<Option<Box<ListNode>>> {
        convert_vec_to_list(nodes)
    }

    /// 将自定义链表转换成数组
    fn convert_list_to_vec(lists: Option<Box<ListNode>>) -> Vec<i32> {
        convert_list_to_vec_iter(lists)
    }

    /// 将自定义链表转换成数组
    fn convert_list_to_vec_iter(mut lists: Option<Box<ListNode>>) -> Vec<i32> {
        let mut ret = vec![];
        while let Some(node) = lists {
            ret.push(node.val);
            lists = node.next;
        }
        ret
    }

    #[test]
    fn basic_test() {
        let lists = Some(Box::new(ListNode::new(1)));
        let vec = convert_list_to_vec(lists);
        assert_eq!(vec, vec![1]);
        let lists = Some(Box::new(ListNode {
            val: 1,
            next: Some(Box::new(ListNode {
                val: 2,
                next: Some(Box::new(ListNode::new(3))),
            })),
        }));
        let vec = convert_list_to_vec(lists);
        assert_eq!(vec, vec![1, 2, 3]);
    }

    #[test]
    fn basic_2_test() {
        let vec = vec![vec![1, 2, 3], vec![2]];
        let list_expected = vec![
            Some(Box::new(ListNode {
                val: 1,
                next: Some(Box::new(ListNode {
                    val: 2,
                    next: Some(Box::new(ListNode::new(3))),
                })),
            })),
            Some(Box::new(ListNode::new(2))),
        ];

        let list = convert_vec_to_list(vec);
        assert_eq!(list_expected, list);
    }

    #[test]
    fn basic_22_test() {
        let vec = vec![vec![1, 2, 3], vec![2]];
        let list_expected = vec![
            Some(Box::new(ListNode {
                val: 1,
                next: Some(Box::new(ListNode {
                    val: 2,
                    next: Some(Box::new(ListNode::new(3))),
                })),
            })),
            Some(Box::new(ListNode::new(2))),
        ];

        let list = convert_vec_to_list_iter(vec);
        assert_eq!(list_expected, list);
    }

    #[test]
    fn basic_3_test() {
        let vec: Vec<Vec<i32>> = (0..10).map(|_| (0..1000).collect()).collect();
        let z = vec.clone();
        let list = convert_vec_to_list(vec);
        for (i, k) in list.into_iter().enumerate() {
            let v = convert_list_to_vec(k);
            assert_eq!(z[i], v);
        }
    }

    #[test]
    fn basic_33_test() {
        let vec: Vec<Vec<i32>> = (0..10).map(|_| (0..1000).collect()).collect();
        let z = vec.clone();
        let list = convert_vec_to_list_iter(vec);
        for (i, k) in list.into_iter().enumerate() {
            let v = convert_list_to_vec_iter(k);
            assert_eq!(z[i], v);
        }
    }
    #[test]
    fn case1_test() {
        let input = vec![vec![1, 4, 5], vec![1, 3, 4], vec![2, 6]];
        let out = vec![1, 1, 2, 3, 4, 4, 5, 6];
        let lists = convert_vec_to_list(input);
        let ret = Solution::merge_k_lists(lists);
        let ret_vec = convert_list_to_vec(ret);
        assert_eq!(ret_vec, out);
    }

    #[test]
    fn case2_test() {
        let input = vec![];
        let out: Vec<i32> = vec![];
        let lists = convert_vec_to_list(input);
        let ret = Solution::merge_k_lists(lists);
        let ret_vec = convert_list_to_vec(ret);
        assert_eq!(ret_vec, out);
    }

    #[test]
    fn case3_test() {
        let input = vec![vec![]];
        let out: Vec<i32> = vec![];
        let lists = convert_vec_to_list(input);
        let ret = Solution::merge_k_lists(lists);
        let ret_vec = convert_list_to_vec(ret);
        assert_eq!(ret_vec, out);
    }
}
