#[allow(unused)]
struct Solution;

impl Solution {
    #[allow(unused)]
    fn can_finish(num_courses: i32, prerequisites: &[Vec<i32>]) -> bool {
        use std::collections::VecDeque;
        let num_courses = num_courses as usize;

        // 记录顶点入度
        let mut indegree = vec![0; num_courses];
        // 邻接表
        let mut adjacency_list: Vec<Vec<i32>> = vec![vec![]; num_courses];

        for item in prerequisites {
            let cur_course = item[0];
            let pre_course = item[1];
            // 计算入度
            indegree[pre_course as usize] += 1;
            // 构造邻接表
            adjacency_list[cur_course as usize].push(pre_course);
        }

        // 将所有入度为0的顶点入队列
        let mut queue: VecDeque<usize> = indegree
            .iter()
            .enumerate()
            .filter_map(|(i, &degree)| (degree == 0).then_some(i))
            .collect();

        // 记录访问过的顶点数
        let mut count = 0;
        // 拓扑排序遍历顶点
        while let Some(point) = queue.pop_front() {
            count += 1;

            // 从邻接表里面访问，把从该顶点出发所能到达人顶点的入度减一
            for &neighbor in &adjacency_list[point] {
                let pre_course = neighbor as usize;
                indegree[pre_course] -= 1;
                // 入度为0则加入队列
                if indegree[pre_course] == 0 {
                    queue.push_back(pre_course);
                }
            }
        }
        // 如果遍历完还有顶点没有访问到，说明该有向图有环
        count == num_courses
    }
}

#[cfg(test)]
mod test {
    use super::*;

    #[test]
    fn case1_test() {
        let v = [vec![1, 0], vec![0, 1]];
        let ret = Solution::can_finish(2, &v);
        assert!(!ret);
    }

    #[test]
    fn case2_test() {
        let v = [vec![1, 0]];
        let ret = Solution::can_finish(2, &v);
        assert!(ret);
    }
}
