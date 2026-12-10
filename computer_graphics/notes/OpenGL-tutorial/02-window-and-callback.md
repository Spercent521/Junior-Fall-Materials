# 2. 创建窗口和处理重绘

上一章区分了 OpenGL 和窗口工具包的职责。本章把这些职责连接成一个最小程序：GLUT 创建窗口，OpenGL 在显示回调中清空窗口并画出内容。

## 一个最小窗口程序

```cpp
#include <GL/glut.h>

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);
    glFlush();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(400, 300);
    glutInitWindowPosition(100, 120);
    glutCreateWindow("OpenGL window");

    glutDisplayFunc(display);
    glutMainLoop();
    return 0;
}
```

`main` 中的代码负责建立运行环境，`display` 负责描述一帧画面。`glutDisplayFunc(display)` 把 `display` 的函数地址交给 GLUT 保存。之后窗口系统需要重绘时，GLUT 会调用这个函数。

这里的 `display` 是回调函数。它不是由 `main` 直接调用，而是由 GLUT 在合适的窗口事件发生时调用。调用时机由 GLUT 决定，绘图代码由程序员提供。

## 初始化顺序

`glutInit` 必须在其他 GLUT 初始化函数之前调用。它接收命令行参数，完成 GLUT 自身的初始化。

`glutInitDisplayMode` 选择窗口使用的缓冲和颜色模式：

```cpp
glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
```

这里使用 RGB 颜色和单缓冲。若使用双缓冲，可以改为：

```cpp
glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
```

`GLUT_DEPTH` 表示请求深度缓冲。只有窗口拥有深度缓冲，后续启用深度测试才有意义。

`glutInitWindowSize` 和 `glutInitWindowPosition` 设置窗口初始大小与位置。`glutCreateWindow` 创建窗口，并把参数作为标题。

创建窗口并不等于已经绘制出图像。程序还需要注册显示回调，然后调用 `glutMainLoop`。事件循环开始后，GLUT 才会显示窗口并等待事件。

## 单缓冲和双缓冲

单缓冲时，绘图命令直接作用于正在显示的颜色缓冲。绘制过程可能被用户看到，动画中容易出现闪烁。

双缓冲时，程序先在后台缓冲中完成一帧，再把后台缓冲和前台缓冲交换：

```cpp
void display()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    drawScene();
    glutSwapBuffers();
}
```

双缓冲程序使用 `glutSwapBuffers` 结束一帧，而不是单缓冲示例中的 `glFlush`。`glFlush` 只要求 OpenGL 尽快处理已经提交的命令，不负责交换前后台缓冲。

## 窗口大小变化回调

窗口尺寸改变后，原来的视区和投影可能不再适合新窗口。程序可以注册一个 reshape 回调：

```cpp
void reshape(int width, int height)
{
    if (height < 1) {
        height = 1;
    }

    glViewport(0, 0, width, height);
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(400, 300);
    glutCreateWindow("Resize example");

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMainLoop();
    return 0;
}
```

`glutReshapeFunc(reshape)` 同样把一个函数交给 GLUT 保存。不同之处在于，GLUT 调用它时会提供新的窗口宽度和高度。

后面的二维和三维示例会在 reshape 回调中同时设置视区和投影矩阵。这样窗口改变后，程序可以重新定义“世界坐标怎样映射到当前窗口”。

