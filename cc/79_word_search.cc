// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Given an m x n grid of characters board and a string word, return true if word
exists in the grid.

The word can be constructed from letters of sequentially adjacent cells, where
adjacent cells are horizontally or vertically neighboring. The same letter cell
may not be used more than once.
*/

#include <benchmark/registration.h>
#include <benchmark/state.h>

#include <array>
#include <stack>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
// m == board.length
// n = board[i].length
// 1 <= m, n <= 6
// 1 <= word.length <= 15
class Solution {
   public:
    bool Exist(vector<vector<char>>& board, const string& word) {
        // Apply DFS from all starting characters in the board.
        m_expect_size = static_cast<int>(word.size());
        m_s.resize(m_expect_size);
        m_row = static_cast<int>(board.size());
        m_col = static_cast<int>(board[0].size());
        for (int i = 0; i < m_row; i++) {
            for (int j = 0; j < m_col; j++) {
                if (board[i][j] == word[0]) {
                    Backtrack(i, j, board, word);
                }
            }
        }
        return m_decision;
    }

   private:
    // Placeholder written into cells that are on the current path.
    static constexpr char k_visited_mark = '?';
    // Interleaved (row_delta, col_delta) pairs: down, left, up, right.
    static constexpr std::array<int, 5> k_dirs = {1, 0, -1, 0, 1};
    static constexpr int k_num_dirs = 4;

    vector<char> m_s;
    int m_expect_size = 0;
    int m_row{}, m_col{};
    int m_index = 0;
    bool m_decision = false;

    [[nodiscard]] bool IsSafe(int i, int j) const {
        return i >= 0 && j >= 0 && i < m_row && j < m_col;
    }

    void Backtrack(int i, int j, vector<vector<char>>& board,
                   const string& word) {
        if (m_index >= static_cast<int>(word.size())) {
            return;  // Base case: the whole word has already been matched.
        }
        if (word[m_index] != board[i][j]) {
            return;  // Search pruning: the cell does not continue the word.
        }

        m_s[m_index] = board[i][j];  // Make move.
        board[i][j] = k_visited_mark;
        m_index++;

        if (m_index == m_expect_size &&
            std::string_view(m_s.data(), m_index) == word) {
            m_decision = true;  // Record solution.
        }

        for (int k = 0; k < k_num_dirs; k++) {
            const int next_row = i + k_dirs[k];
            const int next_col = j + k_dirs[k + 1];
            if (IsSafe(next_row, next_col)) {
                Backtrack(next_row, next_col, board, word);
            }
        }

        board[i][j] = m_s[m_index - 1];  // Undo move.
        m_index--;
    }
};

class SolutionV2 {
   public:
    bool Exist(vector<vector<char>>& board, const string& word) {
        const int m = static_cast<int>(board.size());
        if (m == 0) {
            return false;
        }
        const int n = static_cast<int>(board[0].size());
        m_num_rows = m;
        m_num_cols = n;

        m_visited.assign(m, vector<bool>(n, false));

        for (int i = 0; i < m; i++) {
            for (int j = 0; j < n; j++) {
                if (Dfs(i, j, board, word)) {
                    return true;
                }
            }
        }
        return false;
    }

   private:
    // A pending search state: cell (row, col), matched word prefix length
    // 'pos', and the direction index 'dir' to try next when back to this cell.
    struct Frame {
        int row;
        int col;
        int pos;
        int dir;
    };

    static constexpr int k_num_dirs = 4;
    // (row_delta, col_delta) indexed by dir: up, left, down, right —
    // matching the original dir 0..3 chain.
    static constexpr std::array<std::pair<int, int>, k_num_dirs> k_dirs = {
        std::make_pair(-1, 0), std::make_pair(0, -1), std::make_pair(1, 0),
        std::make_pair(0, 1)};

    bool Dfs(int i, int j, const vector<vector<char>>& board,
             const string& word) {
        const int last_pos = static_cast<int>(word.size()) - 1;
        std::stack<Frame> st;
        st.push({i, j, 0, 0});

        while (!st.empty()) {
            const Frame top = st.top();
            m_visited[top.row][top.col] = true;
            st.pop();
            // Re-push this cell to resume with the next direction later.
            st.push({top.row, top.col, top.pos, top.dir + 1});

            if (board[top.row][top.col] != word[top.pos]) {
                st.pop();
                m_visited[top.row][top.col] = false;
                continue;
            }
            if (top.pos == last_pos) {
                return true;
            }
            if (!TryAdvance(top, st, board)) {
                st.pop();
                m_visited[top.row][top.col] = false;
            }
        }

        return false;
    }

    // Pushes the neighbor cell for top.dir if it is an unvisited in-bounds
    // cell; returns false when all directions of the cell are exhausted
    // (dir == k_num_dirs), signalling the caller to backtrack.
    bool TryAdvance(const Frame& top, std::stack<Frame>& st,
                    const vector<vector<char>>& board) {
        if (top.dir >= k_num_dirs) {
            return false;
        }
        const auto step = k_dirs[top.dir];
        const int next_row = top.row + step.first;
        const int next_col = top.col + step.second;
        if (next_row < 0 || next_row >= m_num_rows || next_col < 0 ||
            next_col >= m_num_cols || m_visited[next_row][next_col]) {
            return true;  // Direction not viable, but not exhausted yet.
        }
        st.push({next_row, next_col, top.pos + 1, 0});
        return true;
    }

    vector<vector<bool>> m_visited;
    int m_num_rows{};
    int m_num_cols{};
};

class SolutionV3 {
   public:
    bool Exist(vector<vector<char>>& board, const string& word) {
        if (board.empty() || word.empty()) {
            return false;
        }
        m_num_rows = static_cast<int>(board.size());
        m_num_cols = static_cast<int>(board[0].size());
        if (static_cast<int>(word.size()) > m_num_rows * m_num_cols) {
            return false;
        }

        for (int i = 0; i < m_num_rows; i++) {
            for (int j = 0; j < m_num_cols; j++) {
                if (board[i][j] == word[0]) {
                    m_visited.assign(m_num_rows,
                                     vector<bool>(m_num_cols, false));
                    if (Dfs(i, j, 0, board, word)) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

   private:
    // Interleaved (row_delta, col_delta) pairs: right, down, left, up.
    static constexpr std::array<int, 5> k_dirs = {0, 1, 0, -1, 0};
    static constexpr int k_num_dirs = 4;

    bool Dfs(int i, int j, int pos, const vector<vector<char>>& board,
             const string& word) {
        if (pos == static_cast<int>(word.size())) {
            return true;
        }
        if (i < 0 || j < 0 || i >= m_num_rows || j >= m_num_cols) {
            return false;
        }
        if (m_visited[i][j] || board[i][j] != word[pos]) {
            return false;
        }

        m_visited[i][j] = true;
        for (int k = 0; k < k_num_dirs; k++) {
            if (Dfs(i + k_dirs[k], j + k_dirs[k + 1], pos + 1, board, word)) {
                return true;
            }
        }
        m_visited[i][j] = false;
        return false;
    }

    vector<vector<bool>> m_visited;
    int m_num_rows{};
    int m_num_cols{};
};

TEST(wordV, t1) {
    /*
         ___ ___ ___ ___
        | A | B | C | E |
        |_-_|_-_|_-_|___|
        | S | F | C | S |
        |___|___|_-_|___|
        | A | D | E | E |
        |___|_-_|_-_|___|
    */
    std::vector<vector<char>> board = {
        {'A', 'B', 'C', 'E'}, {'S', 'F', 'C', 'S'}, {'A', 'D', 'E', 'E'}};
    const std::string word = "ABCCED";
    Solution s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(true, ret);
}

TEST(wordsearchV2, t1) {
    /*
         ___ ___ ___ ___
        | A | B | C | E |
        |_-_|_-_|_-_|___|
        | S | F | C | S |
        |___|___|_-_|___|
        | A | D | E | E |
        |___|_-_|_-_|___|
    */
    std::vector<vector<char>> board = {
        {'A', 'B', 'C', 'E'}, {'S', 'F', 'C', 'S'}, {'A', 'D', 'E', 'E'}};
    const std::string word = "ABCCED";
    SolutionV2 s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(true, ret);
}

TEST(wordV, t2) {
    /*
         ___ ___ ___ ___
        | A | B | C | E |
        |___|___|___|___|
        | S | F | C | S |
        |___|___|___|_-_|
        | A | F | D | E |
        |___|___|_-_|_-_|
    */

    std::vector<vector<char>> board = {
        {'A', 'B', 'C', 'E'}, {'S', 'F', 'C', 'S'}, {'A', 'D', 'E', 'E'}};
    const std::string word = "SEE";
    Solution s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(true, ret);
}

TEST(wordsearchV2, t2) {
    /*
         ___ ___ ___ ___
        | A | B | C | E |
        |___|___|___|___|
        | S | F | C | S |
        |___|___|___|_-_|
        | A | F | D | E |
        |___|___|_-_|_-_|
    */

    std::vector<vector<char>> board = {
        {'A', 'B', 'C', 'E'}, {'S', 'F', 'C', 'S'}, {'A', 'D', 'E', 'E'}};
    const std::string word = "SEE";
    SolutionV2 s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(true, ret);
}

TEST(wordV, t3) {
    /*
         ___ ___ ___ ___
        | A | B | C | E |
        |___|___|___|___|
        | S | F | C | S |
        |___|___|___|___|
        | A | F | D | E |
        |___|___|___|___|
    */

    std::vector<vector<char>> board = {
        {'A', 'B', 'C', 'E'}, {'S', 'F', 'C', 'S'}, {'A', 'D', 'E', 'E'}};
    const std::string word = "ABCB";
    Solution s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(false, ret);
}

TEST(wordsearchV2, t3) {
    /*
         ___ ___ ___ ___
        | A | B | C | E |
        |___|___|___|___|
        | S | F | C | S |
        |___|___|___|___|
        | A | F | D | E |
        |___|___|___|___|
    */

    std::vector<vector<char>> board = {
        {'A', 'B', 'C', 'E'}, {'S', 'F', 'C', 'S'}, {'A', 'D', 'E', 'E'}};
    const std::string word = "ABCB";
    SolutionV2 s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(false, ret);
}

TEST(wordV, t4) {
    std::vector<vector<char>> board =

        {{'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'},
         {'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'},
         {'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'}};
    const std::string word = "AAAAAAAAAAAAAAB";
    Solution s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(false, ret);
}

TEST(wordsearchV2, t4) {
    std::vector<vector<char>> board =

        {{'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'},
         {'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'},
         {'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'}};
    const std::string word = "AAAAAAAAAAAAAAB";
    SolutionV2 s;
    const bool ret = s.Exist(board, word);
    EXPECT_EQ(false, ret);
}

}  // namespace

#ifdef TEST_ADQ
int main(int argc, char* argv[]) {
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif

namespace {
// 6x6 board and a word one character longer than any path can spell.
std::vector<std::vector<char>> MakeBenchmarkBoard() {
    return {{'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'},
            {'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'},
            {'A', 'A', 'A', 'A', 'A', 'A'}, {'A', 'A', 'A', 'A', 'A', 'A'}};
}

static void BenchMarkSolution(benchmark::State& state) {
    std::vector<std::vector<char>> board = MakeBenchmarkBoard();
    const std::string word = "AAAAAAAAAAAAAAB";
    // the binding is required by the google-benchmark iteration protocol,
    // but the value is intentionally never read
    for (auto const _ : state) {  // NOLINT(clang-analyzer-deadcode.DeadStores)
        Solution s;
        s.Exist(board, word);
    }
}
BENCHMARK(BenchMarkSolution);

static void BenchMarkSolutionV2(benchmark::State& state) {
    std::vector<std::vector<char>> board = MakeBenchmarkBoard();
    const std::string word = "AAAAAAAAAAAAAAB";
    // the binding is required by the google-benchmark iteration protocol,
    // but the value is intentionally never read
    for (auto const _ : state) {  // NOLINT(clang-analyzer-deadcode.DeadStores)
        SolutionV2 s;
        s.Exist(board, word);
    }
}
BENCHMARK(BenchMarkSolutionV2);

static void BenchMarkSolutionV3(benchmark::State& state) {
    std::vector<std::vector<char>> board = MakeBenchmarkBoard();
    const std::string word = "AAAAAAAAAAAAAAB";
    // the binding is required by the google-benchmark iteration protocol,
    // but the value is intentionally never read
    for (auto const _ : state) {  // NOLINT(clang-analyzer-deadcode.DeadStores)
        SolutionV3 s;
        s.Exist(board, word);
    }
}
BENCHMARK(BenchMarkSolutionV3);
}  // namespace

BENCHMARK_MAIN();
