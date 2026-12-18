// Given an array of integers arr, return true if the number of occurrences of
// each value in the array is unique, or false otherwise.

use std::collections::{HashMap, HashSet};

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn unique_occurrences(arr: Vec<i32>) -> bool {
        let mut counts: HashMap<i32, usize> = HashMap::new();
        for value in arr {
            *counts.entry(value).or_insert(0) += 1;
        }
        let mut seen = HashSet::new();
        counts.values().all(|&count| seen.insert(count))
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let array = vec![1, 2, 2, 1, 1, 3];
        let output = true;
        let ret = Solution::unique_occurrences(array);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let array = vec![1, 2];
        let output = false;
        let ret = Solution::unique_occurrences(array);
        assert_eq!(ret, output);
    }

    #[test]
    fn case3_test() {
        let array = vec![-3, 0, 1, -3, 1, 1, 1, -3, 10, 0];
        let output = true;
        let ret = Solution::unique_occurrences(array);
        assert_eq!(ret, output);
    }
}
