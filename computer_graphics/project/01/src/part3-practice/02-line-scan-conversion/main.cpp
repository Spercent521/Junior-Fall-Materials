#include <GLUT/glut.h>

#include <algorithm>
#include <cstdlib>

void plot(int x, int y) {
    glVertex2i(x, y);
}

void ddaLine(int x0, int y0, int x1, int y1) {
    const int dx = x1 - x0;
    const int dy = y1 - y0;
    const int steps = std::max(std::abs(dx), std::abs(dy));
    double x = x0;
    double y = y0;
    const double xStep = steps == 0 ? 0.0 : static_cast<double>(dx) / steps;
    const double yStep = steps == 0 ? 0.0 : static_cast<double>(dy) / steps;
    for (int i = 0; i <= steps; ++i) {
        plot(static_cast<int>(x + 0.5), static_cast<int>(y + 0.5));
        x += xStep;
        y += yStep;
    }
}

void bresenhamLine(int x0, int y0, int x1, int y1) {
    const int dx = std::abs(x1 - x0);
    const int sx = x0 < x1 ? 1 : -1;
    const int dy = -std::abs(y1 - y0);
    const int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    while (true) {
        plot(x0, y0);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int twiceError = 2 * error;
        if (twiceError >= dy) {
            error += dy;
            x0 += sx;
        }
        if (twiceError <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glPointSize(3.0f);
    glBegin(GL_POINTS);
    glColor3f(0.85f, 0.12f, 0.12f);
    ddaLine(-340, -220, 320, 210);
    glColor3f(0.10f, 0.35f, 0.85f);
    bresenhamLine(-340, 210, 320, -220);
    glColor3f(0.10f, 0.62f, 0.30f);
    bresenhamLine(-320, -20, -80, 230);
    glColor3f(0.60f, 0.18f, 0.70f);
    bresenhamLine(80, -240, 330, -40);
    glEnd();
    glFlush();
}

void reshape(int width, int height) {
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-400.0, 400.0, -300.0, 300.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void keyboard(unsigned char key, int, int) {
    if (key == 27 || key == 'q') {
        std::exit(0);
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(900, 700);
    glutCreateWindow("Part 3.2 - Line Scan Conversion");
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}
