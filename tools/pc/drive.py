#!/usr/bin/env python3
"""Python 3 + Pillow, tools/pc/drive.py, Windows (CI: pc_screens.yml): main malaycity.exe sebenar dengan data game, macam pemain.

    python -I tools/pc/drive.py <folder MALAYCITY> <folder gambar> [--skip SPC_,cuts.img] [--parts offline,ui,samp,pcway,options,screen,gpu] [--server <folder MALAYCITY_test_server>]
                              [--gpu <d3d11.dll ujian>] [--scripts <mc_test.amx, mc_keys.amx>] [--bot <samp_bot.exe>] [--phases "s6 s9b"] [--hosting <folder>]
                              [--plugin <folder MALAYCITY_server_plugin>]

Muat turun data dengan malaycity.exe --download, kemudian tekan papan kekunci dan tetikus sebenar (SendInput) dalam tetingkap game:
  offline  GTA tanpa server: menu utama, Start Game, langkau cutscene, jalan, lompat, pandang dengan tetikus, menu jeda, tutup
  ui       dari launcher: PLAY, skrin muat, pilih kelas, chat, senarai pemain, dialog dan menu jeda (fasa P3, perlu --server)
  samp     masuk server open.mp di mesin yang sama (perlu --server), kemudian semua kekunci kawalan PC (fasa P2): apa yang server nampak
           (source/samp/test/mc_keys.pwn, arahan lewat fail) dan apa yang pemain, kenderaan dan kamera buat
  options  tetapan launcher dalam game sebenar (fasa P5, perlu --server): kekunci ditukar, stereng tetikus, Anti-Aliasing, ALT+ENTER,
           tetingkap ditarik, saiz paling kecil, monitor lebar
  screen   seluruh skrin (tanpa --window)
  cef      halaman dari server dengan plugin sebenar (fasa C1, tools/pc/pages.py; perlu --server dan --plugin)
  scenes   gambar 1920 x 1080 tanpa UI di beberapa tempat (perlu --server): latar untuk demo UI, bukan ujian
Ujian akhir (fasa P7, tools/pc/final.py; perlu --server, --scripts dan --bot):
  scaled   bahagian ui sekali lagi dengan skala Windows 150%
  speed    FPS dan masa CPU setiap frame di tempat sibuk bila kad grafik tak dikira (perlu --gpu)
  phases   /s3 sampai /s20 dengan kekunci dan tetikus sebenar, semakan yang sama dengan client ujian telefon (tools/pc/phases.py)
  connect  masuk, pilih kelas, urutan /s2, server mula semula (gmx), PC tidur
  two      dua malaycity.exe serentak: nampak satu sama lain, satu kereta, tembak, chat
  voice    dua malaycity.exe lagi, voice chat lewat SampVoice sebenar: A bercakap (nada 440 Hz), B mendengar (arah, jauh, saluran, dibisukan)
  tour     keliling San Andreas: memori, gambar beku, tekstur
--hosting = folder yang dimuat naik ke hosting (artifact MALAYCITY-pc-hosting): app dipasang dengan MALAYCITY_Setup.exe dari situ macam pemain, dan yang
dipasang itulah yang diuji, bukan <folder MALAYCITY>.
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
import os
import pathlib
import re
import shutil
import subprocess
import sys
import threading
import time
import types
import urllib.request

from PIL import Image, ImageChops, ImageDraw, ImageGrab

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


KEYS = {"esc": 0x01, "1": 0x02, "2": 0x03, "backspace": 0x0E, "tab": 0x0F, "q": 0x10, "t": 0x14, "f4": 0x3E, "pageup": 0x149, "w": 0x11, "e": 0x12, "r": 0x13, "y": 0x15, "u": 0x16, "enter": 0x1C, "lctrl": 0x1D,
        "a": 0x1E, "s": 0x1F, "d": 0x20, "f": 0x21, "g": 0x22, "h": 0x23, "lshift": 0x2A, "c": 0x2E, "v": 0x2F, "n": 0x31, "lalt": 0x38,
        "`": 0x29, "z": 0x2C, "b": 0x30, "f1": 0x3B, "f2": 0x3C, "f5": 0x3F, "f6": 0x40, "f7": 0x41, "f8": 0x42, "f9": 0x43, "f10": 0x44, "f11": 0x57, "pagedown": 0x151,
        "space": 0x39, "capslock": 0x3A, "num8": 0x48, "num4": 0x4B, "num6": 0x4D, "num2": 0x50,
        "up": 0x148, "left": 0x14B, "right": 0x14D, "down": 0x150}  # 0x100 = kekunci lanjutan (anak panah, bukan papan angka)
BUTTONS = {"mouse left": (2, 4), "mouse right": (8, 16), "mouse middle": (32, 64), "mouse side": (0x80, 0x100)}


def send(i):
    if user32.SendInput(1, ctypes.byref(i), ctypes.sizeof(i)) != 1:
        say(f"SendInput failed, error {ctypes.get_last_error()}")


def key(name, down):
    if name in BUTTONS:
        return mouse_button(BUTTONS[name][0 if down else 1])
    send(Input(type=1, key=KeyInput(0, KEYS[name] & 0xFF, 8 | (0 if down else 2) | (KEYS[name] >> 8), 0, 0)))


LETTERS = {c: s for row, first in (("1234567890-", 0x02), ("qwertyuiop", 0x10), ("asdfghjkl;", 0x1E), ("zxcvbnm,./", 0x2C)) for s, c in enumerate(row, first)}
LETTERS[" "] = 0x39
SHIFTED = {"_": "-", ":": ";", "?": "/", "!": "1"}


def typing(text):
    """Taip macam orang, papan kekunci US."""
    for c in text:
        plain = SHIFTED.get(c, c.lower())
        if plain != c:
            key("lshift", True)
        for up in (0, 2):
            send(Input(type=1, key=KeyInput(0, LETTERS[plain], 8 | up, 0, 0)))
            time.sleep(0.03)
        if plain != c:
            key("lshift", False)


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
    send(Input(type=0, mouse=MouseInput(0, 0, 1 if flags & 0x180 else 0, flags, 0, 0)))  # butang sisi: yang pertama (MOUSE 4)


def wheel(steps):
    for _ in range(abs(steps)):
        send(Input(type=0, mouse=MouseInput(0, 0, (120 if steps > 0 else -120) & 0xFFFFFFFF, 0x800, 0, 0)))
        time.sleep(0.25)


def look(dx, dy, steps=20):
    """Gerakan tetikus relatif, sedikit demi sedikit macam tangan. Jumlahnya tepat, gerakan kecil pun."""
    for i in range(steps):
        x, y = (round(v * (i + 1) / steps) - round(v * i / steps) for v in (dx, dy))
        send(Input(type=0, mouse=MouseInput(x, y, 0, 1, 0, 0)))
        time.sleep(0.02)


# ---- game

class Growing:
    """Fail log yang sedang ditulis program lain. Hanya bahagian baru dibaca setiap kali: log satu ujian penuh beberapa MB. App yang membuka dirinya
    semula (kemas kini) menulis fail baru dengan nama yang sama: baris pertamanya, masa ia dibuka, lain."""

    def __init__(self, path, encoding):
        self.path, self.encoding, self.text, self.at, self.first = path, encoding, "", 0, b""

    def read(self):
        try:
            with open(self.path, "rb") as f:
                first = f.readline()
                if first != self.first:
                    self.text, self.at, self.first = "", 0, first
                f.seek(self.at)
                new = f.read()
        except OSError:
            return self.text
        whole = new.rfind(b"\n") + 1  # baris terakhir mungkin belum habis ditulis: dibaca semula nanti
        self.text += new[:whole].decode(self.encoding, "replace").replace("\r\n", "\n")
        self.at += whole
        return self.text + new[whole:].decode(self.encoding, "replace")


class Game:
    kind = "SDL_app"  # jenis tetingkap (nama kelas Windows)

    def __init__(self, *options, data, env=None):
        self.data, self.window = data, None
        (data / "log.txt").unlink(missing_ok=True)  # log run lepas dah dicetak; tanpa ni barisnya terbaca sebagai run ni
        self.lines = Growing(data / "log.txt", "utf-8")
        say("starting: malaycity.exe " + " ".join(options))
        self.process = subprocess.Popen([str(APP / "malaycity.exe"), "--no-dialogs", *options], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                        cwd=APP, env={**os.environ, **(env or {})})
        self.output = b""
        threading.Thread(target=self.read_output, daemon=True).start()

    def read_output(self):
        for line in self.process.stdout:
            self.output += line

    def alive(self):
        return self.process.poll() is None

    def log(self, name="log.txt"):
        if name == "log.txt":
            return self.lines.read()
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
                kind = ctypes.create_unicode_buffer(80)
                user32.GetClassNameW(handle, kind, 80)
                if self.kind in (None, kind.value):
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
        for _ in range(3):
            there = user32.GetForegroundWindow()
            if there == self.window:
                return True
            title = ctypes.create_unicode_buffer(80)
            user32.GetWindowTextW(there, title, 80)
            say(f"the keyboard was with another window: {title.value!r}")
            user32.ShowWindow(self.window, 9)
            user32.SetForegroundWindow(self.window)
            time.sleep(0.5)
            if user32.GetForegroundWindow() != self.window:  # Windows kadang-kadang tak beri program lain memilih: balik macam pemain
                key("lalt", True)
                press("tab", 0.05)
                key("lalt", False)
                time.sleep(0.5)
        good = user32.GetForegroundWindow() == self.window
        if not good:
            say("the game window could not get the keyboard focus")
        return good

    def point(self, x, y, pause=0.2):
        """Penunjuk ke satu piksel tetingkap, dengan gerakan sebenar."""
        a = self.area()
        user32.SetCursorPos(a[0] + round(x), a[1] + round(y))
        look(1, 0, 1)
        look(-1, 0, 1)
        time.sleep(pause)

    def click_at(self, x, y):
        self.point(x, y)
        mouse_button(2)
        time.sleep(0.08)
        mouse_button(4)
        time.sleep(0.25)

    def double_click_at(self, x, y):
        self.point(x, y)
        for button in (2, 4, 2, 4):
            mouse_button(button)
            time.sleep(0.05)
        time.sleep(0.25)

    def point_at(self, x, y):
        a = self.area()
        if a:
            self.point((a[2] - a[0]) * x, (a[3] - a[1]) * y)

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

    def grab(self):
        a = self.area()
        try:
            return ImageGrab.grab(a, all_screens=True).convert("RGB") if a else None
        except OSError as e:
            say(f"no picture: {e}")
            return None

    def picture(self, name, width=640):
        image = self.grab()
        if not image:
            say(f"no window for the picture {name}")
            return None
        image.save(PICTURES / f"{name}.png")
        show(name, image.resize((width, round(image.height * width / image.width)), Image.LANCZOS), 60)
        return image

    def place(self):
        """Tempat pemain dari baris log yang terakhir: (x, y, z), None = belum ada pemain."""
        found = re.findall(r"you are at (-?[\d.]+) (-?[\d.]+) (-?[\d.]+)", self.log())
        return tuple(float(v) for v in found[-1]) if found else None

    def status(self):
        found = re.findall(r"^.*\] (status: .*)$", self.log(), re.M)
        return found[-1] if found else "no status line"

    def fps(self, seconds):
        """Baris status keluar setiap 5 saat: selepas 11 saat, yang terakhir diukur sepenuhnya dalam keadaan sekarang."""
        time.sleep(seconds)
        found = re.findall(r"status: ([\d.]+) FPS", self.log())
        return float(found[-1]) if found else 0.0

    def close(self, what):
        """Butang X: proses mesti tamat sendiri dengan kod 0."""
        if self.alive() and self.window:
            user32.PostMessageW(self.window, 0x10, 0, 0)
        self.ended(f"closing the window ends the game ({what})")

    def ended(self, what):
        wait(lambda: not self.alive(), 15, 0.2)
        code = None if self.alive() else self.process.returncode
        check(code == 0, what, f"exit code {code}")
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


class Launcher(Game):
    """Tetingkap launcher (platform/pc/launcher). Tempat = piksel halaman 1280 x 720."""
    kind = "MALAYCITY launcher"
    PLAY = (1072, 634)

    def spot(self, place):
        a = self.area()
        k = (a[2] - a[0]) / 1280
        return place[0] * k, place[1] * k

    def press_at(self, place):
        self.click_at(*self.spot(place))

    def red(self, x0, y0, x1, y1):
        """Bahagian merah MALAYCITY dalam satu petak halaman."""
        a = self.area()
        if not a:
            return 0
        image = ImageGrab.grab(a, all_screens=True).convert("RGB")
        k = image.width / 1280
        pixels = list(image.crop([round(v * k) for v in (x0, y0, x1, y1)]).getdata())
        return sum(r > 190 and g < 110 and b < 140 for r, g, b in pixels) / len(pixels)

    def home(self, seconds):
        """Skrin utama: butang PLAY merah di tempatnya."""
        return wait(lambda: self.alive() and self.red(930, 640, 1000, 660) > 0.6, seconds, 0.5)

    def becomes_game(self):
        """Selepas PLAY: proses yang sama, tetingkap lain."""
        self.kind, self.window = Game.kind, None
        return wait(self.find_window, 30, 0.2)


def show(name, image, quality):
    """Gambar ke dalam log: artifact tak selalu boleh dimuat turun."""
    out = io.BytesIO()
    image.save(out, "JPEG", quality=quality)
    print(f"PICTURE {name} {base64.b64encode(out.getvalue()).decode()}", flush=True)


def sheet(name, pictures, width=320, columns=4):
    """Satu lembaran: [(teks, gambar)] kecil bersebelahan."""
    if not pictures:
        return
    small = [(text, i.resize((width, round(i.height * width / i.width)), Image.LANCZOS)) for text, i in pictures]
    high = max(i.height for _, i in small) + 14
    out = Image.new("RGB", (width * min(columns, len(small)), high * -(-len(small) // columns)), "black")
    draw = ImageDraw.Draw(out)
    for n, (text, i) in enumerate(small):
        x, y = n % columns * width, n // columns * high
        draw.text((x + 4, y + 1), text, fill="white")
        out.paste(i, (x, y + 14))
    show("sheet_" + name, out, 55)


def changed(before, after):
    """Purata beza dua gambar (0-255): kamera diam < 10, pemain berjalan atau kamera berpusing jauh lebih."""
    if not before or not after:
        return 0.0
    a, b = (i.convert("L").resize((160, 90), Image.BILINEAR).tobytes() for i in (before, after))
    return sum(abs(x - y) for x, y in zip(a, b)) / len(a)


def bright(image):
    small = image.convert("L").resize((64, 36), Image.BILINEAR).tobytes()
    return sum(small) / len(small)


# ---- pemasang

def install(folder):
    """MALAYCITY_Setup.exe dengan pc_app yang sama dengan yang akan duduk di hosting. Pulang folder app yang dipasang."""
    from fake_hosting import Hosting
    hosting = Hosting(folder)
    done = subprocess.run([str(folder / "MALAYCITY_Setup.exe"), "--silent", "--versions", f"{hosting.url}/pc_app/version.json"], timeout=900)
    log = pathlib.Path(os.environ["TEMP"]) / "MALAYCITY_Setup.log"
    print(log.read_text(encoding="utf-8", errors="replace") if log.is_file() else "no log of the installer", flush=True)
    home = pathlib.Path(os.environ["LOCALAPPDATA"]) / "Programs" / "MALAYCITY"
    check(done.returncode == 0 and (home / "malaycity.exe").is_file(), "MALAYCITY_Setup.exe installs the app", f"exit code {done.returncode}")
    return home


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
            text = body if self.path.startswith("/manifest.json") else b"{}"  # launcher.json: tiada berita
            self.send_response(200)
            self.send_header("Content-Length", str(len(text)))
            self.end_headers()
            self.wfile.write(text)

        def log_message(self, *_):
            pass
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), List)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return f"http://127.0.0.1:{server.server_port}/manifest.json"


LIST = []  # pilihan --manifest untuk senarai yang dikurangkan


def download(data):
    skip = [s for s in option("--skip").split(",") if s]
    options = LIST[:] = ["--manifest", list_without(skip)] if skip else []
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
    for number, (keys, seconds) in enumerate(((["w", "space"], 8), (["w", "d"], 5), (["w", "space"], 8))):
        hold(keys, seconds)
        press("lshift")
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
    """Macam kebanyakan pemain: monitor 1080p, seluruh skrin, dalam server."""
    big_screen()
    server = Server()
    server.says("Legacy Network started", 40)
    game = Game("--server", "127.0.0.1:7777", "--name", "Pc_Test", data=data)
    started = game.line("first frame displayed", 300)
    if check(started and "first frame" in started, "GTA starts on the whole screen"):
        a = game.area()
        check(a and a[2] - a[0] == user32.GetSystemMetrics(0) and a[3] - a[1] == user32.GetSystemMetrics(1), "the window covers the whole screen", str(a))
        check(server.says("OnPlayerRequestClass id 0 class 0", 120), "class selection on the whole screen")
        time.sleep(8)
        game.picture("30_whole_screen", 960)
        at = len(server.log())
        game.click(.5, .9447)
        check(server.says("OnPlayerSpawn id 0", 20, at), "a click on SPAWN on the whole screen")
        time.sleep(10)
        game.picture("30_whole_screen_world", 1280)
        user32.ShowWindow(game.window, 6)  # minimum, macam pemain pergi ke tetingkap lain
        time.sleep(8)
        user32.ShowWindow(game.window, 9)
        game.focus()
        time.sleep(4)
        back = game.picture("31_back_from_another_window", 960)
        check(back and bright(back) > 8 and game.alive(), "the picture is back after another window was used")
        server.order("", "the key test is on")
        sees(server, "W after coming back", ["w"], ["UP"])
        say(game.status())
        game.close("whole screen")
    game.stop()
    game.report("whole screen")
    server.process.kill()


class Server:
    """open.mp dari zip server ujian (tools/test_server). Lognya = apa yang pemain lain dan skrip server nampak. player = siapa yang diarah."""
    def __init__(self, folder=None, player="Pc_Test"):
        folder = folder or pathlib.Path(option("--server")).resolve() / "Server"
        self.file, self.player = PICTURES / "server.log", player
        self.orders = folder / "scriptfiles" / "mc_keys.txt"
        self.orders.unlink(missing_ok=True)
        out = open(self.file, "wb")
        self.process = subprocess.Popen([str(folder / "omp-server.exe")], cwd=folder, stdin=subprocess.DEVNULL, stdout=out, stderr=out)
        self.lines = Growing(self.file, "cp1252")

    def log(self):
        return self.lines.read()

    def says(self, text, seconds, after=0):
        return wait(lambda: text in self.log()[after:], seconds, 0.1)

    def order(self, words, answer, seconds=12, name=None):
        """Arahan mc_keys.pwn untuk seorang pemain (satu fail, skrip memadamnya selepas dibaca); tunggu jawapannya dalam log."""
        at = len(self.log())
        wait(lambda: not self.orders.exists(), 5, 0.05)
        whole = self.orders.with_suffix(".new")
        whole.write_text(f"{name or self.player} {words}", encoding="cp1252")
        whole.replace(self.orders)
        return self.says(answer, seconds, at)

    def where(self, name=None):
        """Tempat, laju dan keadaan pemain di server; {} = tiada jawapan."""
        at, name = len(self.log()), name or self.player
        if not self.order("where", f"] {name} at ", 5, name) and not self.order("where", f"] {name} at ", 5, name):
            return {}
        names = "x y z angle speed state vehicle seat health weapon ammo action".split()
        line = re.search(re.escape(name) + r" at (\S+) (\S+) " + " ".join((r"(\S+)" if n == "z" else n + r" (\S+)") for n in names[2:]), self.log()[at:])
        return dict(zip(names, (float(v) for v in line.groups()))) if line else {}


def samp(data):
    server = Server()
    if not check(server.says("Legacy Network started", 40), "the open.mp server starts", server.log()[-800:]):
        return
    game = Game("--server", "127.0.0.1:7777", "--window", "960x540", "--name", "Pc_Test", data=data)
    joined = game.line(r"network: .* -> connected", 420)
    say(str(joined))
    if check(joined and "connected" in joined, "joins an open.mp server"):
        game.focus()
        time.sleep(15)
        game.picture("20_class_selection")
        check(server.says("OnPlayerRequestClass", 20), "the server asks for a class")
        say(game.status())
        controls(game, server)
        check(game.alive(), "the game keeps running on the server")
        say(game.status())
        game.close("on a server")
    game.stop()
    game.report("on a server")
    print("======== server")
    print("\n".join(server.log().splitlines()[-400:]), flush=True)
    server.process.kill()


def ui(data):
    """Fasa P3: macam pemain, dari launcher sampai menu jeda. Tempat butang = pecahan tetingkap 16:9, diukur dalam Chrome."""
    big_screen()
    server = Server()
    if not check(server.says("Legacy Network started", 40), "the open.mp server starts", server.log()[-800:]):
        return
    (APP / "malaycity.ini").write_text("[launcher]\nname=Pc_Test\nsamp=1\naddress=127.0.0.1:7777\nfullscreen=0\nwindow=1280x720\n", encoding="utf-8")
    game = Launcher(*LIST, data=data)
    if not check(game.home(90), "the launcher checks the files and shows PLAY"):
        game.picture("70_launcher")
        game.stop()
        return game.report("interface")
    game.focus()
    time.sleep(2)
    game.picture("70_launcher", 900)
    began = time.time()
    game.press_at(Launcher.PLAY)
    if not check(game.becomes_game(), "PLAY opens the game window"):
        game.stop()
        return game.report("interface")

    say("-------- loading")
    frames, moves = [], 0
    while time.time() - began < 300 and "loading screen: game loaded in" not in game.log() and game.alive():
        a = game.area()
        frames.append(ImageGrab.grab(a, all_screens=True).convert("RGB") if a else None)
        if len(frames) > 1 and frames[-1] and frames[-2] and frames[-1].size == frames[-2].size:
            moves += ImageChops.difference(frames[-1], frames[-2]).getbbox() is not None
        if len(frames) in (3, 8, 16, 28):
            game.picture(f"71_loading_{len(frames)}", 480)
        time.sleep(0.7)
    say(f"GTA loaded in {time.time() - began:.0f} s, {len(frames)} pictures of the loading screen, {moves} times something had moved")
    check(len(frames) > 3 and moves >= (len(frames) - 1) * 0.8, "the loading screen keeps moving while GTA loads", f"{moves} of {len(frames) - 1}")
    joined = game.line(r"network: .* -> connected", 120)
    check(joined and "connected" in joined, "and joins the server typed in the launcher", str(joined))

    say("-------- class selection")
    check(user32.GetForegroundWindow() == game.window, "the game window is the active one without a click")
    check(server.says("OnPlayerRequestClass id 0 class 0", 60), "the server asks for a class")
    check(game.line("UI: the page is in the game picture", 60), "the page is drawn inside the game picture")
    time.sleep(6)
    game.focus()
    game.picture("72_class_selection", 900)
    for place, number in (((.5933, .9447), 1), ((.5933, .9447), 2), ((.4067, .9447), 1)):
        at = len(server.log())
        game.click(*place)
        check(server.says(f"OnPlayerRequestClass id 0 class {number}", 10, at), f"a click on the arrow: class {number + 1}")
        time.sleep(1.5)
    at = len(server.log())
    game.click(.5, .9447)
    check(server.says("OnPlayerSpawn id 0 #1 (class 1)", 20, at), "a click on SPAWN")
    time.sleep(8)
    game.picture("73_in_the_world", 900)
    say(game.status())

    say("-------- chat")
    at = len(server.log())
    press("t")
    time.sleep(0.8)
    typing("hello from the PC")
    game.picture("74_typing", 900)
    press("enter")
    check(server.says("OnPlayerText id 0: hello from the PC", 8, at), "T, type, ENTER: the server gets the text", server.log()[at:][-300:])
    time.sleep(0.5)
    check(server.order("", "the key test is on"), "the server writes the keys it sees")
    sees(server, "W after chatting", ["w"], ["UP"])
    at, begun = len(server.log()), len(game.log())
    press("t")
    time.sleep(0.6)
    typing("not sent")
    press("esc")
    time.sleep(1)
    check("not sent" not in server.log()[at:], "ESC closes the box, nothing is sent")
    check("menu open" not in game.log()[begun:], "and does not open the pause menu")
    press("t")
    time.sleep(0.6)
    typing(" yet")
    press("enter")
    check(server.says("OnPlayerText id 0: not sent yet", 8, at), "T again: the text is still there", server.log()[at:][-300:])

    say("-------- player list")
    press("tab")
    time.sleep(1.5)
    listed = game.picture("75_player_list", 900)
    sees(server, "W with the player list open", ["w"], ["UP"])
    with_list = game.fps(11)
    press("tab")
    time.sleep(1)
    after = game.picture("75_player_list_closed")
    check(changed(listed, after) > 3, "TAB opens and closes the player list", f"{changed(listed, after):.1f}")
    without = game.fps(11)
    check(with_list > without * 0.7, f"the open list does not slow the game down ({with_list:.0f} FPS, {without:.0f} without it)")

    say("-------- dialogs")
    at, begun = len(server.log()), len(game.log())
    press("t")  # tanpa menunggu: huruf sebelum kotak terbuka pun milik chat (tools/pc/ui_check.py game_keys)
    typing("/s10")
    press("enter")
    check(server.says("sequence started by /s10", 8, at), "a command typed at once after T")

    def answer(number, action, expected, what):
        begin = len(server.log())
        check(game.line(rf"ShowDialog: id {1000 + number},", 20, begun), f"dialog {number} arrives")
        time.sleep(0.9)
        if number in (1, 2, 3, 5):
            game.picture(f"76_dialog_{number}", 900 if number in (2, 5) else 480)
        action()
        check(server.says(f"dialog {1000 + number}, {expected}", 8, begin), what, "\n".join(re.findall(r".*OnDialogResponse.*", server.log()[begin:])))

    def row_and_button():
        game.click(.5, .5171)
        time.sleep(0.5)
        game.click(.6554, .6362)

    answer(1, lambda: press("enter"), "response 1, listitem -1", "message box: ENTER")
    answer(2, lambda: (typing("hello MALAYCITY"), press("enter")), 'response 1, listitem -1, inputtext "hello MALAYCITY"', "input: type and ENTER")
    answer(3, lambda: (press("down"), press("enter")), 'response 1, listitem 1, inputtext "Item B"', "list: arrow down and ENTER")
    answer(4, lambda: (typing("secret12"), press("esc")), 'response 0, listitem -1, inputtext "secret12"', "password: ESC is the right button")
    answer(5, row_and_button, 'response 1, listitem 1, inputtext "Sawnoff"', "table: the mouse chooses a row and presses Buy")
    answer(6, lambda: (press("down"), press("enter")), 'response 1, listitem 1, inputtext "Sultan"', "table with headings")
    check(server.says("step 8", 20, at) or server.says("step 9", 5, at), "the server closes a dialog itself")
    time.sleep(3)
    at = len(server.log())
    press("tab")
    time.sleep(1.5)
    game.point_at(.5, .2079)
    game.picture("75_player_list_name")
    area = game.area()
    game.double_click_at((area[2] - area[0]) * .5, (area[3] - area[1]) * .2079)
    check(server.says("OnPlayerClickPlayer: Pc_Test", 8, at), "a double click on a name in the player list")
    time.sleep(1)
    game.picture("77_chat_full", 900)
    pause_menu(game)
    say(game.status())
    log = game.log()
    check("page error" not in log, "no errors in the page", str(re.findall(r".*page error.*", log)[:5]))
    check(game.alive(), "the game keeps running")
    at = len(server.log())
    press("t")
    typing("/q")
    press("enter")
    game.ended("/q closes the game")
    check(server.says("left, reason 1", 5, at), "and the server knows it at once")
    game.report("interface")
    print("======== server")
    print("\n".join(server.log().splitlines()[-250:]), flush=True)
    server.process.kill()


class CursorInfo(ctypes.Structure):
    _fields_ = [("size", win.DWORD), ("flags", win.DWORD), ("cursor", win.HANDLE), ("at", win.POINT)]


POINTERS = (32512, 32513, 32514, 32515, 32642, 32643, 32644, 32645, 32646, 32648, 32649, 32650)  # IDC_ARROW sampai IDC_APPSTARTING
user32.LoadCursorW.restype, user32.LoadCursorW.argtypes = win.HANDLE, [win.HINSTANCE, ctypes.c_void_p]


def pointer_shown():
    """Penunjuk yang nampak = penunjuk Windows. SDL menyorok dengan penunjuk kosong buatannya sendiri, yang ada pemegang juga."""
    look(1, 0, 1)  # Windows menukar rupa penunjuk bila tetikus bergerak sahaja
    look(-1, 0, 1)
    time.sleep(0.15)
    info = CursorInfo(size=ctypes.sizeof(CursorInfo))
    return bool(user32.GetCursorInfo(ctypes.byref(info)) and info.flags & 1 and info.cursor in [user32.LoadCursorW(None, n) for n in POINTERS])


def difference(a, b, part):
    """Beza purata (0 - 255) satu petak (pecahan gambar) antara dua gambar."""
    if not a or not b or a.size != b.size:
        return 0
    box = [round(v * (a.width, a.height)[i % 2]) for i, v in enumerate(part)]
    data = ImageChops.difference(a.crop(box), b.crop(box)).convert("L").tobytes()
    return sum(data) / max(1, len(data))


def pc_way(data):
    """Fasa P4: SA-MP macam di PC. Kekunci pilih kelas, F4 - F10, menu server, TextDraw, voice, editor objek, peta, ALT+TAB, butang X."""
    big_screen()
    server = Server()
    if not check(server.says("Legacy Network started", 40), "the open.mp server starts", server.log()[-800:]):
        return
    os.environ["SDL_AUDIODRIVER"] = "dummy"  # mesin GitHub tiada mikrofon, dan server hanya mendaftarkan kekunci bercakap kepada yang ada: mikrofon senyap SDL sendiri
    game = Game("--server", "127.0.0.1:7777", "--window", "1280x720", "--name", "Pc_Test", data=data)
    del os.environ["SDL_AUDIODRIVER"]
    joined = game.line(r"network: .* -> connected", 420)
    if not check(joined and "connected" in joined, "joins an open.mp server", str(joined)):
        game.stop()
        game.report("the PC way")
        return server.process.kill()
    check(server.says("OnPlayerRequestClass id 0 class 0", 60), "the server asks for a class")
    game.line("UI: the page is in the game picture", 60)
    time.sleep(6)
    game.focus()

    say("-------- class selection with the keyboard")
    for name, number in (("right", 1), ("right", 2), ("left", 1)):
        at = len(server.log())
        press(name)
        check(server.says(f"OnPlayerRequestClass id 0 class {number}", 10, at), f"arrow {name}: class {number + 1}")
        time.sleep(1)
    at = len(server.log())
    press("lshift")
    check(server.says("OnPlayerSpawn id 0 #1 (class 1)", 20, at), "SHIFT spawns")
    time.sleep(6)
    server.order("", "the key test is on")
    server.order("field", "on the field")
    time.sleep(10)
    game.focus()

    def logged(name, text, keys=1):
        begin = len(game.log())
        for _ in range(keys):
            press(name)
        return game.line(re.escape(text), 5, begin)

    say("-------- F keys")
    server.order("sky 1 12", "another sky")
    time.sleep(2)
    normal = game.picture("90_normal", 900)
    radar, chat = (0.02, 0.05, 0.13, 0.28), (0.17, 0.08, 0.6, 0.27)
    check(logged("f7", "F7: chat without outline"), "F7: chat without outline")
    check(logged("f7", "F7: chat and GTA HUD hidden"), "F7 again: hidden")
    time.sleep(1)
    hidden = game.picture("91_f7_hidden", 900)
    check(difference(normal, hidden, radar) > 8, "the radar is gone too, like SA-MP PC", f"{difference(normal, hidden, radar):.1f}")
    check(logged("f7", "F7: chat normal"), "F7 once more: normal")
    time.sleep(1)
    back = game.picture("92_f7_normal")
    check(difference(normal, back, radar) < difference(normal, hidden, radar) / 2, "the radar is back", f"{difference(normal, back, radar):.1f}")
    key("f10", True)
    time.sleep(1)
    clean = game.picture("93_f10_held", 900)
    key("f10", False)
    time.sleep(1)
    after = game.picture("94_f10_let_go")
    for what, part in (("radar", radar), ("chat", chat)):
        check(difference(clean, after, part) > 4, f"F10 held: no {what}", f"{difference(clean, after, part):.1f}")
    key("f5", True)
    time.sleep(2.2)
    graphs = game.picture("94_f5_held", 900)
    key("f5", False)
    time.sleep(1)
    after = game.picture("94_f5_let_go")
    box, lines = (0.03, 0.09, 0.26, 0.55), (0.3, 0.08, 0.6, 0.27)  # kotak graf; chat di sebelah kanannya
    check(difference(graphs, after, box) > 15, "F5 held: the graphs on the left", f"{difference(graphs, after, box):.1f}")
    check(difference(clean, graphs, lines) < difference(clean, after, lines) / 2, "no chat behind them, and it comes back",
          f"{difference(clean, graphs, lines):.1f} {difference(clean, after, lines):.1f}")
    press("f1")
    time.sleep(1)
    keys = game.picture("94_f1", 900)
    press("f1")
    time.sleep(1)
    middle = (0.3, 0.35, 0.7, 0.7)
    check(difference(keys, game.picture("94_f1_closed"), middle) > 25, "F1 shows the list of keys, F1 again closes it")
    press("tab")
    time.sleep(1)
    game.picture("94_player_list", 900)
    press("tab")
    time.sleep(1)
    again = game.picture("94_list_closed")
    check(difference(clean, again, radar) > 4 and difference(clean, again, chat) > 4, "TAB twice: the player list is gone, radar and chat are back",
          f"{difference(clean, again, radar):.1f} {difference(clean, again, chat):.1f}")
    check(logged("f9", "F9: kill feed off") and logged("f9", "F9: kill feed on"), "F9 switches the kill feed")
    check(logged("f4", "F4: class selection after the next death"), "F4")
    screens = data / "SAMP" / "screens"
    had = set(screens.glob("*.png"))
    press("f8")
    new = wait(lambda: set(screens.glob("*.png")) - had, 8)
    time.sleep(1)
    if check(new, "F8 writes a file"):
        image = Image.open(new.pop()).convert("RGB")
        shown = game.picture("95_after_f8", 900)
        same = difference(image, shown, (0, 0, 1, 1)) if shown and image.size == shown.size else 255
        if not check(same < 25, "it is the picture on the screen", f"{image.size}, difference {same:.1f}"):
            out = io.BytesIO()
            image.resize((900, 506)).save(out, "JPEG", quality=60)
            print(f"PICTURE 95_the_file {base64.b64encode(out.getvalue()).decode()}", flush=True)
    begin = len(game.log())
    press("t")
    typing("scroll ")
    press("f6")
    server.order("lines 12", "lines sent")
    time.sleep(1)
    newest = game.picture("96_chat")
    press("pageup")
    time.sleep(0.8)
    older = game.picture("97_page_up", 900)
    check(difference(newest, older, chat) > 1, "PAGE UP scrolls the chat", f"{difference(newest, older, chat):.1f}")
    for _ in range(4):
        press("pagedown")
    check("menu open" not in game.log()[begin:], "none of this opens the pause menu")

    say("-------- server menu")
    server.order("menu", "a menu: arrows")
    time.sleep(1)
    check(not pointer_shown(), "a player who can walk keeps the mouse for the camera")
    at = len(server.log())
    press("down")
    press("down")
    game.picture("98_menu", 900)
    press("space")
    check(server.says("menu row 3", 6, at), "arrow down twice skips the row that is off, SPACE picks", server.log()[at:][-300:])
    server.order("menu", "a menu: arrows")
    time.sleep(1)
    sees(server, "W with a menu open", ["w"], ["UP"])
    at = len(server.log())
    press("f")
    check(server.says("left the menu", 6, at), "F leaves it")
    server.order("menu 1", "a menu, you are frozen")
    time.sleep(1.5)
    check(pointer_shown(), "frozen by the server: the mouse pointer comes out")
    frozen = game.picture("99_frozen", 900)
    check(difference(normal, frozen, radar) < difference(normal, hidden, radar) / 2, "radar and money stay while frozen, like SA-MP PC",
          f"{difference(normal, frozen, radar):.1f}")
    at = len(server.log())
    row = menu_row(frozen, 1)
    game.click(*row)
    time.sleep(0.5)
    game.picture("99_menu_mouse", 900)
    game.click(*row)
    check(server.says("menu row 1", 6, at), "a click marks a row, a second one picks it")
    time.sleep(1)
    sees(server, "W after the menu", ["w"], ["UP"])

    say("-------- TextDraws")
    server.order("td", "click ONE or TWO")
    time.sleep(1.5)
    game.point_at(265 / 640, 212 / 448)
    time.sleep(0.8)
    game.picture("100_textdraw_hover", 900)
    for x, word in ((265, "ONE"), (375, "TWO")):
        at = len(server.log())
        game.click(x / 640, 212 / 448)
        check(server.says(f"clicked {word}", 6, at), f"a click on the TextDraw {word}")
    at = len(server.log())
    press("t")
    time.sleep(0.6)
    typing("while choosing")
    press("enter")
    check(server.says("OnPlayerText id 0: scroll while choosing", 8, at), "T still opens the chat, with the text that F6 left in it", server.log()[at:][-300:])
    time.sleep(0.6)
    press("esc")
    check(server.says("stopped choosing", 6, at), "ESC stops it")
    time.sleep(1)
    sees(server, "W after the TextDraws", ["w"], ["UP"])

    say("-------- voice chat")
    game.focus()
    begin = len(game.log())
    for name, code in (("b", "0x42"), ("z", "0x5A")):
        key(name, True)
        check(game.line(f"Activation key {code} down -> sent", 5, begin), f"{name.upper()} held: the voice server knows it")
        game.picture(f"100_talking_{name}")
        key(name, False)
        check(game.line(f"Activation key {code} up -> sent", 5, begin), f"{name.upper()} let go")
    begin = len(game.log())
    press("t")
    time.sleep(0.6)
    typing("bz")
    press("esc")
    time.sleep(1)
    check("Activation key" not in game.log()[begin:], "in the chat box they are letters")

    say("-------- objects")
    server.order("field", "on the field")
    time.sleep(2)
    begin = len(game.log())
    server.order("object", "click the box")
    time.sleep(1.5)
    check(pointer_shown(), "choosing an object: the pointer")
    a, found = game.area(), None
    for y in (.5, .55, .6, .65, .45, .7):
        for x in (.62, .58, .66, .7, .54, .74, .5, .78):
            if not found:
                game.point((a[2] - a[0]) * x, (a[3] - a[1]) * y)
                found = "under the pointer" in game.log()[begin:] and (x, y)
    game.picture("101_object", 900)
    at = len(server.log())
    if check(found, "the box is marked under the pointer", str(found)):
        mouse_button(2)
        time.sleep(0.08)
        mouse_button(4)
        check(server.says("chose the box", 6, at), "a click chooses it")
    line = game.line(r"object editor: centre", 10, begin)
    spots = [tuple(float(v) for v in p) for p in re.findall(r"\((-?\d+), (-?\d+)\)", line or "")]
    if check(len(spots) == 4, "the editor opens", str(line)):
        time.sleep(1)
        game.picture("102_editor", 900)
        centre, handle = spots[0], max(spots[1:3], key=lambda p: abs(p[0] - spots[0][0]) + abs(p[1] - spots[0][1]))
        at = len(server.log())
        game.point(*handle)
        mouse_button(2)
        time.sleep(0.2)
        way = (handle[0] - centre[0], handle[1] - centre[1])
        length = max(1.0, (way[0] ** 2 + way[1] ** 2) ** 0.5)
        for i in range(1, 9):
            user32.SetCursorPos(round(a[0] + handle[0] + way[0] / length * 10 * i), round(a[1] + handle[1] + way[1] / length * 10 * i))
            time.sleep(0.06)
        mouse_button(4)
        check(server.says("the box moved", 6, at), "a handle dragged with the mouse moves it")
        game.picture("103_dragged", 900)
        key("space", True)
        time.sleep(0.6)
        held = pointer_shown()
        look(120, 0)
        key("space", False)
        time.sleep(0.6)
        check(not held and pointer_shown(), "SPACE held: the mouse is the camera again", f"{held} {pointer_shown()}")
        game.picture("104_other_side", 900)
        at = len(server.log())
        press("esc")
        check(server.says("cancelled: the box is", 6, at), "ESC cancels")
    time.sleep(1)
    sees(server, "W after the editor", ["w"], ["UP"])

    say("-------- the map of the pause menu")
    begin = len(game.log())
    press("esc")
    if check(game.line("menu open|GTA menu opened", 15, begin), "ESC opens the pause menu"):
        time.sleep(2)
        game.click(.35, .3)
        time.sleep(2)
        game.picture("105_map", 900)
        at = len(server.log())
        game.point_at(.6, .4)
        press("mouse right")
        check(server.says("OnPlayerClickMap id 0", 8, at), "a right click on the map is told to the server", server.log()[at:][-300:])
        time.sleep(0.5)
        game.picture("106_map_marker", 900)
        for _ in range(3):
            if not game.line("menu closed", 2, begin):
                press("esc")
        check(game.line("menu closed", 4, begin), "ESC goes back to the game")
    time.sleep(2)

    say("-------- ALT+TAB")
    other = subprocess.Popen(["notepad.exe"])
    time.sleep(3)
    game.focus()
    at = len(server.log())
    key("w", True)
    server.says("down UP", 4, at)
    key("lalt", True)
    press("tab", 0.05)
    key("lalt", False)
    check(wait(lambda: user32.GetForegroundWindow() not in (0, game.window), 5), "another window is in front")
    check(server.says("up UP after", 4, at), "W is let go for the server")
    key("w", False)
    at = len(server.log())
    typing("wasd")
    time.sleep(1)
    check("down" not in server.log()[at:], "what is typed there does not reach the game", server.log()[at:][-300:])
    check(game.alive() and game.focus(), "back to the game")
    time.sleep(1)
    sees(server, "W after ALT+TAB", ["w"], ["UP"])
    other.kill()

    say(game.status())
    log = game.log()
    check("page error" not in log, "no errors in the page", str(re.findall(r".*page error.*", log)[:5]))
    at = len(server.log())
    game.close("the PC way")
    check(server.says("left, reason 1", 5, at), "and the server knows it at once", server.log()[at:][-300:])
    game.report("the PC way")
    print("======== server")
    print("\n".join(server.log().splitlines()[-300:]), flush=True)
    server.process.kill()


class DisplayMode(ctypes.Structure):  # DEVMODEW, bahagian paparan
    _fields_ = [("device", win.WCHAR * 32), ("version", win.WORD), ("driver", win.WORD), ("size", win.WORD), ("extra", win.WORD),
                ("fields", win.DWORD), ("position", win.LONG * 2), ("orientation", win.DWORD), ("fixed", win.DWORD), ("color", win.SHORT),
                ("duplex", win.SHORT), ("y_resolution", win.SHORT), ("tt", win.SHORT), ("collate", win.SHORT), ("form", win.WCHAR * 32),
                ("log_pixels", win.WORD), ("bits", win.DWORD), ("width", win.DWORD), ("height", win.DWORD), ("flags", win.DWORD),
                ("frequency", win.DWORD), ("more", win.DWORD * 8)]


def alt_enter():
    key("lalt", True)
    time.sleep(0.1)
    press("enter")
    key("lalt", False)
    time.sleep(4)


def size_of(game):
    a = game.area()
    return (a[2] - a[0], a[3] - a[1]) if a else (0, 0)


def drag_corner(game, width, height, name=None):
    """Tarik bucu kanan bawah tetingkap dengan tetikus, macam pemain, sampai kawasan game width x height."""
    user32.SystemParametersInfoW(0x25, 1, None, 0)  # SPI_SETDRAGFULLWINDOWS: Windows Server lukis garis luar sahaja, PC biasa tetingkap penuh
    r, now = win.RECT(), size_of(game)
    user32.GetWindowRect(game.window, ctypes.byref(r))
    x, y = r.right - 3, r.bottom - 3
    user32.SetCursorPos(x, y)
    look(1, 0, 1)
    look(-1, 0, 1)
    time.sleep(0.4)
    mouse_button(2)
    time.sleep(0.3)
    for n in range(1, 31):
        user32.SetCursorPos(x + (width - now[0]) * n // 30, y + (height - now[1]) * n // 30)
        time.sleep(0.05)
    time.sleep(0.6)
    if name:
        game.picture(name)
    mouse_button(4)
    time.sleep(2.5)


def options(data):
    """Fasa P5: pilihan dalam launcher (malaycity.ini), dalam game sebenar di server."""
    big_screen()
    server = Server()
    if not check(server.says("Legacy Network started", 40), "the open.mp server starts", server.log()[-800:]):
        return
    ini = APP / "malaycity.ini"
    ini.write_text("[launcher]\nname=Pc_Test\nfullscreen=0\nwindow=1280x720\nantialiasing=4\nmouse=50\nsteerwithmouse=1\n"
                   "[keys]\nforward=KeyE\nfire=Mouse1\nlookback=Mouse0\nchat=KeyU\n", encoding="utf-8")
    game = Game("--server", "127.0.0.1:7777", "--name", "Pc_Test", data=data)
    joined = game.line(r"network: .* -> connected", 420)
    if not check(joined and "connected" in joined, "joins an open.mp server", str(joined)):
        game.stop()
        game.report("options")
        return server.process.kill()
    check(server.says("OnPlayerRequestClass id 0 class 0", 60), "the server asks for a class")
    game.line("UI: the page is in the game picture", 60)
    time.sleep(6)
    game.focus()
    say(str(game.line("game: mouse speed", 1)))
    say(str(game.line("smooth edges: ", 1)))
    check(size_of(game) == (1280, 720), "the window has the size in malaycity.ini", str(size_of(game)))
    check(re.search(r"smooth edges: world 1280x720, 4 points", game.log()), "Anti-Aliasing 4x is used", "\n".join(re.findall(r"^.*smooth edges.*$", game.log(), re.M)[:6]))
    at = len(server.log())
    press("lshift")
    check(server.says("OnPlayerSpawn id 0", 20, at), "SHIFT spawns")
    time.sleep(6)
    server.order("", "the key test is on")
    server.order("field", "on the field")
    time.sleep(10)
    game.focus()
    game.picture("100_smooth_edges", 1280)

    say("-------- changed keys")
    sees(server, "E, now Forward", ["e"], ["UP"])
    sees(server, "W, now nothing on foot", ["w"], [])
    server.order("gun 24", "a weapon")
    time.sleep(2)
    sees(server, "the middle button, now Fire", ["mouse middle"], ["FIRE"])
    sees(server, "the left button, now Look Back", ["mouse left"], ["SUBMISSION"])
    check("not valid" not in game.log(), "the keys in malaycity.ini are used")
    at = len(server.log())
    press("u")
    time.sleep(0.8)
    typing("the u key opens it")
    press("enter")
    check(server.says("OnPlayerText id 0: the u key opens it", 8, at), "U opens the chat, letters are letters inside it", server.log()[at:][-300:])
    press("f1")
    time.sleep(1)
    game.picture("101_changed_keys", 900)
    press("f1")
    time.sleep(1)

    say("-------- steering with the mouse")
    server.order("field", "on the field")
    server.order("drive 411", "is here")
    time.sleep(4)
    turn = lambda a, b: (b["angle"] - a["angle"] + 180) % 360 - 180 if a and b else 0  # noqa: E731  (+ = ke kiri)
    key("e", True)
    time.sleep(2)
    a = server.where()
    look(360, 0, 40)
    time.sleep(0.8)
    b = server.where()
    key("e", False)
    server.order("field", "on the field")  # mula semula: di kanan ada bangsal
    server.order("drive 411", "is here")
    time.sleep(4)
    key("e", True)
    time.sleep(2)
    c = server.where()
    look(-360, 0, 40)
    time.sleep(0.8)
    d = server.where()
    key("e", False)
    say(f"straight {a}, mouse right {b}; straight {c}, mouse left {d}")
    check(turn(a, b) < -8, "the mouse to the right turns the car right", f"{turn(a, b):.0f} degrees")
    check(turn(c, d) > 8, "the mouse to the left turns it left", f"{turn(c, d):.0f} degrees")
    server.order("field", "on the field")
    server.order("drive 411", "is here")
    time.sleep(3)

    say("-------- ALT+ENTER")
    whole = (user32.GetSystemMetrics(0), user32.GetSystemMetrics(1))
    begin = len(game.log())
    alt_enter()
    check(size_of(game) == whole, "ALT+ENTER: the whole screen", f"{size_of(game)} of {whole}")
    check(game.line(f"window: {whole[0]}x{whole[1]}, full screen", 5, begin), "GTA draws for the whole screen")
    where = server.where()
    check(where.get("vehicle", 0) > 0 and where.get("state") == 2, "ENTER with ALT does not get out of the car", str(where))
    game.picture("102_whole_screen", 1280)
    sees(server, "E in a car on the whole screen", ["e"], ["SPRINT"])
    begin = len(game.log())
    alt_enter()
    check(size_of(game) == (1280, 720), "ALT+ENTER again: the window has its old size", str(size_of(game)))
    check(game.line("window: 1280x720", 5, begin), "GTA draws for the window")
    game.picture("103_window_again", 640)

    say("-------- a dragged window")
    press("tab")  # senarai pemain: penunjuk tetikus muncul, macam pemain yang mahu menarik tetingkap
    time.sleep(1)
    begin = len(game.log())
    drag_corner(game, 1000, 640, "104_while_dragging")
    size, told = size_of(game), re.findall(r"window: (\d+)x(\d+)", game.log()[begin:])
    check(abs(size[0] - 1000) < 25 and abs(size[1] - 640) < 25, "the corner follows the mouse", str(size))
    check(len(told) > 3 and told[-1] == (str(size[0]), str(size[1])), "GTA follows while it is dragged and ends with the right size", f"{size} {told[-8:]}")
    game.picture("105_dragged", 1000)
    drag_corner(game, 400, 250)
    check(size_of(game) == (800, 450), "a window cannot be made smaller than 800x450", str(size_of(game)))
    press("tab")
    time.sleep(1.5)
    game.picture("106_smallest", 800)
    pause_menu(game)

    say("-------- a wide monitor (21:9)")
    r, now = win.RECT(), size_of(game)
    user32.GetWindowRect(game.window, ctypes.byref(r))
    user32.SetWindowPos(game.window, None, 60, 60, r.right - r.left - now[0] + 1720, r.bottom - r.top - now[1] + 720, 4)
    time.sleep(4)
    game.focus()
    check(size_of(game) == (1720, 720), "the window is 21:9", str(size_of(game)))
    normal = game.picture("107_wide", 1720)
    key("f10", True)
    time.sleep(1)
    clean = game.picture("107_wide_clean")
    key("f10", False)
    time.sleep(1)
    if normal and clean:
        edge = ImageChops.difference(normal.crop((0, 0, 400, 3)), clean.crop((0, 0, 400, 3))).convert("L").tobytes()
        check(sum(edge) / len(edge) < 6, "the radar does not reach the top edge of the picture", f"{sum(edge) / len(edge):.1f}")
        check(difference(normal, clean, (0.01, 0.04, 0.16, 0.36)) > 4, "and it is there", f"{difference(normal, clean, (0.01, 0.04, 0.16, 0.36)):.1f}")
    sees(server, "E after all of it", ["e"], ["SPRINT"])
    say(game.status())
    game.close("options")
    game.report("options")
    text = ini.read_text(encoding="utf-8", errors="replace")
    saved = {k: re.search(rf"^{k}\s*=\s*(\S+)", text, re.M) for k in ("window", "fullscreen", "forward", "fire", "lookback", "chat")}
    check({k: v and v.group(1) for k, v in saved.items()} == {"window": "1720x720", "fullscreen": "0", "forward": "KeyE", "fire": "Mouse1", "lookback": "Mouse0", "chat": "KeyU"},
          "malaycity.ini keeps the last size and the changed keys", text)
    print("======== server")
    print("\n".join(server.log().splitlines()[-200:]), flush=True)
    server.process.kill()


def gpu(data):
    """Pemacu grafik dimulakan semula semasa bermain (tools/pc/gpu_check/d3d11.c): server diberitahu, program dibuka semula dan masuk balik."""
    test = pathlib.Path(option("--gpu", "none"))
    if not check(test.is_file(), "the test d3d11.dll is here", str(test)):
        return
    server = Server()
    if not check(server.says("Legacy Network started", 40), "the open.mp server starts", server.log()[-800:]):
        return
    shutil.copyfile(test, APP / "d3d11.dll")
    try:
        game = Game("--server", "127.0.0.1:7777", "--name", "Pc_Test", "--window", "1280x720", data=data)
        joined = game.line(r"network: .* -> connected", 420)
        if check(joined and "connected" in joined, "joins an open.mp server", str(joined)):
            game.line("UI: the page is in the game picture", 60)
            time.sleep(8)
            game.picture("gpu_1_before")
            at = len(server.log())
            event = ctypes.windll.kernel32.OpenEventW(2, False, "MALAYCITY-test-gpu-lost")
            check(event and ctypes.windll.kernel32.SetEvent(event), "the graphics driver restarts")
            check(wait(lambda: not game.alive(), 30, 0.2), "the program ends by itself")
            check("the graphics device was lost" in game.log("log_previous.txt") + game.log(), "it knows why")
            check(server.says("left, reason 1", 5, at), "the server knows it at once", server.log()[at:][-600:])
            again = wait(lambda: "the graphics device was lost" not in game.log() and re.search(r"network: .* -> connected", game.log()), 420, 1)
            check(again, "it starts again and is back on the server")
            check(server.says("OnPlayerRequestClass id 0 class 0", 60, at), "where he can choose a class again")
            running = subprocess.run(["tasklist", "/fi", "imagename eq malaycity.exe", "/fo", "csv", "/nh"], capture_output=True, text=True).stdout
            found = re.findall(r'"malaycity.exe","(\d+)"', running)
            if check(len(found) == 1, "one malaycity.exe is running", running):
                game.window, game.process = None, types.SimpleNamespace(pid=int(found[0]), poll=lambda: None, returncode=None)
                time.sleep(10)
                game.picture("gpu_2_started_again")
                check(size_of(game) == (1280, 720), "in a window of the same size", str(size_of(game)))
                return game.report("gpu")
        game.stop()
        game.report("gpu")
    finally:
        subprocess.run(["taskkill", "/f", "/im", "malaycity.exe"], capture_output=True)
        server.process.kill()
        time.sleep(1)
        (APP / "d3d11.dll").unlink(missing_ok=True)


def big_screen(width=1920, height=1080):
    """Mesin GitHub mula dengan 1024 x 768. Ambil mod paling besar yang muat dalam width x height."""
    mode, best, n = DisplayMode(size=ctypes.sizeof(DisplayMode)), None, 0
    while user32.EnumDisplaySettingsW(None, n, ctypes.byref(mode)):
        n += 1
        if mode.bits == 32 and mode.width <= width and mode.height <= height and (not best or mode.width * mode.height > best[0] * best[1]):
            best = (mode.width, mode.height)
    if best:
        mode = DisplayMode(size=ctypes.sizeof(DisplayMode), fields=0x80000 | 0x100000, width=best[0], height=best[1])
        say(f"display mode {best[0]}x{best[1]}: answer {user32.ChangeDisplaySettingsW(ctypes.byref(mode), 0)}")
        time.sleep(3)
    say(f"screen {user32.GetSystemMetrics(0)}x{user32.GetSystemMetrics(1)}, {n} modes, Windows {sys.getwindowsversion().build}")


def scenes(data):
    """Gambar besar dalam log: PICTURE_PART nama bahagian/jumlah base64."""
    big_screen()
    server = Server()
    server.says("Legacy Network started", 40)
    game = Game("--server", "127.0.0.1:7777", "--name", "Pc_Test", data=data)

    def big(name):
        a = game.area()
        image = ImageGrab.grab(a, all_screens=True).convert("RGB")
        out = io.BytesIO()
        image.save(out, "JPEG", quality=86)
        text = base64.b64encode(out.getvalue()).decode()
        parts = [text[i:i + 60000] for i in range(0, len(text), 60000)]
        say(f"{name}: {image.width}x{image.height}, {len(out.getvalue()) // 1024} KB; {game.status()}")
        for i, p in enumerate(parts):
            print(f"PICTURE_PART {name} {i + 1}/{len(parts)} {p}", flush=True)

    joined = game.line(r"network: .* -> connected", 420)
    if check(joined and "connected" in joined, "joins an open.mp server"):
        time.sleep(15)
        game.focus()
        big("class")
        check(server.order("start", "spawned on the field", 40), "spawned")
        server.order("", "the key test is on")
        for name, sky, place, model, keys in (
                ("los_santos_day", "1 12", "1481.0 -1737.5 13.6 0", 0, []),
                ("los_santos_aim", "1 12", "1481.0 -1737.5 13.6 0", -31, ["mouse right"]),
                ("strip_night", "1 22", "2068.0 1400.0 10.9 0", 0, []),
                ("strip_night_drive", "1 22", "2068.0 1330.0 10.9 0", 562, ["w"]),
                ("grove_evening", "1 19", "2495.3 -1687.3 13.6 0", 0, []),
                ("san_fierro_drive", "1 10", "-2681.0 1250.0 55.6 0", 411, ["w"])):
            server.order("sky " + sky, "another sky")
            server.order("go " + place, "moved")
            time.sleep(16)
            server.order("go " + place, "moved")  # tanah dah dimuat
            if model > 0:
                server.order(f"here {model}", "is here")
            elif model < 0:
                server.order(f"gun {-model}", "a weapon")
            time.sleep(8)
            game.focus()
            for k in keys:
                key(k, True)
            time.sleep(4 if keys else 1)
            big(name)
            if model >= 0:  # sekali lagi tanpa HUD GTA
                server.order("hud 0", "hud switched")
                time.sleep(1)
                big(name + "_clean")
                server.order("hud 1", "hud switched")
            for k in keys:
                key(k, False)
            if model < 0:
                server.order("gun 1", "a weapon")
        game.close("scenes")
    game.stop()
    server.process.kill()


def menu_row(image, number, rows=4):
    """Baris menu server (bahagian tetingkap 0-1), dikira dari butang SELECT: panel duduk di bawah log chat, jadi tingginya ikut /pagesize dan /fontsize."""
    unit, found = image.width / 900, []
    part = image.crop((0, 0, round(image.width * .3), image.height)).convert("RGB")
    dots, width = part.tobytes(), part.width
    for y in range(part.height):
        run = longest = 0
        for x in range(width):
            r, g, b = dots[3 * (y * width + x):3 * (y * width + x) + 3]
            run = run + 1 if r > 225 and g < 90 and b < 125 else 0
            longest = max(longest, run)
        if longest > 30 * unit:
            found.append(y)
    if not found:
        say("no SELECT button in the picture")
        return .142, .5
    top = found[-1]
    for y in reversed(found):  # perkataan SELECT memotong warna merah di tengah butang
        if top - y > 14 * unit:
            break
        top = y
    return .142, ((top + found[-1]) / 2 - (26 + 21 * (rows - 1 - number)) * unit) / image.height


def sees(server, name, keys, expected, seconds=1.3):
    """Tahan kekunci: server mesti nampak kekunci SA-MP tu sahaja, selama ia ditahan, dan ia hilang bila dilepas."""
    at = len(server.log())
    for k in keys:
        key(k, True)
    time.sleep(seconds)
    for k in reversed(keys):
        key(k, False)
    time.sleep(0.7)
    new = server.log()[at:]
    down = sorted(set(re.findall(r"Pc_Test down (\w+)", new)))
    held = {k: int(ms) for k, ms in re.findall(r"Pc_Test up (\w+) after (\d+) ms", new)}
    good = down == sorted(expected) and sorted(held) == down and all(ms > seconds * 600 for ms in held.values())
    check(good, f"the server sees {name}: {' + '.join(expected)} as long as it is held", f"down {down}, held {held}")


def controls(game, server):
    """Fasa P2: papan kekunci dan tetikus macam GTA SA PC."""
    if not check(server.order("start", "spawned on the field", 30), "the server spawns the player on the airfield"):
        return
    server.order("field", "on the field")
    time.sleep(12)  # peta dimuat
    game.focus()
    before = game.picture("40_on_foot")
    say(str(server.where()))
    body = before.crop([round(v) for v in (before.width * .42, before.height * .4, before.width * .58, before.height * .98)]).resize((64, 64)) if before else None
    jeans = sum(b > r + 8 for r, b in zip(body.tobytes()[0::3], body.tobytes()[2::3])) / 4096 if body else 0
    check(jeans > 0.02, "skin 0 is CJ: his blue jeans are in the picture", f"{jeans:.3f} of the middle")

    say("-------- keys on foot")
    for name, keys, expected in (
            ("W", ["w"], ["UP"]), ("A", ["a"], ["LEFT"]), ("S", ["s"], ["DOWN"]), ("D", ["d"], ["RIGHT"]),
            ("arrow up", ["up"], ["UP"]), ("arrow left", ["left"], ["LEFT"]), ("arrow down", ["down"], ["DOWN"]), ("arrow right", ["right"], ["RIGHT"]),
            ("left ALT", ["lalt"], ["WALK"]), ("SPACE", ["space"], ["SPRINT"]), ("left SHIFT", ["lshift"], ["JUMP"]), ("F", ["f"], ["SECONDARY_ATTACK"]),
            ("ENTER", ["enter"], ["SECONDARY_ATTACK"]), ("TAB", ["tab"], ["ACTION"]), ("C", ["c"], ["CROUCH"]), ("C again", ["c"], ["CROUCH"]),
            ("Y", ["y"], ["YES"]), ("N", ["n"], ["NO"]), ("H", ["h"], ["CTRL_BACK"]), ("numpad 4", ["num4"], ["ANALOG_LEFT"]),
            ("numpad 6", ["num6"], ["ANALOG_RIGHT"]), ("the left mouse button", ["mouse left"], ["FIRE"]),
            ("the right mouse button", ["mouse right"], ["HANDBRAKE"]), ("the middle mouse button", ["mouse middle"], ["SUBMISSION"]),
            ("W + left ALT", ["w", "lalt"], ["UP", "WALK"]), ("W + SPACE", ["w", "space"], ["SPRINT", "UP"])):
        sees(server, name, keys, expected)
        if name == "TAB":  # ia membuka senarai pemain juga: tekan lagi untuk menutupnya, kalau tidak tetikus milik senarai
            press("tab")
            time.sleep(0.7)

    say("-------- walking, running, sprinting")
    speeds = []
    for keys in (["w", "lalt"], ["w"], ["w", "space"]):
        server.order("field", "on the field")
        time.sleep(3)
        for k in keys:
            key(k, True)
        time.sleep(2)
        a, begin = server.where(), time.time()
        time.sleep(3)
        b, end = server.where(), time.time()
        for k in keys:
            key(k, False)
        speeds.append(((a["x"] - b["x"]) ** 2 + (a["y"] - b["y"]) ** 2) ** 0.5 / (end - begin) if a and b else 0)
        time.sleep(1)
    check(0.3 < speeds[0] < speeds[1] * 0.7 and speeds[1] < speeds[2] * 0.95, "left ALT walks, W runs, SPACE sprints (%.1f, %.1f, %.1f m/s)" % tuple(speeds))
    for _ in range(7):
        press("lshift", 0.06)
    time.sleep(1.5)
    check(user32.GetForegroundWindow() == game.window, "SHIFT seven times: Windows opens no Sticky Keys window")

    say("-------- aiming")
    server.order("field", "on the field")
    server.order("gun 24", "a weapon")
    time.sleep(3)
    before = game.picture("41_gun")
    key("mouse right", True)
    time.sleep(2)
    aimed = game.picture("41_gun_aimed")
    check(changed(before, aimed) > 4, "the right button aims: the camera moves behind the shoulder", f"{changed(before, aimed):.1f}")
    look(150, 0)
    time.sleep(0.5)
    turned = game.picture("41_gun_turned")
    check(changed(aimed, turned) > 4, "the mouse turns the aim", f"{changed(aimed, turned):.1f}")
    loaded = server.where().get("ammo", 0)
    sees(server, "the left button while aiming", ["mouse left"], ["FIRE"], 2)
    left = server.where().get("ammo", loaded)
    check(left < loaded, "the left button fires (%d of %d bullets left)" % (left, loaded))
    key("mouse right", False)
    time.sleep(2)
    after = game.picture("41_gun_down")
    check(changed(turned, after) > 4, "let go: the gun goes down", f"{changed(turned, after):.1f}")
    server.order("gun 34", "a weapon")
    time.sleep(2)
    key("mouse right", True)
    time.sleep(2)
    scope = game.picture("42_scope")
    wheel(5)
    time.sleep(1)
    near = game.picture("42_scope_near")
    key("mouse right", False)
    time.sleep(2)
    after = game.picture("42_scope_closed")
    check(changed(scope, near) > 3 and changed(near, after) > 10, "sniper: the scope opens, the wheel zooms, let go closes it",
          f"{changed(scope, near):.1f}, {changed(near, after):.1f}")

    say("-------- a car")
    server.order("field", "on the field")
    server.order("car 411", "is here")
    time.sleep(5)
    at = len(server.log())
    press("f", 0.25)
    if not check(server.says("Pc_Test state 2 ", 25, at), "F gets in as the driver"):
        server.order("drive 411", "is here")
    time.sleep(4)
    game.picture("50_car")
    for name, keys, expected in (
            ("S", ["s"], ["JUMP"]), ("SPACE", ["space"], ["HANDBRAKE"]), ("A", ["a"], ["LEFT"]), ("arrow right", ["right"], ["RIGHT"]), ("H", ["h"], ["CROUCH"]),
            ("CAPS LOCK", ["capslock"], ["CROUCH"]), ("Q", ["q"], ["LOOK_LEFT"]), ("E", ["e"], ["LOOK_RIGHT"]), ("left CTRL", ["lctrl"], ["ACTION"]),
            ("left ALT", ["lalt"], ["FIRE"]), ("the left mouse button", ["mouse left"], ["FIRE"]), ("2", ["2"], ["SUBMISSION"]),
            ("numpad 8", ["num8"], ["ANALOG_UP"]), ("numpad 2", ["num2"], ["ANALOG_DOWN"]), ("numpad 4", ["num4"], ["ANALOG_LEFT"]),
            ("numpad 6", ["num6"], ["ANALOG_RIGHT"]), ("Y", ["y"], ["YES"]), ("N", ["n"], ["NO"]), ("W", ["w"], ["SPRINT"])):
        sees(server, name + " in a car", keys, expected)
    press("capslock")  # lampunya mati semula: huruf yang ditaip selepas ni kecil
    server.order("drive 411", "is here")
    time.sleep(4)
    a = server.where()
    key("w", True)
    time.sleep(5)
    b = server.where()
    game.picture("50_car_fast")
    key("w", False)
    key("s", True)
    time.sleep(6)
    c = server.where()
    key("s", False)
    check(a and b and c and b["speed"] > 8 and a["x"] - b["x"] > 5, "W drives forward (%.0f m/s)" % b.get("speed", 0), f"{a} {b}")
    check(c and c["speed"] < b.get("speed", 0), "S brakes (%.0f m/s)" % c.get("speed", 0))
    look(-700, 60)
    time.sleep(0.4)
    game.picture("50_car_look")
    pictures = []
    for number in range(5):
        press("v", 0.25)
        time.sleep(1.5)
        pictures.append(game.picture(f"51_camera_{number}", 320))
    check(all(changed(x, y) > 3 for x, y in zip(pictures, pictures[1:])), "V changes the camera every time", str([round(changed(x, y)) for x, y in zip(pictures, pictures[1:])]))
    at = len(server.log())
    press("enter", 0.25)
    check(server.says("Pc_Test state 1 ", 20, at), "ENTER gets out")
    time.sleep(3)
    server.order("field", "on the field")
    server.order("car 411", "is here")
    time.sleep(4)
    at = len(server.log())
    press("g", 0.25)
    check(server.says("Pc_Test state 3 ", 25, at), "G gets in as a passenger")
    time.sleep(3)
    game.picture("52_passenger")

    say("-------- other vehicles")
    server.order("drive 522", "is here")
    time.sleep(4)
    key("w", True)
    time.sleep(2)
    key("down", True)
    time.sleep(1.5)
    game.picture("53_motorbike")
    check(server.where().get("speed", 0) > 4, "NRG-500: W drives, arrow down leans back")
    key("down", False)
    key("w", False)
    server.order("drive 596", "is here")
    time.sleep(4)
    at = len(server.log())
    press("h", 0.15)
    on = server.says("Pc_Test siren on", 5, at)
    press("h", 0.15)
    check(on and server.says("Pc_Test siren off", 5, at), "police car: H switches the siren on and off")
    server.order("drive 530", "is here")
    time.sleep(4)
    before = game.picture("54_forklift")
    sees(server, "numpad 8 in a forklift", ["num8"], ["ANALOG_UP"], 4)
    after = game.picture("54_forklift_up")
    check(changed(before, after) > 0.3, "the fork goes up", f"{changed(before, after):.2f}")
    server.order("drive 497", "is here")
    time.sleep(4)
    a = server.where()
    key("w", True)
    wait(lambda: server.where().get("z", 0) > a.get("z", 0) + 15, 45, 2)
    b = server.where()
    key("up", True)
    time.sleep(4)
    c = server.where()
    game.picture("55_helicopter")
    key("up", False)
    key("w", False)
    check(a and b and b["z"] > a["z"] + 5, "helicopter: W climbs (%.0f m)" % (b.get("z", 0) - a.get("z", 0)))
    check(b and c and ((b["x"] - c["x"]) ** 2 + (b["y"] - c["y"]) ** 2) ** 0.5 > 3, "arrow up flies forward", f"{b} {c}")
    server.order("drive 513", "is here")
    time.sleep(4)
    a = server.where()
    key("w", True)
    wait(lambda: server.where().get("speed", 0) > 28, 25, 1)
    press("2", 0.3)
    for _ in range(5):  # tarik sikit-sikit macam pemain; ditarik terus = pusingan penuh dan jatuh
        press("down", 0.35)
        time.sleep(0.5)
    b = server.where()
    game.picture("56_aeroplane")
    key("w", False)
    check(a and b and b["z"] > a["z"] + 6, "aeroplane: W and arrow down take off (%.0f m)" % (b.get("z", 0) - a.get("z", 0)), f"{a} {b}")

    say("-------- jetpack, parachute, shooting out of the window")
    server.order("field", "on the field")
    server.order("jetpack", "a jetpack")
    time.sleep(3)
    a = server.where()
    key("space", True)
    time.sleep(3)
    b = server.where()
    game.picture("60_jetpack")
    key("space", False)
    key("lshift", True)
    down = wait(lambda: server.where().get("z", 99) < a.get("z", 0) + 0.5, 25, 1)
    key("lshift", False)
    check(a and b and b["z"] > a["z"] + 3 and down, "jetpack: SPACE rises (%.0f m), SHIFT comes down" % (b.get("z", 0) - a.get("z", 0)), f"{a} {b}")
    time.sleep(1)
    press("f", 0.3)
    time.sleep(1.5)
    check(b.get("action") == 2 and server.where().get("action") == 0, "F takes the jetpack off")
    server.order("fall", "in the air")
    time.sleep(6)
    a = server.where()
    press("mouse left", 0.3)
    time.sleep(5)
    b = server.where()
    game.picture("61_parachute")
    check(a and b and a["speed"] > 20 and b["speed"] < a["speed"] * 0.6, "parachute: the left button opens it (%.0f, then %.0f m/s)" % (a.get("speed", 0), b.get("speed", 0)), f"{a} {b}")
    server.order("ride 411", "is here")
    time.sleep(5)
    a = server.where()
    press("h", 0.3)
    time.sleep(2)
    key("mouse left", True)
    time.sleep(2)
    game.picture("62_drive_by")
    key("mouse left", False)
    b = server.where()
    check(a and b and a["seat"] == 1 and b["ammo"] < a["ammo"], "passenger: H and the left button shoot out of the window (%.0f of %.0f)" % (b.get("ammo", 0), a.get("ammo", 0)), f"{a} {b}")
    server.order("field", "on the field")
    time.sleep(3)


def main():
    global APP
    ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")  # log game: chat dan nama bukan ASCII
    PICTURES.mkdir(parents=True, exist_ok=True)
    say(f"screen {user32.GetSystemMetrics(0)}x{user32.GetSystemMetrics(1)}")
    sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
    sys.dont_write_bytecode = True
    if option("--hosting"):
        APP = install(pathlib.Path(option("--hosting")).resolve())
    data = APP / "data"
    import final
    import pages
    here = sys.modules[__name__]
    parts = {"offline": offline, "ui": ui, "samp": samp, "screen": screen, "scenes": scenes, "pcway": pc_way, "options": options, "gpu": gpu,
             "cef": lambda data: pages.run(here, data)}
    parts.update({name: (lambda data, run=run: run(here, data)) for name, run in final.PARTS.items()})
    if download(data):
        for part in option("--parts", "offline,ui,samp,screen").split(","):
            say(f"---------------- {part}")
            (APP / "malaycity.ini").unlink(missing_ok=True)
            try:
                parts[part](data)
            except Exception as e:  # bahagian seterusnya tetap diuji: data 2 GB dah dimuat turun
                import traceback
                traceback.print_exc()
                check(False, f"the test of the part {part} itself", str(e))
                for program in ("malaycity.exe", "omp-server.exe", "samp_bot.exe"):  # port dan paip mesti kosong untuk bahagian seterusnya
                    subprocess.run(["taskkill", "/f", "/im", program], capture_output=True)
    print(f"\n{len(failed)} failed" + "".join(f"\n  {f}" for f in failed))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
