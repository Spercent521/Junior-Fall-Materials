# 软件课程设计 class-01：HTTP 服务开发

本项目实现一个随机图片 HTTP 服务。客户端访问 `/image` 时，服务器从 `images/` 目录中随机选择一张图片并返回；访问 `/health` 可以检查服务是否正常以及当前图片数量。示例图片由 `generate_images.py` 生成，支持 SVG 以及常见位图格式。

## 运行

解压后，在终端进入 `class-01` 文件夹。需要 Python 3.9 或更新版本，不需要安装第三方依赖。

已安装 uv 时：

```bash
uv run python server.py
```

也可以直接使用 Python：

```bash
python3 server.py
```

压缩包中已附带三张示例图片；需要重新生成时，执行 `uv run python generate_images.py` 或 `python3 generate_images.py`。

服务启动后：

- 图片接口：<http://127.0.0.1:8081/image>
- 健康检查：<http://127.0.0.1:8081/health>

按 `Ctrl+C` 停止服务。

## 测试

```bash
curl -i http://127.0.0.1:8081/health
curl -i http://127.0.0.1:8081/image
curl -i http://127.0.0.1:8081/not-found
```

完整设计、运行环境、打包部署和正常/异常场景说明见 [./report/实验一 HTTP服务开发说明.md](./report/实验一%20HTTP服务开发说明.md)。

最终报告见 [./report/report.pdf](./report/report.pdf)。本次按本地验证提交；报告中的云服务器部署步骤仅作操作说明，不需要实际部署。
