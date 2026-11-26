# 真实终端截图

三张原始截图已由用户提供并核对，报告直接引用：

| 文件 | 对应内容 |
| --- | --- |
| `problem1_terminal.png` | 第一题生产方案与三参数灵敏度 |
| `problem2_terminal.png` | 第二题 KKT 结果与独立校验 |
| `problem3_terminal.png` | 第三题最短路线与穷举校验 |

三张图片均原样保留，没有裁切、重绘或修改输出。顶部少量上一条输出不影响核验。
图片与既有文本日志来自不同次运行，未显示运行时间，不能根据文件时间推断。

若以后需要更新，在项目根目录逐题执行以下命令，使用系统截图工具保存实际终端窗口；
每张图需保留命令、相关完整输出和最终提示符，避免截断或过度缩小。

```bash
.venv/bin/python src/solve.py --part 1
.venv/bin/python src/solve.py --part 2
.venv/bin/python src/solve.py --part 3
```

分别保存为 `problem1_terminal.png`、`problem2_terminal.png`、
`problem3_terminal.png`，放在本目录。报告直接引用这些文件，不复制截图。
每次截图对应一次新的真实运行，不应描述成此前日志记录的同一次运行。
更新后执行 `bash scripts/build_report.sh --report-only`，再执行
`.venv/bin/python scripts/package_submission.py`。
