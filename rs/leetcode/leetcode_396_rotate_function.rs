// You are given an integer array nums of length n.
//
// Assume arrk to be an array obtained by rotating nums by k positions
// clock-wise. We define the rotation function F on nums as follow:
//
// F(k) = 0 * arrk[0] + 1 * arrk[1] + ... + (n - 1) * arrk[n - 1].
// Return the maximum value of F(0), F(1), ..., F(n-1).
//
// The test cases are generated so that the answer fits in a 32-bit integer.
#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn max_rotate_function(nums: &[i32]) -> i32 {
        let n = nums.len() as i64;

        // All rotation sums are accumulated in `i64`: `n * nums[i]` overflows
        // `i32` well before the problem constraints are exhausted, even
        // though the returned maximum is guaranteed to fit in `i32`.
        let sum: i64 = nums.iter().map(|&v| i64::from(v)).sum();

        // `nums[0]` has weight `0` in F(0) and is never the element that
        // leaves the highest weight while rotating, so only the tail matters.
        let Some((_, tail)) = nums.split_first() else {
            return 0;
        };

        // F(0) = sum i * nums[i], with `nums[0]` contributing nothing.
        let mut curr = tail
            .iter()
            .enumerate()
            .fold(0_i64, |acc, (i, &v)| acc + i64::from(v) * (i as i64 + 1));

        // Rotating one step clockwise lifts every element by one weight
        // (`+ sum`) and drops `nums[n - k]` from weight `n - 1` back to `0`
        // (`- n * nums[n - k]`).
        let mut ret = curr;
        for &v in tail.iter().rev() {
            curr += sum - n * i64::from(v);
            ret = ret.max(curr);
        }

        ret as i32
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Length of the degenerate fixture in [`case3_test`].
    const LONG_LEN: usize = 6_555;

    #[test]
    fn case1_test() {
        let nums = [4, 3, 2, 6];
        let ret = Solution::max_rotate_function(&nums);
        assert_eq!(26, ret);
        // Explanation:
        // F(0) = (0 * 4) + (1 * 3) + (2 * 2) + (3 * 6) = 0 + 3 + 4 + 18 = 25
        // F(1) = (0 * 6) + (1 * 4) + (2 * 3) + (3 * 2) = 0 + 4 + 6 + 6 = 16
        // F(2) = (0 * 2) + (1 * 6) + (2 * 4) + (3 * 3) = 0 + 6 + 8 + 9 = 23
        // F(3) = (0 * 3) + (1 * 2) + (2 * 6) + (3 * 4) = 0 + 2 + 12 + 12 = 26
        // So the maximum value of F(0), F(1), F(2), F(3) is F(3) = 26.
    }

    #[test]
    fn case2_test() {
        let nums = [100];
        let ret = Solution::max_rotate_function(&nums);
        assert_eq!(0, ret);
    }

    #[test]
    fn case3_test() {
        // A single leading `1` padded with `-100`s. Every rotation swaps a
        // `-100` out of the highest weight, so F(k) = F(0) + 101 * k and the
        // maximum sits at the last rotation, deep in the `i32` range.
        let mut nums = vec![-100; LONG_LEN];
        nums[0] = 1;

        let ret = Solution::max_rotate_function(&nums);
        assert_eq!(-2_147_411_546, ret);
    }
}
