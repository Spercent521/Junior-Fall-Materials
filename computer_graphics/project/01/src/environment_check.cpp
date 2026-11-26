#include <GLUT/glut.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
bool check_mode = false;
bool verified = false;

void reshape(int width, int height) {
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(1.0f, 0.0f, 0.0f);
    glRectf(-0.5f, -0.5f, 0.5f, 0.5f);
    glFinish();

    if (check_mode && !verified) {
        GLint viewport[4] = {};
        GLubyte center[3] = {};
        GLubyte corner[3] = {};
        glGetIntegerv(GL_VIEWPORT, viewport);
        glReadBuffer(GL_FRONT);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(viewport[2] / 2, viewport[3] / 2,
                     1, 1, GL_RGB, GL_UNSIGNED_BYTE, center);
        glReadPixels(viewport[2] / 8, viewport[3] / 8,
                     1, 1, GL_RGB, GL_UNSIGNED_BYTE, corner);
        const GLenum error = glGetError();
        const bool red = center[0] > 240 && center[1] < 15 && center[2] < 15;
        const bool white = corner[0] > 240 && corner[1] > 240 && corner[2] > 240;
        std::printf("Center RGB: %u %u %u\n", center[0], center[1], center[2]);
        std::printf("Background RGB: %u %u %u\n", corner[0], corner[1], corner[2]);
        if (error != GL_NO_ERROR || !red || !white) {
            std::fprintf(stderr, "FAIL: rendering check (OpenGL error 0x%x).\n", error);
            std::exit(EXIT_FAILURE);
        }
        verified = true;
        std::puts("PASS: OpenGL, GLU, GLUT and framebuffer rendering.");
        std::fflush(stdout);
    }
}

void keyboard(unsigned char key, int, int) {
    if (key == 27 || key == 'q') {
        std::exit(EXIT_SUCCESS);
    }
}

void finish_check(int) {
    if (!verified) {
        std::fputs("FAIL: display callback did not complete.\n", stderr);
    }
    std::exit(verified ? EXIT_SUCCESS : EXIT_FAILURE);
}
}  // namespace

int main(int argc, char* argv[]) {
    check_mode = argc == 2 && std::strcmp(argv[1], "--check") == 0;
    // Keep our own option out of GLUT's argument parser.
    if (check_mode) {
        argc = 1;
    }
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(800, 600);
    glutInitWindowPosition(200, 150);
    if (glutCreateWindow("OpenGL Environment Check") <= 0) {
        std::fputs("FAIL: could not create a GLUT window.\n", stderr);
        return EXIT_FAILURE;
    }
    std::printf("OpenGL: %s\n", glGetString(GL_VERSION));
    std::printf("Renderer: %s\n", glGetString(GL_RENDERER));
    std::printf("GLU: %s\n", gluGetString(GLU_VERSION));
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    if (check_mode) {
        glutTimerFunc(1500, finish_check, 0);
    }
    glutMainLoop();
    return EXIT_SUCCESS;
}
