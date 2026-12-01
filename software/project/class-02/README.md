# 软件课程设计 class-02：基金会基金管理系统 UI 设计

这是教育基金会基金管理系统的 UI 设计作业，覆盖捐助受理、身份核验、证书授予、银行入账、中小学用款审核与月度财务报表。正式设计稿在 Figma 中制作，另保留一份 HTML 交互演示。

## 快速查看

优先阅读 PDF 报告 [./report/report.pdf](./report/report.pdf)。报告按题目要求逐页说明名称、角色、功能、字段和按钮去向。

- 可编辑设计稿：[./design/基金会基金管理系统.fig](./design/基金会基金管理系统.fig)，在 Figma 文件浏览器中导入后打开。
- 离线查看：[./design/screens/](./design/screens/)，包含六个主页面和七个弹窗状态的完整 PNG。
- 设计稿入口、检查范围与演示限制：[./design/设计稿说明.md](./design/设计稿说明.md)。
- 打包清单：[./提交清单.md](./提交清单.md)。本地 `submission/` 中的 PDF 和 ZIP 不随仓库分发。

Figma 原型连接了六个模块的导航，以及新增请求、身份核验、银行入账、新增用款申请、审核、支出登记、证书预览等入口。它用于查看页面与流程，不是真实业务系统；表单、上传、搜索和 CSV 按钮中的数据处理不由 Figma 执行。

## HTML 补充演示

直接打开 [./index.html](./index.html) 即可，不需要启动服务，也不依赖第三方包。它可演示以下数据变化：

- 捐助人管理：新增个人或企业请求，按名称和状态查询，核对身份。
- 捐款入账：仅已认证记录可登记银行回单和入账日期，随后计入月报。
- 用款申请：新增申请、检查资质与用途、填写审核意见，通过后登记支出。
- 捐助证书：为已认证捐助人授予证书，预览并调用浏览器打印。
- 月度报表：切换月份，查看收入、支出、余额与明细，生成 CSV。
- 窄屏导航和表格可以横向滚动。

数据只保存在当前页面内存中，刷新恢复初始记录；不执行真实身份核验、银行交易或账号权限控制。HTML 与 Figma 使用不同的示例明细，汇总金额相同，不共享数据。

初始演示数据：2026 年 11 月收入 128,600 元，支出 46,820 元，期初余额 1,204,670 元，期末余额 1,286,450 元。

2026 年 11 月 16 日已从新增记录开始验证两条完整流程：个人捐助请求→核验→入账→证书，以及学校申请→审核→支出。另检查了未核验不能入账、材料校验不全不能通过、月报联动、CSV 内容和刷新重置。六张操作结果截图及导出 CSV 位于 `report/assets/html-verification/`，报告末尾说明了操作与金额变化；这些证据属于 HTML，不是 Figma 动态填表的证明。

## 文件说明

```text
index.html                         页面结构
styles.css                         页面样式与响应式布局
app.js                             页面切换和弹窗交互
design/基金会基金管理系统.fig       Figma 原生设计文件
design/screens/                    Figma 导出的十三个画板
design/设计稿说明.md                设计入口、检查范围和限制
report/实验二 UI页面设计说明.md    设计说明与页面控件文档
report/assets/                     报告截图
report/report.pdf                  最终报告（含校徽封面）
submission/                        提交用 PDF 与 ZIP
实验2-基金会基金管理系统UI页面设计.docx  原始作业要求
```

完整页面说明见 [./report/实验二 UI页面设计说明.md](./report/实验二%20UI页面设计说明.md)。原始 DOCX 保持不变。

## 重建报告

已安装 XeLaTeX 时，在本目录运行：

```bash
uv run --with pypandoc-binary python tools/build_report.py
```

脚本从 Markdown 更新 `report/body.tex`，再生成 `report/report.pdf`。编译缓存放在临时目录并自动清理；封面和版式由 `report/report.tex` 控制。

复测 HTML 时，需要 Node.js、Playwright 和 Microsoft Edge，运行 `node tools/verify_demo.cjs`。也可设置 `BROWSER_CHANNEL` 指定其他已安装的 Playwright 浏览器通道。脚本直接打开本地文件，重新生成六张截图和 CSV，不修改应用初始数据。

本次未启动本地服务。若自行使用静态文件服务器，结束后在对应终端按 `Ctrl+C` 停止。
