// Given an array nums of distinct integers, return all the possible
// permutations. You can return the answer in any order.

#[allow(unused)]
struct Solution;
type Ret = Vec<Vec<i32>>;

impl Solution {
    #[allow(unused)]
    pub fn permute(nums: &[i32]) -> Ret {
        fn backtrack(nums: &[i32], sub: &[i32], res: &mut Ret) {
            if nums.is_empty() {
                res.push(sub.to_vec());
                return;
            }
            for (i, &v) in nums.iter().enumerate() {
                let mut nums_c = nums.to_vec();
                nums_c.remove(i);
                let mut sub_c = sub.to_vec();
                sub_c.push(v);
                backtrack(&nums_c, &sub_c, res);
            }
        }
        let mut res: Ret = Vec::new();
        backtrack(nums, &[], &mut res);
        res
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let nums = [1, 2, 3];
        let output = vec![
            vec![1, 2, 3],
            vec![1, 3, 2],
            vec![2, 1, 3],
            vec![2, 3, 1],
            vec![3, 1, 2],
            vec![3, 2, 1],
        ];
        let ret = Solution::permute(&nums);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let nums = [0, 1];
        let output = vec![vec![0, 1], vec![1, 0]];
        let ret = Solution::permute(&nums);
        assert_eq!(ret, output);
    }

    #[test]
    fn case3_test() {
        let nums = [1];
        let output = vec![vec![1]];
        let ret = Solution::permute(&nums);
        assert_eq!(ret, output);
    }
}
