#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    fn num_squares(n: i32) -> i32 {
        let mut dp = vec![i32::MAX; (n + 1) as usize];
        dp[0] = 0;
        let mut count = 1;
        while count * count <= n {
            let sq = (count * count) as usize;
            for i in sq..dp.len() {
                dp[i] = (dp[i - sq] + 1).min(dp[i]);
            }
            count += 1;
        }
        dp[n as usize]
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let n = 12;
        let output = 3;
        // Explanation: 12 = 4 + 4 + 4.
        let ret = Solution::num_squares(n);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let n = 13;
        let output = 2;
        // Explanation: 12 = 4 + 9

        let ret = Solution::num_squares(n);
        assert_eq!(ret, output);
    }
}
