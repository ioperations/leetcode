// Given a pattern and a string s, find if s follows the same pattern.
// Here follow means a full match
// such that there is a bijection between a letter in pattern and a non-empty
// word in s.

#[allow(unused)]
struct Solution;
impl Solution {
    #[allow(unused)]
    pub fn word_pattern(pattern: &str, s: &str) -> bool {
        use std::collections::{HashMap, HashSet, hash_map::Entry};

        let words: Vec<&str> = s.split_whitespace().collect();
        if pattern.chars().count() != words.len() {
            return false;
        }

        let mut mapping: HashMap<char, &str> = HashMap::new();
        let mut used: HashSet<&str> = HashSet::new();
        for (c, word) in pattern.chars().zip(words) {
            match mapping.entry(c) {
                Entry::Occupied(entry) => {
                    if *entry.get() != word {
                        return false;
                    }
                }
                Entry::Vacant(entry) => {
                    if !used.insert(word) {
                        return false;
                    }
                    entry.insert(word);
                }
            }
        }
        true
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let pattern = "abba";
        let s = "dog cat cat dog";
        let output = true;
        let ret = Solution::word_pattern(pattern, s);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let pattern = "abba";
        let s = "dog cat cat fish";
        let output = false;
        let ret = Solution::word_pattern(pattern, s);
        assert_eq!(ret, output);
    }

    #[test]
    fn case4_test() {
        let pattern = "aaaa";
        let s = "dog cat cat dog";
        let output = false;
        let ret = Solution::word_pattern(pattern, s);
        assert_eq!(ret, output);
    }
}
