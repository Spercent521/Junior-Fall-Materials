#include <GLUT/glut.h>

#include <cmath>
#include <cstdlib>

void plot(int x, int y) {
    glVertex2i(x, y);
}

void midpointCircle(int cx, int cy, int radius) {
    int x = 0;
    int y = radius;
    int decision = 1 - radius;
    while (x <= y) {
        plot(cx + x, cy + y); plot(cx + y, cy + x);
        plot(cx - y, cy + x); plot(cx - x, cy + y);
        plot(cx - x, cy - y); plot(cx - y, cy - x);
        plot(cx + y, cy - x); plot(cx + x, cy - y);
        if (decision < 0) {
            decision += 2 * x + 3;
        } else {
            decision += 2 * (x - y) + 5;
            --y;
        }
        ++x;
    }
}

void midpointEllipse(int cx, int cy, int a, int b) {
    double x = 0.0;
    double y = b;
    double d1 = b * b - a * a * b + 0.25 * a * a;
    while (b * b * (x + 1) < a * a * (y - 0.5)) {
        plot(cx + static_cast<int>(x), cy + static_cast<int>(y));
        plot(cx - static_cast<int>(x), cy + static_cast<int>(y));
        plot(cx + static_cast<int>(x), cy - static_cast<int>(y));
        plot(cx - static_cast<int>(x), cy - static_cast<int>(y));
        if (d1 < 0) {
            d1 += b * b * (2 * x + 3);
            ++x;
        } else {
            d1 += b * b * (2 * x + 3) + a * a * (-2 * y + 2);
            ++x;
            --y;
        }
    }
    double d2 = b * b * (x + 0.5) * (x + 0.5)
              + a * a * (y - 1) * (y - 1) - a * a * b * b;
    while (y >= 0) {
        plot(cx + static_cast<int>(x), cy + static_cast<int>(y));
        plot(cx - static_cast<int>(x), cy + static_cast<int>(y));
        plot(cx + static_cast<int>(x), cy - static_cast<int>(y));
        plot(cx - static_cast<int>(x), cy - static_cast<int>(y));
        if (d2 > 0) {
            d2 += a * a * (-2 * y + 3);
            --y;
        } else {
            d2 += b * b * (2 * x + 2) + a * a * (-2 * y + 3);
            ++x;
            --y;
        }
    }
}

void fillCircle(int cx, int cy, int radius) {
    for (int y = -radius; y <= radius; ++y) {
        const int span = static_cast<int>(std::sqrt(radius * radius - y * y));
        for (int x = -span; x <= span; ++x) {
            plot(cx + x, cy + y);
        }
    }
}

void fillEllipse(int cx, int cy, int a, int b) {
    for (int y = -b; y <= b; ++y) {
        const int span = static_cast<int>(a * std::sqrt(1.0 - (y * y) / static_cast<double>(b * b)));
        for (int x = -span; x <= span; ++x) {
            plot(cx + x, cy + y);
        }
    }
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glPointSize(2.0f);
    glColor3f(0.28f, 0.62f, 0.92f);
    glBegin(GL_POINTS);
    fillCircle(-190, 40, 145);
    fillEllipse(190, 40, 185, 120);
    glEnd();

    glPointSize(3.0f);
    glColor3f(0.86f, 0.10f, 0.10f);
    glBegin(GL_POINTS);
    midpointCircle(-190, 40, 145);
    midpointEllipse(190, 40, 185, 120);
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
    glutCreateWindow("Part 3.3 - Circle and Ellipse");
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}
