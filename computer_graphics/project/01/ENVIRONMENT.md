# macOS 实验环境

本目录使用 C++17、Xcode 的 Apple Clang，以及 macOS 自带的 OpenGL、GLU、GLUT 框架。
不需要复制作业文档中的 Windows `.dll`、`.lib` 文件，也不需要安装 XQuartz、FreeGLUT 或 CMake。
目前只提供环境测试，不包含实验算法或报告答案。

## 本机验证结果

2026-11-12 已在本机通过 `make` 和 `make check`：

- macOS 26.6.2，Apple M1，arm64。
- Apple Clang 21.0.0。
- OpenGL 2.1 Metal - 90.5，GLU 1.3 MacOSX。
- 中心像素 RGB 为 255 0 0，背景像素 RGB 为 255 255 255。
- 测试输出 `PASS`，退出码为 0。

## 编译和运行

在终端执行：

```sh
cd /Users/zelong/Desktop/class/computer_graphics/project/01
make
make check
make run
```

`make check` 创建测试窗口，绘制白底红色矩形，读取中心和背景像素。
成功时输出 `PASS`，窗口随后自动关闭；失败时返回非零退出码。
`make run` 保留窗口，按 Esc 或 q 退出。
窗口测试需要在已登录的 macOS 图形桌面中运行。

## 与作业示例的差异

macOS 使用：

```cpp
#include <GLUT/glut.h>
```

替换文档中的 `#include <gl/glut.h>`。链接参数使用：

```sh
-framework OpenGL -framework GLUT
```

GLU 包含在 OpenGL 框架中。保留传统兼容上下文，以支持作业使用的
`glBegin`、`glVertex2i`、`glMatrixMode` 和 `gluOrtho2D` 等接口。
不要为这些示例请求 Core Profile。

Apple 已将 OpenGL 标记为弃用；本项目为了兼容课程接口继续使用，
编译参数只屏蔽系统弃用提示，保留其他常见编译警告。
这不意味着安装失败，也不代表适用于现代 OpenGL 的所有功能。

新增算法源文件后，需要相应调整 Makefile 的目标及源文件列表。
