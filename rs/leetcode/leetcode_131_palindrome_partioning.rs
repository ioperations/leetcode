// Given a string s, partition s such that every
// substring of the partition is a palindrome
// Return all possible palindrome partitioning of s.

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn partition(s: &str) -> Vec<Vec<String>> {
        // 1 <= s.length <= 16
        // s contains only lowercase English letters.
        let mut ret = vec![];
        let mut t = vec![];
        let s: Vec<char> = s.chars().collect();

        Self::backtrack(0, &mut ret, &mut t, &s);
        ret
    }

    #[allow(unused)]
    fn backtrack(
        i: usize,
        ret: &mut Vec<Vec<String>>,
        t: &mut Vec<usize>,
        s: &[char],
    ) {
        if i == s.len() {
            let mut partition = Vec::with_capacity(t.len());
            let mut start = 0;
            for &end in t.iter().skip(1) {
                partition.push(s[start..end].iter().collect());
                start = end;
            }
            partition.push(s[start..].iter().collect());
            ret.push(partition);
            return;
        }

        t.push(i);
        for j in i..s.len() {
            if Self::is_palindrome(&s[i..=j]) {
                Self::backtrack(j + 1, ret, t, s);
            }
        }
        t.pop();
    }

    #[allow(unused)]
    fn is_palindrome(s: &[char]) -> bool {
        s.iter().eq(s.iter().rev())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let s = "aab";

        let output = vec![vec!["a", "a", "b"], vec!["aa", "b"]];
        let ret = Solution::partition(s);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let s = "a";

        let output = vec![vec!["a"]];
        let ret = Solution::partition(s);
        assert_eq!(ret, output);
    }
}
