# A.1 功能、流水线与基本语法

这里使用固定功能 OpenGL、GLU 与 GLUT 的兼容环境 . GL 负责图元、状态和绘制 , GLU 提供相机、透视等较高层操作 , GLUT 管窗口和事件 ; WGL 是 Windows 的上下文接口 , AUX 是早期辅助库 , 不是这段程序的必需依赖 . `glColor3f` 中 `gl` 指核心库 , `Color` 改颜色 , `3f` 表示三个浮点分量 . GL 的无符号短整数叫 `GLushort` , 不要从讲义的类型表推断所有平台上的 C `long` 都是 32 位 .

一条顶点命令不是直接给屏幕某一格着色 : 应用提交顶点和状态 , 顶点变换到观察系 , 投影、裁剪、映到视口 , 再光栅化成片元 , 通过深度等测试后才写入缓冲 . 观察、光照、纹理、混合等实际启用的状态决定同一几何可以产生怎样不同的像素 .

# A.2 程序实例

## A.2.1 绘制矩形

先 `glutInit` , 选择颜色与缓冲模式 , 设窗口尺寸 , 再创建窗口 , 此后才有可供 GL 设置的上下文 . 用 `glutDisplayFunc` 注册绘制回调 , 不是仅在 `main` 里画一次 ; 窗口暴露或请求刷新时 , 回调还要能重画 . 原例设白背景和正交窗口 $(0,0)$ 到 $(200,150)$ , 绘制时先清颜色缓冲 , 再设红色 , 调用 `glRectf(50,100,150,50)` . 在 $400\times300$ 窗口中 , 矩形跨度是 $200\times100$ 像素 . 单缓冲调用 `glFlush()` 提交命令 ; 双缓冲通常在后台画完后交换前后台 .

## A.2.2 绘制奥运五环

`glGenLists(1)` 申请一个显示列表编号 , `glNewList(id,GL_COMPILE)` 至 `glEndList()` 把绘图命令记录下来 , 随后 `glCallList(id)` 才重放 . 五次 `glutSolidTorus(0.5,20,15,50)` 使用相同管半径和环半径 , 改变颜色和累计位移形成不同环 . `ChangeSize` 更新视口与投影 , `Display` 在模型视图矩阵上从单位阵重画 , 否则渲染一帧留下的位移会在下一帧继续累积 . 五次位移和逐个环心见 [4.4.1 五环](./chap04-geometric-modeling.md) .

# A.3 在 OpenGL 中绘图

`glBegin(mode)` 与 `glEnd()` 之间依序给顶点 . 四个顶点 A、B、C、D 在 `GL_LINES` 下组成 AB、CD ; `GL_LINE_STRIP` 再连 BC ; `GL_LINE_LOOP` 还闭合 DA . `GL_POINTS` 各画一点 . `GL_TRIANGLES` 每三个点一面 ; `GL_TRIANGLE_STRIP` 每添一点与前两点成面 ; 扇形 `GL_TRIANGLE_FAN` 一直复用第一个点 . `GL_QUADS` 四点一面 , `GL_QUAD_STRIP` 每添一对点扩一个四边形 . 单个 `GL_POLYGON` 要求共面、凸且不自交 , 凹轮廓应先三角化 .

`glPointSize`、`glLineWidth` 设置后续点线属性 ; 线段点划可用 `glLineStipple` 的位模式及重复因子 . `glFrontFace` 规定正面绕序 , `glPolygonMode` 指定面按填充、线或点显示 , `glShadeModel` 的平滑指顶点颜色插值 , 不等于反走样 . 点线平滑与混合配合时 , 边缘样本的覆盖率可以成为透明度 : 红色覆盖蓝背景的四分之一 , 按源透明度混合得到 $(0.25,0,0.75)$ 而不是整格纯红 .

# A.4 二维观察与三维变换

视口 `glViewport(x,y,w,h)` 定义像素矩形 ; `gluOrtho2D(l,r,b,t)` 定义二维坐标窗口 ; 三维正交投影用 `glOrtho(l,r,b,t,n,f)` . `glFrustum(l,r,b,t,n,f)` 用近面的四条边和近远距离定义透视 , `gluPerspective(fovy,aspect,n,f)` 则用垂直视场角、宽高比和正的近远距离定义对称截锥 . `gluLookAt` 的三组三元数依次是眼点、注视点、向上参考方向 , 不是三个旋转角 .

下面的补充程序把回调、矩阵栈、观察与投影放在一次绘制中 . 画面是蓝色中心球和绕它旋转的红色小球 , 用来练习课堂提及的 "原子旋转" 机制 , 不是该课堂程序的源码 .

```cpp
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

float angle = 0;
void reshape(int w, int h) {
    if (h < 1) h = 1;
    if (w < 1) w = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45, double(w) / h, 1, 30);
    glMatrixMode(GL_MODELVIEW);
}
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(0, 3, 7, 0, 0, 0, 0, 1, 0);
    glColor3f(0.2f, 0.4f, 1);
    glutSolidSphere(0.7, 24, 16);
    glPushMatrix();
    glRotatef(angle, 0, 1, 0);
    glTranslatef(2, 0, 0);
    glScalef(0.3f, 0.3f, 0.3f);
    glColor3f(1, 0.2f, 0.1f);
    glutSolidSphere(1, 24, 16);
    glPopMatrix();
    glutSwapBuffers();
}
void tick(int) {
    angle += 2;
    if (angle >= 360) angle -= 360;
    glutPostRedisplay();
    glutTimerFunc(16, tick, 0);
}
int main(int argc, char **argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(500, 400);
    glutCreateWindow("Orbit");
    glClearColor(1, 1, 1, 1);
    glEnable(GL_DEPTH_TEST);
    glutReshapeFunc(reshape);
    glutDisplayFunc(display);
    glutTimerFunc(16, tick, 0);
    glutMainLoop();
    return 0;
}
```

顶点实际经历缩小、移到距原点 2 个单位处、再绕中心公转 ; 交换平移和旋转的调用 , 球心就不会按同样的轨道运动 . `glPopMatrix()` 恢复的是当前栈顶矩阵 , 不恢复颜色 . 要改为正交观察 , 可在 `reshape` 的同一个位置以 `glOrtho(-3.0*w/h,3.0*w/h,-3,3,1,30)` 代替透视调用 ; 远处的球不再因距离更远而缩小 .
