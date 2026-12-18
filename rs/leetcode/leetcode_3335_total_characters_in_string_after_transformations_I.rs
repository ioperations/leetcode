#[allow(unused)]
struct Solution;

#[allow(unused)]
impl Solution {
    pub fn length_after_transformations(s: &str, t: i32) -> i32 {
        const MOD: i32 = 1_000_000_007;
        let mut counts = [0_i32; 26];
        for &c in s.as_bytes() {
            counts[usize::from(c - b'a')] += 1;
        }
        let mut i = 0_usize;
        for _ in 0..t {
            let j = i;
            i = (i + 25) % 26;
            counts[j] = (counts[j] + counts[i]) % MOD;
        }
        counts.into_iter().fold(0, |ans, cnt| (ans + cnt) % MOD)
    }
}

#[cfg(test)]
mod test {
    use super::*;

    #[test]
    fn test_case1() {
        let s = "abc";
        let t = 3;
        let result = Solution::length_after_transformations(s, t);
        assert_eq!(result, 3);
    }

    #[test]
    fn test_case2() {
        let s = "a";
        let t = 1;
        let result = Solution::length_after_transformations(s, t);
        assert_eq!(result, 1);
    }
}
