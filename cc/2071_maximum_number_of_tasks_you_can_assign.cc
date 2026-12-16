// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
    You have n tasks and m workers. Each task has a strength requirement stored
    in a 0-indexed integer array tasks, with the ith task requiring tasks[i]
    strength to complete. The strength of each worker is stored in a 0-indexed
    integer array workers, with the jth worker having workers[j] strength. Each
    worker can only be assigned to a single task and must have a strength
   greater than or equal to the task's strength requirement (i.e., workers[j] >=
   tasks[i]).

    Additionally, you have pills magical pills that will increase a worker's
    strength by strength. You can decide which workers receive the magical
   pills, however, you may only give each worker at most one magical pill.

    Given the 0-indexed integer arrays tasks and workers and the integers pills
   and strength, return the maximum number of tasks that can be completed.

*/

#include <algorithm>
#include <queue>
#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {
class Solution {
   public:
    struct AssignState {
        std::vector<int>* m_tasks = nullptr;
        std::vector<int>* m_workers = nullptr;
        std::priority_queue<int> m_workers_q;  // Workers than have a task
                                               // assigned to them, but can only
                                               // complete with a pill. Needs to
                                               // be in descending order
        int m_pills;
        int m_strength;
        int m_t = 0;   // Current task we are assessing
        int m_w = 0;   // Current worker we are checking
        int m_wp = 0;  // Weakest worker than can complete task with a pill
        int m_completed_tasks = 0;  // Final output
        bool m_b_search_down =
            true;  // When false, we've  hit the point that all workers can
                   // complete remaining tasks with a pill?
    };

    int MaxTaskAssign(vector<int>& tasks, vector<int>& workers, int pills,
                      int strength) {
        /*
            n == tasks.length
            m == workers.length
            1 <= n, m <= 5 * 104
            0 <= pills <= m
            0 <= tasks[i], workers[j], strength <= 109
        */
        // Sort in descending order, could sort in ascending. Would just need to
        // change loop iteration direction
        sort(tasks.begin(), tasks.end(),
             [](int lhs, int rhs) { return lhs > rhs; });
        sort(workers.begin(), workers.end(),
             [](int lhs, int rhs) { return lhs > rhs; });

        AssignState st{&tasks, &workers, {}, pills, strength};

        while (st.m_t < static_cast<int>(tasks.size())) {
            ProcessTask(st);

            st.m_t++;  // Processed one task
            st.m_wp =
                max(st.m_wp,
                    st.m_w);  // If ever WP becomes greater than w, clamp it to
                              // w
        }

        return st.m_completed_tasks +
               min(static_cast<int>(st.m_workers_q.size()),
                   pills);  // Return number of completed tasks + number of
                            // workers in queue (i.e. number of workers than can
                            // complete a task with a pill.)
    }

   private:
    static void ProcessTask(AssignState& st) {
        while (st.m_w < static_cast<int>(st.m_workers->size()) &&
               (*st.m_workers)[st.m_w] == -1) {
            st.m_w++;
        }  // Find next worker that has not already been processed

        if (st.m_w >=
            static_cast<int>(
                st.m_workers
                    ->size()))  // If we've run out of workers, look to see if
                                // any in the queue can solve the task.
        {
            TryQueueFallback(st);
        } else if ((*st.m_workers)[st.m_w] >=
                   (*st.m_tasks)[st.m_t])  // If the current worker can solve
                                           // the
                                           // task without a pill, use her.
        {
            (*st.m_workers)[st.m_w] = -1;
            st.m_w++;
            st.m_completed_tasks++;
        } else {
            TryPillAssignment(st);
        }
    }

    static void TryQueueFallback(AssignState& st) {
        if (!st.m_workers_q.empty() &&
            st.m_workers_q.top() > (*st.m_tasks)[st.m_t]) {
            st.m_workers_q.pop();
            st.m_completed_tasks++;
        }
    }

    static void TryPillAssignment(AssignState& st) {
        if (st.m_b_search_down) {  // Find the lowest strength worker that can
                                   // solve the task with a pill
            SearchWeakestWorker(st);
        }

        // Iterate up till we find a worker that has not been processed
        // and can complete the task. Should be the next valid worker.
        ClampToValidWorker(st);

        // If we have equal or more workers assigned to the queue than
        // pills, see if we can pull one out to finish this task
        if (static_cast<int>(st.m_workers_q.size()) >= st.m_pills &&
            !st.m_workers_q.empty() &&
            st.m_workers_q.top() >= (*st.m_tasks)[st.m_t]) {
            st.m_completed_tasks++;
            st.m_workers_q.pop();
        }
        // Can wp worker finish the task?
        else if ((*st.m_workers)[st.m_wp] + st.m_strength >=
                 (*st.m_tasks)[st.m_t]) {
            st.m_workers_q.push((*st.m_workers)[st.m_wp]);
            (*st.m_workers)[st.m_wp] = -1;
            st.m_wp += st.m_b_search_down ? -1 : 1;
        }
        // Even if we haven't filled queue, check to see if a worker can
        // finish a task without a pill (task would be wasted otherwise)
        else if (!st.m_workers_q.empty() &&
                 st.m_workers_q.top() >= (*st.m_tasks)[st.m_t]) {
            st.m_completed_tasks++;
            st.m_workers_q.pop();
        }
    }

    static void SearchWeakestWorker(AssignState& st) {
        // Find first worker that can't do task with pill
        while (st.m_wp < static_cast<int>(st.m_workers->size()) &&
               ((*st.m_workers)[st.m_wp] == -1 ||
                (*st.m_workers)[st.m_wp] + st.m_strength >=
                    (*st.m_tasks)[st.m_t])) {
            st.m_wp++;
        }

        // All tasks can now be completed by all workers with pill
        if (st.m_wp == static_cast<int>(st.m_workers->size())) {
            st.m_b_search_down = false;
            st.m_wp = static_cast<int>(st.m_workers->size()) - 1;
        }
    }

    static void ClampToValidWorker(AssignState& st) {
        while (st.m_wp >= static_cast<int>(st.m_workers->size()) ||
               (st.m_wp > st.m_w &&
                ((*st.m_workers)[st.m_wp] == -1 ||
                 (*st.m_workers)[st.m_wp] + st.m_strength <
                     (*st.m_tasks)[st.m_t]))) {
            st.m_wp--;
        }
    }
};

TEST(MaximumNumberOfTasksYouCanAssign, t1) {
    std::vector<int> tasks = {3, 2, 1}, workers = {0, 3, 3};
    int const pills = 1, strength = 1;
    int const output = 3;
    Solution sl;
    int const ret = sl.MaxTaskAssign(tasks, workers, pills, strength);
    EXPECT_EQ(output, ret);
    // Explanation:
    // We can assign the magical pill and tasks as follows:
    // - Give the magical pill to worker 0.
    // - Assign worker 0 to task 2 (0 + 1 >= 1)
    // - Assign worker 1 to task 1 (3 >= 2)
    // - Assign worker 2 to task 0 (3 >= 3)
}

TEST(MaximumNumberOfTasksYouCanAssign, t2) {
    std::vector<int> tasks = {5, 4}, workers = {0, 0, 0};
    int const pills = 1, strength = 5;
    int const output = 1;
    Solution sl;
    int const ret = sl.MaxTaskAssign(tasks, workers, pills, strength);
    EXPECT_EQ(output, ret);
    /*
        We can assign the magical pill and tasks as follows:
        - Give the magical pill to worker 0.
        - Assign worker 0 to task 0 (0 + 5 >= 5)
    */
}

TEST(MaximumNumberOfTasksYouCanAssign, t3) {
    std::vector<int> tasks = {10, 15, 30}, workers = {0, 10, 10, 10, 10};
    int const pills = 3, strength = 10;
    int const output = 2;
    Solution sl;
    int const ret = sl.MaxTaskAssign(tasks, workers, pills, strength);
    EXPECT_EQ(output, ret);
    /*
        We can assign the magical pills and tasks as follows:
        - Give the magical pill to worker 0 and worker 1.
        - Assign worker 0 to task 0 (0 + 10 >= 10)
        - Assign worker 1 to task 1 (10 + 10 >= 15)
        The last pill is not given because it will not make any worker strong
       enough for the last task.
    */
}

}  // namespace
