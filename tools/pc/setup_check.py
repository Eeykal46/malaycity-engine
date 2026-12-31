#!/usr/bin/env python3
"""Python 3, tools/pc/setup_check.py, Windows (CI: pc.yml) atau Wine: MALAYCITY_Setup.exe yang sebenar, dengan hosting palsu.

    python -I tools/pc/setup_check.py <MALAYCITY_Setup.exe> <folder MALAYCITY x64> <folder MALAYCITY x86> <folder kerja baru>
                                      [--window <program.exe> <folder gambar>]  [--wine]

Tanpa tetingkap (--silent): pasang app sebenar, baiki, buang, folder pilihan, folder data pilihan, samp:// milik program lain, hosting mati, fail
rosak, putus di tengah. --window (Windows sahaja, perlu Pillow): tetingkapnya dengan tetikus dan papan kekunci sebenar; program.exe =
setup_check/program.c, sebab launcher sebenar akan memuat turun data game. Rupa pada setiap skala Windows: setup_look.py.
"""
import json
import os
import pathlib
import shutil
import subprocess
import sys
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
from fake_hosting import Hosting, make_hosting  # noqa: E402

SETUP, X64, X86, WORK = (pathlib.Path(p).resolve() for p in sys.argv[1:5])
WINE = "--wine" in sys.argv
PREFIX = ["wine"] if WINE else []
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
UNINSTALL = r"HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\MALAYCITY"
SAMP = r"HKCU\Software\Classes\samp"
OWN = ("data", "malaycity.ini", "app_files.txt", "uninstall.exe", "my notes.txt")
failed = 0


def check(good, name, detail=""):
    global failed
    print(("PASS " if good else "FAIL ") + name + ("" if good or not detail else f": {detail}"), flush=True)
    failed += not good
    return good


def wait(condition, seconds):
    end = time.time() + seconds
    while not condition():
        if time.time() > end:
            return False
        time.sleep(0.2)
    return True


def output(*command):
    return subprocess.run([*PREFIX, *command], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=120).stdout.decode("utf-8", "replace")


ENV = {k.upper(): v for k, _, v in (line.strip().partition("=") for line in output("cmd", "/c", "set").splitlines())}


def native(path):
    """Laluan Windows -> Path yang Python di sini boleh buka."""
    if not WINE:
        return pathlib.Path(path)
    drive, rest = path.split(":", 1)
    return pathlib.Path(os.environ["WINEPREFIX"], f"drive_{drive.lower()}" if drive.lower() != "z" else "", rest.replace("\\", "/").strip("/")) if drive.lower() != "z" \
        else pathlib.Path(rest.replace("\\", "/"))


def windows(path):
    return "Z:" + str(path).replace("/", "\\") if WINE else str(path)


HOME = native(ENV["LOCALAPPDATA"]) / "Programs/MALAYCITY"
DESKTOP = native(ENV["USERPROFILE"]) / "Desktop/MALAYCITY.lnk"
MENU = native(ENV["APPDATA"]) / "Microsoft/Windows/Start Menu/Programs/MALAYCITY.lnk"


def registry(key, name=None):
    for line in output("reg", "query", key, *(["/v", name] if name else ["/ve"])).splitlines():
        if "REG_" in line:
            return line.split("REG_", 1)[1].split(None, 1)[1].strip() if len(line.split("REG_", 1)[1].split(None, 1)) > 1 else ""
    return None


def tree(folder):
    return {f.relative_to(folder).as_posix(): f.read_bytes() for f in sorted(folder.rglob("*")) if f.is_file() and f.relative_to(folder).parts[0] not in OWN}


def left(folder):
    return sorted(f.relative_to(folder).as_posix() for f in folder.rglob("*") if f.is_file()) if folder.exists() else None


def setup(hosting, *options, url=None):
    hosting.asked.clear()
    done = subprocess.run([*PREFIX, str(SETUP), "--silent", "--versions", url or f"{hosting.url}/pc_app/version.json", *options], timeout=900,
                          stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    log = native(ENV["TEMP"]) / "MALAYCITY_Setup.log"
    text = log.read_text(encoding="utf-8", errors="replace") if log.is_file() else "no log"
    print(f"    setup ended with {done.returncode}\n" + "".join(f"      | {line[:220]}\n" for line in text.splitlines()), end="", flush=True)
    return done.returncode, text


def remove(folder):
    done = subprocess.run([*PREFIX, str(folder / "uninstall.exe"), "--uninstall"], timeout=300, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    listed = registry(UNINSTALL, "DisplayName")
    gone = wait(lambda: not (folder / "uninstall.exe").exists(), 30)
    log = native(ENV["TEMP"]) / "MALAYCITY_Remove.log"
    print(f"    uninstall ended with {done.returncode}\n" + "".join(f"      | {line[:220]}\n" for line in log.read_text(encoding="utf-8", errors="replace").splitlines()), end="", flush=True)
    check(done.returncode == 0 and listed is None and gone, "uninstall.exe takes MALAYCITY away; the list of Windows is right as soon as it ends", f"{done.returncode} {listed} {gone}")


def without_window(hosting, root):
    app = X64 if ENV["PROCESSOR_ARCHITECTURE"] == "AMD64" or ENV.get("PROCESSOR_ARCHITEW6432") == "AMD64" else X86
    whole = tree(app)
    make_hosting(X64, X86, 1, root / "pc_app")
    print("-------- a new PC")
    if not WINE:
        pathlib.Path(f"{SETUP}:Zone.Identifier").write_text("[ZoneTransfer]\nZoneId=3\n")  # macam dimuat turun dengan pelayar
    code, _ = setup(hosting)
    check(code == 0 and tree(HOME) == whole, f"the {'64' if app == X64 else '32'}-bit app is installed, every file right", f"exit {code}")
    check((HOME / "uninstall.exe").read_bytes() == SETUP.read_bytes(), "uninstall.exe is there")
    if not WINE:
        check(not pathlib.Path(f"{HOME / 'uninstall.exe'}:Zone.Identifier").exists(), "without the browser's mark, so Windows does not warn again")
    check(not (HOME / "update.tmp").exists(), "nothing unfinished stays")
    check(DESKTOP.is_file() and MENU.is_file(), "shortcuts on the desktop and in the Start menu", f"{DESKTOP} {MENU}")
    check(registry(UNINSTALL, "DisplayName") == "MALAYCITY" and registry(UNINSTALL, "UninstallString") == f'"{ENV["LOCALAPPDATA"]}\\Programs\\MALAYCITY\\uninstall.exe" --uninstall',
          "Settings > Apps knows it", str(registry(UNINSTALL, "UninstallString")))
    size = int(registry(UNINSTALL, "EstimatedSize") or "0", 0)
    check(2 * 1024 * 1024 + 20000 < size < 2 * 1024 * 1024 + 80000, "with its size", str(size))
    check(registry(SAMP + r"\shell\open\command") == f'"{ENV["LOCALAPPDATA"]}\\Programs\\MALAYCITY\\malaycity.exe" "%1"', "samp:// links open it", str(registry(SAMP + r"\shell\open\command")))
    if not WINE:
        clients = r"Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}"
        version = registry(rf"HKLM\SOFTWARE\WOW6432Node\{clients}", "pv") or registry(rf"HKCU\Software\{clients}", "pv")
        check(version, "Microsoft WebView2 is there", str(version))
    done = subprocess.run([*PREFIX, str(HOME / "malaycity.exe"), "--no-dialogs", "--update", "--manifest", hosting.manifest, "--data", windows(WORK / "data")],
                          stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, timeout=120)
    check(done.returncode == 0 and b"newest" in done.stdout, "the installed program starts, and is the newest", f"{done.returncode} {done.stdout}")

    print("-------- installed again: repaired")
    (HOME / "libEGL.dll").write_bytes(b"damaged")
    lost = next(p for p in whole if p.startswith("assets/mcui/"))
    (HOME / lost).unlink()
    mine = {"data/SAMP/screens/sa-mp-000.png": b"a picture", "data/GTASAsf1.b": b"a save", "data/SAMP/savedpositions.txt": b"places", "my notes.txt": b"not MALAYCITY"}
    others = {"data/texdb/gta3/gta3.dxt.dat": b"game", "data/SAMP/main.scm": b"game", "data/SAMP/chatlog.txt": b"chat", "data/SAMP/sa-mp.cfg": b"fpslimit=60", "data/log.txt": b"log",
              "data/mc_cache/samp_cinfo.bin": b"cache", "data/.mc_index.json": b"{}", "malaycity.ini": b"[launcher]\nname=Haikal\n"}
    for name, text in {**mine, **others}.items():
        (HOME / name).parent.mkdir(parents=True, exist_ok=True)
        (HOME / name).write_bytes(text)
    code, _ = setup(hosting, "--no-shortcut")
    asked = sorted(p.split("/", 3)[3] for p in hosting.asked if not p.endswith("version.json"))
    check(code == 0 and tree(HOME) == whole and asked == sorted(["libEGL.dll", lost]), "only the two bad files are downloaded, and right again", f"exit {code} {asked}")
    check(all((HOME / name).read_bytes() == text for name, text in {**mine, **others}.items()), "game data, settings, saves and pictures are untouched")

    print("-------- uninstalled")
    remove(HOME)
    check(left(HOME) == sorted(mine), "only the pictures, the save, the places and the strange file stay", str(left(HOME)))
    check(not DESKTOP.exists() and not MENU.exists(), "the shortcuts are gone")
    check(registry(SAMP + r"\shell\open\command") is None, "samp:// too")
    shutil.rmtree(HOME, ignore_errors=True)

    print("-------- another folder, its own folder for the game data, samp:// of another program")
    games, chosen = WORK / "My games & more é 数据", WORK / "game data é 数据"
    games.mkdir()
    (games / "other game.txt").write_text("not MALAYCITY")
    other = r'"C:\Program Files\SA-MP\samp.exe" "%1"'
    output("reg", "add", SAMP + r"\shell\open\command", "/ve", "/d", other, "/f")
    check(registry(SAMP + r"\shell\open\command") == other, "(another program holds samp://)", str(registry(SAMP + r"\shell\open\command")))
    code, log = setup(hosting, "--folder", windows(games), "--no-shortcut")
    app_folder = games / "MALAYCITY"
    check(code == 0 and tree(app_folder) == whole and left(games)[-1] == "other game.txt", "a folder with other things: MALAYCITY gets its own inside it", f"exit {code}")
    check(not DESKTOP.exists() and MENU.is_file(), "no shortcut on the desktop when it is not wanted")
    check("samp.exe" in str(registry(SAMP + r"\shell\open\command")), "samp:// stays with the program that has it", str(registry(SAMP + r"\shell\open\command")))
    code, log = setup(hosting, "--no-shortcut")
    check(code == 0 and "there is one already" in log and len(hosting.asked) == 1 and not HOME.exists(), "the next setup finds that folder by itself", f"exit {code} {hosting.asked}")
    index = {"texdb/gta3/gta3.dxt.dat": "x:4", "SAMP/main.scm": "x:4", "../outside.txt": "x:4"}
    for name in (*index, "CINFO.BIN", "MODELS/MINFO.BIN", "mc_cache/a/b.bin", "log.txt", "log_previous_2.txt", ".mc_manifest.json", "my mod.txt", "SAMP/screens/sa-mp-001.png"):
        (chosen / name).parent.mkdir(parents=True, exist_ok=True)
        (chosen / name).write_text("game")
    (chosen / ".mc_index.json").write_text(json.dumps(index))
    (app_folder / "malaycity.ini").write_text(f"[launcher]\ndata={windows(chosen)}\n", encoding="utf-8")
    remove(app_folder)
    check(left(games) == ["other game.txt"] and not app_folder.exists(), "MALAYCITY is gone, the other game is not", str(left(games)))
    check(left(chosen) == ["SAMP/screens/sa-mp-001.png", "my mod.txt"] and (WORK / "outside.txt").is_file(), "of the chosen data folder only the game files are gone", str(left(chosen)))
    check("samp.exe" in str(registry(SAMP + r"\shell\open\command")), "and samp:// still belongs to the other program")
    output("reg", "delete", SAMP, "/f")

    print("-------- things that go wrong")
    code, log = setup(hosting, url="http://127.0.0.1:9/pc_app/version.json")
    check(code == 1 and "did not answer" in log and not HOME.exists(), "no hosting: a clear answer, nothing left behind", f"exit {code} {left(HOME)}")
    blocked = WORK / "a file"
    blocked.write_text("not a folder")
    code, log = setup(hosting, "--folder", windows(blocked / "x"))
    check(code == 1 and "Choose another one" in log, "a folder that cannot be written", f"exit {code}")
    name = f"pc_app/1/{'x64' if app == X64 else 'x86'}/libGLESv2.dll"
    good = (root / name).read_bytes()
    (root / name).write_bytes(good[:-1] + b"?")
    code, log = setup(hosting)
    check(code == 1 and "download stopped" in log and not HOME.exists(), "a damaged file on the hosting: refused, nothing left behind", f"exit {code} {left(HOME)}")
    (root / name).write_bytes(good)
    hosting.cut = {name}
    code, log = setup(hosting)
    check(code == 0 and tree(HOME) == whole and hosting.asked.count(name) == 2, "a connection that breaks: goes on where it was", f"exit {code} {hosting.asked.count(name)}")
    remove(HOME)
    check(not HOME.exists(), "nothing stays when there is nothing of the player", str(left(HOME)))


def with_window(hosting, root, program, pictures):
    sys.argv[1:] = [str(HOME), str(pictures)]  # drive.py membaca argv semasa diimport
    import drive
    drive.PICTURES.mkdir(parents=True, exist_ok=True)
    small = WORK / "small app"
    shutil.copytree(X64, small, ignore=shutil.ignore_patterns("data", "malaycity.ini"))
    shutil.copyfile(program, small / "malaycity.exe")
    make_hosting(small, small, 2, root / "pc_app")
    INSTALL, CHANGE, SHORTCUT, CLOSE, PLAY, EMPTY = (719, 432), (800, 356), (120, 432), (868, 30), (775, 432), (450, 280)

    class Setup(drive.Game):
        kind = "MALAYCITY setup"

        def __init__(self, url=None):
            self.window, self.output, self.data = None, b"", native(ENV["TEMP"])
            self.process = subprocess.Popen([str(SETUP), "--versions", url or f"{hosting.url}/pc_app/version.json"])
            drive.wait(self.find_window, 20, 0.1)

        def spot(self, place):
            a = self.area()
            return place[0] * (a[2] - a[0]) / 900, place[1] * (a[3] - a[1]) / 506

        def press_at(self, place):
            self.click_at(*self.spot(place))

        def title(self, window=None):
            text = drive.ctypes.create_unicode_buffer(300)
            drive.user32.GetWindowTextW(window or self.window, text, 300)
            return text.value

        def dialog(self, seconds=8):
            """Kotak Windows (class #32770) milik proses ni."""
            kind, self.kind, main = self.kind, "#32770", self.window
            found = drive.wait(self.find_window, seconds, 0.2)
            self.kind, self.window = kind, main
            return found

    print("-------- the window")
    began = time.time()
    s = Setup()
    if not check(s.window, "the window opens"):
        return
    print(f"    window after {time.time() - began:.1f} s, {s.area()}")
    s.focus()
    check(wait(lambda: any(p.endswith("version.json") for p in hosting.asked), 10), "it asks the hosting how much there is to download")
    s.point(*s.spot(EMPTY))
    time.sleep(1)
    look = s.picture("1_start", 900)
    edges = [look.getpixel(p) for p in ((look.width // 2, 0), (look.width // 2, look.height - 1), (0, look.height // 2), (look.width - 1, look.height // 2))]
    check(all(abs(a - b) < 40 for e in edges for a, b in zip(e, (144, 28, 47))), "the thin red line goes all the way around", str(edges))
    s.point(*s.spot(CHANGE))
    time.sleep(0.4)
    s.picture("1_start_change", 900)
    before = s.area()
    s.point(*s.spot(EMPTY))
    drive.mouse_button(2)
    time.sleep(0.2)
    drive.look(-90, 50, 12)
    drive.mouse_button(4)
    time.sleep(0.5)
    after = s.area()
    check(after[0] < before[0] - 40 and after[1] > before[1] + 20, "it can be moved by any empty place", f"{before} {after}")
    s.press_at(CHANGE)
    dialog = s.dialog()
    check(dialog, "Change opens the folder window of Windows")
    time.sleep(1)
    drive.press("esc")
    check(wait(lambda: not s.dialog(0.1), 8), "ESC closes only that")
    s.focus()
    s.press_at(SHORTCUT)
    for _ in range(3):
        drive.press("tab")
    time.sleep(0.4)
    s.picture("1_start_keys", 900)
    drive.press("esc")
    check(drive.wait(lambda: not s.alive(), 10, 0.1) and not HOME.exists(), "ESC closes the setup, nothing was installed")

    print("-------- stopped in the middle")
    hosting.slow = 0.12
    s = Setup()
    s.focus()
    s.press_at(INSTALL)
    check(wait(lambda: any(f" - {n}%" in s.title() for n in range(15, 70)), 60), "INSTALL: the title counts", s.title())
    s.picture("2_installing", 900)
    s.press_at(CLOSE)
    check(drive.wait(lambda: not s.alive(), 40, 0.1), "X closes it")
    check(not HOME.exists() and registry(UNINSTALL, "DisplayName") is None, "and nothing stays", str(left(HOME)))

    print("-------- no internet")
    s = Setup("http://127.0.0.1:9/pc_app/version.json")
    s.focus()
    time.sleep(1)
    drive.press("enter")
    box = s.dialog(20)
    check(box, "ENTER installs too; without the hosting there is a message")
    time.sleep(0.5)
    s.picture("2_no_internet", 900)
    drive.press("enter")
    check(wait(lambda: not s.dialog(0.1), 8) and s.alive(), "OK goes back to the first page")
    s.press_at(CLOSE)
    check(drive.wait(lambda: not s.alive(), 10, 0.1), "X closes it")

    print("-------- the whole way")
    hosting.slow = 0.01
    s = Setup()
    s.focus()
    s.press_at(INSTALL)
    check(wait(lambda: s.title() == "MALAYCITY Setup" and (HOME / "uninstall.exe").exists() and registry(UNINSTALL, "DisplayName"), 120), "it installs")
    s.point(*s.spot(EMPTY))
    time.sleep(0.8)
    s.picture("3_ready", 900)
    check(tree(HOME) == tree(small) and DESKTOP.is_file(), "every file is right, with a shortcut on the desktop")
    s.press_at(PLAY)
    started = HOME / "started.txt"
    check(wait(lambda: started.is_file() and started.read_text().splitlines()[:1] == [str(HOME)], 15), "PLAY starts MALAYCITY in its folder", started.read_text() if started.is_file() else "not started")
    check(drive.wait(lambda: not s.alive(), 10, 0.1), "and closes the setup")

    print("-------- uninstalled while it is open")
    remove(HOME)
    check(not HOME.exists() and not DESKTOP.exists(), "MALAYCITY is closed first, then everything is gone", str(left(HOME)))
    global failed
    failed += len(drive.failed)


def main():
    WORK.mkdir(parents=True)
    if HOME.exists():
        sys.exit(f"{HOME} exists already")
    root = WORK / "hosting"
    root.mkdir()
    hosting = Hosting(root)
    window = sys.argv[sys.argv.index("--window") + 1:][:2] if "--window" in sys.argv else None
    without_window(hosting, root)
    if window:
        with_window(hosting, root, pathlib.Path(window[0]).resolve(), pathlib.Path(window[1]).resolve())
    print(f"{failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
