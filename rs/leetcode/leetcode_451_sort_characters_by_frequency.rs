// Given a string s, sort it in decreasing order based on the frequency of the
// characters. The frequency of a character is the number of times it appears in
// the string. Return the sorted string. If there are multiple answers, return
// any of them.

use std::cmp::Reverse;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn frequency_sort(s: &str) -> String {
        let mut counts = [0usize; 256];
        for &byte in s.as_bytes() {
            counts[byte as usize] += 1;
        }

        let mut chars = counts
            .into_iter()
            .enumerate()
            .filter(|&(_, count)| count > 0)
            .map(|(byte, count)| (byte as u8, count))
            .collect::<Vec<_>>();
        chars.sort_by_key(|&(_, count)| Reverse(count));

        chars
            .into_iter()
            .flat_map(|(byte, count)| std::iter::repeat_n(byte as char, count))
            .collect()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let s = "tree";
        // Explanation: 'e' appears twice while 'r' and 't' both appear once.
        // So 'e' must appear before both 'r' and 't'. Therefore "eetr" is also
        // a valid answer.
        let ret = Solution::frequency_sort(s);
        assert!(["eert", "eetr"].contains(&ret.as_str()));
    }

    #[test]
    fn case2_test() {
        let s = "cccaaa";
        // Both 'c' and 'a' appear three times, so both "cccaaa" and "aaaccc"
        // are valid answers. Note that "cacaca" is incorrect, as the
        // same characters must be together.
        let ret = Solution::frequency_sort(s);
        assert!(["aaaccc", "cccaaa"].contains(&ret.as_str()));
    }

    #[test]
    fn case3_test() {
        let s = "Aabb";
        // "bbaA" is also a valid answer, but "Aabb" is incorrect.
        // Note that 'A' and 'a' are treated as two different characters.
        let ret = Solution::frequency_sort(s);
        assert!(["bbAa", "bbaA"].contains(&ret.as_str()));
    }
}
