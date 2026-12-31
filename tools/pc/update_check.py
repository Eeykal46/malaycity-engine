#!/usr/bin/env python3
"""Python 3, tools/pc/update_check.py (pustaka standard sahaja): app PC mengemas kini dirinya sendiri dari hosting palsu.

    python3 -I tools/pc/update_check.py <folder MALAYCITY> <folder kerja baru> [wine]

"malaycity.exe --update" yang sebenar dalam SALINAN folder app: versi baru (exe yang sedang jalan ditukar), putus di tengah, fail rosak, fail
sedang dipakai program lain, senarai jahat. Folder hosting dibuat oleh platform/pc/hosting.py. Butang Update dalam launcher: launcher_check.py.
"""
import hashlib
import http.server
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import threading
import urllib.parse

REPO = pathlib.Path(__file__).resolve().parents[2]
SOURCE, WORK = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
PREFIX = sys.argv[3:]
failed = 0


def check(name, good, detail=""):
    global failed
    print(("PASS " if good else "FAIL ") + name + ("" if good or not detail else f": {detail}"), flush=True)
    failed += not good


class Hosting:
    """Folder biasa lewat HTTP. cut: laluan yang sambungannya putus di tengah, sekali sahaja."""

    def __init__(self, root):
        self.root, self.cut, self.asked = root, set(), []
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
                self.wfile.write(data[start:])

        class Server(http.server.ThreadingHTTPServer):
            def handle_error(self, *args):
                pass

        self.server = Server(("127.0.0.1", 0), Handler)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()
        self.manifest = f"http://127.0.0.1:{self.server.server_port}/mobile/manifest.php"


def tree(folder):
    return {f.relative_to(folder).as_posix(): hashlib.sha256(f.read_bytes()).hexdigest() for f in sorted(folder.rglob("*"))
            if f.is_file() and f.relative_to(folder).parts[0] not in ("data", "malaycity.ini")}


def update(app, hosting, *options):
    hosting.asked.clear()
    data = str(WORK / "data")
    command = [*PREFIX, str(app / "malaycity.exe"), "--no-dialogs", *(options or ("--update",)), "--manifest", hosting.manifest, "--data",
               "Z:" + data.replace("/", "\\") if PREFIX else data]
    done = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=300, env={**os.environ, "WINEDEBUG": "-all"})
    text = done.stdout.decode("utf-8", "replace").strip()
    print(f"    exit {done.returncode}: {text}", flush=True)
    log = WORK / "data/log.txt"
    for line in log.read_text(encoding="utf-8", errors="replace").splitlines() if log.is_file() else []:
        if "update:" in line or "download:" in line:
            print("      | " + line.split("] ", 1)[-1][:200])
    return done.returncode, text


def make_hosting(version, build, folder, minimum=0):
    """pc_app sebenar daripada folder app 'version' (kedua-dua CPU sama: ujian ni ada satu exe)."""
    if folder.exists():
        shutil.rmtree(folder)
    subprocess.run([sys.executable, "-I", str(REPO / "platform/pc/hosting.py"), str(build), str(version), str(version), str(folder), str(minimum)],
                   check=True, stdout=subprocess.DEVNULL)


def main():
    WORK.mkdir(parents=True)
    app, new, root = WORK / "MALAYCITY", WORK / "new", WORK / "hosting"
    ignore = shutil.ignore_patterns("data", "malaycity.ini")
    shutil.copytree(SOURCE, app, ignore=ignore)
    shutil.copytree(SOURCE, new, ignore=ignore)
    with open(new / "malaycity.exe", "ab") as f:  # exe lain yang masih boleh dijalankan
        f.write(b"the next build" * 100)
    page = sorted((new / "assets/launcher").glob("*.html"))[0]
    page.write_bytes(page.read_bytes() + b"\n<!-- next build -->\n")
    extra = new / "assets/new folder/new & file.txt"
    extra.parent.mkdir()
    extra.write_text("new in this build")
    before, after = tree(app), tree(new)
    changed = {p for p in after if before.get(p) != after[p]}
    root.mkdir()
    h = Hosting(root)

    code, text = update(app, h)
    check("a hosting without app updates: nothing happens", code == 3 and tree(app) == before, text)
    make_hosting(new, 1, root / "pc_app")
    mine = int(re.search(r"build (\d+) is the newest", update(app, h)[1])[1])
    if not mine:
        sys.exit("FAIL build 0 is never updated: configure with -DMC_BUILD=<number>")
    make_hosting(new, mine, root / "pc_app")
    code, text = update(app, h)
    check("the same build: up to date", code == 0 and "newest" in text and tree(app) == before, text)

    make_hosting(new, mine + 1, root / "pc_app")
    listing = json.loads((root / "pc_app/version.json").read_text())
    exe = next(f"pc_app/{mine + 1}/{cpu}/malaycity.exe" for cpu in ("x64", "x86"))
    h.cut = {f"pc_app/{mine + 1}/{cpu}/malaycity.exe" for cpu in ("x64", "x86")}
    held = page.relative_to(new)
    if os.name == "nt":  # program lain memegang satu fail: Windows menolak pertukaran nama
        import msvcrt
        handle = open(app / held, "rb")
        code, text = update(app, h)
        check("a file in use: a clear message", code == 5 and "in use" in text, text)
        check("and everything is as before", tree(app).items() >= before.items() and not list(app.rglob("*.old*")), str(set(tree(app).items()) ^ set(before.items()))[:300])
        handle.close()
        del msvcrt
        h.cut = set()
    code, text = update(app, h)
    asked = {re.sub(r"^pc_app/\d+/x\d\d/", "", p) for p in h.asked if not p.endswith("version.json")}
    check("a new build: installed while the old malaycity.exe runs", code == 0 and f"build {mine + 1} is in place" in text, text)
    if os.name != "nt":
        check("the download that was cut went on", exe.rsplit("/", 1)[1] in asked)
        check("only the files that changed were downloaded", asked == changed, str(asked ^ changed))
    now = tree(app)
    check("every file is the new one", all(now.get(p) == s for p, s in after.items()), str([p for p, s in after.items() if now.get(p) != s]))
    code, text = update(app, h)
    check("the new program starts and has nothing to do", code == 0 and "newest" in text, text)
    check("the old files are gone", tree(app) == after, str(set(tree(app)) ^ set(after)))
    check("the temporary folder too", not (app / "update.tmp").exists())

    broken = root / f"pc_app/{mine + 2}"
    with open(new / "malaycity.exe", "ab") as f:
        f.write(b"and one more")
    make_hosting(new, mine + 2, root / "pc_app")
    for cpu in ("x64", "x86"):
        f = broken / cpu / "malaycity.exe"
        f.write_bytes(bytes(b ^ 1 for b in f.read_bytes()[:4096]) + f.read_bytes()[4096:])
    code, text = update(app, h)
    check("a damaged file on the hosting: refused", code == 5 and "stopped" in text, text)
    check("and nothing was touched", {p: s for p, s in tree(app).items() if not p.startswith("update.tmp")} == after)

    for path in ("../outside.txt", "C:/outside.txt", "/outside.txt", "update.tmp/old_files.txt", "a/../../outside.txt"):
        listing["build"] = mine + 3
        for cpu in ("x64", "x86"):
            listing[cpu] = [{"path": path, "size": 4, "sha256": hashlib.sha256(b"evil").hexdigest()}]
        (root / "pc_app/version.json").write_text(json.dumps(listing))
        code, text = update(app, h)
        check(f"a list with {path!r}: refused", code == 3 and not list(WORK.glob("outside*")), text)
    (root / "pc_app/version.json").write_text("<html>error 500</html>")
    code, text = update(app, h)
    check("an error page instead of the list: nothing happens", code == 3)
    print(f"{failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
