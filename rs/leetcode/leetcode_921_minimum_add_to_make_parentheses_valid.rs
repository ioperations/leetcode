// A parentheses string is valid if and only if:
//
// It is the empty string,
// It can be written as AB (A concatenated with B), where A and B are valid
// strings, or It can be written as (A), where A is a valid string.
// You are given a parentheses string s. In one move, you can insert a
// parenthesis at any position of the string.
//
// For example, if s = "()))", you can insert an opening parenthesis to be
// "(()))" or a closing parenthesis to be "())))".
// Return the minimum number of moves required to make s valid.
//
#[allow(unused)]
struct Solution;
impl Solution {
    #[allow(unused)]
    pub fn min_add_to_make_valid(s: &str) -> i32 {
        let mut open = 0;
        let mut missing = 0;

        for c in s.bytes() {
            if c == b'(' {
                open += 1;
            } else if open > 0 {
                open -= 1;
            } else {
                missing += 1;
            }
        }

        missing + open
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let s = "())";
        let output = 1;
        let ret = Solution::min_add_to_make_valid(s);
        assert_eq!(output, ret);
    }

    #[test]
    fn case2_test() {
        let s = "(((";
        let output = 3;
        let ret = Solution::min_add_to_make_valid(s);
        assert_eq!(output, ret);
    }
}
