// Given n pairs of parentheses, write a function to generate all combinations
// of well-formed parentheses.

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn generate_parenthesis(n: i32) -> Vec<String> {
        fn back_track(s: &mut String, open: i32, close: i32) -> Vec<String> {
            let mut res = Vec::new();
            if open == 0 && close == 0 {
                return vec![s.clone()];
            }
            if open > 0 {
                s.push('(');
                res.extend(back_track(s, open - 1, close + 1));
                s.pop();
            }
            if close > 0 {
                s.push(')');
                res.extend(back_track(s, open, close - 1));
                s.pop();
            }
            res
        }
        back_track(&mut String::new(), n, 0)
    }
}

#[cfg(test)]
mod tests {
    use std::collections::HashSet;

    use super::*;

    #[test]
    fn case1_test() {
        let ret: HashSet<String> =
            Solution::generate_parenthesis(3).into_iter().collect();
        let expect: HashSet<String> =
            ["((()))", "(()())", "(())()", "()(())", "()()()"]
                .into_iter()
                .map(String::from)
                .collect();

        assert_eq!(ret, expect);
    }

    #[test]
    fn case2_test() {
        let ret: HashSet<String> =
            Solution::generate_parenthesis(1).into_iter().collect();
        let expect: HashSet<String> =
            ["()"].into_iter().map(String::from).collect();

        assert_eq!(ret, expect);
    }
}
