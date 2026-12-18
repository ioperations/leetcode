// In the world of Dota2, there are two parties: the Radiant and the Dire.
//
// The Dota2 senate consists of senators coming from two parties. Now the Senate
// wants to decide on a change in the Dota2 game. The voting for this change is
// a round-based procedure. In each round, each senator can exercise one of the
// two rights:
//
// Ban one senator's right: A senator can make another senator lose all his
// rights in this and all the following rounds. Announce the victory: If this
// senator found the senators who still have rights to vote are all from the
// same party, he can announce the victory and decide on the change in the game.
//
// Given a string senate representing each senator's party belonging. The
// character 'R' and 'D' represent the Radiant party and the Dire party. Then if
// there are n senators, the size of the given string will be n.
//
// The round-based procedure starts from the first senator to the last senator
// in the given order. This procedure will last until the end of voting. All the
// senators who have lost their rights will be skipped during the procedure.
//

// Suppose every senator is smart enough and will play the best strategy for his
// own party. Predict which party will finally announce the victory and change
// the Dota2 game. The output should be "Radiant" or "Dire".
#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn predict_party_victory(senate: &str) -> String {
        use std::collections::VecDeque;

        let mut stack: Vec<char> = vec![];
        let mut queue: VecDeque<char> = senate.chars().collect();

        while let Some(top) = queue.pop_front() {
            match stack.last() {
                Some(&last) if last != top => {
                    queue.push_back(stack.pop().unwrap());
                }
                _ => stack.push(top),
            }
        }

        if stack.pop().unwrap() == 'R' {
            "Radiant".to_string()
        } else {
            "Dire".to_string()
        }
    }
}

#[cfg(test)]
mod test {
    use super::*;

    #[test]
    fn case1_test() {
        let senate = "RD";
        let output: String = "Radiant".into();
        let ret = Solution::predict_party_victory(senate);
        assert_eq!(ret, output);
        // Explanation:
        // The first senator comes from Radiant and he can just ban the next
        // senator's right in round 1. And the second senator can't
        // exercise any rights anymore since his right has been banned.
        // And in round 2, the first senator can just announce the victory since
        // he is the only guy in the senate who can vote.
    }

    #[test]
    fn case2_test() {
        let senate = "RDD";
        let output: String = "Dire".into();
        let ret = Solution::predict_party_victory(senate);
        assert_eq!(ret, output);
        // Explanation:
        // The first senator comes from Radiant and he can just ban the next
        // senator's right in round 1. And the second senator can't
        // exercise any rights anymore since his right has been banned.
        // And the third senator comes from Dire and he can ban the first
        // senator's right in round 1. And in round 2, the third senator
        // can just announce the victory since he is the only guy in the senate
        // who can vote.
    }
}
