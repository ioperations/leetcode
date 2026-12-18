#[allow(unused)]
pub fn add_binary(a: &str, b: &str) -> String {
    use std::iter;
    let mut carry = 0;
    // 1111
    // 10101
    //  用0填充reverse之后的序列  11110000
    //  用0填充reverse之后的序列  10101000
    //
    let len = a.len().max(b.len());
    let mut result: Vec<char> = a
        .bytes()
        .rev()
        .chain(iter::repeat_n(b'0', len))
        .zip(b.bytes().rev().chain(iter::repeat_n(b'0', len)))
        .take(len)
        .map(|(ac, bc)| {
            let sum = (ac - b'0') + (bc - b'0') + carry;
            carry = sum / 2;
            char::from(b'0' + sum % 2)
        })
        .collect();

    if carry == 1 {
        result.push('1');
    }

    result.into_iter().rev().collect()
}

#[allow(unused)]
fn add_binary_2(a: &str, b: &str) -> String {
    use std::iter;

    let mut carry = 0;
    let len = a.len().max(b.len());
    let mut result: Vec<char> = a
        .bytes()
        .rev()
        .chain(iter::repeat_n(b'0', len))
        .zip(b.bytes().chain(iter::repeat_n(b'0', len)))
        .take(len)
        .map(|(ac, bc)| {
            let sum = (ac - b'0') + (bc - b'0') + carry;
            carry = sum / 2;
            char::from(b'0' + sum % 2)
        })
        .collect();

    if carry == 1 {
        result.push('1');
    }

    result.into_iter().rev().collect()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn add_binary_1_test() {
        assert_eq!(add_binary("1111", "10101"), "100100");
    }

    #[test]
    fn add_binary_2_test() {
        assert_eq!(add_binary("11", "1"), "100");
    }
}

#[cfg(test)]
mod tests_v2 {
    use super::*;

    #[test]
    fn add_binary_1_test() {
        assert_eq!(add_binary_2("1111", "10101"), "100100");
    }

    #[test]
    fn add_binary_2_test() {
        assert_eq!(add_binary_2("11", "1"), "100");
    }
}
