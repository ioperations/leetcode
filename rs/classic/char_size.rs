#[cfg(test)]
mod tests {
    use std::mem::size_of_val;

    #[test]
    fn char_size_test() {
        let z = 'c';
        assert_eq!(size_of_val(&z), 4);
    }

    #[test]
    fn list_usage_v2() {
        let guo = '国';
        assert_eq!(size_of_val(&guo), 4);
    }
}
