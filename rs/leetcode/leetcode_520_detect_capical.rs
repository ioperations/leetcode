// We define the usage of capitals in a word to be right when one of the
// following cases holds: All letters in this word are capitals, like "USA".
// All letters in this word are not capitals, like "leetcode".
// Only the first letter in this word is capital, like "Google".
// Given a string word, return true if the usage of capitals in it is right.

#[allow(unused)]
struct Solution;
impl Solution {
    #[allow(unused)]
    pub fn detect_capital_use(word: &str) -> bool {
        let mut chars = word.chars();
        let Some(first) = chars.next() else {
            return true;
        };
        let rest = chars.as_str();
        if first.is_ascii_lowercase() {
            rest.chars().all(|c| c.is_ascii_lowercase())
        } else {
            rest.chars().all(|c| c.is_ascii_lowercase())
                || rest.chars().all(|c| c.is_ascii_uppercase())
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let word = "USA";
        let output = true;
        let ret = Solution::detect_capital_use(word);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let word = "FlaG";
        let output = false;
        let ret = Solution::detect_capital_use(word);
        assert_eq!(ret, output);
    }

    #[test]
    fn case3_test() {
        let word = "mL";
        let output = false;
        let ret = Solution::detect_capital_use(word);
        assert_eq!(ret, output);
    }
}
