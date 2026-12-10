# 3. 绘制第一个二维图形

窗口建立以后，程序还需要解决一个问题：坐标 `(50, 100)` 应该对应窗口中的哪个位置？OpenGL 通过投影矩阵定义可见的坐标范围，再通过视区把结果映射到窗口像素。

## 设置二维观察窗口

`gluOrtho2D` 建立一个二维正交观察窗口：

```cpp
glMatrixMode(GL_PROJECTION);
glLoadIdentity();
gluOrtho2D(0.0, 200.0, 0.0, 150.0);
```

四个参数依次表示左、右、下、上边界。上面的设置让可见二维坐标范围为：

$$
[0,200]\times[0,150].
$$

`glMatrixMode(GL_PROJECTION)` 选择投影矩阵，后续矩阵操作会修改投影设置。`glLoadIdentity` 把当前投影矩阵重置为单位矩阵，避免新的投影叠加到旧设置上。

设置完投影后，通常切回模型视图矩阵：

```cpp
glMatrixMode(GL_MODELVIEW);
glLoadIdentity();
```

这样后续对物体做平移或旋转时，不会误修改投影矩阵。

## 矩形程序

下面的程序在二维坐标窗口中绘制红色矩形：

```cpp
#include <GL/glut.h>

void reshape(int width, int height)
{
    if (height < 1) {
        height = 1;
    }

    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 200.0, 0.0, 150.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void display()
{
    glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(1.0f, 0.0f, 0.0f);
    glRectf(50.0f, 100.0f, 150.0f, 50.0f);

    glFlush();
}

int main(int argc, char** argv)
{
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(400, 300);
    glutCreateWindow("2D rectangle");

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMainLoop();
    return 0;
}
```

`glClearColor` 设置清屏时使用的背景颜色。它只修改背景颜色状态，不会立刻填充窗口；真正清空颜色缓冲的是 `glClear(GL_COLOR_BUFFER_BIT)`。

`glColor3f` 设置后续图元的当前颜色。`glRectf(x1, y1, x2, y2)` 使用两个对角点定义矩形，因此这里的矩形范围是：

$$
[50,150]\times[50,100].
$$

它不是“左下角加宽高”的参数形式。

## 视区和坐标映射

`glViewport(0, 0, width, height)` 指定结果写入窗口中的哪个像素矩形。这里的四个参数分别是视区左下角的像素坐标、视区宽度和视区高度。

如果坐标窗口宽度为 200，而窗口宽度为 400，那么横向坐标大致会放大两倍。坐标窗口的纵横比和窗口视区的纵横比不一致时，图形可能被拉伸。三维示例会在设置投影时考虑这个问题。

