// Given a circular integer array nums of length n, return the maximum possible
// sum of a non-empty subarray of nums. A circular array means the end of the
// array connects to the beginning of the array. Formally, the next element of
// nums[i] is nums[(i + 1) % n] and the previous element of nums[i] is nums[(i -
// 1 + n) % n]. A subarray may only include each element of the fixed buffer
// nums at most once. Formally, for a subarray nums[i], nums[i + 1], ...,
// nums[j], there does not exist i <= k1, k2 <= j with k1 % n == k2 % n.
#[allow(unused)]
struct Solution;
impl Solution {
    #[allow(unused)]
    pub fn max_subarray_sum_circular(nums: &[i32]) -> i32 {
        let mut dp_max = nums[0];
        let mut dp_min = nums[0];
        let mut max = nums[0];
        let mut min = nums[0];
        let mut total = nums[0];

        for &num in &nums[1..] {
            dp_max = (dp_max + num).max(num);
            dp_min = (dp_min + num).min(num);

            max = max.max(dp_max);
            min = min.min(dp_min);

            total += num;
        }

        if max > 0 { max.max(total - min) } else { max }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let nums = [1, -2, 3, -2];
        let output = 3;
        // Explanation: Subarray [3] has maximum sum 3.
        let ret = Solution::max_subarray_sum_circular(&nums);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let nums = [5, -3, 5];
        let output = 10;
        // Explanation: Subarray [5,5] has maximum sum 5 + 5 = 10.
        let ret = Solution::max_subarray_sum_circular(&nums);
        assert_eq!(ret, output);
    }

    #[test]
    fn case3_test() {
        let nums = [-3, -2, -3];
        let output = -2;
        // Subarray [-2] has maximum sum -2.
        let ret = Solution::max_subarray_sum_circular(&nums);
        assert_eq!(ret, output);
    }
}
