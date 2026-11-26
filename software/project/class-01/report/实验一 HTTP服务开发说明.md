# 实验一 HTTP 服务开发说明

姓名：孙泽龙  
学号：20241003223  
班级：191242

## 1 实验目标

这次实验要完成的是一个小型图片服务：把服务器上的图片放在指定目录中，客户端请求接口后，服务随机返回其中一张。这个过程可以模拟拍照设备上传图片后，其他程序通过 HTTP 接口取图的场景。除此之外，我还加了一个健康检查接口，用来确认程序是否启动以及当前目录中有多少张图片。

## 2 设计思路

实现时没有引入 Flask 等框架，而是直接使用 Python 标准库。`ThreadingHTTPServer` 负责监听端口，`RandomImageHandler` 根据 URL 路径决定返回什么：

```text
GET /image
  → 检查 images/ 目录
  → 筛选图片文件
  → 随机选择一张
  → 读取文件内容
  → 按图片类型返回二进制响应
```

接口不接收客户端传入的文件路径，只会在指定的图片目录中选择文件。每次请求都会重新扫描目录，因此运行过程中放入新图片后，下一次请求就可以使用它。

接口设计如下：

| 接口 | 方法 | 返回内容 |
| --- | --- | --- |
| `/image` | GET | 随机图片；目录为空时返回 404 JSON |
| `/health` | GET | 服务状态和图片数量 |
| 其他路径 | GET | 404 JSON |

## 3 代码说明

主要代码在 `server.py` 中。启动时，`main()` 读取主机、端口和图片目录三个参数，创建服务器并进入等待请求的循环。

收到 `/image` 请求时，`image_files()` 遍历图片目录，只保留普通文件和允许的扩展名。程序用 `random.choice()` 选出一个文件，读取文件内容后设置 `Content-Type` 和 `Content-Length`，再写入响应体。

如果目录不存在或目录为空，`/image` 返回 404 和 `no_images`；如果请求了未定义路径，则返回 `path_not_found`。两种情况都用 JSON 说明原因，调试时更容易判断问题。

## 4 开发与运行环境

| 项目 | 配置 |
| --- | --- |
| 操作系统 | macOS / Linux / Windows 均可 |
| Python | 3.9 或更新版本 |
| 依赖 | Python 标准库，无第三方依赖 |
| 默认监听地址 | `127.0.0.1:8081` |
| 图片目录 | 项目根目录下的 `images/` |
| 图片格式 | JPG、JPEG、PNG、GIF、WEBP、SVG |

## 5 打包与部署步骤

### 5.1 本地运行

```bash
cd /Users/zelong/Desktop/class/software/project/class-01
python3 generate_images.py
python3 server.py
```

`generate_images.py` 只用于生成本地演示图片，方便第一次运行时马上测试接口。实际部署时，可以把拍摄得到的图片直接复制到 `images/` 目录。服务会根据文件扩展名返回对应的 `Content-Type`。

### 5.2 指定端口和图片目录

```bash
python3 server.py --host 0.0.0.0 --port 8081 --images /absolute/path/to/images
```

部署到云服务器时，先上传 `server.py`、`images/` 和 `requirements.txt`，安装 Python 3.9 以上版本，确认云服务器安全组放行服务端口，再执行上面的命令。若需要长期后台运行，可以使用 `systemd`、Docker 或云平台进程管理器托管该进程。

### 5.3 使用 systemd 的示例

将下面内容保存为 `/etc/systemd/system/random-image.service`，并把路径替换成服务器实际路径：

```ini
[Unit]
Description=Random Image HTTP Service
After=network.target

[Service]
WorkingDirectory=/opt/random-image
ExecStart=/usr/bin/python3 /opt/random-image/server.py --host 0.0.0.0 --port 8081 --images /opt/random-image/images
Restart=on-failure
User=www-data

[Install]
WantedBy=multi-user.target
```

启动和查看状态：

```bash
sudo systemctl daemon-reload
sudo systemctl enable --now random-image
sudo systemctl status random-image
```

## 6 浏览器或 Postman 调用

### 6.1 正常场景

服务运行后，在浏览器打开：

```text
http://127.0.0.1:8081/image
```

浏览器会直接显示一张随机图片。重复刷新页面时，服务会重新随机选择图片。

使用 Postman 时，新建 GET 请求，输入 `http://127.0.0.1:8081/image`，点击 Send，响应状态应为 `200 OK`，响应头的 `Content-Type` 应为图片类型。

本次本地验证返回状态为 `200 OK`，响应头为 `Content-Type: image/svg+xml`，健康检查显示图片数量为 3。

![正常返回图片](assets/class-01-normal.png)

### 6.2 异常场景

访问不存在的路径：

```text
http://127.0.0.1:8081/not-found
```

服务返回 `404 Not Found`，响应内容类似：

```json
{"error": "path_not_found", "message": "请访问 /image 或 /health"}
```

如果 `images/` 目录为空，访问 `/image` 会返回 `404 Not Found`：

```json
{"error": "no_images", "message": "图片目录为空"}
```

本次访问不存在的路径返回状态为 `404 Not Found`，响应内容与接口约定一致。

![异常路径返回 404](assets/class-01-exception.png)

## 7 实验结论

这次实验把“目录中的图片如何通过 HTTP 返回”这条链路跑通了。我实际验证了正常请求的 200 响应，也验证了不存在路径的 404 响应。程序目前适合做后续实训的基础服务；如果继续使用，还可以再增加访问日志、缓存策略和更严格的图片内容校验。
