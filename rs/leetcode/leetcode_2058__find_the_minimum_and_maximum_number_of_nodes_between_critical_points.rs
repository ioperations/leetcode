// A critical point in a linked list is defined as either a local maxima or a
// local minima.
//
// A node is a local maxima if the current node has a value strictly greater
// than the previous node and the next node.
//
// A node is a local minima if the current node has a value strictly smaller
// than the previous node and the next node.
//
// Note that a node can only be a local maxima/minima if there exists both a
// previous node and a next node.
//
// Given a linked list head, return an array of length 2 containing
// [minDistance, maxDistance] where minDistance is the minimum distance between
// any two distinct critical points and maxDistance is the maximum distance
// between any two distinct critical points. If there are fewer than two
// critical points, return [-1, -1].
//
//
//
// The number of nodes in the list is in the range [2, 105].
// 1 <= Node.val <= 105

use super::leetcode_linklist::ListNode as LN;
use itertools::Itertools;

type ListNode = LN<i32>;

#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    pub fn nodes_between_critical_points(head: Option<&ListNode>) -> Vec<i32> {
        // Stream the node values without allocating an intermediate vector,
        // then slide a window of three over them to spot strict extrema.
        let mut cursor = head;
        let values = std::iter::from_fn(move || {
            let node = cursor.take()?;
            let val = node.val;
            cursor = node.next.as_deref();
            Some(val)
        });

        let mut first = None;
        let mut prev_critical = None;
        let mut min_dist = i32::MAX;

        for (i, [prev, curr, next]) in values.array_windows::<3>().enumerate() {
            if !((prev < curr && curr > next) || (prev > curr && curr < next)) {
                continue;
            }
            let index = i as i32;
            first.get_or_insert(index);
            if let Some(prev_index) = prev_critical.replace(index) {
                min_dist = min_dist.min(index - prev_index);
            }
        }

        match (first, prev_critical) {
            (Some(first), Some(last)) if first != last => {
                vec![min_dist, last - first]
            }
            _ => vec![-1, -1],
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::leetcode::leetcode_linklist::build_list_from_vec;

    fn solve(values: &[i32]) -> Vec<i32> {
        let list = build_list_from_vec(values);
        Solution::nodes_between_critical_points(list.as_deref())
    }

    /// Deterministic pseudo-random values in `1..=100_000` (the problem's
    /// constraint on `Node.val`), produced by a xorshift64 generator so the
    /// stress case stays reproducible without a 15k-element literal.
    fn random_values(len: usize, seed: u64) -> Vec<i32> {
        let mut state = seed.max(1);
        (0..len)
            .map(|_| {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                (state % 100_000 + 1) as i32
            })
            .collect()
    }

    /// Straightforward reference used to cross-check the single-pass
    /// solution: enumerate every critical point, then read off the first,
    /// the last and the smallest gap between adjacent ones.
    fn reference(values: &[i32]) -> Vec<i32> {
        let critical: Vec<usize> = (1..values.len().saturating_sub(1))
            .filter(|&i| {
                let (prev, curr, next) =
                    (values[i - 1], values[i], values[i + 1]);
                (prev < curr && curr > next) || (prev > curr && curr < next)
            })
            .collect();
        let (Some(&first), Some(&last)) = (critical.first(), critical.last())
        else {
            return vec![-1, -1];
        };
        if first == last {
            return vec![-1, -1];
        }
        let min_dist = critical
            .windows(2)
            .map(|w| (w[1] - w[0]) as i32)
            .min()
            .unwrap_or(-1);
        vec![min_dist, (last - first) as i32]
    }

    #[test]
    fn case1_test() {
        // There are no critical points in [3,1].
        assert_eq!(vec![-1, -1], solve(&[3, 1]));
    }

    #[test]
    fn case2_test() {
        // Critical points: node 3 (minima, 3 > 1 < 2), node 5 (maxima,
        // 2 < 5 > 1) and node 6 (minima, 5 > 1 < 2). The minimum distance
        // is between nodes 5 and 6 (6 - 5 = 1), the maximum between
        // nodes 3 and 6 (6 - 3 = 3).
        assert_eq!(vec![1, 3], solve(&[5, 3, 1, 2, 5, 1, 2]));
    }

    #[test]
    fn case3_test() {
        // Only nodes 2 and 5 are local maxima; the last node (7) has no
        // next node, so it never counts. Both distances are 5 - 2 = 3.
        assert_eq!(vec![3, 3], solve(&[1, 3, 2, 2, 3, 2, 2, 2, 7]));
    }

    #[test]
    fn case4_test() {
        // Stress case at the original fixture's scale (15,711 nodes): the
        // one-pass solution must agree with the reference implementation
        // on a long pseudo-random list containing many critical points.
        let head = random_values(15_711, 2058);
        let expected = reference(&head);
        assert_ne!(
            expected,
            vec![-1, -1],
            "stress data must contain at least two critical points"
        );
        assert_eq!(expected, solve(&head));
    }
}
