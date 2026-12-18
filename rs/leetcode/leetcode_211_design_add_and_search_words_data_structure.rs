// Design a data structure that supports adding new words and finding if a
// string matches any previously added string.↳
//
// Implement the WordDictionary class:
// WordDictionary() Initializes the object.
// void addWord(word) Adds word to the data structure, it can be matched later.
// bool search(word) Returns true if there is any string in the data structure
// that matches word or false otherwise. word may contain dots '.' where dots
// can be matched with any letter.

#[allow(unused)]
#[derive(Clone)]
struct TrieNode {
    c_byte: u8,
    is_end: bool,
    next: [Option<Box<TrieNode>>; 26],
}

impl TrieNode {
    #[allow(unused)]
    fn new(c_byte: u8) -> Self {
        Self {
            c_byte,
            is_end: false,
            next: Default::default(),
        }
    }
}

#[allow(unused)]
struct WordDictionary {
    // 1 <= word.length <= 25
    // word in addWord consists of lowercase English letters.
    // word in search consist of '.' or lowercase English letters.
    // There will be at most 3 dots in word for search queries.
    // At most 104 calls will be made to addWord and search.
    root: Box<TrieNode>,
}

/// `&self` means the method takes an immutable reference.
/// If you need a mutable reference, change it to `&mut self` instead.
impl WordDictionary {
    #[allow(unused)]
    fn new() -> Self {
        WordDictionary {
            root: Box::new(TrieNode::new(b'\0')),
        }
    }

    #[allow(unused)]
    fn add_word(&mut self, word: &str) {
        let mut node = &mut self.root;
        for ch in word.bytes() {
            node = node.next[(ch - b'a') as usize]
                .get_or_insert_with(|| Box::new(TrieNode::new(ch)));
        }
        node.is_end = true;
    }

    #[allow(unused)]
    fn search(&self, word: &str) -> bool {
        Self::dfs(word.as_bytes(), &self.root)
    }

    #[allow(unused)]
    fn dfs(word: &[u8], node: &TrieNode) -> bool {
        const ANY: u8 = b'.';
        let Some((&ch, rest)) = word.split_first() else {
            return node.is_end;
        };
        match ch {
            ANY => node
                .next
                .iter()
                .flatten()
                .any(|child| Self::dfs(rest, child)),
            _ => node.next[(ch - b'a') as usize]
                .as_deref()
                .is_some_and(|child| Self::dfs(rest, child)),
        }
    }
}

#[cfg(test)]
mod test {
    use super::*;

    #[test]
    fn case1_test() {
        let mut word_dictionary = WordDictionary::new();

        word_dictionary.add_word("bad");
        word_dictionary.add_word("dad");
        word_dictionary.add_word("mad");
        assert!(!word_dictionary.search("pad")); // return False
        assert!(word_dictionary.search("bad")); // return True
        assert!(word_dictionary.search(".ad")); // return True
        assert!(word_dictionary.search("b..")); // return True
    }
}
