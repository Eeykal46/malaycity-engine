#!/usr/bin/env python3
"""Python 3, tools/pc/download_check.py (pustaka standard sahaja): uji "malaycity.exe --download" yang sebenar lawan pelayan HTTP palsu.

    python3 -I tools/pc/download_check.py <malaycity.exe> <folder kerja baru> [wine]

Jalan di Windows (CI) dan dalam Wine (Linux). Kes sama dengan tools/android_check (launcher Android): pasang baru, sambung fail separuh,
server tanpa Range, fail rosak, MD5 salah, 404, sambungan putus, tekstur GPU lain, fail tetapan pemain, laluan jahat, --verify; dan alamat
serta kata laluan server dalam manifest tak pernah sampai ke fail atau log.
"""
import hashlib
import http.server
import json
import os
import pathlib
import random
import re
import subprocess
import sys
import threading
import time
import urllib.parse

EXE, WORK = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
PREFIX = sys.argv[3:]
SECRET_HOST, SECRET_PASSWORD = "203.0.113.77", "do-not-leak-me"
random.seed(7)
failed = 0


def check(name, good, detail=""):
    global failed
    print(("PASS " if good else "FAIL ") + name + ("" if good or not detail else f": {detail}"), flush=True)
    failed += not good


class Hosting:
    """Fail palsu + manifest. behave: {laluan: nama kelakuan}."""

    def __init__(self):
        self.files, self.keep, self.behave, self.requests = {}, set(), {}, []
        self.extra = []  # baris manifest tambahan (laluan jahat, ...)
        self.pages = {}  # fail lain di hosting (launcher.json, ...)
        self.fallback = False
        hosting = self

        class Handler(http.server.BaseHTTPRequestHandler):
            protocol_version = "HTTP/1.1"

            def log_message(self, *args):
                pass

            def do_GET(self):
                path = urllib.parse.unquote(self.path.split("?")[0]).lstrip("/")
                spec = self.headers.get("Range")
                hosting.requests.append((path, spec))
                if path == "manifest.json":
                    if hosting.fallback:
                        return self.answer(500, b"broken")
                    return self.answer(200, hosting.manifest())
                if path in hosting.pages:
                    return self.answer(200, hosting.pages[path])
                name = path[len("files/"):]
                data = hosting.files.get(name)
                how = hosting.behave.get(name, "")
                if data is None or how == "404":
                    return self.answer(404, b"not here")
                if how == "wrong bytes":
                    data = bytes(b ^ 0x55 for b in data)
                if how == "cut once":  # sambungan putus di tengah, sekali sahaja
                    hosting.behave[name] = ""
                    self.send_response(200)
                    self.send_header("Content-Length", str(len(data)))
                    self.end_headers()
                    self.wfile.write(data[:len(data) // 2])
                    self.wfile.flush()
                    self.connection.close()
                    return
                if how == "slow":  # ~2 MB sesaat, supaya skrin muat turun sempat dilihat
                    self.send_response(200)
                    self.send_header("Content-Length", str(len(data)))
                    self.end_headers()
                    for start in range(0, len(data), 200_000):
                        self.wfile.write(data[start:start + 200_000])
                        time.sleep(0.1)
                    return
                if spec and how != "no range":
                    start = int(re.match(r"bytes=(\d+)-", spec).group(1))
                    if start >= len(data):
                        return self.answer(416, b"")
                    return self.answer(206, data[start:], {"Content-Range": f"bytes {start}-{len(data) - 1}/{len(data)}"})
                self.answer(200, data)

            def answer(self, code, body, headers=None):
                self.send_response(code)
                self.send_header("Content-Length", str(len(body)))
                for k, v in (headers or {}).items():
                    self.send_header(k, v)
                self.end_headers()
                self.wfile.write(body)

        class Server(http.server.ThreadingHTTPServer):
            def handle_error(self, *args):
                pass  # program ditutup semasa sambungan masih terbuka: biasa

        self.server = Server(("127.0.0.1", 0), Handler)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.url = f"http://127.0.0.1:{self.server.server_port}/manifest.json"

    def manifest(self):
        rows = [{"path": p, "size": len(d), "md5": hashlib.md5(d).hexdigest(), **({"keep": True} if p in self.keep else {})}
                for p, d in self.files.items()]
        return json.dumps({"app": {"minVersionCode": 1}, "baseUrl": "files/", "files": rows + self.extra,
                           "server": {"name": "TEST", "host": SECRET_HOST, "port": 7777, "password": SECRET_PASSWORD}}).encode()

    def fetched(self):
        return [p[len("files/"):] for p, _ in self.requests if p.startswith("files/")]


def blob(size):
    return random.randbytes(size)


def windows_path(path):
    return "Z:" + str(path).replace("/", "\\") if PREFIX else str(path)


def run(hosting, data, *options):
    hosting.requests.clear()
    command = [*PREFIX, str(EXE), "--no-dialogs", "--download", "--manifest", hosting.url, "--data", windows_path(data), *options]
    done = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=300, env={**os.environ, "WINEDEBUG": "-all"})
    return done.returncode, done.stdout.decode("utf-8", "replace")


def same(data, name, content):
    f = data / name
    return f.is_file() and f.read_bytes() == content


def main():
    h = Hosting()
    h.files = {
        "models/gta3.img": blob(3_500_000), "data/ped.dat": blob(1234), "audio/SFX/a b (1).osw": blob(70_000), "anim/ped.ifp": b"",
        "texdb/gta3/gta3.dxt.dat": blob(200_000), "texdb/gta3/gta3.etc.dat": blob(1000), "texdb/gta3/gta3.pvr.dat": blob(1000),
        "texdb/gta3/gta3.unc.dat": blob(1000), "texdb/menu/menu.pvr.dat": blob(5000), "texdb/menu/menu.dxt.dat": blob(500),
        "texdb/player/player.pvr.dat": blob(5000), "texdb/playerhi/playerhi.pvr.dat": blob(500), "SAMP/settings.ini": b"[client]\nname=Old\n",
        **{f"data/many/{i:02}.dat": blob(random.randrange(1, 40_000)) for i in range(30)},
    }
    h.keep = {"SAMP/settings.ini"}
    h.extra = [{"path": p, "size": 3, "md5": "x"} for p in ("../evil.txt", "a/../../evil.txt", "C:/evil.txt", "/evil.txt", "a\\..\\evil.txt",
                                                            ".. /evil.txt", "x.mcpart", ".mc_index.json")]
    wanted = {n for n in h.files if not re.search(r"gta3\.(etc|pvr|unc)\.|menu\.dxt|playerhi", n)}
    data = WORK / "game data é 数据"  # nama folder Windows dalam bahasa lain

    code, text = run(h, data)
    check("a new download finishes", code == 0 and "complete" in text, f"code {code}: {text[-300:]}")
    check("every wanted file is right", all(same(data, n, h.files[n]) for n in wanted), [n for n in wanted if not same(data, n, h.files[n])])
    check("only the textures a PC reads", set(h.fetched()) == wanted, set(h.fetched()) ^ wanted)
    check("dangerous paths are refused", not list(WORK.rglob("evil.txt")) and not any("evil" in p for p in h.fetched()))
    check("no unfinished files are left", not list(data.rglob("*.mcpart")))

    code, text = run(h, data)
    check("the second time downloads nothing", code == 0 and not h.fetched() and "files are here" in text, text[-300:])

    (data / "SAMP/settings.ini").write_bytes(b"[client]\nname=Mine\n")
    (data / "data/ped.dat").unlink()
    big = h.files["models/gta3.img"]
    (data / "models/gta3.img").unlink()
    (data / "models/gta3.img.mcpart").write_bytes(big[:1_000_000])
    code, text = run(h, data)
    ranges = [r for p, r in h.requests if p == "files/models/gta3.img"]
    check("an unfinished file continues where it stopped", code == 0 and ranges == ["bytes=1000000-"] and same(data, "models/gta3.img", big), ranges)
    check("the player's own settings are kept", same(data, "SAMP/settings.ini", b"[client]\nname=Mine\n"))
    check("a deleted file comes back", same(data, "data/ped.dat", h.files["data/ped.dat"]))

    (data / "models/gta3.img").unlink()
    (data / "models/gta3.img.mcpart").write_bytes(blob(500_000))  # separuh yang salah: MD5 gagal, mula semula
    code, text = run(h, data)
    check("a wrong unfinished file starts again", code == 0 and same(data, "models/gta3.img", big), text[-300:])

    (data / "models/gta3.img").unlink()
    (data / "models/gta3.img.mcpart").write_bytes(big[:1_000_000])
    h.behave = {"models/gta3.img": "no range"}
    code, text = run(h, data)
    check("a server without Range still works", code == 0 and same(data, "models/gta3.img", big), text[-300:])

    (data / "models/gta3.img").unlink()
    h.behave = {"models/gta3.img": "cut once"}
    code, text = run(h, data)
    check("a connection that breaks is tried again", code == 0 and same(data, "models/gta3.img", big), text[-300:])

    damaged = bytearray(h.files["data/many/03.dat"])
    damaged[0] ^= 1
    (data / "data/many/03.dat").write_bytes(damaged)
    code, _ = run(h, data)
    unnoticed = not h.fetched()
    code, text = run(h, data, "--verify")
    check("--verify finds a damaged file and repairs only that", code == 0 and unnoticed and h.fetched() == ["data/many/03.dat"]
          and same(data, "data/many/03.dat", h.files["data/many/03.dat"]), h.fetched())

    h.files["data/ped.dat"] = blob(2222)  # hosting dikemas kini
    code, _ = run(h, data)
    check("a changed file on the hosting is downloaded", code == 0 and h.fetched() == ["data/ped.dat"] and same(data, "data/ped.dat", h.files["data/ped.dat"]))

    (data / "texdb/gta3/gta3.etc.dat").write_bytes(b"from a phone")
    code, _ = run(h, data)
    check("textures of another GPU are removed", code == 0 and not (data / "texdb/gta3/gta3.etc.dat").exists())

    old = h.files["data/many/05.dat"]
    h.files["data/many/05.dat"] = blob(9000)
    h.behave = {"data/many/05.dat": "wrong bytes"}
    code, text = run(h, data)
    check("wrong bytes are never kept", code != 0 and "MD5" in text and same(data, "data/many/05.dat", old), text[-300:])
    h.behave = {"data/many/05.dat": "404"}
    code, text = run(h, data)
    check("a missing file on the hosting is reported", code != 0 and "HTTP 404" in text and "05.dat" in text, text[-300:])
    h.behave = {}
    code, _ = run(h, data)
    check("and the next try finishes", code == 0 and same(data, "data/many/05.dat", h.files["data/many/05.dat"]))

    h.fallback = True
    code, text = run(h, data)
    check("no file list: a clear message", code == 3 and "HTTP 500" in text, text[-300:])

    leaked = [str(f) for f in WORK.rglob("*") if f.is_file() and (SECRET_PASSWORD.encode() in f.read_bytes() or SECRET_HOST.encode() in f.read_bytes())]
    check("the server address and password are written nowhere", not leaked and SECRET_PASSWORD not in text, leaked)
    print(f"{failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
