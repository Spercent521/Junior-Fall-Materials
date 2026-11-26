# 实验二 二维图形变换与观察

正式任务是教材 p172 T6.15：自行实现 Sutherland–Hodgman，
按每条窗口边界画出裁剪结果，标明有序输入、输出顶点，并用程序验证。
题图来自原始 DOCX，不使用实验一的数据或结论。

当前已具备各项练习、正式任务、数值验证和实际渲染图。
教材 OpenGL 例子的具体页码/源码、人工交互确认及线上提交仍未完成，
详见 [验收清单](docs/acceptance.md)。报告允许 PDF，原文没有强制 Word。

## 目录

```text
src/common/                              自行实现的矩阵、裁剪算法与显示辅助
src/part3-practice/01-transform/           矩阵变换练习
src/part3-practice/02-line-polyline/       点、三种线裁剪及任意折线裁剪
src/part3-practice/03-weiler-atherton/     双边裁剪尝试
src/part3-practice/04-opengl-observation/  OpenGL 接口对照（非指定教材例子）
src/part4-task/01-sutherland-hodgman/      T6.15 正式任务
src/verification/                        不依赖窗口的独立验证程序
docs/assignment/                         未改动的老师原始要求
docs/report/                             report.tex、report.pdf、assets/
docs/results/                            本次真实文本日志与证据说明
submission/                              指定名称的 PDF 和 ZIP
```

## 环境

macOS；Xcode Command Line Tools 或 Xcode；Apple Clang；GNU Make；
系统 OpenGL/GLU/GLUT 框架。报告另需含 `ctex` 的 TeX Live/MacTeX、
XeLaTeX、中文字体（本机采用 ctex 的 macOS 字体配置）。
打包和解压复现使用 Python 3 标准库，不依赖额外 Python 包。

```sh
xcrun clang++ --version
make -j4
make check
make run
```

所有命令均在本项目根目录执行。首次缺少编译器时，按 macOS 提示安装
Command Line Tools；本项目不会自动安装。窗口程序需要已登录的图形桌面。
本次环境版本及 Windows 兼容调整见 [环境说明](docs/environment.md)。
不需要 Windows 的 DLL、LIB、`Windows.h`、XQuartz 或 FreeGLUT。

## 正式任务

`make run` 打开左右对照窗口。左边为本轮输入，右边为输出；
绿色为裁剪窗口，红色为当前裁剪线，灰色为裁去前的轮廓，蓝色为本轮结果。
底部按列从上到下列出有序顶点，闭合边为末点到首点。

- `0`：原图与最终结果；`1`、`2`、`3`、`4`：左、下、右、上四轮。
- `n` 或空格：下一轮；`p`：上一轮；`r`：回到总览。
- `q` 或 Esc：退出。窗口调整尺寸时保持坐标等比例；最小布局为 720×600。

```sh
make trace
make -C src/part4-task/01-sutherland-hodgman run
make -C src/part4-task/01-sutherland-hodgman check
```

`trace` 在终端输出每条边的内外分类、发出的顶点及每轮有序输出。
输入为 A(4,1)、B(5,4)、C(8,1)、D(6,8)、E(1,5)，窗口为 [2,6]×[2,6]。
边界上的点保留；左、下、右、上是本项目约定的处理顺序。
完整手算见 [推导](docs/derivation.md)。

## 各项练习

每个实验目录都支持 `make`、`make run`、`make check`、
`make check-window`、`make clean`；公共构建规则只维护一份。

| 目录（位于 `src/part3-practice/`） | 交互 |
| --- | --- |
| `01-transform` | `0`～`9` 选择平移、缩放、旋转、关于 x/y/原点反射、错切、参考点旋转、任意方向反射、坐标系变换；`n`/空格切换；`r` 复位 |
| `02-line-polyline` | `1` 编码裁剪；`2` 中点裁剪；`3` Liang–Barsky；`4` 点裁剪；`n`/空格切换；`r` 复位 |
| `03-weiler-atherton` | `n`/空格切换双区域案例和完全在内案例；`r` 复位 |
| `04-opengl-observation` | `v` 切换观察范围；`r` 复位；左为 CPU 矩阵结果，右为 OpenGL 结果 |

所有练习均用 `q` 或 Esc 退出。例如：

```sh
make -C src/part3-practice/02-line-polyline run
```

“任意折线”指算法接受任意长度的顶点数组，逐段裁剪并输出分离的可见段列；
演示窗口采用固定案例，修改案例时只改该练习的顶点数组。
矩阵、裁剪不调用现成几何处理库或 OpenGL 裁剪接口。
Weiler–Atherton 是一般位置下的尝试：支持简单多边形、矩形窗口和多个分离输出；
不支持孔洞、自交、共线重合、顶点/窗口角点接触，后两类接触显式报错。
中点裁剪是近似方法，终止容差为世界坐标 `1e-7`，临界输出可在边界邻域内，
不声称与解析裁剪逐位相同。

## 验证与证据

```sh
make check
make check-window
make evidence
```

`check` 不开窗口，使用手算分数、已知点、逆变换、独立奇偶包含判定、
三种线裁剪交叉对照、边界与分离区域案例。
`check-window` 创建真实 OpenGL 上下文，读回像素、检查错误及 OpenGL 矩阵；
其中脚本调用键盘回调不等于人工键盘测试。
窄窗口会受本机桌面高度限制，日志记录的是实际尺寸，不是请求尺寸。

`evidence` 逐轮真实运行正式程序，读取帧缓冲为 PPM，再用 macOS `sips`
无损转为 `docs/report/assets/stage-1.png`～`stage-4.png`。
这四张是运行画面，不是示意图，也不是带标题栏的桌面截屏。
此命令会更新这四张可再生成的运行图，不改原始题图和校徽。

本次输出位于 [证据目录](docs/results/README.md)。
若平台要求桌面窗口截图而不接受帧缓冲图，请按
[人工检查步骤](docs/manual-check.md) 补四张截图；不需要终端截图。
没有声称已完成人工拖动、按键检查或线上作业上传。

## 报告与提交

```sh
make report
make package
make verify-package
```

`report` 运行三次 XeLaTeX 更新目录、引用和书签，输出 `docs/report/report.pdf`；
LaTeX 中间文件只放 `build/report/`。
正式报告仅围绕原文“四、提交报告及要求”的 p172-T6.15，
严格采用实验目的、实验原理、实验步骤及源码、实验结果及分析四部分。
附录直接引用 `src/` 中的正式程序、必要几何定义、显示辅助及相关构建文件，
不收录配套练习；练习源码与状态仍保留在项目和验收清单中，不作为正式报告缺项。
校徽沿用实验一，报告不填写未知学院、教师和实验日期。

`package` 在 `submission/` 生成：

```text
191242-20241003223-孙泽龙.pdf
191242-20241003223-孙泽龙.zip
```

ZIP 为单一项目目录，含全部实验源码、Makefile、报告源码与图、
原始要求、说明及文本证据，不含可执行文件、缓存、私密配置或 ZIP 本身。
ZIP 内 `MANIFEST.sha256` 供逐文件校验。
`verify-package` 检查 CRC 和清单，从临时解压副本重新编译全部实验、
执行数值测试、强制编译报告，并检查报告无未定义引用及严重溢出。
日志保存在 `docs/results/package-validation.txt`。
验证后的日志不自动反写旧 ZIP；更新文档或证据后再次 `make package`。

```sh
make clean
```

清理仅删除本项目构建目录，保留报告、真实 PNG、文本证据和提交文件。
本项目未初始化 Git，也未提交或推送。
