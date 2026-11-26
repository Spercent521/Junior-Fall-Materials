# 本次证据

日期：2026-11-17（Asia/Shanghai）。均为第二项目本次执行，不引用第一项目历史结果。

- `numeric.txt`：`make check` 的原始文本输出；断言数由实际程序输出，不是随机样本数量。
- `t615-numeric.txt`：报告范围调整时重新执行正式程序目录的 `make check`，
  仅运行多边形分组，通过 22,585 项断言；不替代或改写此前全部练习测试日志。
- `clip-trace.txt`：正式程序 `--trace` 输出每条输入边、内外状态与发出的顶点。
- `window.txt`：`make check-window` 原始输出；包含真实帧缓冲大小、非白像素数量及矩阵验证。
- `evidence.txt`：`make evidence` 原始输出；证明四轮画面分别创建窗口后读回。
- `package-validation.txt`：从最终 ZIP 临时解压后检查 CRC、SHA-256、
  重新编译、数值测试与报告强制编译的输出。
- `report-review.md`：最终 17 页 T6.15 报告的页面、字体、引用与忽略规则检查记录。
- `../report/assets/stage-1.png`～`stage-4.png`：实际 OpenGL 帧缓冲无损转换，
  未重新描图、未拼接日志，也未冒充桌面/终端截图。

图片来源：

- `assignment-t6-15.png`：从原 DOCX 的 `word/media/image28.png` 原样提取。
- `cug-emblem.png`：复制第一项目已使用的校徽，不修改第一项目原件。
- `stage-*.png`：由本项目真实执行 `make evidence` 产生。

窗口检查仅将像素读回作为非空、无 GL 错误的证据；图形几何正确性另由数值测试验证。
指定 760×1000 的窄窗口受当前桌面可用高度限制，实际为日志中的 760×775。
不能把请求尺寸写成已测尺寸。
人工键盘/鼠标调整、教材指定例子及作业平台上传仍见 `../manual-check.md`。
