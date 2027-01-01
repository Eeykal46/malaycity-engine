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
sound = None
if not PREFIX:  # cara "PC screens" mendengar game: semak di sini, di situ datanya 0.9 GB
    from ears import Ears
    sound = Ears(work / "sound.raw")
    os.environ.update(sound.env())
code, out, log = run(marked, "--offline", "--window", "800x450", until=r"new thread: RenderQueue")
print(log[:6000])
check("the window opens at the size asked", "screen 800x450 pixels" in log)
found = re.search(r"GL: (Google Inc\..*ANGLE.*Direct3D.*)", log)
check("OpenGL ES runs on Direct3D (ANGLE)", bool(found))
check("DXT textures can be read by this GPU", "GL texture format of the game: dxt" in log)
check("SDL audio starts", "SDL audio ready" in log)
if sound:
    check("its sound can be read while it runs", sound.now() > 2000 and not any(any(side) for side in sound.samples(0, 1000)), f"{sound.now()} samples")
check("the game's own threads start", "new thread: CdStream" in log and "new thread: RenderQueue" in log)
if not PREFIX:  # Wine tiada WebView2
    check("the page of the interface is open before the game loads", "UI: the page is ready" in log, str(re.findall(r".*(?:UI:|page layer).*", log)))
    check("no errors in the page", "page error" not in log)
shutil.rmtree(work, ignore_errors=True)
print(f"{failed} failed")
sys.exit(1 if failed else 0)
