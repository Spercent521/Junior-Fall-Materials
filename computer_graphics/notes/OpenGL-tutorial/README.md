# OpenGL Tutorial

这是一套基于固定功能管线 OpenGL 和 GLUT 的入门教程。读者默认已经理解变量、条件、循环和普通函数，但没有系统写过 OpenGL 程序。

教程围绕一个问题展开：程序提交的顶点，怎样经过窗口管理、坐标变换、裁剪和光栅化，最后成为窗口中的像素。

## 阅读路线

| 顺序 | 文件 | 这一章解决的问题 |
| --- | --- | --- |
| 1 | [01-opengl-program.md](./01-opengl-program.md) | OpenGL、GLU、GLUT 分别负责什么，绘图程序的整体流程是什么 |
| 2 | [02-window-and-callback.md](./02-window-and-callback.md) | 怎样创建窗口，并让程序在需要重绘时调用自己的绘图函数 |
| 3 | [03-first-2d-drawing.md](./03-first-2d-drawing.md) | 怎样设置二维坐标并绘制第一个矩形 |
| 4 | [04-primitives-and-state.md](./04-primitives-and-state.md) | 顶点怎样组成点、线和多边形，OpenGL 状态怎样影响后续图元 |
| 5 | [05-transformations-and-matrix-stack.md](./05-transformations-and-matrix-stack.md) | 怎样移动、旋转和缩放物体，以及怎样隔离不同物体的变换 |
| 6 | [06-view-and-projection.md](./06-view-and-projection.md) | 视区、二维观察窗口、正交投影和透视投影怎样配合 |
| 7 | [07-cs-algorithm.md](./07-cs-algorithm.md) | 怎样把 Cohen–Sutherland 编码裁剪写成一个可复用的程序例子 |
| 8 | [08-complete-3d-example.md](./08-complete-3d-example.md) | 怎样把窗口、相机、投影、深度测试和三维绘图组合起来 |

## 代码约定

示例使用 C++ 语法和 GLUT 风格接口。不同系统可能使用不同的 GLUT 兼容库和头文件路径，但这不改变示例要说明的 OpenGL 调用关系。

教程中的 OpenGL 函数属于固定功能接口。它们通过修改当前状态或当前矩阵，影响之后提交的图元。阅读代码时应特别留意：

- 当前选择的是投影矩阵还是模型视图矩阵；
- 当前颜色、线宽、面模式等状态是什么；
- 当前矩阵是否已经包含了前一个物体的变换；
- 绘制完成后是否需要刷新单缓冲，或交换双缓冲。

