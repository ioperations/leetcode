#[allow(unused)]
struct Solution {}

impl Solution {
    #[allow(unused)]
    pub fn find_words_containing(words: &[&str], x: char) -> Vec<i32> {
        words
            .iter()
            .enumerate()
            .filter_map(|(index, word)| {
                word.contains(x).then_some(index as i32)
            })
            .collect()
    }
}

#[cfg(test)]
mod test {
    use super::Solution;

    #[test]
    fn test_1() {
        let words = ["leet", "code"];
        let x = 'e';
        let output = [0, 1];
        let ret = Solution::find_words_containing(&words, x);
        assert_eq!(ret, output);
    }

    #[test]
    fn test_2() {
        let words = ["abc", "bcd", "aaaa", "cbc"];
        let x = 'a';
        let output = [0, 2];
        let ret = Solution::find_words_containing(&words, x);
        assert_eq!(ret, output);
    }

    #[test]
    fn test_3() {
        let words = ["abc", "bcd", "aaaa", "cbc"];
        let x = 'z';
        let output: Vec<i32> = vec![];
        let ret = Solution::find_words_containing(&words, x);
        assert_eq!(ret, output);
    }
}
