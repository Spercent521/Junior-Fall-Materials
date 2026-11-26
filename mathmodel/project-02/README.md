# 数学建模第二次上机作业

三道题分别为装货优化、车间比赛安排和旅行商问题。报告包含建模分析、符号、公式、算法伪代码、实际终端截图及完整代码附录。

## 提交文件

- `submission/数学建模第二次上机报告_孙泽龙.pdf`：当前报告，20 页，含真实运行截图和完整代码附录。
- `submission/project-02_提交材料.zip`：包含当前 PDF、源程序、LaTeX 源文件、题目及结果材料的完整提交包。解压后保留本项目目录结构，不包含历史版本、缓存或压缩包自身。

仅需上传报告时使用 PDF；需要一并提交代码和材料时使用提交包。项目仅保留当前版本，旧 Word、旧源码压缩包和历史排版文件已删除。

## 目录

```text
project-02/
├── src/                  # 求解与结果校验程序
├── docs/
│   ├── assignment/       # 原始作业要求
│   ├── latex/            # 当前报告的 main.tex 与所用图片
│   └── solution_notes.md # 建模与结果笔记
├── results/
│   ├── logs/             # 前期运行日志
│   ├── figures/          # 结果示意图，不是运行截图
│   └── screenshots/      # 四张实际终端截图原件
├── scripts/              # 构建报告、生成示意图和打包工具
├── submission/           # 当前 PDF 与提交压缩包
├── requirements.txt
└── README.md
```

## 运行程序

需要 Python 3.10 或更高版本。在项目根目录执行：

```bash
python3 -m venv .venv
source .venv/bin/activate
python3 -m pip install -r requirements.txt

python3 src/solve_problem1.py
python3 src/check_global_limit.py
python3 src/solve_problem2.py
python3 src/solve_problem3.py
```

第一题两种限制口径的最大装载厚度分别为 2040.0 cm 和 2039.4 cm；第二题最高得分为 309.8；第三题最短回路为 77。第二题计算期间可能暂时没有输出，请等待完成。

完整约束校验与旅行商穷举复核：

```bash
python3 src/verify_results.py
```

该校验会重新求解并检查 362880 条固定起点的旅行商路线，可能需要较长时间。需要中止前台程序时按 `Control+C`。

## 报告源文件

`docs/latex/main.tex` 直接引用 `src/` 中的程序生成代码附录，不再维护重复代码副本。请保留两个目录的相对位置。

编译需要 XeLaTeX、latexmk、ctex、algorithm2e 等 TeX 依赖，以及 Songti SC、Heiti SC、Times New Roman、Arial、Menlo 字体。当前版式使用 macOS 字体；其他系统需安装相应字体或修改字体配置。

```bash
bash scripts/build_report.sh
```

该命令在临时目录编译并更新 `submission/` 中的 PDF，不会把编译缓存写进项目目录，也不会自动运行求解程序。完成编辑或重新编译后，使用下列命令更新提交包：

```bash
python3 scripts/package_submission.py
```

可选：`python3 scripts/make_materials.py` 会重新求解并更新 `results/figures/` 下的结果示意图，不会替换报告中的实际运行截图。

## Git 管理

项目内的 `.gitignore` 同样适用于在上级 `mathmodel/` 初始化 Git 的情况，无需另建子仓库。

应跟踪 `src/`、`scripts/`、README、依赖清单、原始题目、建模笔记、LaTeX 源文件及所用图片、实际终端截图原件和文本运行日志。

`submission/` 内的 PDF 与提交压缩包、`results/figures/` 内的生成图表、本地虚拟环境、密钥配置、系统和编辑器临时文件、Python 缓存及 LaTeX 编译缓存均已排除。PDF 和提交包仍保留在本地；拉取仓库后可以按上述命令重新生成。

忽略规则不会自动移除已经被 Git 跟踪的文件；若以后调整规则，需单独处理此前已跟踪的生成物。
