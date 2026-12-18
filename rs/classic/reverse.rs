#[allow(unused)]
fn reverse(x: &str) -> String {
    x.chars().rev().collect()
}

#[test]
fn reverse_test() {
    assert_eq!(reverse("hello"), "olleh");
}
