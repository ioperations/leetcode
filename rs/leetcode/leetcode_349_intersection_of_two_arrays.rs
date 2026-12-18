use std::collections::HashSet;

#[allow(unused)]
struct Solution {}

impl Solution {
    #[allow(unused)]
    pub fn intersection(nums1: &[i32], nums2: &[i32]) -> Vec<i32> {
        let mut ret_set: HashSet<i32> = HashSet::new();
        for &i in nums1 {
            if nums2.contains(&i) {
                ret_set.insert(i);
            }
        }
        ret_set.into_iter().collect()
    }

    #[allow(unused)]
    pub fn intersection_v2(nums1: &[i32], nums2: &[i32]) -> Vec<i32> {
        nums1
            .iter()
            .copied()
            .filter(|i| nums2.contains(i))
            .collect::<HashSet<_>>()
            .into_iter()
            .collect()
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn cast1_test() {
        let nums1 = [1, 2, 2, 1];
        let nums2 = [2, 2];

        let ret = Solution::intersection(&nums1, &nums2);
        assert_eq!(ret, vec![2]);
    }

    #[test]
    fn cast2_test() {
        let nums1 = [4, 9, 5];
        let nums2 = [9, 4, 9, 8, 4];

        let ret = Solution::intersection(&nums1, &nums2);
        assert!((ret == vec![9, 4]) || (ret == vec![4, 9]), "ret is {ret:?}");
    }

    #[test]
    fn cast1_v2_test() {
        let nums1 = [1, 2, 2, 1];
        let nums2 = [2, 2];

        let ret = Solution::intersection_v2(&nums1, &nums2);
        assert_eq!(ret, vec![2]);
    }

    #[test]
    fn cast2_v2_test() {
        let nums1 = [4, 9, 5];
        let nums2 = [9, 4, 9, 8, 4];

        let ret = Solution::intersection_v2(&nums1, &nums2);
        assert!((ret == vec![9, 4]) || (ret == vec![4, 9]), "ret is {ret:?}");
    }
}
