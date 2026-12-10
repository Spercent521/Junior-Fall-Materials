# 8. 一个完整的三维程序

前面的章节分别介绍了窗口、回调、图元、状态、矩阵、投影和裁剪。下面的程序把这些部分组合起来：窗口显示一个蓝色球，另一个红色球围绕原点旋转，深度测试保证前后遮挡关系正确。

## 程序结构

```cpp
#include <GL/glut.h>

float angle = 0.0f;

void reshape(int width, int height)
{
    if (height < 1) {
        height = 1;
    }

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(
        45.0,
        static_cast<double>(width) / height,
        1.0,
        30.0
    );
    glMatrixMode(GL_MODELVIEW);
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(
        0.0, 3.0, 7.0,
        0.0, 0.0, 0.0,
        0.0, 1.0, 0.0
    );

    glColor3f(0.2f, 0.4f, 1.0f);
    glutSolidSphere(0.7, 24, 16);

    glPushMatrix();
    glRotatef(angle, 0.0f, 1.0f, 0.0f);
    glTranslatef(2.0f, 0.0f, 0.0f);
    glScalef(0.3f, 0.3f, 0.3f);
    glColor3f(1.0f, 0.2f, 0.1f);
    glutSolidSphere(1.0, 24, 16);
    glPopMatrix();

    glutSwapBuffers();
}

void update(int)
{
    angle += 1.0f;
    if (angle >= 360.0f) {
        angle -= 360.0f;
    }

    glutPostRedisplay();
    glutTimerFunc(16, update, 0);
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(600, 450);
    glutCreateWindow("3D example");

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.05f, 0.05f, 1.0f);

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutTimerFunc(16, update, 0);
    glutMainLoop();
    return 0;
}
```

## 按执行顺序阅读

程序启动时，`glutInitDisplayMode` 请求双缓冲、RGB 颜色缓冲和深度缓冲。`glEnable(GL_DEPTH_TEST)` 开启深度测试；每帧的 `glClear` 同时清空颜色缓冲和深度缓冲，否则上一帧的深度值会影响当前帧。

窗口改变大小时，`reshape` 更新视区和透视投影。`width / height` 是投影平面的宽高比，用来避免窗口拉伸导致的几何变形。

每次显示回调开始时，模型视图矩阵被重置，然后 `gluLookAt` 设置相机。蓝色球直接放在当前坐标系的原点附近。

红色球的绘制位于矩阵堆栈保护范围内：

1. `glRotatef` 让局部坐标系绕 y 轴旋转；
2. `glTranslatef` 把球移到轨道位置；
3. `glScalef` 缩小球；
4. 绘制红色球；
5. `glPopMatrix` 恢复蓝色球所在的父坐标系。

这里的调用顺序必须结合当前矩阵约定理解。不能只看函数出现的先后就把它们当作普通的“依次改坐标变量”。

## 动画为什么需要两个函数

`update` 只修改角度并请求重绘：

```cpp
glutPostRedisplay();
```

真正的绘制仍由 `display` 完成。这样窗口被遮挡后重新暴露时，GLUT 可以再次调用 `display`，程序根据当前 `angle` 生成完整画面。

`glutTimerFunc(16, update, 0)` 请求 GLUT 在约 16 毫秒后再次调用 `update`。它不会直接绘制红色球，也不会替代显示回调。

这个分工可以概括为：

状态更新函数修改“场景现在是什么状态”，显示回调回答“按照当前状态应该画什么”。

