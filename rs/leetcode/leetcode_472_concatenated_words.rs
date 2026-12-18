// Given an array of strings words (without duplicates), return all the
// concatenated words in the given list of words. A concatenated word is defined
// as a string that is comprised entirely of at least two shorter words in the
// given array.

use std::collections::HashSet;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn find_all_concatenated_words_in_a_dict(
        words: &[String],
    ) -> Vec<String> {
        let store: HashSet<String> = words.iter().cloned().collect();

        words
            .iter()
            .filter(|w| Self::foo(0, 0, w, &store))
            .cloned()
            .collect()
    }

    fn foo(i: usize, cnt: usize, s: &str, store: &HashSet<String>) -> bool {
        if i == s.len() {
            return cnt > 1;
        }

        (i..s.len()).any(|j| {
            store.contains(&s[i..=j]) && Self::foo(j + 1, cnt + 1, s, store)
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn to_strings(words: &[&str]) -> Vec<String> {
        words.iter().map(|word| word.to_string()).collect()
    }

    fn to_set(words: &[&str]) -> HashSet<String> {
        words.iter().map(|word| word.to_string()).collect()
    }

    #[test]
    fn case1_test() {
        let words = to_strings(&[
            "cat",
            "cats",
            "catsdogcats",
            "dog",
            "dogcatsdog",
            "hippopotamuses",
            "rat",
            "ratcatdogcat",
        ]);
        let output = to_set(&["catsdogcats", "dogcatsdog", "ratcatdogcat"]);
        // Explanation: "catsdogcats" can be concatenated by "cats", "dog" and
        // "cats"; "dogcatsdog" can be concatenated by "dog", "cats" and
        // "dog"; "ratcatdogcat" can be concatenated by "rat", "cat",
        // "dog" and "cat".
        let ret: HashSet<_> =
            Solution::find_all_concatenated_words_in_a_dict(&words)
                .into_iter()
                .collect();
        assert_eq!(output, ret);
    }

    #[test]
    fn case2_test() {
        let words = to_strings(&["cat", "dog", "catdog"]);
        let output = to_set(&["catdog"]);
        // Explanation: "catsdogcats" can be concatenated by "cats", "dog" and
        // "cats"; "dogcatsdog" can be concatenated by "dog", "cats" and
        // "dog"; "ratcatdogcat" can be concatenated by "rat", "cat",
        // "dog" and "cat".
        let ret: HashSet<_> =
            Solution::find_all_concatenated_words_in_a_dict(&words)
                .into_iter()
                .collect();
        assert_eq!(output, ret);
    }
}
