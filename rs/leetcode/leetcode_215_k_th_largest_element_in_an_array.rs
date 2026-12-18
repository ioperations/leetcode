// Given an integer array nums and an integer k, return the kth largest element
// in the array. Note that it is the kth largest element in the sorted order,
// not the kth distinct element. Can you solve it without sorting?

use std::collections::BinaryHeap;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn find_kth_largest(nums: &[i32], k: i32) -> i32 {
        let mut binary_heap: BinaryHeap<i32> = nums.iter().copied().collect();

        for _ in 0..k - 1 {
            let _ = binary_heap.pop();
        }

        let Some(&top) = binary_heap.peek() else {
            todo!()
        };
        top
    }
}

#[cfg(test)]
mod test {
    use super::*;

    #[test]
    fn case1_test() {
        let nums = [3, 2, 1, 5, 6, 4];
        let k = 2;
        let ret = Solution::find_kth_largest(&nums, k);
        assert_eq!(ret, 5);
    }

    #[test]
    fn case2_test() {
        let nums = [3, 2, 3, 1, 2, 4, 5, 5, 6];
        let k = 4;
        let ret = Solution::find_kth_largest(&nums, k);
        assert_eq!(ret, 4);
    }
}
