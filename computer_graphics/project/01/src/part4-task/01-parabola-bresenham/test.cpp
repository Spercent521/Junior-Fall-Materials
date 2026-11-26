#include "parabola.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

void require(bool passed, const char* message) {
    if (!passed) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(EXIT_FAILURE);
    }
}

int main() {
    const auto points = parabola::firstQuadrant();
    require(points.size() == 286, "point count");
    require(points.front().x == 0 && points.front().y == 0, "vertex");
    double rowError = 0.0, columnError = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto p = points[i];
        if (i < 50) {
            require(p.y == static_cast<int>(i), "one pixel per row in region 1");
            const double exact = p.y * p.y / 100.0;
            require(p.x == static_cast<int>(std::floor(exact + 0.5)), "region 1 reference");
            rowError = std::max(rowError, std::abs(p.x - exact));
        } else {
            require(p.x == static_cast<int>(i) - 25, "one pixel per column in region 2");
            const double exact = std::sqrt(100.0 * p.x);
            require(p.y == static_cast<int>(std::floor(exact + 0.5)), "region 2 reference");
            columnError = std::max(columnError, std::abs(p.y - exact));
        }
        if (i > 0) {
            const int dx = p.x - points[i - 1].x;
            const int dy = p.y - points[i - 1].y;
            require(dx >= 0 && dx <= 1 && dy >= 0 && dy <= 1 && dx + dy > 0,
                    "monotone 8-connected path without duplicates");
        }
    }
    require(points[50].x == 25 && points[50].y == 50, "region boundary");
    require(points.back().x == 260 && points.back().y == 161, "endpoint");
    std::printf("PASS: %zu first-quadrant pixels; %zu symmetric pixels\n",
                points.size(), 2 * points.size() - 1);
    std::printf("Maximum row-direction x error: %.8f\n", rowError);
    std::printf("Maximum column-direction y error: %.8f\n", columnError);
    for (const int y : {0, 10, 20, 30, 40, 49, 50, 100, 161}) {
        for (const auto p : points) {
            if (p.y == y) {
                std::printf("Sample: (%d, %d), F=%d\n", p.x, p.y, p.y * p.y - 100 * p.x);
                break;
            }
        }
    }
}
