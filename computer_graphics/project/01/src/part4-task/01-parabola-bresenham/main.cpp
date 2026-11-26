#include <GLUT/glut.h>

#include "parabola.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
const auto points = parabola::firstQuadrant();
bool checkMode = false;
double viewLeft = -30.0, viewRight = 290.0;
double viewBottom = -180.0, viewTop = 180.0;

void plot(int x, int y) {
    glVertex2i(x, y);
    if (y != 0) {
        glVertex2i(x, -y);
    }
}

// Midpoint scan conversion for y^2 = 100x, first quadrant.
void midpointParabola() {
    glBegin(GL_POINTS);
    for (const auto& point : points) {
        plot(point.x, point.y);
    }
    glEnd();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glPointSize(1.0f);
    glColor3f(0.65f, 0.65f, 0.65f);
    glBegin(GL_LINES);
    glVertex2d(viewLeft, 0); glVertex2d(viewRight, 0);
    glVertex2d(0, viewBottom); glVertex2d(0, viewTop);
    glEnd();

    glPointSize(2.0f);
    glColor3f(0.08f, 0.34f, 0.78f);
    midpointParabola();

    glFinish();
    if (checkMode) {
        GLint vp[4];
        glGetIntegerv(GL_VIEWPORT, vp);
        std::vector<unsigned char> pixels(vp[2] * vp[3] * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_FRONT);
        glReadPixels(0, 0, vp[2], vp[3], GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        int upper = 0, lower = 0;
        bool border = false;
        for (int row = 0; row < vp[3]; ++row) {
            for (int col = 0; col < vp[2]; ++col) {
                const auto i = (row * vp[2] + col) * 3;
                if (pixels[i] < 60 && pixels[i + 1] < 130 && pixels[i + 2] > 150) {
                    (row < vp[3] / 2 ? lower : upper)++;
                    border |= row < 2 || col < 2 || row >= vp[3] - 2 || col >= vp[2] - 2;
                }
            }
        }
        const bool passed = upper > 100 && lower > 100 && !border && glGetError() == GL_NO_ERROR;
        std::printf("%s: framebuffer %dx%d, upper=%d lower=%d, border=%d\n",
                    passed ? "PASS" : "FAIL", vp[2], vp[3], upper, lower, border);
        std::exit(passed ? EXIT_SUCCESS : EXIT_FAILURE);
    }
}

void reshape(int width, int height) {
    width = std::max(width, 1);
    height = std::max(height, 1);
    const double units = std::max(320.0 / width, 360.0 / height);
    viewLeft = 130.0 - width * units / 2.0;
    viewRight = 130.0 + width * units / 2.0;
    viewBottom = -height * units / 2.0;
    viewTop = height * units / 2.0;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(viewLeft, viewRight, viewBottom, viewTop);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void keyboard(unsigned char key, int, int) {
    if (key == 27 || key == 'q') std::exit(0);
}
}  // namespace

int main(int argc, char** argv) {
    checkMode = argc > 1 && std::strcmp(argv[1], "--check") == 0;
    const bool portrait = argc > 2 && std::strcmp(argv[2], "portrait") == 0;
    if (checkMode) argc = 1;
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(portrait ? 600 : 1000, portrait ? 900 : 760);
    glutCreateWindow("Part 4 - Midpoint Parabola y^2 = 100x");
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}
