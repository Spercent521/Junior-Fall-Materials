本专题通过固定功能 OpenGL 的程序实例 , 说明一个图形程序怎样从窗口创建走到最终像素 . 程序提交的顶点不会立即变成屏幕颜色 , 而是依次经过状态设置、模型与观察变换、投影、裁剪、光栅化和深度测试 .

# A.1 OpenGL 图形软件包

## A.1.1 OpenGL 的职责

OpenGL 负责描述图元、设置绘制状态并执行图形流水线 . 它不负责创建操作系统窗口 , 也不负责处理全部键盘和鼠标事件 .

常见组件的职责是 :

- **OpenGL** : 顶点、图元、颜色、矩阵和绘制状态 ;
- **GLU** : 提供正交投影、透视投影和相机等较高层辅助函数 ;
- **GLUT** : 创建窗口、注册回调和进入事件循环 ;
- **操作系统接口** : 创建实际的图形上下文 .

一条顶点命令只是向流水线提交一个顶点 . 顶点还要经过矩阵变换、投影、裁剪和光栅化 , 最后才可能写入颜色缓冲 .

## A.1.2 OpenGL 的基本语法

OpenGL 函数名通常包含库前缀、功能名称和参数类型后缀 . 例如 :

```c
glColor3f(1.0f, 0.0f, 0.0f);
```

`gl` 表示 OpenGL 函数 , `Color` 表示设置颜色 , `3f` 表示三个 `float` 参数 , 分别对应红、绿、蓝分量 .

OpenGL 的状态会持续影响后续绘制 . 例如调用 `glColor3f` 后 , 颜色状态会保持为新值 , 直到程序再次修改它 . 矩阵、颜色、线宽、面模式和深度测试都属于可能持续生效的状态 .

# A.2 OpenGL 程序实例

## A.2.1 窗口管理

一个基本程序需要完成以下工作 :

1. 初始化 GLUT ;
2. 选择颜色缓冲、双缓冲和深度缓冲 ;
3. 设置窗口初始大小 ;
4. 创建窗口 ;
5. 注册窗口大小变化和显示回调 ;
6. 进入事件循环 .

窗口创建以后 , 程序才拥有可以使用的 OpenGL 上下文 . 绘图代码通常写在显示回调中 , 因为窗口暴露、缩放或系统请求刷新时 , 程序需要重新绘制整帧 .

## A.2.2 绘制矩形

下面的代码使用二维正交观察窗口绘制一个矩形 :

```c
void ChangeSize(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, 200, 0, 150);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void Display(void) {
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(1.0f, 0.0f, 0.0f);
    glRectf(50.0f, 100.0f, 150.0f, 50.0f);
    glFlush();
}
```

程序在 `ChangeSize` 中完成观察设置 :

- `glViewport` 指定结果写入窗口的哪个像素矩形 ;
- `glMatrixMode(GL_PROJECTION)` 选择投影矩阵 ;
- `glLoadIdentity` 清除旧投影 ;
- `gluOrtho2D(0, 200, 0, 150)` 把二维坐标窗口设为宽 200、高 150 ;
- 最后切回 `GL_MODELVIEW` , 避免后续模型变换误改投影矩阵 .

`glRectf(50,100,150,50)` 给出矩形的两个对角坐标 , 不是 "左下角加宽高" . 在坐标窗口中 , 矩形横向范围是 $[50,150]$ , 纵向范围是 $[50,100]$ .

如果视区为 $400\times300$ , 横向坐标按比例放大 2 倍 , 纵向坐标也按比例放大 2 倍 . 因此矩形在设备上的宽度为 200 像素 , 高度为 100 像素 .

## A.2.3 绘制奥运五环

五环程序重复绘制同一种环形图元 , 但每次改变颜色和位置 . 重复绘制时 , 程序必须注意矩阵状态会累积 .

```cpp
void drawRing(float x, float r, float g, float b) {
    glPushMatrix();
    glTranslatef(x, 0.0f, 0.0f);
    glColor3f(r, g, b);
    glutSolidTorus(0.5, 20.0, 15, 50);
    glPopMatrix();
}
```

`glPushMatrix` 保存当前模型视图矩阵 . `glTranslatef` 只影响这一个环 . `glPopMatrix` 恢复绘制该环之前的矩阵 , 因此下一个环仍从共同的父坐标系开始 .

`glPopMatrix` 只恢复矩阵 , 不恢复颜色状态 . 因此每次绘制环时都要重新设置颜色 .

如果不使用压栈和弹栈 , 而是连续调用多个平移 , 第二个平移会叠加在第一个平移之后 . 此时传入的不是 "相对世界原点的位置” , 而是“相对于当前坐标系的位移" .

# A.3 在 OpenGL 中绘图

## A.3.1 图元模式

`glBegin(mode)` 和 `glEnd()` 之间提交的顶点 , 会按照 `mode` 组合成不同图元 .

常用模式包括 :

- `GL_POINTS` : 每个顶点生成一个点 ;
- `GL_LINES` : 每两个顶点生成一条独立线段 ;
- `GL_LINE_STRIP` : 相邻顶点依次连接成折线 ;
- `GL_LINE_LOOP` : 连接成闭合折线 ;
- `GL_TRIANGLES` : 每三个顶点生成一个三角形 ;
- `GL_TRIANGLE_STRIP` : 复用前两个顶点连续生成三角形 ;
- `GL_TRIANGLE_FAN` : 固定第一个顶点 , 连接后续顶点生成三角形 .

同一组顶点在不同模式下会产生不同图形 , 原因是模式规定了 "哪些顶点属于同一个图元" , 而不是顶点坐标发生了变化 .

## A.3.2 多边形面

`GL_POLYGON` 将一组顶点解释为一个多边形面 . 为了保证结果可靠 , 顶点通常应共面、按一致方向排列 , 并且多边形不能自交 . 复杂凹多边形通常应先三角化 , 再提交三角形 .

面顶点的绕序还会影响正面和背面判断 . 程序可以使用 `glFrontFace` 指定哪种绕序表示正面 , 再通过背面剔除减少不需要绘制的面 .

## A.3.3 图元属性

属性状态控制后续图元如何显示 :

- `glPointSize` 设置点大小 ;
- `glLineWidth` 设置线宽 ;
- `glLineStipple` 设置点划线模式 ;
- `glPolygonMode` 设置面以填充、线框或点显示 ;
- `glShadeModel` 设置颜色在顶点之间采用平面插值还是平滑插值 .

这些属性不会改变图元的几何坐标 , 只改变光栅化和显示方式 .

## A.3.4 OpenGL 中的反走样

像素只能保存离散颜色 , 斜线边缘通常只覆盖像素的一部分 . 如果程序把边缘像素完全设为前景色 , 线条会出现锯齿 .

反走样会根据像素覆盖程度或采样结果调整边缘颜色 . 边缘像素覆盖面积越小 , 前景颜色所占比例越低 ; 与背景混合后 , 边缘看起来更平滑 .

反走样需要和混合等状态配合 . `glShadeModel(GL_SMOOTH)` 只是插值顶点颜色 , 不等于自动开启几何边缘反走样 .

# A.4 OpenGL 中的二维观察和三维变换

## A.4.1 视口、投影和模型视图

OpenGL 将观察相关操作分为不同部分 :

- `glViewport(x,y,w,h)` 指定像素视区 ;
- 投影矩阵指定观察空间 ;
- 模型视图矩阵指定物体变换和观察者变换 .

二维正交投影使用 :

```c
gluOrtho2D(left, right, bottom, top);
```

三维正交投影使用 :

```c
glOrtho(left, right, bottom, top, near, far);
```

透视投影可以使用 :

```c
glFrustum(left, right, bottom, top, near, far);
gluPerspective(fovy, aspect, near, far);
```

`gluLookAt` 用眼点、注视点和向上参考方向建立观察坐标系 :

```c
gluLookAt(eyeX, eyeY, eyeZ,
          centerX, centerY, centerZ,
          upX, upY, upZ);
```

这三个参数组不是三个旋转角 , 而是三个空间点或方向向量 .

## A.4.2 矩阵操作

`glMatrixMode` 选择当前矩阵栈 :

```c
glMatrixMode(GL_PROJECTION);
glMatrixMode(GL_MODELVIEW);
```

`glLoadIdentity` 把当前矩阵重置为单位矩阵 . `glLoadMatrix*` 用新矩阵替换当前矩阵 ; `glMultMatrix*` 则把给定矩阵与当前矩阵相乘 .

`glPushMatrix` 保存当前矩阵 , `glPopMatrix` 恢复保存的矩阵 . 程序可以用它表示父子层次 :

1. 父物体先设置共同变换 ;
2. 子物体压栈 ;
3. 子物体附加自己的局部变换并绘制 ;
4. 弹栈后恢复父物体状态 .

矩阵调用顺序会影响最终结果 . OpenGL 的列向量约定与本项目二维、三维笔记前面使用的行向量约定在书写形式上不同 , 阅读代码时必须先确认矩阵和顶点的乘法方向 , 再判断哪个变换先作用 .

## A.4.3 一个完整的三维观察流程

下面的程序展示窗口、相机、投影、矩阵堆栈和深度测试如何配合 :

```cpp
float angle = 0.0f;

void reshape(int w, int h) {
    if (h < 1) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0, double(w) / h, 1.0, 30.0);
    glMatrixMode(GL_MODELVIEW);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0, 3, 7, 0, 0, 0, 0, 1, 0);

    glColor3f(0.2f, 0.4f, 1.0f);
    glutSolidSphere(0.7, 24, 16);

    glPushMatrix();
    glRotatef(angle, 0, 1, 0);
    glTranslatef(2, 0, 0);
    glScalef(0.3f, 0.3f, 0.3f);
    glColor3f(1.0f, 0.2f, 0.1f);
    glutSolidSphere(1.0, 24, 16);
    glPopMatrix();

    glutSwapBuffers();
}
```

蓝色球在世界原点 . 红色球先在自己的局部坐标中缩小 , 再根据当前矩阵被放置到旋转轨道上 . `glPushMatrix` 保证红球的旋转、平移和缩放不会影响后续物体 .

每帧开始时同时清除颜色缓冲和深度缓冲 . 定时器只更新 `angle` 并请求重绘 , 真正的绘制仍在 `display` 回调中完成 . 因此窗口重新暴露时 , 程序可以根据当前角度重新生成完整画面 .
