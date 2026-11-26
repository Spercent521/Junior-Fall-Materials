# 数学建模第三次上机

孙泽龙，20241003223，191242。三题分别为彩电生产优化与灵敏度、KKT 二次规划、
有向最小费用路线。原始题目未规定强制 Word，采用可编辑 LaTeX 与 PDF。

## 目录

| 路径 | 职责 |
| --- | --- |
| `docs/assginment/` | 原始 DOCX，保留已有目录拼写与原件 |
| `docs/solution_notes.md` | 题意、建模口径与证据说明 |
| `docs/latex/` | 报告、必要原图和校徽；生成表格在 `generated/` |
| `src/solve.py`、`src/verify.py` | 实际求解、独立校验与回归测试 |
| `results/data/` | 必要输入与可再生成的结构化结果 |
| `results/logs/` | 本次真实运行文本输出、环境版本 |
| `results/screenshots/` | 用户补充的真实终端截图及操作说明 |
| `results/figures/` | 可再生成结果图，非截图 |
| `scripts/` | 材料生成、报告编译、提交打包 |
| `submission/` | 已含三题真实终端截图的 PDF 与提交 ZIP |

## 环境准备

Python 3.12 或更高版本；依赖见 `requirements.txt`。
报告需要 XeLaTeX、latexmk 及 ctex、algorithm2e、listings 等常用 TeX 包。
项目已保留必要原图，正常重跑不需再次提取。
只有缺少原图时，素材脚本需要 Inkscape 导出 WMF 公式，
以及 LibreOffice、Poppler 导出原路线图（本机 Inkscape 的 EMF 导入会崩溃）。
字体优先采用宋体、Times New Roman 与 Menlo，缺失时自动使用 TeX 自带替代字体。

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements.txt
```

实际执行版本记录于 `results/logs/environment.json`，不依赖本机绝对路径。
若使用其他环境，可设置 `PYTHON` 为其解释器路径。

## 求解与验证

在项目根目录执行：

```bash
.venv/bin/python src/solve.py
.venv/bin/python src/verify.py
```

核心程序定位输入时相对自身文件查找项目目录，也可从其他目录运行。
`--part 1`、`--part 2`、`--part 3` 控制显示对应题目的完整输出。
`solve.py` 更新 `solutions.json`；`verify.py` 不覆盖原件。
完整日志及图片由 `.venv/bin/python scripts/make_materials.py` 重新生成。
重跑会更新同名生成结果与运行日志；需要保留某次运行证据时先另行归档。

## 关键结果

| 题目 | 结果 | 核验 |
| --- | --- | --- |
| 1 | 整数产量 4735、7043；利润 553641.025 美元/年 | 33901 个第一维整数取值的条件全枚举、有理数目标值、连续上界 |
| 2 | `(955/27,1745/27)`；最大值 `598205/54` | 精确 KKT、SLSQP、三条可行域边的一维优化 |
| 3 | `v1→v3→v2→v5→v8`；费用 12 | 14 条简单路径穷举、Bellman-Ford、距离势函数下界 |

第一题采用建议售价为零销量截距的线性均价模型、产量等于销量；
给出连续和整数解，分别扰动两种基准售价与固定成本 ±10%。
另一种“第一台为建议售价”的解释及停产口径见建模笔记，整数生产建议不变。
第二题严格保持连续变量。第三题按有向图处理，不允许反向通行，
不要求访问全部地点，节点 v9 从起点不可达。

## 编译与打包

```bash
# 一键求解、验证、生成素材、编译 PDF 并检查 ZIP
bash scripts/submit.sh

# 只编译（已有生成表格、日志和素材时）
bash scripts/build_report.sh --report-only

# 只打包
.venv/bin/python scripts/package_submission.py
```

输出为 `submission/数学建模第三次上机报告_孙泽龙_20241003223.pdf`
及 `submission/project-03_提交材料.zip`。
PDF 目录页用罗马数字，正文从 1 开始，封面无页码。
附录使用 `lstinputlisting` 直接引用 `src/` 与 Python 辅助脚本，不重复保存源码。

打包程序采用允许列表，包含原题、源码、必要数据、笔记、素材、日志、结果图、
三题真实截图、PDF 和复现脚本；不包含虚拟环境、缓存、旧版或 ZIP 本身。
完成后校验 ZIP CRC、临时解包字节一致性及关键引用文件。
解压到新目录后可直接执行上述命令；`--report-only` 不要求 Inkscape。

## 真实终端截图

用户已提供三题真实终端截图，原始 PNG 保存于 `results/screenshots/`，
未裁切、重绘或修改输出。报告直接引用原图，保留命令、完整相关输出及结束提示符。
截图数值与既有结果一致，但截图和文本日志来自不同次运行。
图片未显示运行时间，不将文件时间作为实际运行时间。

如以后更换截图，按 `results/screenshots/README.md` 操作，再执行
`bash scripts/build_report.sh --report-only` 和打包命令。

## 版本管理与清理

未初始化 Git、未提交、未推送。`.gitignore` 保留原题、输入、源码、校徽、
原图、真实截图和文本日志，忽略最终产物、生成图、生成表格及计算结果、
虚拟环境和 Python/LaTeX 缓存，屏蔽常见密钥及私有配置。
校验图片和编译缓存仅用于检查；删除本次 `.build/` 不影响已有源文件或最终 PDF。
不要用全目录清理命令删除原材料或历史工作。
