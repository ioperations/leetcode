// Given an array of characters chars, compress it using the following
// algorithm: Begin with an empty string s. For each group of consecutive
// repeating characters in chars: If the group's length is 1, append the
// character to s. Otherwise, append the character followed by the group's
// length. The compressed string s should not be returned separately, but
// instead, be stored in the input character array chars. Note that group
// lengths that are 10 or longer will be split into multiple characters in
// chars. After you are done modifying the input array, return the new length of
// the array.
//
// You must write an algorithm that uses only constant extra space.
#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn compress(chars: &mut [char]) -> i32 {
        let mut read = 0;
        let mut write = 0;

        while read < chars.len() {
            let current = chars[read];
            let run =
                chars[read..].iter().take_while(|&&c| c == current).count();
            read += run;

            // A group of `run` characters always compresses to at most `run`
            // characters, so `write` never catches up with `read` and unread
            // input is never clobbered.
            chars[write] = current;
            write += 1;

            if run > 1 {
                let digits = write;
                let mut remaining = run;
                while remaining > 0 {
                    chars[write] = char::from(b'0' + (remaining % 10) as u8);
                    write += 1;
                    remaining /= 10;
                }
                chars[digits..write].reverse();
            }
        }

        write as i32
    }
}

#[cfg(test)]
mod test {
    use super::*;

    fn chars_of(text: &str) -> Vec<char> {
        text.chars().collect()
    }

    fn expect_prefix(expected: &[char], compressed: &[char]) {
        assert_eq!(expected, &compressed[..expected.len()]);
    }

    #[test]
    fn case1_test() {
        let mut chars = chars_of("aabbccc");
        // Explanation: The groups are "aa", "bb", and "ccc". This compresses to
        // "a2b2c3".
        let output = 6; // and the first 6 characters of the input array should
        // be: ["a","2","b","2","c","3"]
        let expected = chars_of("a2b2c3");

        let ret = Solution::compress(&mut chars);
        assert_eq!(ret, output);
        expect_prefix(&expected, &chars);
    }

    #[test]
    fn case2_test() {
        let mut chars = chars_of("a");
        // Explanation:
        // Return 1, and the first character of the input array should be: ["a"]
        // Explanation: The only group is "a", which remains uncompressed since
        // it's a single character.
        let output = 1;
        let expected = chars_of("a");

        let ret = Solution::compress(&mut chars);
        assert_eq!(ret, output);
        expect_prefix(&expected, &chars);
    }

    #[test]
    fn case3_test() {
        let mut chars = chars_of("a");
        // Explanation: The groups are "a" and "bbbbbbbbbbbb". This compresses
        // to "ab12", so the first 4 characters of the input array should be:
        // ["a","b","1","2"].
        chars.extend(chars_of("bbbbbbbbbbbb"));
        let expected = chars_of("ab12");
        let output = 4;

        let ret = Solution::compress(&mut chars);
        assert_eq!(ret, output);
        expect_prefix(&expected, &chars);
    }

    #[test]
    fn case4_test() {
        let mut chars = vec!['a'; 100];
        let expected = chars_of("a100");
        // Explanation:
        // The only group is the 100 'a's, so the first 4 characters of the
        // input array become ["a","1","0","0"].
        let output = 4;

        let ret = Solution::compress(&mut chars);
        assert_eq!(ret, output);
        expect_prefix(&expected, &chars);
    }

    #[test]
    fn case5_test() {
        let mut chars = vec!['a'; 1000];
        let expected = chars_of("a1000");
        // Explanation:
        // The only group is the 1000 'a's, so the first 5 characters of the
        // input array become ["a","1","0","0","0"].
        let output = 5;

        let ret = Solution::compress(&mut chars);
        assert_eq!(ret, output);
        expect_prefix(&expected, &chars);
    }
}
