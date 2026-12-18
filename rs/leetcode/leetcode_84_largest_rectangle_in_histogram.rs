// Given an array of integers heights representing the histogram's bar height
// where the width of each bar is 1, return the area of the largest rectangle in
// the histogram.

use std::collections::VecDeque;
#[allow(unused)]
struct Solution;
impl Solution {
    #[allow(unused)]
    pub fn largest_rectangle_area(heights: &[i32]) -> i32 {
        // 1 <= heights.len() <= 10^5
        // 0 <= heights[i] <= 10^4
        Self::max_area(heights)
    }

    #[allow(unused)]
    fn max_area(heights: &[i32]) -> i32 {
        let Some(&first) = heights.first() else {
            return 0;
        };
        if heights.len() == 1 {
            return first;
        }

        let pivot = heights.iter().enumerate().fold(
            heights.len() / 2,
            |res, (i, &h)| {
                if h < heights[res] { i } else { res }
            },
        );
        let mut res = heights[pivot] * heights.len() as i32;
        res = res.max(Self::max_area(&heights[..pivot]));
        res = res.max(Self::max_area(&heights[pivot + 1..]));
        res
    }

    // @author: Leon
    // https://leetcode.com/problems/largest-rectangle-in-histogram/
    // Time Complexity:    O(`len_hts`)
    // Space Complexity:   O(`len_hts`)
    #[allow(unused)]
    pub fn largest_rectangle_area_v2(heights: &[i32]) -> i32 {
        let len_hts = heights.len();
        let mut stk = VecDeque::new();
        let mut largest = 0;
        for (idx, &height) in heights.iter().enumerate() {
            while stk.back().is_some_and(|&top| height < heights[top]) {
                let top = stk.pop_back().unwrap();
                let left = stk.back().map_or(0, |&i| i + 1);
                largest = largest.max(heights[top] * (idx - left) as i32);
            }
            stk.push_back(idx);
        }
        while let Some(top) = stk.pop_back() {
            let left = stk.back().map_or(0, |&i| i + 1);
            largest = largest.max(heights[top] * (len_hts - left) as i32);
        }
        largest
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let heights = [2, 1, 5, 6, 2, 3];
        let output = 10;
        // Explanation: The above is a histogram where width of each bar is 1.
        // The largest rectangle is shown in the red area, which has an area =
        // 10 units.
        let ret = Solution::largest_rectangle_area(&heights);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let heights = [2, 4];
        let output = 4;
        let ret = Solution::largest_rectangle_area(&heights);
        assert_eq!(ret, output);
    }
    #[test]
    fn case3_test() {
        let heights = [2, 1, 5, 6, 2, 3];
        let output = 10;
        // Explanation: The above is a histogram where width of each bar is 1.
        // The largest rectangle is shown in the red area, which has an area =
        // 10 units.
        let ret = Solution::largest_rectangle_area_v2(&heights);
        assert_eq!(ret, output);
    }

    #[test]
    fn case4_test() {
        let heights = [2, 4];
        let output = 4;
        let ret = Solution::largest_rectangle_area_v2(&heights);
        assert_eq!(ret, output);
    }

    #[bench]
    fn case1(b: &mut test::Bencher) {
        let heights = [2, 1, 5, 6, 2, 3];
        b.iter(|| {
            Solution::largest_rectangle_area(&heights);
        });
    }

    #[bench]
    fn case2(b: &mut test::Bencher) {
        let heights = [2, 1, 5, 6, 2, 3];
        b.iter(|| {
            Solution::largest_rectangle_area_v2(&heights);
        });
    }
}
