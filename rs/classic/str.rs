#[allow(dead_code)]
fn greetings(s: &str) {
    println!("{s}");
}

#[allow(unused)]
fn reverse_str(str_slice: &str) -> String {
    let Some(first) = str_slice.chars().next() else {
        return String::new();
    };
    let tail = &str_slice[first.len_utf8()..];
    let mut reversed = reverse_str(tail);
    reversed.push(first);
    reversed
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn function_name_test() {
        let s: Box<str> = "hello, world".into();
        greetings(&s);
    }

    #[test]
    fn string_push_test() {
        let mut s = String::from("hello");
        s.push(',');
        s.push_str(" world");
        s += "!";

        println!("{s}");
    }

    #[test]
    fn string_move_test() {
        let s1 = String::from("hello,");
        {
            let s2 = String::from("world!");
            let s3 = format!("{s1}{s2}");
            assert_eq!(s3, "hello,world!");
        }
        println!("{s1}");
    }

    #[test]
    fn string_revese_test() {
        let s1 = String::from("hello,");
        let ret = reverse_str(s1.as_str());
        assert_eq!(ret, ",olleh");
    }
}
