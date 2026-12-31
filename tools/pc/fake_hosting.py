"""Python 3, tools/pc/fake_hosting.py (pustaka standard sahaja): hosting palsu (update_check.py, setup_check.py)."""
import http.server
import pathlib
import re
import shutil
import subprocess
import sys
import threading
import time
import urllib.parse

REPO = pathlib.Path(__file__).resolve().parents[2]


class Hosting:
    """Folder biasa lewat HTTP. cut: laluan yang sambungannya putus di tengah, sekali sahaja. slow: saat setiap 256 KB."""

    def __init__(self, root):
        self.root, self.cut, self.asked, self.slow = root, set(), [], 0
        hosting = self

        class Handler(http.server.BaseHTTPRequestHandler):
            def log_message(self, *args):
                pass

            def do_GET(self):
                path = urllib.parse.unquote(self.path).lstrip("/")
                hosting.asked.append(path)
                file = hosting.root / path
                if not file.is_file():
                    return self.send_error(404)
                data = file.read_bytes()
                start = int((re.match(r"bytes=(\d+)-", self.headers.get("Range") or "") or [0, 0])[1])
                self.send_response(206 if start else 200)
                self.send_header("Content-Length", str(len(data) - start))
                if start:
                    self.send_header("Content-Range", f"bytes {start}-{len(data) - 1}/{len(data)}")
                self.end_headers()
                if path in hosting.cut:
                    hosting.cut.discard(path)
                    self.wfile.write(data[start:start + (len(data) - start) // 2])
                    self.wfile.flush()
                    return self.connection.close()
                for at in range(start, len(data), 256 * 1024):
                    self.wfile.write(data[at:at + 256 * 1024])
                    if hosting.slow:
                        time.sleep(hosting.slow)

        class Server(http.server.ThreadingHTTPServer):
            def handle_error(self, *args):
                pass

        self.server = Server(("127.0.0.1", 0), Handler)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.url = f"http://127.0.0.1:{self.server.server_port}"
        self.manifest = f"{self.url}/mobile/manifest.php"


def make_hosting(x64, x86, build, folder, minimum=0):
    """pc_app sebenar (platform/pc/hosting.py) daripada dua folder app."""
    if folder.exists():
        shutil.rmtree(folder)
    subprocess.run([sys.executable, "-I", str(REPO / "platform/pc/hosting.py"), str(build), str(x64), str(x86), str(folder), str(minimum)],
                   check=True, stdout=subprocess.DEVNULL)
