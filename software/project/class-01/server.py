"""Random image HTTP service for experiment 1."""

import argparse
import json
import mimetypes
import random
from http import HTTPStatus
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import urlparse


class RandomImageHandler(BaseHTTPRequestHandler):
    image_dir = Path("images")

    def do_GET(self):
        path = urlparse(self.path).path
        if path == "/health":
            self.send_json({"status": "ok", "image_count": len(self.image_files())})
            return
        if path != "/image":
            self.send_json({"error": "path_not_found", "message": "请访问 /image 或 /health"}, HTTPStatus.NOT_FOUND)
            return

        images = self.image_files()
        if not images:
            self.send_json({"error": "no_images", "message": "图片目录为空"}, HTTPStatus.NOT_FOUND)
            return

        selected = random.choice(images)
        content = selected.read_bytes()
        content_type = mimetypes.guess_type(selected.name)[0] or "application/octet-stream"
        self.send_response(HTTPStatus.OK)
        self.send_header("Content-Type", content_type)
        self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(content)

    def image_files(self):
        if not self.image_dir.exists():
            return []
        return sorted(
            path
            for path in self.image_dir.iterdir()
            if path.is_file() and path.suffix.lower() in {
                ".jpg",
                ".jpeg",
                ".png",
                ".gif",
                ".webp",
                ".svg",
            }
        )

    def send_json(self, payload, status=HTTPStatus.OK):
        data = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(status)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def log_message(self, fmt, *args):
        print(f"{self.address_string()} - {fmt % args}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8081)
    parser.add_argument("--images", type=Path, default=Path("images"))
    args = parser.parse_args()
    RandomImageHandler.image_dir = args.images.resolve()
    server = ThreadingHTTPServer((args.host, args.port), RandomImageHandler)
    print(f"服务已启动：http://{args.host}:{args.port}/image")
    print(f"图片目录：{RandomImageHandler.image_dir}")
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n服务已停止")
    finally:
        server.server_close()


if __name__ == "__main__":
    main()
