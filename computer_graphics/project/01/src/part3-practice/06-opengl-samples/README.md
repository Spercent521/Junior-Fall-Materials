# OpenGL 教材示例验证

教材示例源文件位于 `res/OpenGL-sample`。这些文件按照 Windows
头文件和库配置编写，不能直接作为 macOS 的统一构建目标。

本目录的 Makefile 会在 `build/migrated/` 生成临时 macOS 适配副本，
不会修改 `res/OpenGL-sample` 中的原始教材文件。适配内容包括：

```cpp
#include <gl/glut.h>
```

替换为：

```cpp
#include <GLUT/glut.h>
```

并使用项目现有的 macOS 链接参数：

```text
-framework OpenGL -framework GLUT
```

同时移除 Windows 专用头文件，并把旧式 `void main` 改为标准 C++ 的
`int main`。

## 验证结果

2026-11-13 在 macOS 26.6.2、Apple M1、Apple Clang 21.0.0 环境下：

- 15/15 个示例完成 macOS 适配并成功编译、链接；
- `chap2-1`、`chap3-1`、`chap3-2`、`chap3-3`、`chap4-1`、`chap4-2`、
  `chap5-12`、`chap6-2`、`chap7-1`、`chap8-1`、`chap8-2`、`chap8-4`、
  `chap9-1`、`chap9-2`、`chap10-1` 均可生成可执行文件；
- 直接批量创建 GLUT 窗口时，除 `chap7-1` 外示例出现
  `GLUT Fatal Error: out of memory`。项目独立环境测试仍能成功创建窗口并
  读取 OpenGL 像素，因此该问题属于教材示例的旧式 GLUT 初始化/窗口兼容性，
  不是编译器或 OpenGL 链接失败；
- 示例源文件中保留了旧编码中文字符串，Clang 会给出编码警告，但不影响编译。

## 命令

```sh
cd /Users/zelong/Desktop/class/computer_graphics/project/01/src/part3-practice/06-opengl-samples
make
make run-chap2-1
```

`make run-chap2-1` 需要在 macOS 图形桌面中运行。教材示例可能持续进入
GLUT 事件循环，使用窗口关闭操作退出。
