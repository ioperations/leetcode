// Given an m x n matrix, return all elements of the matrix in spiral order.
#[allow(unused)]
struct Solution;

use std::collections::HashSet;

#[derive(Clone, Copy)]
enum Direction {
    Left,
    Right,
    Up,
    Down,
}

impl Solution {
    #[allow(unused)]
    pub fn spiral_order(matrix: &[Vec<i32>]) -> Vec<i32> {
        if matrix.is_empty() {
            return Vec::new();
        }
        let row = matrix.len() as i32;
        let column = matrix[0].len() as i32;
        let mut dir = Direction::Right;
        let mut current_position = (0, -1);
        let mut visited = HashSet::new();
        let mut ret = Vec::with_capacity((row * column) as usize);

        while ret.len() < (row * column) as usize {
            let (dx, dy) = match dir {
                Direction::Right => (0, 1),
                Direction::Down => (1, 0),
                Direction::Left => (0, -1),
                Direction::Up => (-1, 0),
            };
            let next = (current_position.0 + dx, current_position.1 + dy);
            let (x, y) = next;
            if x < 0
                || x >= row
                || y < 0
                || y >= column
                || visited.contains(&next)
            {
                dir = match dir {
                    Direction::Right => Direction::Down,
                    Direction::Down => Direction::Left,
                    Direction::Left => Direction::Up,
                    Direction::Up => Direction::Right,
                };
                continue;
            }
            current_position = next;
            ret.push(matrix[x as usize][y as usize]);
            visited.insert(next);
        }

        ret
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn case1_test() {
        let matrix = vec![vec![1, 2, 3], vec![4, 5, 6], vec![7, 8, 9]];
        let output = vec![1, 2, 3, 6, 9, 8, 7, 4, 5];
        let ret = Solution::spiral_order(&matrix);
        assert_eq!(ret, output);
    }

    #[test]
    fn case2_test() {
        let matrix =
            vec![vec![1, 2, 3, 4], vec![5, 6, 7, 8], vec![9, 10, 11, 12]];
        let output = vec![1, 2, 3, 4, 8, 12, 11, 10, 9, 5, 6, 7];
        let ret = Solution::spiral_order(&matrix);
        assert_eq!(ret, output);
    }
}
