#!/usr/bin/env python3
"""Python 3, tools/pc/window_check.py (pustaka standard sahaja): malaycity.exe sebenar di Windows (atau Wine) tanpa data game.

    python3 -I tools/pc/window_check.py <folder MALAYCITY> [wine]

1. Tanpa data: mesej jelas, bukan crash.
2. Dengan satu fail penanda palsu: enjin mula, tetingkap + konteks OpenGL ES (ANGLE), bunyi, thread game. GTA kemudian berhenti sendiri
   sebab fail pertamanya tiada (models/coll/peds.col), jadi semakan ni berakhir di situ; game penuh = workflow "PC screens".
"""
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
APP, PREFIX = pathlib.Path(sys.argv[1]).resolve(), sys.argv[2:]
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
failed = 0


def check(name, good, detail=""):
    global failed
    print(("PASS " if good else "FAIL ") + name + ("" if good or not detail else f": {detail}"), flush=True)
    failed += not good


def run(data, *options, seconds=40, until=None):
    where = "Z:" + str(data) if PREFIX else str(data)
    process = subprocess.Popen([*PREFIX, str(APP / "malaycity.exe"), "--no-dialogs", "--data", where, *options], stdout=subprocess.PIPE,
                               stderr=subprocess.DEVNULL)
    log = data / "log.txt"
    end = time.time() + seconds
    while time.time() < end and process.poll() is None:
        time.sleep(0.3)
        if until and log.exists() and re.search(until, log.read_text(encoding="utf-8", errors="replace")):
            time.sleep(1)
            break
    code = process.poll()
    if code is None:
        process.kill()
    out = process.communicate()[0].decode("utf-8", "replace")
    return code, out, log.read_text(encoding="utf-8", errors="replace") if log.exists() else ""


work = pathlib.Path(tempfile.mkdtemp(prefix="malaycity_"))
empty = work / "empty"
empty.mkdir()
code, out, log = run(empty, "--offline")
check("without game data: a clear message", code == 2 and "game data is not complete" in out and "CRASH" not in log, f"code {code}, {out[-300:]}")

marked = work / "marked"
(marked / "texdb/menu").mkdir(parents=True)
(marked / "texdb/menu/menu.pvr.dat").write_bytes(b"x")
if not PREFIX:  # cara "PC screens" mendengar game: semak paipnya di sini, di situ datanya 0.9 GB
    sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
    from ears import Ears, as_sdl
    ears = Ears(work / "sound.raw")
    for start in (0, 1):  # game dibuka dua kali
        end = time.time() + 5
        while time.time() < end:
            try:
                as_sdl(ears.pipe, bytes(range(100)) * 441)
                break
            except OSError as e:  # 231: paip belum sempat disambung semula selepas game pertama
                print("the pipe:", e)
                time.sleep(0.1)
        while ears.now() < 11025 * (start + 1) and time.time() < end:
            time.sleep(0.05)
    left, right = ears.samples(0, 4)
    check("sound through a pipe arrives while the other side is still writing", ears.now() == 22050 and [*left, *right] == [256, 1284, 2312, 3340, 770, 1798, 2826, 3854],
          f"{ears.now()} samples, {[*left, *right]}")
code, out, log = run(marked, "--offline", "--window", "800x450", until=r"new thread: RenderQueue")
print(log[:6000])
check("the window opens at the size asked", "screen 800x450 pixels" in log)
found = re.search(r"GL: (Google Inc\..*ANGLE.*Direct3D.*)", log)
check("OpenGL ES runs on Direct3D (ANGLE)", bool(found))
check("DXT textures can be read by this GPU", "GL texture format of the game: dxt" in log)
check("SDL audio starts", "SDL audio ready" in log)
check("the game's own threads start", "new thread: CdStream" in log and "new thread: RenderQueue" in log)
if not PREFIX:  # Wine tiada WebView2
    check("the page of the interface is open before the game loads", "UI: the page is ready" in log, str(re.findall(r".*(?:UI:|page layer).*", log)))
    check("no errors in the page", "page error" not in log)
shutil.rmtree(work, ignore_errors=True)
print(f"{failed} failed")
sys.exit(1 if failed else 0)
