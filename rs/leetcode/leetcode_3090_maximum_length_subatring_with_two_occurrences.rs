// Given a string s, return the maximum length of a substring such that it
// contains at most two occurrences of each character.
//

use std::collections::HashMap;

#[allow(unused)]
struct Solution {}

impl Solution {
    #[allow(unused)]
    pub fn maximum_length_substring(s: &str) -> u32 {
        let chars = s.as_bytes();
        let mut start = 0;
        let mut max_len = 0;

        let mut freq: HashMap<u8, i32> = HashMap::new();
        for end in 0..chars.len() {
            let x = chars[end];
            *freq.entry(x).or_insert(0) += 1;

            while *freq.get(&x).unwrap() == 3 {
                let y = chars[start];
                *freq.entry(y).or_insert(0) -= 1;
                start += 1;
            }

            max_len = max_len.max(end - start + 1);
        }
        max_len as u32
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    extern crate test;

    #[test]
    fn case1_test() {
        let s = "bcbbbcba";
        let output = 4;
        let ret = Solution::maximum_length_substring(s);
        assert_eq!(output, ret);
    }

    #[test]
    fn case2_test() {
        let s = "aaaa";
        let output = 2;
        let ret = Solution::maximum_length_substring(s);
        assert_eq!(output, ret);
        // The following substring has a length of 2 and contains at most two
        // occurrences of each character: "aa".
    }
}
