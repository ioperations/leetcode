// You are given a string s of even length. Split this string into two halves of
// equal lengths, and let a be the first half and b be the second half.
// Two strings are alike if they have the same number of vowels ('a', 'e', 'i',
// 'o', 'u', 'A', 'E', 'I', 'O', 'U'). Notice that s contains uppercase and
// lowercase letters. Return true if a and b are alike. Otherwise, return false.

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn halves_are_alike(s: &str) -> bool {
        fn same(first: &[u8], second: &[u8]) -> bool {
            fn count_vowels(s: &[u8]) -> usize {
                s.iter().filter(|b| b"AEIOUaeiou".contains(*b)).count()
            }

            count_vowels(first) == count_vowels(second)
        }

        if !s.len().is_multiple_of(2) {
            return false;
        }
        let (first, second) = s.as_bytes().split_at(s.len() / 2);
        same(first, second)
    }

    #[allow(unused)]
    pub fn halves_are_alike_v2(s: &str) -> bool {
        let chars: Vec<char> = s.chars().collect();
        let vowels = "AEIOUaeiou";
        let (first, second) = chars.split_at(chars.len() / 2);
        let count = |part: &[char]| {
            part.iter().filter(|&&c| vowels.contains(c)).count()
        };
        count(first) == count(second)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let s = "book";
        let ret = Solution::halves_are_alike(s);
        //  a = "bo" and b = "ok". a has 1 vowel and b has 1 vowel. Therefore,
        // they are alike.
        assert!(ret);
    }

    #[test]
    fn case2_test() {
        let s = "textbook";
        let ret = Solution::halves_are_alike(s);
        // a = "text" and b = "book". a has 1 vowel whereas b has 2. Therefore,
        // they are not alike. Notice that the vowel o is counted twice.
        assert!(!ret);
    }

    #[test]
    fn case3_test() {
        let s = "book";
        let ret = Solution::halves_are_alike_v2(s);
        //  a = "bo" and b = "ok". a has 1 vowel and b has 1 vowel. Therefore,
        // they are alike.
        assert!(ret);
    }

    #[test]
    fn case4_test() {
        let s = "textbook";
        let ret = Solution::halves_are_alike_v2(s);
        // a = "text" and b = "book". a has 1 vowel whereas b has 2. Therefore,
        // they are not alike. Notice that the vowel o is counted twice.
        assert!(!ret);
    }
}
