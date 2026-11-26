#pragma once

#include <vector>

namespace parabola {
struct Point {
    int x;
    int y;
};

constexpr int maxX = 260;

inline std::vector<Point> firstQuadrant() {
    std::vector<Point> points;
    int x = 0;
    int y = 0;

    // d1 = F(x + 1/2, y + 1); increments use the OLD y.
    int d1 = -49;
    while (y < 50) {
        points.push_back({x, y});
        if (d1 < 0) {
            d1 += 2 * y + 3;
        } else {
            d1 += 2 * y - 97;
            ++x;
        }
        ++y;
    }

    // D2 = 4 F(x + 1, y + 1/2), an exact integer decision.
    int d2 = (2 * y + 1) * (2 * y + 1) - 400 * (x + 1);
    while (x <= maxX) {
        points.push_back({x, y});
        if (d2 < 0) {
            d2 += 8 * y - 392;
            ++y;
        } else {
            d2 -= 400;
        }
        ++x;
    }
    return points;
}
}  // namespace parabola
