// This is a personal academic project. Dear PVS-Studio, please check it.
// PVS-Studio Static Code Analyzer for C, C++, C#, and Java:
// https://pvs-studio.com
/*
Given the radius and the position of the center of a circle, implement the
function randPoint which generates a uniform random point inside the circle.

Implement the Solution class:

Solution(double radius, double x_center, double y_center) initializes the object
with the radius of the circle radius and the position of the center (x_center,
y_center). randPoint() returns a random point inside the circle. A point on the
circumference of the circle is considered to be in the circle. The answer is
returned as an array [x, y].
*/

#include <cmath>
#include <random>
#include <vector>

#include "gtest/gtest.h"

using namespace std;

namespace {
// M_PI is a non-standard extension; <cmath> does not guarantee it (C++17)
constexpr double k_pi = 3.14159265358979323846;

class Solution {
    double m_x_center;
    double m_y_center;
    double m_radius;

   public:
    Solution(double rad, double cx_center, double cy_center)
        : m_x_center(cx_center), m_y_center(cy_center), m_radius(rad) {}

    double Random() { return m_dist(m_rng); }

    vector<double> RandPoint() {
        double const length = std::sqrt(Random()) * m_radius;
        double const angle = Random() * 2 * k_pi;
        double const x_rand = m_x_center + length * std::cos(angle),
                     y_rand = m_y_center + length * std::sin(angle);
        return {x_rand, y_rand};
    }

   private:
    std::mt19937 m_rng{std::random_device{}()};
    std::uniform_real_distribution<double> m_dist{0.0, 1.0};
};

/**
 * Your Solution object will be instantiated and called as such:
 * Solution* obj = new Solution(radius, x_center, y_center);
 * vector<double> param_1 = obj->randPoint();
 */

TEST(GenerateRandomPointInACircle, t1) {
    Solution sl(1.0, 0.0, 0.0);
    vector<double> t1;
    t1 = sl.RandPoint();  // return [-0.02493, -0.38077]
    t1 = sl.RandPoint();  // return [0.82314, 0.38945]
    t1 = sl.RandPoint();  // return [0.36572, 0.17248]
}

}  // namespace
