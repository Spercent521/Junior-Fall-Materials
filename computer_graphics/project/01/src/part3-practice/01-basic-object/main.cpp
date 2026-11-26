#include <GLUT/glut.h>

#include <cstdlib>

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glPointSize(7.0f);
    glColor3f(0.85f, 0.15f, 0.12f);
    glBegin(GL_POINTS);
    glVertex2i(-260, 170);
    glVertex2i(-230, 170);
    glVertex2i(-200, 170);
    glEnd();

    glLineWidth(3.0f);
    glColor3f(0.10f, 0.35f, 0.82f);
    glBegin(GL_LINES);
    glVertex2i(-300, 90);
    glVertex2i(-80, 90);
    glEnd();

    glColor3f(0.12f, 0.62f, 0.35f);
    glBegin(GL_LINE_LOOP);
    glVertex2i(-290, -40);
    glVertex2i(-160, -40);
    glVertex2i(-110, -150);
    glVertex2i(-280, -150);
    glEnd();

    glColor3f(0.92f, 0.55f, 0.08f);
    glBegin(GL_TRIANGLES);
    glVertex2i(60, 150);
    glVertex2i(260, 150);
    glVertex2i(160, 30);
    glEnd();

    glColor3f(0.55f, 0.20f, 0.68f);
    glBegin(GL_POLYGON);
    glVertex2i(70, -60);
    glVertex2i(240, -60);
    glVertex2i(280, -160);
    glVertex2i(120, -170);
    glVertex2i(40, -120);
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
    glutCreateWindow("Part 3.1 - Basic OpenGL Objects");
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutMainLoop();
    return 0;
}
