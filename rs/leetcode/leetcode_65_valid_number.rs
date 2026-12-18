// A valid number can be split up into these components (in order):
//
// A decimal number or an integer.
// (Optional) An 'e' or 'E', followed by an integer.
//
// A decimal number can be split up into these components (in order):
//
// (Optional) A sign character (either '+' or '-').
// One of the following formats:
// One or more digits, followed by a dot '.'.
// One or more digits, followed by a dot '.', followed by one or more digits.
// A dot '.', followed by one or more digits.
//
// An integer can be split up into these components (in order):
//
// (Optional) A sign character (either '+' or '-').
// One or more digits.
//
// For example, all the following are valid numbers: ["2", "0089", "-0.1",
// "+3.14", "4.", "-.9", "2e10", "-90E3", "3e+7", "+6e-1", "53.5e93",
// "-123.456e789"], while the following are not valid numbers: ["abc", "1a",
// "1e", "e3", "99e2.5", "--6", "-+3", "95a54e53"].
//
// Given a string s, return true if s is a valid number.

#[allow(unused)]
struct Parser;

impl Parser {
    #[allow(unused)]
    fn parse_number(s: &[char]) -> Option<&[char]> {
        if let Some(v) = Self::parse_digitail(s) {
            return match Self::consume_scitinic(v) {
                Some(v) => Self::parse_integer(v),
                None => Some(v),
            };
        }
        Self::parse_integer(s)
            .and_then(Self::consume_scitinic)
            .and_then(Self::parse_integer)
    }

    #[allow(unused)]
    fn consume_scitinic(s: &[char]) -> Option<&[char]> {
        let (&first, rest) = s.split_first()?;
        matches!(first, 'e' | 'E').then_some(rest)
    }

    #[allow(unused)]
    fn consume_dot(s: &[char]) -> Option<&[char]> {
        let (&first, rest) = s.split_first()?;
        (first == '.').then_some(rest)
    }

    #[allow(unused)]
    fn consume_plus_or_minus(s: &[char]) -> Option<&[char]> {
        let (&first, rest) = s.split_first()?;
        matches!(first, '+' | '-').then_some(rest)
    }

    #[allow(unused)]
    fn consume_all_digits(s: &[char]) -> Option<&[char]> {
        let count = s.iter().take_while(|c| c.is_ascii_digit()).count();
        (count > 0).then(|| &s[count..])
    }

    #[allow(unused)]
    fn parse_digitail(s: &[char]) -> Option<&[char]> {
        let s = Self::consume_plus_or_minus(s).unwrap_or(s);
        if let Some(s) = Self::consume_dot(s) {
            return Self::consume_all_digits(s);
        }
        let left = Self::consume_all_digits(s)?;
        let Some(after_dot) = Self::consume_dot(left) else {
            return Some(left);
        };
        Self::consume_all_digits(after_dot).or(Some(after_dot))
    }

    #[allow(unused)]
    fn parse_integer(s: &[char]) -> Option<&[char]> {
        let s = Self::consume_plus_or_minus(s).unwrap_or(s);
        Self::consume_all_digits(s)
    }
}

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn is_number(s: &str) -> bool {
        // 1 <= s.length <= 20
        // s consists of only English letters (both uppercase and lowercase),
        // digits (0-9), plus '+', minus '-', or dot '.'.
        let chars: Vec<char> = s.chars().collect();
        Parser::parse_number(&chars).is_some_and(<[char]>::is_empty)
    }
}

#[cfg(test)]
mod parser_test {
    use super::*;

    #[test]
    fn consume_plus_or_minus_or_return_test() {
        let s: Vec<char> = "0".chars().collect();
        let ret = Parser::consume_plus_or_minus(&s);
        assert_eq!(ret, None);

        let s: Vec<char> = "+".chars().collect();
        let ret = Parser::consume_plus_or_minus(&s);
        let expected: &[char] = &[];
        assert_eq!(ret, Some(expected));
    }

    #[test]
    fn consume_all_digits_test() {
        let s: Vec<char> = "0".chars().collect();
        let ret = Parser::consume_all_digits(&s);
        let expected: &[char] = &[];
        assert_eq!(ret, Some(expected));

        let s: Vec<char> = "+".chars().collect();
        let ret = Parser::consume_all_digits(&s);
        assert_eq!(ret, None, "ok");
    }
}

#[cfg(test)]
mod test {
    use super::*;

    #[test]
    fn case1_test() {
        let s = "0";
        let ret = Solution::is_number(s);
        assert!(ret);
    }

    #[test]
    fn case2_test() {
        let s = "e";
        let ret = Solution::is_number(s);
        assert!(!ret);
    }

    #[test]
    fn case3_test() {
        let s = ".";
        let ret = Solution::is_number(s);
        assert!(!ret);
    }

    #[test]
    fn case4_test() {
        let s = [
            "2",
            "0089",
            "-0.1",
            "+3.14",
            "4.",
            "-.9",
            "2e10",
            "-90E3",
            "3e+7",
            "+6e-1",
            "53.5e93",
            "-123.456e789",
        ];
        for i in s {
            let ret = Solution::is_number(i);
            assert!(ret, "{}", i);
        }
    }

    #[test]
    fn case5_test() {
        let s = ["abc", "1a", "1e", "e3", "99e2.5", "--6", "-+3", "95a54e53"];
        for i in s {
            let ret = Solution::is_number(i);
            assert!(!ret, "{}", i);
        }
    }
}
