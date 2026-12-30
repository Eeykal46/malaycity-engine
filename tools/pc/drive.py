#!/usr/bin/env python3
"""Python 3 + Pillow, tools/pc/drive.py, Windows (CI: pc_screens.yml): main malaycity.exe sebenar dengan data game, macam pemain.

    python -I tools/pc/drive.py <folder MALAYCITY> <folder gambar> [--skip SPC_,cuts.img] [--parts offline,samp,screen] [--server <folder MALAYCITY_test_server>]

Muat turun data dengan malaycity.exe --download, kemudian tekan papan kekunci dan tetikus sebenar (SendInput) dalam tetingkap game:
  offline  GTA tanpa server: menu utama, Start Game, langkau cutscene, jalan, lompat, pandang dengan tetikus, menu jeda, tutup
  samp     masuk server open.mp di mesin yang sama (perlu --server)
  screen   seluruh skrin (tanpa --window)
--skip = nama fail besar yang tak dimuat turun (ujian awal; GTA tahan bila fail suara dan cutscene tiada). Setiap langkah: baris PASS / FAIL,
gambar kecil dalam log (PICTURE nama base64), dan log game di hujung, sebab artifact tak selalu boleh dimuat turun.
Data game tak pernah masuk cache atau artifact GitHub (hak cipta Rockstar). Alamat dan kata laluan server dalam manifest tak pernah dicetak.
"""
import base64
import ctypes
import ctypes.wintypes as win
import http.server
import io
import json
import pathlib
import re
import subprocess
import sys
import threading
import time
import urllib.request

from PIL import Image, ImageGrab

APP, PICTURES = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
MANIFEST = "https://malaycity.com/mobile/manifest.php"
START = time.time()
failed = []
user32 = ctypes.WinDLL("user32", use_last_error=True)


def option(name, missing=""):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else missing


def say(text):
    print(f"[{time.time() - START:6.0f}s] {text}", flush=True)


def check(good, text, detail=""):
    say(("PASS " if good else "FAIL ") + text + (f": {detail}" if detail and not good else ""))
    if not good:
        failed.append(text)
    return good


def wait(condition, seconds, every=0.5):
    end = time.time() + seconds
    while True:
        value = condition()
        if value or time.time() > end:
            return value
        time.sleep(every)


# ---- papan kekunci dan tetikus

class MouseInput(ctypes.Structure):
    _fields_ = [("dx", win.LONG), ("dy", win.LONG), ("data", win.DWORD), ("flags", win.DWORD), ("time", win.DWORD), ("extra", ctypes.c_size_t)]


class KeyInput(ctypes.Structure):
    _fields_ = [("key", win.WORD), ("scan", win.WORD), ("flags", win.DWORD), ("time", win.DWORD), ("extra", ctypes.c_size_t)]


class Input(ctypes.Structure):
    class Any(ctypes.Union):
        _fields_ = [("mouse", MouseInput), ("key", KeyInput)]
    _anonymous_ = ("any",)
    _fields_ = [("type", win.DWORD), ("any", Any)]


KEYS = {"esc": 0x01, "1": 0x02, "2": 0x03, "tab": 0x0F, "q": 0x10, "w": 0x11, "e": 0x12, "r": 0x13, "enter": 0x1C, "a": 0x1E, "s": 0x1F,
        "d": 0x20, "f": 0x21, "lshift": 0x2A, "c": 0x2E, "v": 0x2F, "space": 0x39}


def send(i):
    if user32.SendInput(1, ctypes.byref(i), ctypes.sizeof(i)) != 1:
        say(f"SendInput failed, error {ctypes.get_last_error()}")


def key(name, down):
    send(Input(type=1, key=KeyInput(0, KEYS[name], 8 | (0 if down else 2), 0, 0)))


def press(name, seconds=0.12):
    key(name, True)
    time.sleep(seconds)
    key(name, False)
    time.sleep(0.15)


def hold(names, seconds):
    for n in names:
        key(n, True)
    time.sleep(seconds)
    for n in names:
        key(n, False)


def mouse_button(flags):
    send(Input(type=0, mouse=MouseInput(0, 0, 0, flags, 0, 0)))


def look(dx, dy, steps=20):
    """Gerakan tetikus relatif, sedikit demi sedikit macam tangan."""
    for _ in range(steps):
        send(Input(type=0, mouse=MouseInput(round(dx / steps), round(dy / steps), 0, 1, 0, 0)))
        time.sleep(0.02)


# ---- game

class Game:
    def __init__(self, *options, data):
        self.data, self.window = data, None
        (data / "log.txt").unlink(missing_ok=True)  # log run lepas dah dicetak; tanpa ni barisnya terbaca sebagai run ni
        say("starting: malaycity.exe " + " ".join(options))
        self.process = subprocess.Popen([str(APP / "malaycity.exe"), "--no-dialogs", *options], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                        cwd=APP)
        self.output = b""
        threading.Thread(target=self.read_output, daemon=True).start()

    def read_output(self):
        for line in self.process.stdout:
            self.output += line

    def alive(self):
        return self.process.poll() is None

    def log(self, name="log.txt"):
        try:
            return (self.data / name).read_text(encoding="utf-8", errors="replace")
        except OSError:
            return ""

    def line(self, pattern, seconds, after=0):
        """Baris log pertama yang sepadan (selepas aksara `after`), None = tak datang."""
        def find():
            ended = not self.alive()  # sebelum log dibaca: baris terakhir sebelum tamat tetap dijumpai
            found = re.search(rf"^.*(?:{pattern}).*$", self.log()[after:], re.M)
            return found.group(0) if found else "the game ended" if ended else None
        return wait(find, seconds, 1)

    def find_window(self):
        found = []

        @ctypes.WINFUNCTYPE(win.BOOL, win.HWND, win.LPARAM)
        def each(handle, _):
            pid = win.DWORD()
            user32.GetWindowThreadProcessId(handle, ctypes.byref(pid))
            if pid.value == self.process.pid and user32.IsWindowVisible(handle):
                found.append(handle)
            return True
        user32.EnumWindows(each, 0)
        self.window = found[0] if found else None
        return self.window

    def area(self):
        """Kawasan dalam tetingkap (kiri, atas, kanan, bawah) dalam piksel skrin."""
        if not self.window and not self.find_window():
            return None
        r, p = win.RECT(), win.POINT(0, 0)
        if not user32.GetClientRect(self.window, ctypes.byref(r)) or not user32.ClientToScreen(self.window, ctypes.byref(p)) or r.right < 8:
            return None
        return p.x, p.y, p.x + r.right, p.y + r.bottom

    def focus(self):
        if not self.window and not self.find_window():
            return False
        if user32.GetForegroundWindow() != self.window:
            user32.ShowWindow(self.window, 9)
            user32.SetForegroundWindow(self.window)
            time.sleep(0.5)
        good = user32.GetForegroundWindow() == self.window
        if not good:
            say("the game window could not get the keyboard focus")
        return good

    def click(self, x, y):
        """Klik pada bahagian tetingkap (0-1)."""
        a = self.area()
        if not a:
            return
        user32.SetCursorPos(round(a[0] + (a[2] - a[0]) * x), round(a[1] + (a[3] - a[1]) * y))
        time.sleep(0.25)
        mouse_button(2)
        time.sleep(0.12)
        mouse_button(4)

    def picture(self, name, width=640):
        a = self.area()
        if not a:
            say(f"no window for the picture {name}")
            return None
        try:
            image = ImageGrab.grab(a, all_screens=True).convert("RGB")
        except OSError as e:
            say(f"picture {name} failed: {e}")
            return None
        image.save(PICTURES / f"{name}.png")
        out = io.BytesIO()
        image.resize((width, round(image.height * width / image.width)), Image.LANCZOS).save(out, "JPEG", quality=60)
        print(f"PICTURE {name} {base64.b64encode(out.getvalue()).decode()}", flush=True)
        return image

    def place(self):
        """Tempat pemain dari baris log yang terakhir: (x, y, z), None = belum ada pemain."""
        found = re.findall(r"you are at (-?[\d.]+) (-?[\d.]+) (-?[\d.]+)", self.log())
        return tuple(float(v) for v in found[-1]) if found else None

    def status(self):
        found = re.findall(r"^.*\] (status: .*)$", self.log(), re.M)
        return found[-1] if found else "no status line"

    def close(self, what):
        """Butang X: proses mesti tamat sendiri dengan kod 0."""
        if self.alive() and self.window:
            user32.PostMessageW(self.window, 0x10, 0, 0)
        code = wait(lambda: self.process.poll() if not self.alive() else None, 15)
        if not self.alive():
            code = self.process.returncode
        check(code == 0, f"closing the window ends the game ({what})", f"exit code {code}")
        self.stop()

    def stop(self):
        if self.alive():
            self.process.kill()
        self.process.wait()

    def report(self, what):
        """Log run ni. Baris "file read" yang berjaya ditinggalkan: beribu-ribu."""
        lines = [l for l in self.log().splitlines() if "] file read " not in l or "MISSING" in l]
        if len(lines) > 1500:
            lines = lines[:900] + [f"... {len(lines) - 1500} lines left out ..."] + lines[-600:]
        file = what.replace(" ", "_")
        (PICTURES / f"log_{file}.txt").write_text(self.log(), encoding="utf-8")  # untuk tools/ci/pc_symbolize.py
        print(f"======== log.txt ({what})")
        for l in lines:
            print("| " + l[:400])
        crash = self.log("crash.txt")
        if crash:
            print("======== crash.txt")
            print(crash[-12000:])
            (PICTURES / f"crash_{file}.txt").write_text(crash, encoding="utf-8")
            (self.data / "crash.txt").unlink()
        print("========", flush=True)
        check(not crash, f"no crash report ({what})")
        check("*** FROZEN" not in self.log(), f"the picture never froze ({what})")


def changed(before, after):
    """Purata beza dua gambar (0-255): kamera diam < 10, pemain berjalan atau kamera berpusing jauh lebih."""
    if not before or not after:
        return 0.0
    a, b = (i.convert("L").resize((160, 90), Image.BILINEAR).tobytes() for i in (before, after))
    return sum(abs(x - y) for x, y in zip(a, b)) / len(a)


def bright(image):
    small = image.convert("L").resize((64, 36), Image.BILINEAR).tobytes()
    return sum(small) / len(small)


# ---- data

def list_without(skip):
    """Manifest hosting tanpa fail besar yang disebut, dihidang di mesin ni. Pulang alamatnya. Bahagian server manifest tak disalin."""
    m = json.load(urllib.request.urlopen(urllib.request.Request(MANIFEST, headers={"User-Agent": "MALAYCITY-CI"}), timeout=60))
    base = urllib.request.urljoin(MANIFEST, m.get("baseUrl", "files/"))
    files = [f for f in m["files"] if not any(s.lower() in f["path"].lower() for s in skip)]
    left = [f for f in m["files"] if f not in files]
    say(f"left out: {len(left)} files, {sum(f['size'] for f in left) / 1048576:.0f} MB ({', '.join(skip)})")
    body = json.dumps({"baseUrl": base, "files": files}).encode()

    class List(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            self.send_response(200)
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, *_):
            pass
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), List)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return f"http://127.0.0.1:{server.server_port}/manifest.json"


def download(data):
    skip = [s for s in option("--skip").split(",") if s]
    options = ["--manifest", list_without(skip)] if skip else []
    begin = time.time()
    out = subprocess.run([str(APP / "malaycity.exe"), "--no-dialogs", "--download", *options], capture_output=True, timeout=3600, cwd=APP)
    text = out.stdout.decode("utf-8", "replace")
    print("\n".join(text.splitlines()[:3] + ["..."] + text.splitlines()[-4:]))
    size = sum(f.stat().st_size for f in data.rglob("*") if f.is_file()) / 1048576
    say(f"data folder: {size:.0f} MB, {time.time() - begin:.0f} s")
    return check(out.returncode == 0, "every game file is downloaded and checked", f"exit code {out.returncode}")


# ---- bahagian

def walk(game, prefix):
    """Pemain dalam dunia: jalan, lari, lompat, pandang. Tempat pemain datang dari log game."""
    game.focus()
    time.sleep(6)
    first = game.place()
    before = game.picture(f"{prefix}_world")
    say(f"the player is at {first}; {game.status()}")
    if not check(first is not None, "there is a player in the world"):
        return
    check(before and bright(before) > 8, "the world is drawn (not a black picture)", str(before and bright(before)))
    hold(["w"], 6)
    time.sleep(6)
    second = game.place()
    after = game.picture(f"{prefix}_walked")
    moved = sum((a - b) ** 2 for a, b in zip(first[:2], second[:2])) ** 0.5
    check(moved > 3, "W walks forward", f"{first} -> {second}")
    say(f"moved {moved:.1f} m, picture changed by {changed(before, after):.0f}")
    before = game.picture(f"{prefix}_look_before")
    look(900, 0)
    time.sleep(1.5)
    after = game.picture(f"{prefix}_look_after")
    check(changed(before, after) > 8, "the mouse turns the camera", f"{changed(before, after):.1f}")
    for number, (keys, seconds) in enumerate(((["w", "lshift"], 8), (["w", "d"], 5), (["w", "lshift"], 8))):
        hold(keys, seconds)
        press("space")
        time.sleep(1)
        look(400 if number % 2 else -500, 30)
        game.picture(f"{prefix}_run_{number}")
    time.sleep(5)
    say(f"then at {game.place()}; {game.status()}")


def offline(data):
    game = Game("--offline", "--window", "960x540", "--name", "Pc_Test", data=data)
    started = game.line("first frame displayed", 420)
    say(str(started))
    if not check(started and "first frame" in started, "GTA starts without a server"):
        game.picture("10_not_started")
        game.stop()
        return game.report("offline")
    game.focus()
    for second in (10, 20):
        time.sleep(10)
        game.picture(f"10_menu_{second}s")
    # menu utama GTA (tiada simpanan): Start Game di bawah tengah, macam telefon
    asked = None
    for number in range(4):
        at = len(game.log())
        if number < 3:
            game.click(.5, .88)
        else:
            press("enter")
        asked = game.line(r"CUTS\.IMG|loading screen: |story cutscenes are skipped", 25, at)
        say(f"Start Game, try {number + 1}: {asked}")
        if asked:
            break
    game.picture("11_started")
    if check(asked and game.alive(), "a click on Start Game starts a new game"):
        say(str(game.line(r"CUTS\.IMG|story cutscenes are skipped", 240)))
        for second in range(3):
            time.sleep(8)
            game.picture(f"12_cutscene_{second}")
        for number in range(8):  # SPACE atau ENTER langkau cutscene (CHIDKeyboardPC); cerita mula dengan beberapa cutscene berturut-turut
            game.focus()
            press("space" if number % 2 == 0 else "enter")
            time.sleep(10)
            if number % 3 == 2:
                game.picture(f"13_skipped_{number}")
        time.sleep(15)
        if check(game.alive(), "the game still runs after the cutscene"):
            walk(game, "14")
            pause_menu(game)
    if game.alive():
        say(game.status())
        game.close("offline")
    else:
        check(False, "the game ended by itself", f"exit code {game.process.returncode}")
    game.report("offline")


def pause_menu(game):
    at = len(game.log())
    game.focus()
    press("esc")
    opened = game.line("menu open|GTA menu opened", 15, at)
    time.sleep(2)
    before = game.picture("15_pause_menu")
    say(str(opened))
    check(opened, "ESC opens the pause menu")
    at = len(game.log())
    press("esc")
    closed = game.line("menu closed", 15, at)
    time.sleep(2)
    after = game.picture("15_back_in_game")
    check(closed and changed(before, after) > 5, "ESC again goes back to the game", str(closed))


def screen(data):
    game = Game("--offline", "--name", "Pc_Test", data=data)
    started = game.line("first frame displayed", 300)
    if check(started and "first frame" in started, "GTA starts on the whole screen"):
        time.sleep(15)
        game.picture("30_whole_screen")
        a = game.area()
        check(a and a[2] - a[0] == user32.GetSystemMetrics(0) and a[3] - a[1] == user32.GetSystemMetrics(1), "the window covers the whole screen", str(a))
        user32.ShowWindow(game.window, 6)  # minimum, macam pemain pergi ke tetingkap lain
        time.sleep(8)
        user32.ShowWindow(game.window, 9)
        game.focus()
        time.sleep(3)
        back = game.picture("31_back_from_another_window")
        check(back and bright(back) > 8 and game.alive(), "the picture is back after another window was used")
        game.close("whole screen")
    game.stop()
    game.report("whole screen")


def samp(data):
    folder = pathlib.Path(option("--server")).resolve() / "Server"
    out = open(PICTURES / "server.log", "wb")
    server = subprocess.Popen([str(folder / "omp-server.exe")], cwd=folder, stdin=subprocess.DEVNULL, stdout=out, stderr=out)

    def server_log():
        return (PICTURES / "server.log").read_text(encoding="cp1252", errors="replace")
    if not check(wait(lambda: "Legacy Network started" in server_log(), 40), "the open.mp server starts", server_log()[-800:]):
        return
    game = Game("--server", "127.0.0.1:7777", "--window", "960x540", "--name", "Pc_Test", data=data)
    joined = game.line(r"network: .* -> connected", 420)
    say(str(joined))
    if check(joined and "connected" in joined, "joins an open.mp server"):
        game.focus()
        time.sleep(15)
        game.picture("20_class_selection")
        check(wait(lambda: "OnPlayerRequestClass" in server_log(), 20), "the server asks for a class")
        time.sleep(20)
        game.picture("21_class_selection_later")
        say(game.status())
        check(game.alive(), "the game keeps running on the server")
        game.close("on a server")
    game.stop()
    game.report("on a server")
    print("======== server")
    print("\n".join(server_log().splitlines()[-60:]), flush=True)
    server.kill()


def main():
    ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
    PICTURES.mkdir(parents=True, exist_ok=True)
    data = APP / "data"
    say(f"screen {user32.GetSystemMetrics(0)}x{user32.GetSystemMetrics(1)}")
    if download(data):
        for part in option("--parts", "offline,samp,screen").split(","):
            say(f"---------------- {part}")
            try:
                {"offline": offline, "samp": samp, "screen": screen}[part](data)
            except Exception as e:  # bahagian seterusnya tetap diuji: data 2 GB dah dimuat turun
                import traceback
                traceback.print_exc()
                check(False, f"the test of the part {part} itself", str(e))
                subprocess.run(["taskkill", "/f", "/im", "malaycity.exe"], capture_output=True)
    print(f"\n{len(failed)} failed" + "".join(f"\n  {f}" for f in failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
