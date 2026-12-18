#[allow(dead_code)]
pub fn find_median_sorted_arrays(
    nums1: &mut Vec<i32>,
    nums2: &[i32],
) -> Vec<i32> {
    nums1.extend_from_slice(nums2);
    nums1.clone()
}

#[allow(dead_code)]
pub fn find_median_sorted_arrays2(nums1: &[i32], nums2: &[i32]) -> f64 {
    let mut merged = Vec::with_capacity(nums1.len() + nums2.len());
    let mut i = 0;
    let mut j = 0;
    while i < nums1.len() && j < nums2.len() {
        if nums1[i] < nums2[j] {
            merged.push(nums1[i]);
            i += 1;
        } else {
            merged.push(nums2[j]);
            j += 1;
        }
    }
    merged.extend_from_slice(&nums1[i..]);
    merged.extend_from_slice(&nums2[j..]);

    let size = merged.len();
    if size.is_multiple_of(2) {
        let index1 = (size - 1) / 2;
        let index2 = size / 2;
        (merged[index1] + merged[index2]) as f64 / 2.0
    } else {
        merged[size / 2] as f64
    }
}

#[cfg(test)]
pub mod tests {
    use super::*;

    #[test]
    pub fn find_median_sorted_arrays_test() {
        let mut nums1 = vec![1, 2, 3];
        let nums2 = vec![4, 5, 6];

        let ret = find_median_sorted_arrays(&mut nums1, &nums2);
        let expected = vec![1, 2, 3, 4, 5, 6];
        assert_eq!(ret, expected);
    }

    #[test]
    pub fn find_median_sorted_arrays2_test() {
        let nums1 = vec![1, 2];
        let nums2 = vec![3, 4];

        let ret = find_median_sorted_arrays2(&nums1, &nums2);
        assert!((ret - 2.5).abs() < 0.000_001);
    }

    #[test]
    pub fn find_median_sorted_arrays2_test2() {
        let nums1 = vec![1, 3];
        let nums2 = vec![2];

        let ret = find_median_sorted_arrays2(&nums1, &nums2);
        assert!((ret - 2.0).abs() < 0.000_001);
    }
}
