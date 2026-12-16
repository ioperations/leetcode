// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
#include <cstdint>
#include <vector>

#include "gtest/gtest.h"

using namespace std;
namespace {

// Walking direction while filling the spiral.
enum class direction : std::uint8_t {
    right,
    down,
    left,
    up,
};

// Spiral fill state: the grid being written, its side length, the cell (i, j)
// under inspection, the next value to store and the walking direction.
struct SpiralState {
    vector<vector<int>> ret;
    int n = 0;
    int i = 0;
    int j = 0;
    int count = 1;
    direction dir = direction::right;
};

class Solution {
   public:
    vector<vector<int>> GenerateMatrix(int n) {
        /*
         _______ _______ _______
        |       |       |       |
        |   1 --|-> 2 --|-> 3   |
        |       |       |   |   |
        |_______|_______|___|___|
        |       |       |   `   |
        |   8 --|-> 9   |   4   |
        |   ^   |       |   |   |
        |___|___|_______|___|___|
        |   |   |       |   *   |
        |   7 <-|-- 6 <-|-- 5   |
        |       |       |       |
        |_______|_______|_______|
        */

        SpiralState st;
        st.n = n;
        st.ret.resize(n);
        for (auto& ptr : st.ret) {
            ptr.resize(n);
        }

        while (st.count <= n * n) {
            switch (st.dir) {
                case direction::right:
                    StepRight(st);
                    break;
                case direction::down:
                    StepDown(st);
                    break;
                case direction::left:
                    StepLeft(st);
                    break;
                case direction::up:
                    StepUp(st);
                    break;
            }
        }

        return st.ret;
    }

   private:
    // Stores the next value in the cell under inspection.
    static void Place(SpiralState& st) {
        st.ret[st.i][st.j] = st.count;
        st.count++;
    }

    static void StepRight(SpiralState& st) {
        if (st.j >= st.n) {
            st.dir = direction::down;
            st.j = st.n - 1;
            st.i++;
            return;
        }
        if (st.ret[st.i][st.j]) {
            st.dir = direction::down;
            st.j--;
            st.i++;
            return;
        }

        Place(st);
        st.j++;
    }

    static void StepDown(SpiralState& st) {
        if (st.i >= st.n) {
            st.dir = direction::left;
            st.i = st.n - 1;
            st.j--;
            return;
        }

        if (st.ret[st.i][st.j]) {
            st.dir = direction::left;
            st.i--;
            st.j--;
            return;
        }
        Place(st);
        st.i++;
    }

    static void StepLeft(SpiralState& st) {
        if (st.j < 0) {
            st.dir = direction::up;
            st.j = 0;
            st.i--;
            return;
        }

        if (st.ret[st.i][st.j]) {
            st.dir = direction::up;
            st.j++;
            st.i--;
            return;
        }
        Place(st);
        st.j--;
    }

    static void StepUp(SpiralState& st) {
        if (st.i < 0) {
            st.dir = direction::right;
            st.i = 0;
            st.j++;
            return;
        }

        if (st.ret[st.i][st.j]) {
            st.dir = direction::right;
            st.i++;
            st.j++;
            return;
        }
        Place(st);
        st.i--;
    }
};

TEST(SpiralMatrixIi, t0) {
    int const n = 3;

    std::vector<std::vector<int>> const expected = {
        {1, 2, 3}, {8, 9, 4}, {7, 6, 5}};
    Solution s;
    auto const ret = s.GenerateMatrix(n);
    EXPECT_EQ(expected, ret);
}

TEST(SpiralMatrixIi, t1) {
    int const n = 1;
    std::vector<std::vector<int>> const expected = {{1}};
    Solution s;
    auto const ret = s.GenerateMatrix(n);
    EXPECT_EQ(expected, ret);
}

}  // namespace
