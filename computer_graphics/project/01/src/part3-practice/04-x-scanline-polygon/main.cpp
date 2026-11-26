#include <GLUT/glut.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

struct Point { int x; int y; };

const std::vector<Point> polygon = {
    {-280, -170}, {-100, 180}, {80, 230}, {300, -120}, {160, -220}, {-100, -210}
};

void fillByScanline() {
    int minY = polygon.front().y;
    int maxY = polygon.front().y;
    for (const Point& point : polygon) {
        minY = std::min(minY, point.y);
        maxY = std::max(maxY, point.y);
    }
    glBegin(GL_POINTS);
    for (int y = minY; y <= maxY; ++y) {
        std::vector<double> intersections;
        for (std::size_t i = 0; i < polygon.size(); ++i) {
            const Point a = polygon[i];
            const Point b = polygon[(i + 1) % polygon.size()];
            if (a.y == b.y) continue;
            const int low = std::min(a.y, b.y);
            const int high = std::max(a.y, b.y);
            if (y < low || y >= high) continue;
            intersections.push_back(a.x + (y - a.y) * (b.x - a.x) / static_cast<double>(b.y - a.y));
        }
        std::sort(intersections.begin(), intersections.end());
        for (std::size_t i = 0; i + 1 < intersections.size(); i += 2) {
            for (int x = static_cast<int>(std::ceil(intersections[i]));
                 x <= static_cast<int>(std::floor(intersections[i + 1])); ++x) {
                glVertex2i(x, y);
            }
        }
    }
    glEnd();
}

void outline() {
    glBegin(GL_LINE_LOOP);
    for (const Point& point : polygon) glVertex2i(point.x, point.y);
    glEnd();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(0.25f, 0.68f, 0.92f);
    glPointSize(2.0f);
    fillByScanline();
    glColor3f(0.85f, 0.10f, 0.10f);
    glLineWidth(3.0f);
    outline();
    glFlush();
}

void reshape(int width, int height) {
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    gluOrtho2D(-400.0, 400.0, -300.0, 300.0);
    glMatrixMode(GL_MODELVIEW); glLoadIdentity();
}

void keyboard(unsigned char key, int, int) {
    if (key == 27 || key == 'q') std::exit(0);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(900, 700);
    glutCreateWindow("Part 3.4 - X Scanline Polygon");
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glutReshapeFunc(reshape); glutDisplayFunc(display); glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}
