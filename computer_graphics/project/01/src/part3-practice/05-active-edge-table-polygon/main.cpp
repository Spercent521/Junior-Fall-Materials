#include <GLUT/glut.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

struct Point { int x; int y; };
struct Edge {
    int yMax;
    double x;
    double inverseSlope;
};

const std::vector<Point> polygon = {
    {-280, -170}, {-100, 180}, {80, 230}, {300, -120}, {160, -220}, {-100, -210}
};

void fillByAET() {
    int minY = polygon.front().y;
    int maxY = polygon.front().y;
    std::vector<std::vector<Edge>> edgeTable(500);
    const int offset = 250;
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        Point a = polygon[i];
        Point b = polygon[(i + 1) % polygon.size()];
        if (a.y == b.y) continue;
        if (a.y > b.y) std::swap(a, b);
        minY = std::min(minY, a.y);
        maxY = std::max(maxY, b.y);
        edgeTable[a.y + offset].push_back(
            {b.y, static_cast<double>(a.x), (b.x - a.x) / static_cast<double>(b.y - a.y)});
    }

    std::vector<Edge> active;
    glBegin(GL_POINTS);
    for (int y = minY; y < maxY; ++y) {
        if (y + offset >= 0 && y + offset < static_cast<int>(edgeTable.size())) {
            active.insert(active.end(), edgeTable[y + offset].begin(), edgeTable[y + offset].end());
        }
        active.erase(std::remove_if(active.begin(), active.end(),
                                    [y](const Edge& edge) { return edge.yMax <= y; }),
                     active.end());
        std::sort(active.begin(), active.end(),
                  [](const Edge& lhs, const Edge& rhs) { return lhs.x < rhs.x; });
        for (std::size_t i = 0; i + 1 < active.size(); i += 2) {
            for (int x = static_cast<int>(std::ceil(active[i].x));
                 x <= static_cast<int>(std::floor(active[i + 1].x)); ++x) {
                glVertex2i(x, y);
            }
        }
        for (Edge& edge : active) edge.x += edge.inverseSlope;
    }
    glEnd();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glPointSize(2.0f);
    glColor3f(0.20f, 0.70f, 0.40f);
    fillByAET();
    glColor3f(0.85f, 0.10f, 0.10f);
    glLineWidth(3.0f);
    glBegin(GL_LINE_LOOP);
    for (const Point& point : polygon) glVertex2i(point.x, point.y);
    glEnd();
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
    glutCreateWindow("Part 3.5 - Active Edge Table");
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glutReshapeFunc(reshape); glutDisplayFunc(display); glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}
