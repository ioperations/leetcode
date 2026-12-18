mod str {

    #[allow(dead_code)]
    pub fn edit_distance_fn(a: &str, b: &str) -> usize {
        let len_a = a.chars().count();
        let len_b = b.chars().count();
        if len_a < len_b {
            return edit_distance_fn(b, a);
        }
        // handle special case of 0 length
        if len_b == 0 {
            return len_a;
        }

        let len_b = len_b + 1;

        // initialize string b
        let mut cur: Vec<usize> = (0..len_b).collect();

        // calculate edit distance
        for (i, ca) in a.chars().enumerate() {
            // get first column for this row
            let mut pre = cur[0];
            cur[0] = i + 1;
            for (j, cb) in b.chars().enumerate() {
                let tmp = cur[j + 1];
                cur[j + 1] =
                    (tmp + 1).min(cur[j] + 1).min(pre + usize::from(ca != cb));
                pre = tmp;
            }
        }
        cur[len_b - 1]
    }
} // EditDistance

#[cfg(test)]
mod tests {
    use super::str::edit_distance_fn;

    #[test]
    fn edit_distance_test() {
        let a = "hello";
        let b = "hell";
        assert_eq!(edit_distance_fn(a, b), 1);
    }

    #[test]
    fn edit_distance2_test() {
        let a = "hello";
        let b = "world";
        assert_eq!(edit_distance_fn(a, b), 4);
    }
}
