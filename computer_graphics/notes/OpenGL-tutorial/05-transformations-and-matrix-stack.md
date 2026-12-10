# 5. 变换和矩阵堆栈

如果所有物体都直接使用世界坐标，多个物体的绘制会很难组织。OpenGL 通过当前模型视图矩阵把物体的局部坐标变换到观察坐标中，并用矩阵堆栈保存和恢复局部变换。

## 模型变换和观察变换

模型变换回答“物体在场景中的什么位置、朝向和大小”。常见操作包括：

```cpp
glTranslatef(x, y, z);
glRotatef(angle, x, y, z);
glScalef(sx, sy, sz);
```

观察变换回答“观察者从哪里看场景”。固定功能 OpenGL 通常用 `gluLookAt` 建立观察坐标系：

```cpp
gluLookAt(
    eyeX, eyeY, eyeZ,
    centerX, centerY, centerZ,
    upX, upY, upZ
);
```

第一组参数是观察者位置，第二组是注视点，第三组是向上的参考方向。它们不是三个旋转角。

OpenGL 把模型变换和观察变换统一放在模型视图矩阵中：

```cpp
glMatrixMode(GL_MODELVIEW);
glLoadIdentity();
```

每帧开始时重置模型视图矩阵，可以避免上一帧或前一个场景状态继续影响当前绘制。

## 变换会累积

下面的代码先把第一个球移动到 `(10, 0, 0)`，再把当前坐标系移动到 `(10, 10, 0)` 绘制第二个球：

```cpp
glMatrixMode(GL_MODELVIEW);
glLoadIdentity();

glTranslatef(10.0f, 0.0f, 0.0f);
drawSphere();

glTranslatef(0.0f, 10.0f, 0.0f);
drawSphere();
```

第二次平移是在第一次平移之后继续进行的。因此第二个球的位置不是单独由第二个 `glTranslatef` 决定，而是由当前已经累积的矩阵决定。

这正是矩阵堆栈有用的地方：绘制一个子物体前保存当前矩阵，绘制结束后恢复父坐标系。

## 用 `glPushMatrix` 隔离物体

```cpp
glMatrixMode(GL_MODELVIEW);
glLoadIdentity();

drawBaseObject();

glPushMatrix();
glRotatef(angle, 0.0f, 1.0f, 0.0f);
glTranslatef(2.0f, 0.0f, 0.0f);
glScalef(0.3f, 0.3f, 0.3f);
drawChildObject();
glPopMatrix();

drawAnotherObject();
```

`glPushMatrix` 保存当前模型视图矩阵，`glPopMatrix` 恢复最后一次保存的矩阵。子物体的旋转、平移和缩放不会继续影响 `drawAnotherObject`。

这可以表示简单的父子关系：

1. 父物体设置共同变换；
2. 子物体压入当前矩阵；
3. 子物体附加自己的局部变换并绘制；
4. 子物体弹出矩阵；
5. 回到父物体的坐标系。

矩阵堆栈只保存矩阵，不会自动恢复颜色、线宽或其他状态。一个函数如果依赖某个颜色，就应在绘制时明确设置颜色。

## 一个奥运五环例子

与其连续累积五次平移，可以把每个环的绘制写成独立函数：

```cpp
void drawRing(float x, float r, float g, float b)
{
    glPushMatrix();
    glTranslatef(x, 0.0f, 0.0f);
    glColor3f(r, g, b);
    glutSolidTorus(0.5, 20.0, 15, 50);
    glPopMatrix();
}

void display()
{
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    drawRing(-40.0f, 0.0f, 0.0f, 1.0f);
    drawRing(  0.0f, 0.0f, 0.0f, 0.0f);
    drawRing( 40.0f, 0.0f, 1.0f, 0.0f);

    glFlush();
}
```

每个环都从相同的父坐标系开始。`glPopMatrix` 不会恢复颜色，所以 `drawRing` 在每次绘制时重新设置颜色。

