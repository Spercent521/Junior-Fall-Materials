# 环境与兼容调整

2026-11-17 在第二项目重新编译、测试；不是沿用第一项目的历史测试结果。
当前 macOS 26.6.2，arm64，Apple Clang 21.0.0，C++17。
构建参数沿用第一项目已经使用的方式：

```make
CXX := xcrun clang++
CPPFLAGS := -DGL_SILENCE_DEPRECATION
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -Wno-deprecated-declarations -O2
LDLIBS := -framework OpenGL -framework GLUT
```

原文 Visual Studio / Win32 项目在 macOS 改用 Makefile；
`<gl/glut.h>` 改为 `<GLUT/glut.h>`。
`Windows.h`、`COLORREF`、`BYTE`、`RGB` 和颜色提取宏不作为依赖；
颜色直接传 `glColor3d`，几何算法只处理坐标数组。
保留传统兼容接口，不请求 Core Profile。
弃用警告抑制仅为适配课程旧接口，其他常用警告保留。

老师的程序框架用于说明窗口和回调，不直接原样编译：
其 Bresenham 例程没有完整处理负斜率，扫描转换例程对空数组、奇数交点及迭代器
有风险。第二实验不以重新实现第一实验的扫描转换为目标；
本项目自行计算裁剪结果，OpenGL 仅绘制线框、点及文字。
没有调用 OpenGL 裁剪来替代 Sutherland–Hodgman。
左右视区在一个窗口内展示每轮输入和输出，承担原框架两个窗口的对照职责；
老师原文没有把“双独立窗口”列为提交条件。

`gluOrtho2D` 只设置显示投影，`glViewport` 只设置显示区域。
独立练习 `04-opengl-observation` 使用 `glTranslated`、`glRotated`、
`glScaled`、矩阵栈、矩阵读取与 `glMultMatrixd` 对照 CPU 结果，
不用于绕过自行实现的变换练习。

报告编译使用 XeLaTeX、ctex、amsmath、booktabs、graphicx、listings、xurl 等标准包，
西文正文采用系统 Times New Roman，中文沿用 ctex 的 macOS 宋体/黑体配置，
不需要 shell-escape。Windows/Linux 若要复现图形程序，需另配 GLUT 和链接参数；
本次验证仅针对 macOS，不声称跨平台实测。
