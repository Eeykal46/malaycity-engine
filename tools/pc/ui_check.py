#!/usr/bin/env python3
"""Python 3 + Pillow, tools/pc/ui_check.py, Windows (CI: pc_ui.yml): bukti lapisan UI PC (platform/pc/webview) dengan ui_proof.exe.

    python -I tools/pc/ui_check.py <folder ui_proof.exe> <folder gambar> <folder source/ui>

Papan kekunci dan tetikus sebenar (SendInput, dari tools/pc/drive.py). Setiap langkah: baris PASS / FAIL. Tak perlu data game.
"""
import http.server
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import ctypes  # noqa: E402

import drive  # noqa: E402  (baca argv[1] dan argv[2] yang sama)
from drive import APP, PICTURES, check, key, press, say, typing, wait, wheel  # noqa: E402
from PIL import Image, ImageGrab  # noqa: E402

UI = pathlib.Path(sys.argv[3]).resolve()
REPO = pathlib.Path(__file__).resolve().parents[2]
CEF_SCRIPT = REPO / "source/malaycity/cef/page/cef.js"
WORLD, RED, GREEN = (40, 120, 200), (255, 46, 77), (0, 200, 120)
# mesin GitHub yang sibuk: Edge kadang-kadang siap selepas game berhenti menunggunya (15 s)
GAME_PAGE = r"UI: the page is ready|mcui/index\.html is open"


def near(a, b, most=3):
    return a is not None and all(abs(x - y) <= most for x, y in zip(a, b))


class Proof(drive.Game):
    """ui_proof.exe: arahan lewat stdin, jawapan lewat stdout."""
    kind = None

    def __init__(self, pages, first, size=(960, 540), browser=None, like_game="", **environment):
        self.window, self.lines, self.size = None, [], size
        self.files = browser or tempfile.mkdtemp(prefix="mc_ui_")
        self.process = subprocess.Popen([str(APP / "ui_proof.exe"), str(pages).replace("\\", "/"), first, self.files.replace("\\", "/"), *map(str, size), *like_game.split()],
                                        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=APP,
                                        env={**os.environ, **environment})
        threading.Thread(target=self.read, daemon=True).start()

    def read(self):
        for line in self.process.stdout:
            text = line.decode("utf-8", "replace").rstrip()
            self.lines.append(text)
            print("  | " + text[:300], flush=True)

    def order(self, text):
        try:
            self.process.stdin.write((text + "\n").encode())
            self.process.stdin.flush()
        except OSError:
            say(f"the program did not take the order {text!r}")

    def answer(self, pattern, seconds=8, after=0):
        def find():
            for line in self.lines[after:]:
                found = re.search(pattern, line)
                if found:
                    return found
            return None
        return wait(find, seconds, 0.05)

    def ask(self, order, pattern, seconds=8):
        at = len(self.lines)
        self.order(order)
        return self.answer(pattern, seconds, at)

    def pixel(self, x, y):
        found = self.ask(f"pixel {x} {y}", r"PIXEL \d+ \d+ = (\d+) (\d+) (\d+)")
        return tuple(int(v) for v in found.groups()) if found else None

    def screen(self):
        return ImageGrab.grab(self.area(), all_screens=True).convert("RGB")

    def shot(self, name):
        file = PICTURES / f"{name}.bmp"
        if not self.ask(f"shot {str(file).replace(chr(92), '/')}", r"SHOT .* written"):
            return None
        image = Image.open(file).convert("RGB")
        image.save(PICTURES / f"{name}.png")
        file.unlink()
        out = drive.io.BytesIO()
        image.save(out, "JPEG", quality=70)
        print(f"PICTURE {name} {drive.base64.b64encode(out.getvalue()).decode()}", flush=True)
        return image

    def end(self):
        self.order("quit")
        wait(lambda: self.process.poll() is not None, 15, 0.1)
        if self.process.poll() is None:
            self.process.kill()
            return "still running"
        return self.process.poll()


def edge(kind):
    """ID proses WebView2 ui_proof: "renderer" (halaman) atau "browser" (induk semuanya)."""
    text = subprocess.run(["pwsh", "-NoProfile", "-Command",
                           "Get-CimInstance Win32_Process -Filter \"name='msedgewebview2.exe'\" | % { \"$($_.ProcessId)|$($_.CommandLine)\" }"],
                          capture_output=True, text=True).stdout
    rows = [r.split("|", 1) for r in text.splitlines() if "|" in r and "mc_ui_" in r]
    return [int(p) for p, line in rows if (f"--type={kind}" in line if kind != "browser" else "--type=" not in line)]


def colours(p, w, h, what):
    """Gambar game yang dibaca balik dari GPU, dan apa yang benar-benar ada di skrin."""
    places = {"an empty place shows the game": ((12, 12), WORLD), "a half black box": ((90, 70), (20, 60, 100)), "the red box": ((210, 70), RED),
              "the box in the corner": ((w - 60, h - 40), GREEN)}
    screen = p.screen()
    for name, (at, wanted) in places.items():
        there = p.pixel(*at)
        check(near(there, wanted), f"{name} ({what})", f"{there}, expected {wanted}")
        check(near(screen.getpixel(at), wanted, 4), f"{name} on the screen too ({what})", f"{screen.getpixel(at)}, expected {wanted}")


def opening():
    """Halaman dalam game dibuka macam malaycity.exe membukanya: sebelum GTA memuat, atas tetingkap."""
    browser = tempfile.mkdtemp(prefix="mc_ui_")
    for ways in ("", "wait", "swap", "top", "pads", "audio", "swap wait", "swap top wait", "pads audio swap top wait"):
        begin = time.time()
        p = Proof(UI, "mcui/index.html?pc=1", (800, 450), browser, like_game=ways)
        ready = p.answer(r"READY", 60)
        taken = time.time() - begin
        p.end()
        if not ways:  # WebView2 kali pertama di mesin yang baru dibuka: Windows baca + imbas ~250 MB; dalam game launcher dah lalui ni
            check(ready, f"the page opens on a fresh machine ({taken:.1f} s)")
        else:
            check(ready and taken < 5, f"the page opens quickly ({ways}: {taken:.1f} s)")


def page_layer():
    p = Proof(APP / "page", "index.html")
    if not check(p.answer(r"READY", 60), "the page opens"):
        return p.end()
    check(p.answer(r"PAGE IN THE PICTURE", 20), "the page is drawn inside the game picture")
    p.focus()
    time.sleep(1)
    colours(p, 960, 540, "first size")
    p.shot("1_first")

    # klik
    at = len(p.lines)
    p.click_at(400, 400)
    check(p.answer(r"GAME MOUSE down 1 at 400 400", 3, at), "a click beside the page goes to the game")
    check(not p.answer(r"PAGE MOUSE|FROM PAGE click", 0.5, at), "and the page does not see it")
    p.point(60, 154)
    check(wait(lambda: near(p.pixel(60, 154), (255, 255, 255)), 3), "the button lights up under the pointer", str(p.pixel(60, 154)))
    p.point(400, 400)
    check(wait(lambda: near(p.pixel(60, 154), RED), 3), "and goes back when the pointer leaves", str(p.pixel(60, 154)))
    at = len(p.lines)
    for n in range(3):
        p.click_at(120, 154)
    check(p.answer(r"FROM PAGE click \[3\]", 3, at), "three clicks on the button reach the page")
    check(not p.answer(r"GAME MOUSE", 0.3, at), "and the game does not see them")
    at = len(p.lines)
    press("w")
    check(p.answer(r"GAME KEY W", 2, at), "after clicking a page button the keyboard still belongs to the game")
    at = len(p.lines)
    p.point(100, 300)
    wheel(-2)
    check(p.answer(r"FROM PAGE scroll \[[1-9]", 3, at), "the mouse wheel scrolls a list of the page")

    # menaip
    for n, text in enumerate(("Hello 123", "second line")):
        at = len(p.lines)
        p.click_at(200, 222)
        check(p.answer(r"PANEL 1", 3, at), f"a click on the text box gives it the keyboard ({n + 1})")
        time.sleep(0.4)
        typing(text)
        if n == 0:
            time.sleep(0.3)
            p.shot("2_typing")
        press("enter")
        found = p.answer(r"FROM PAGE typed (\[.*\])", 3, at)
        check(found and f'"{text}"' in found.group(1), f"the text arrives as typed ({n + 1})", found.group(1) if found else "nothing arrived")
        check(not p.answer(r"GAME KEY", 0.2, at), f"no letter leaks into the game ({n + 1})")
        check(not p.answer(r"GAME FOCUS lost", 0.1, at), f"the game window stays the active window ({n + 1})")
        time.sleep(0.3)
        at = len(p.lines)
        press("w")
        check(p.answer(r"GAME KEY W", 2, at), f"after ENTER the keyboard is the game's again ({n + 1})")

    # saiz
    for w, h in ((800, 600), (1000, 640)):
        at = len(p.lines)
        p.order(f"size {w} {h}")
        check(p.answer(rf"FROM PAGE page_size \[{w},{h},1\]", 5, at), f"the page follows the window to {w} x {h}")
        time.sleep(1.5)
        colours(p, w, h, f"{w} x {h}")
    p.shot("3_resized")

    # laju
    p.ask("speed 6", r"SPEED .*", 12)
    p.ask("latency 20 310 70", r"LATENCY .*", 30)
    p.ask("show 0", r"show 0")
    p.ask("speed 6", r"SPEED .*", 12)
    p.ask("show 1", r"show 1")

    # game sibuk memuat: Windows yang menindan halaman
    p.ask("show 0", r"show 0")
    time.sleep(0.5)
    check(near(p.screen().getpixel((210, 70)), WORLD, 4), "the page can be left out of the picture")
    p.ask("top 1", r"top 1")
    time.sleep(1)
    check(near(p.screen().getpixel((210, 70)), RED, 4), "Windows itself can lay the page over the window", str(p.screen().getpixel((210, 70))))
    check(near(p.screen().getpixel((90, 70)), (20, 60, 100), 4), "also with the half black box", str(p.screen().getpixel((90, 70))))
    p.ask("freeze 4000", r"FROZEN")
    seen = set()
    for _ in range(12):
        image = p.screen()
        row = [image.getpixel((x, image.height - 52))[0] > 128 for x in range(40, 280)]
        seen.add(row.index(True) if True in row else -1)
        time.sleep(0.2)
    say(f"the moving box while the game stands still: {sorted(seen)}")
    check(len(seen) >= 5, "the page keeps moving while the game is busy", str(sorted(seen)))
    found = p.answer(r"THAWED, (\d+) game frames", 8)
    check(found and int(found.group(1)) <= 1, "the game really stood still", found.group(0) if found else "no answer")
    p.ask("top 0", r"top 0")
    p.ask("show 1", r"show 1")
    time.sleep(1)
    check(near(p.pixel(210, 70), RED), "and back into the picture", str(p.pixel(210, 70)))
    check(near(p.screen().getpixel((90, 70)), (20, 60, 100), 4), "drawn once, not twice", str(p.screen().getpixel((90, 70))))

    memory = subprocess.run(["pwsh", "-NoProfile", "-Command",
                             "(Get-Process msedgewebview2 | Measure-Object PrivateMemorySize64 -Sum).Sum / 1MB"], capture_output=True, text=True).stdout
    say(f"memory of all WebView2 processes: {memory.strip()} MB in {len(edge('browser')) + len(edge('renderer'))}+ processes")

    # proses Edge mati
    for kind in ("renderer", "browser"):
        found = edge(kind)
        at = len(p.lines)
        for pid in found:
            subprocess.run(["taskkill", "/f", "/pid", str(pid)], capture_output=True)
        back = p.answer(r"READY", 40, at)
        check(found and back, f"when the {kind} process of Edge dies the page comes back", f"processes {found}")
        time.sleep(2)
        check(near(p.pixel(210, 70), RED), f"and is in the picture again ({kind})", str(p.pixel(210, 70)))

    at = len(p.lines)
    p.focus()
    p.click_at(200, 222)
    p.answer(r"PANEL 1", 3, at)
    time.sleep(0.4)
    key("lalt", True)
    press("f4", 0.05)
    key("lalt", False)
    check(p.answer(r"WINDOW CLOSED", 4, at), "ALT+F4 closes the game while the page has the keyboard")
    check(p.end() == 0, "the program ends by itself", str(p.process.poll()))


def real_page():
    """Halaman UI telefon yang sebenar (source/ui/mcui), tanpa diubah."""
    p = Proof(UI, "mcui/index.html", (1600, 900))
    if check(p.answer(r"READY", 60), "the in-game page of the phones opens on Windows"):
        check(p.answer(r"FROM PAGE ready", 10), "it talks to the app through the same bridge")
        p.focus()
        p.order("scale 1.875")
        p.order('send conn 1')
        p.order('send cmsg {"t": "Welcome to the test server", "c": "FFFFFF"}')
        p.order('send cst {"k": "ok", "t": "Connected", "s": "Test server"}')
        p.order('send spawn {"v": 1, "c": 2, "n": 3, "s": 280}')
        time.sleep(3)
        p.shot("4_phone_page")
        at, begin, found = len(p.lines), time.time(), None
        while not found and time.time() - begin < 15:  # mesin GitHub kadang-kadang tersekat beberapa saat semasa Edge mula
            p.click_at(800, 844)
            found = p.answer(r"FROM PAGE sp_\w+", 2, at)
            if not found:
                p.order("script mcNative.send('seen', JSON.stringify([!!MC.page.S.spw, document.getElementById('spw').className, document.body.className, document.readyState]))")
        check(found, f"a click on its SPAWN button arrives ({time.time() - begin:.1f} s)", "nothing arrived")
        check(not [l for l in p.lines if "page error" in l], "no script errors in the page")
        p.ask("speed 5", r"SPEED .*", 12)
    p.end()


def player_list():
    """TAB di PC: senarai pemain mengambil tetikus sahaja. Papan kekunci milik game sampai kotak cariannya diklik."""
    p = Proof(UI, "mcui/index.html?pc=1", (1600, 900))
    if not check(p.answer(r"READY", 60), "the in-game page opens as it does on a PC"):
        return p.end()
    p.focus()
    p.order("scale 1.1842")
    p.order("send conn 1")
    p.order('send players {"srv": "Test server", "me": 0, "p": [[0, "Pc_Test", "FFFFFF", 5, 20, 0], [7, "Second_Player", "33CCFF", 6, 30, 0]]}')

    def open_list():
        p.order("script MC.key('players')")
        time.sleep(0.8)

    def game_has_keys(what):
        at = len(p.lines)
        press("w")
        check(p.answer(r"GAME KEY W", 2, at), what)

    for leave in ("tab", "esc"):
        open_list()
        game_has_keys("player list open: the keys are still the game's")
        p.click_at(1600 * .6636, 900 * .125)
        time.sleep(0.5)
        at = len(p.lines)
        typing("second")
        report = "script mcNative.send('found', JSON.stringify([document.getElementById('sbQ').value, document.querySelectorAll('#sbList .row').length]))"
        p.order(report)
        check(p.answer(r'FROM PAGE found \["second",1\]', 3, at), "its search box takes the typed letters")
        for letter in "acv":  # salin semua, kemudian tampal di hujung
            if letter == "v":
                press("right")
            key("lctrl", True)
            press(letter)
            key("lctrl", False)
        time.sleep(0.4)
        p.order(report)
        check(p.answer(r'FROM PAGE found \["secondsecond",0\]', 3, at), "CTRL + A, C, V work in it")
        check(not p.answer(r"GAME KEY", 0.3, at), "and nothing of that reaches the game")
        press(leave)
        check(p.answer(r"FROM PAGE sb_close", 2, at), f"{leave} closes the list")
        time.sleep(0.4)
        game_has_keys("the keys are the game's again")
    p.ask("speed 4", r"SPEED .*", 12)
    open_list()
    # mesin GitHub: animasi Windows dimatikan, jadi animasi disebut penuh di sini
    for what, style in (("moving", "animation:bflow 5s linear infinite}X::after{backdrop-filter:blur(12px)}"),
                        ("still (html.still)", "animation:none}X::after{backdrop-filter:none}")):
        css = ("X::before{" + style).replace("X", "html.pc body #sb .panel")
        p.order("script (document.getElementById('try')||document.head.appendChild(Object.assign(document.createElement('style'),{id:'try'})))"
                f".textContent='{css}'")
        time.sleep(0.5)
        found = p.ask("speed 4", r"SPEED (.*)", 12)
        say(f"player list open, edges {what}: {found.group(1) if found else '?'}")
    p.order("script document.getElementById('try').remove()")
    p.shot("5_player_list")
    at = len(p.lines)
    p.click_at(800, 900 * .2432)
    check(not p.answer(r"FROM PAGE sb_click", 1, at), "one click on a name only marks it")
    p.double_click_at(800, 900 * .2432)
    check(p.answer(r"FROM PAGE sb_click \[7\]", 3, at), "a double click chooses it")
    time.sleep(0.5)
    game_has_keys("after the click the keys are the game's")
    check(not [l for l in p.lines if "page error" in l], "no script errors in the page")
    p.end()


class GameKeys(Proof):
    """keys_proof.exe: lapisan UI game yang sebenar (mc_pc_ui.cpp) dengan game palsu yang menulis kekunci yang sampai kepadanya."""

    def __init__(self, frame, pages=UI, browser=None, **environment):
        self.window, self.lines, self.size = None, [], (1280, 720)
        self.files = browser or tempfile.mkdtemp(prefix="mc_ui_").replace("\\", "/")
        self.process = subprocess.Popen([str(APP / "keys_proof.exe"), str(pages).replace("\\", "/"), self.files, str(frame)],
                                        stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=APP,
                                        env={**os.environ, **environment})
        threading.Thread(target=self.read, daemon=True).start()

    def game(self, after):
        return [l.split("GAME ", 1)[1] for l in self.lines[after:] if " GAME " in l]

    def chat(self, after, seconds=6):
        found = self.answer(r"FROM PAGE chat_send (.*)", seconds, after)
        return found.group(1) if found else None


def tap(name):
    key(name, True)
    time.sleep(0.04)
    key(name, False)


def game_keys():
    """Siapa dapat papan kekunci bila chat dibuka dan ditutup. T membuka kotak dalam proses lain, jadi pada PC perlahan ia lewat."""
    for frame, pc in ((8, "a fast PC"), (110, "8 frames a second")):
        p = GameKeys(frame)
        if not check(p.answer(GAME_PAGE, 60), f"{pc}: the game's page opens"):
            p.end()
            continue
        p.focus()
        p.order("send conn 1")
        time.sleep(4)

        at = len(p.lines)
        tap("t")
        typing("Two words: fast")  # huruf pertama T juga, dengan SHIFT
        tap("enter")
        got = p.chat(at)
        check(got == '["Two words: fast"]', f"{pc}: T and typing at once, every letter is in the chat", str(got))
        time.sleep(0.6)
        check(not p.game(at), f"{pc}: the game sees none of these keys", str(p.game(at)))

        at = len(p.lines)
        tap("t")
        typing("helo")
        tap("backspace")
        typing("lo")
        tap("enter")
        got = p.chat(at)
        check(got == '["hello"]', f"{pc}: BACKSPACE works from the first letter", str(got))
        time.sleep(0.6)

        at = len(p.lines)
        key("w", True)
        check(p.answer(r"GAME KEY W down", 2, at), f"{pc}: W is the game's")
        tap("t")
        check(p.answer(r"GAME KEY W up", 3, at), f"{pc}: the chat box opens while W is held: the player stops")
        time.sleep(0.6)
        typing("go")
        at = len(p.lines)
        tap("enter")
        check(p.answer(r"GAME KEY W down", 3, at), f"{pc}: after ENTER he walks on, W is still held", str(p.game(at)))
        key("w", False)
        check(p.answer(r"GAME KEY W up", 2, at), f"{pc}: and stops when W is let go", str(p.game(at)))

        at = len(p.lines)
        tap("t")
        time.sleep(1)
        typing("held")
        for _ in range(25):  # Windows mengulang kekunci yang ditahan
            key("enter", True)
            time.sleep(0.04)
        key("enter", False)
        time.sleep(0.6)
        sent = [l for l in p.lines[at:] if "FROM PAGE chat_send" in l]
        check(len(sent) == 1 and not p.game(at), f"{pc}: ENTER held for a second sends once and is no key of the game", f"{sent} {p.game(at)}")
        at = len(p.lines)
        tap("enter")
        check(p.answer(r"GAME KEY Return up", 2, at), f"{pc}: the next ENTER is the game's")

        at = len(p.lines)
        tap("t")
        typing("no")
        tap("esc")
        check(p.answer(r"FROM PAGE chat_close", 4, at), f"{pc}: ESC closes the box")
        time.sleep(0.8)
        check(not p.game(at), f"{pc}: that ESC does not open the pause menu", str(p.game(at)))
        at = len(p.lines)
        tap("esc")
        check(p.answer(r"GAME ESCAPE", 3, at), f"{pc}: the next ESC does")
        check(not [l for l in p.lines if "page error" in l], f"{pc}: no script errors in the page")
        p.end()


def another_window():
    """Tetingkap lain di belakang game, untuk ALT+TAB."""
    program = subprocess.Popen(["notepad.exe"])
    time.sleep(3)
    return program


def alt_tab(p):
    key("lalt", True)
    time.sleep(0.1)
    tap("tab")
    time.sleep(0.1)
    key("lalt", False)
    return wait(lambda: drive.user32.GetForegroundWindow() not in (0, p.window), 5, 0.1)


def samp_keys():
    """Kekunci SA-MP PC (fasa P4): cara lain membuka chat, teks yang kekal, voice chat, gambar F8, ALT+TAB, ALT+F4."""
    other = another_window()
    for frame, pc in ((8, "a fast PC"), (110, "8 frames a second")):
        p = GameKeys(frame)
        if not check(p.answer(GAME_PAGE, 60), f"{pc}: the game's page opens"):
            p.end()
            continue
        p.focus()
        p.order("send conn 1")
        p.order('send cmsg {"t": "Welcome to the test server", "c": "FFFFFF"}')
        time.sleep(4)

        at = len(p.lines)
        tap("`")
        typing("one")
        tap("enter")
        got = p.chat(at)
        check(got == '["one"]', f"{pc}: the key left of 1 opens the chat, and is no letter in it", str(got))
        time.sleep(0.6)
        at = len(p.lines)
        tap("f6")
        typing("two")
        time.sleep(1)
        tap("f6")
        check(p.answer(r"FROM PAGE chat_close", 4, at), f"{pc}: F6 opens it and closes it")
        time.sleep(0.8)
        tap("t")
        typing(" three")
        tap("enter")
        got = p.chat(at)
        check(got == '["two three"]', f"{pc}: what was typed is still there when it opens again", str(got))
        time.sleep(0.6)
        check(not p.game(at), f"{pc}: the game sees none of these keys", str(p.game(at)))

        # voice
        at = len(p.lines)
        key("b", True)
        check(p.answer(r"VOICE KEY B down", 2, at), f"{pc}: B held: the microphone is on")
        key("b", False)
        check(p.answer(r"VOICE KEY B up", 2, at), f"{pc}: B let go: off")
        at = len(p.lines)
        key("b", True)
        p.answer(r"VOICE KEY B down", 2, at)
        tap("t")
        check(p.answer(r"VOICE KEY B up", 4, at), f"{pc}: the chat opens while B is held: off")
        key("b", False)
        time.sleep(0.8)
        at = len(p.lines)
        typing("bz")
        tap("enter")
        got = p.chat(at)
        check(got == '["bz"]' and not p.answer(r"VOICE KEY . down", 0.3, at), f"{pc}: B and Z are letters while typing", str(got))
        time.sleep(0.6)

        # F7 dan F5 sampai kepada game dari dua tempat
        at = len(p.lines)
        tap("f7")
        check(p.answer(r"SA-MP KEY f7 down", 2, at), f"{pc}: F7 while playing")
        key("f5", True)
        check(p.answer(r"SA-MP KEY f5 down", 2, at) and not p.answer(r"SA-MP KEY f5 up", 0.3, at), f"{pc}: F5 held while playing")
        key("f5", False)
        check(p.answer(r"SA-MP KEY f5 up", 2, at), f"{pc}: F5 let go")
        tap("t")
        time.sleep(1)
        at = len(p.lines)
        tap("f7")
        check(p.answer(r'FROM PAGE hotkey \["f7",1\]', 2, at), f"{pc}: F7 while typing")
        key("f5", True)
        check(p.answer(r'FROM PAGE hotkey \["f5",1\]', 2, at) and not p.answer(r'FROM PAGE hotkey \["f5",0\]', 0.3, at), f"{pc}: F5 held while typing")
        key("f5", False)
        check(p.answer(r'FROM PAGE hotkey \["f5",0\]', 2, at) and not p.answer(r"FROM PAGE ready", 1, at), f"{pc}: F5 let go, and the page was not loaded again")

        tap("esc")
        time.sleep(0.8)

        # F1: halaman sahaja, dibuka dari game dan ditutup dari halaman
        at = len(p.lines)
        tap("f1")
        check(p.answer(r"FROM PAGE panel \[1\]", 4, at), f"{pc}: F1 opens the list of keys")
        time.sleep(0.4)
        at = len(p.lines)
        tap("f1")
        check(p.answer(r"FROM PAGE panel \[0\]", 4, at) and not p.game(at), f"{pc}: F1 again closes it", str(p.game(at)))
        time.sleep(0.6)
        tap("t")
        time.sleep(1)

        # ALT+ENTER, dengan kotak chat terbuka dan tanpanya
        def alt_enter():
            at = len(p.lines)
            key("lalt", True)
            press("enter", 0.05)
            key("lalt", False)
            return p.answer(r"WINDOW SWITCH", 3, at) and not p.answer(r"WINDOW SWITCH.*WINDOW SWITCH|chat_send|GAME KEY Return", 0.3, at)

        check(alt_enter(), f"{pc}: ALT+ENTER while typing: another window mode, nothing is sent")
        tap("esc")
        time.sleep(0.8)
        check(alt_enter(), f"{pc}: ALT+ENTER while playing")
        for on, what in ((1, "the mouse is the camera: no pointer"), (0, "and the pointer comes back")):
            at = len(p.lines)
            p.order(f"look {on}")
            p.answer(f"LOOK {on}", 3, at)
            time.sleep(0.4)
            check(drive.pointer_shown() == (not on), f"{pc}: {what}")
        tap("t")
        time.sleep(1)

        # gambar F8, dengan kotak chat terbuka
        for n, where in enumerate(("while typing", "while playing")):
            at = len(p.lines)
            tap("f8")
            saved = p.answer(r"NOTE Screenshot saved \| (\S+)", 6, at)
            file = pathlib.Path(p.files) / (saved.group(1) if saved else "none")
            if check(saved and file.is_file() and file.name == f"sa-mp-{n:03}.png", f"{pc}: F8 {where} saves a picture", saved.group(0) if saved else "no answer"):
                image = Image.open(file).convert("RGB")
                check(image.size == p.size and near(image.getpixel((640, 700)), (51, 89, 77)), "as large as the window, the right way round, the right colours",
                      f"{image.size} {image.getpixel((640, 700))}")
                bright = sum(min(image.getpixel((x, y))) > 200 for x in range(205, 600) for y in range(40, 215))
                check(bright > 60, "with the chat in it", f"{bright} white pixels")
            if n == 0:
                tap("esc")
                time.sleep(0.8)

        # tetingkap lain di depan
        at = len(p.lines)
        tap("t")
        time.sleep(1)
        typing("later")
        time.sleep(0.4)  # pada 8 frame sesaat, huruf yang belum sampai ke halaman semasa ALT ditekan jadi ALT + huruf; tangan orang lebih lambat
        if check(alt_tab(p), f"{pc}: ALT+TAB"):
            check(p.answer(r"FROM PAGE chat_close", 4, at), f"{pc}: it closes the chat box")
            at = len(p.lines)
            typing("zzz")
            time.sleep(0.5)
            check(not p.game(at), f"{pc}: keys for the other window are not the game's", str(p.game(at)))
            p.focus()
            time.sleep(0.5)
            at = len(p.lines)
            press("w")
            check(p.answer(r"GAME KEY W down", 2, at) and p.answer(r"GAME KEY W up", 2, at), f"{pc}: back in the game he walks at once")
            at = len(p.lines)
            tap("t")
            time.sleep(1)
            tap("enter")
            got = p.chat(at)
            check(got == '["later"]', f"{pc}: and the text waited", str(got))
            time.sleep(0.6)
            at = len(p.lines)
            key("b", True)
            p.answer(r"VOICE KEY B down", 2, at)
            alt_tab(p)
            check(p.answer(r"VOICE KEY B up", 4, at), f"{pc}: ALT+TAB while talking switches the microphone off")
            key("b", False)
            p.focus()
            time.sleep(0.5)
        at = len(p.lines)
        key("lalt", True)
        press("f4", 0.05)
        key("lalt", False)
        check(p.answer(r"END", 4, at) and not p.answer(r"KEY f4", 0.1, at), f"{pc}: ALT+F4 closes the game, and is no F4")
        check(not [l for l in p.lines if "page error" in l], f"{pc}: no script errors in the page")
        p.end()
    other.kill()


def changed_keys():
    """Kekunci yang dipilih dalam launcher (P5): chat = Y, senarai = T, voice = butang sisi tetikus."""
    p = GameKeys(8)
    if not check(p.answer(GAME_PAGE, 60), "changed keys: the game's page opens"):
        return p.end()
    p.focus()
    p.order("send conn 1")
    p.point(640, 360)
    p.order("keys chat KeyY list KeyT voice Mouse3")
    p.answer(r"KEYS ", 3)
    time.sleep(4)
    at = len(p.lines)
    tap("y")
    typing("yes sir")
    tap("enter")
    got = p.chat(at)
    check(got == '["yes sir"]' and not p.game(at), "Y opens the chat, and is no letter in it", f"{got} {p.game(at)}")
    time.sleep(0.6)
    at = len(p.lines)
    tap("t")
    check(p.answer(r'FROM PAGE hotkey \["list",1\]', 4, at) and not p.answer(r"FROM PAGE panel \[1\]", 0.5, at), "T opens the player list, not the chat")
    time.sleep(0.4)
    at = len(p.lines)
    key("mouse side", True)
    check(p.answer(r"VOICE KEY B down", 2, at), "the side button of the mouse talks, with the list open")
    key("mouse side", False)
    check(p.answer(r"VOICE KEY B up", 2, at), "until it is let go")
    at = len(p.lines)
    tap("t")
    check(p.answer(r'FROM PAGE hotkey \["list",0\]', 4, at), "T closes the list")
    time.sleep(0.6)
    at = len(p.lines)
    tap("tab")
    tap("b")
    time.sleep(0.6)
    check(not p.answer(r"VOICE KEY|hotkey", 0.3, at), "TAB and B do nothing of that any more", str(p.lines[at:]))
    p.order("keys chat Mouse3")
    p.answer(r"KEYS ", 3, at)
    time.sleep(0.3)
    at = len(p.lines)
    tap("mouse side")
    check(p.answer(r"FROM PAGE panel \[1\]", 4, at), "the chat on the side button")
    time.sleep(1)
    typing("side")
    tap("enter")
    got = p.chat(at)
    check(got == '["side"]', "every letter is in it", str(got))
    check(not [l for l in p.lines if "page error" in l], "no script errors in the page")
    p.end()


# ---- halaman dari server (CEF): mesej plugin yang sebenar, Edge, tetikus dan papan kekunci yang sebenar

GAME, PINK, BLUE = (51, 89, 77), (255, 46, 120), (20, 90, 220)
FIRST = """<!doctype html><html><head><title>first</title><style>body{margin:0;height:3000px}
#box{position:fixed;left:100px;top:100px;width:420px;height:300px;background:#ff2e78}
#b{position:absolute;left:20px;top:20px;width:140px;height:50px}#i{position:absolute;left:20px;top:100px;width:300px;height:40px}</style></head><body>
<div id=box><button id=b>Click</button><input id=i></div><script>
let n = 0; b.onclick = () => cef.emit('click', ++n); i.oninput = () => cef.emit('typed', i.value);
addEventListener('keydown', e => cef.emit('key', e.key)); addEventListener('scroll', () => cef.emit('scrolled', scrollY > 0));
addEventListener('dblclick', () => cef.emit('double')); addEventListener('contextmenu', () => cef.emit('right'));
cef.on('say', (...a) => cef.emit('heard', ...a)); cef.on('loose', () => cef.set_focus(false));
cef.on('size', () => cef.emit('size', innerWidth, innerHeight, devicePixelRatio, document.visibilityState));</script></body></html>"""
SECOND = """<!doctype html><html><body style="margin:0"><div style="position:fixed;left:300px;top:200px;width:420px;height:300px;background:#145adc">
</div><script>addEventListener('click', () => cef.emit('second'))</script></body></html>"""


class Site(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        page = {"/first": FIRST, "/second": SECOND}.get(self.path.split("?")[0])
        body = (page or "<!doctype html>nothing here").encode()
        self.send_response(200 if page else 404)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_):
        pass


class ServerPages(GameKeys):
    def cef(self, number, page, *more):
        body = bytes([1, number]) + page.to_bytes(4, "little") + b"".join(m if isinstance(m, bytes) else bytes([m]) for m in more)
        self.order("server " + body.hex())

    def open(self, page, address, hidden=0, focused=1):
        text = address.encode()
        self.cef(1, page, hidden | focused << 1, len(text).to_bytes(2, "little") + text)

    def event(self, name, *words):
        values = b"".join(b"\0" + len(w.encode()).to_bytes(2, "little") + w.encode() for w in words)
        self.order("server " + (b"\1\6" + bytes([len(name)]) + name.encode() + bytes([len(words)]) + values).hex())

    def told(self, after):
        """Yang app hantar kepada plugin: ("loaded", halaman, status) atau (event, halaman, hujah)."""
        out = []
        for line in self.lines[after:]:
            found = re.search(r"TO SERVER 01(0[12])([0-9a-f]{8})([0-9a-f]*)", line)
            if not found:
                continue
            kind, page, rest = found.group(1), int.from_bytes(bytes.fromhex(found.group(2)), "little"), bytes.fromhex(found.group(3))
            if kind == "01":
                out.append(("loaded", page, int.from_bytes(rest[:4], "little", signed=True)))
            else:
                name, rest = rest[1:1 + rest[0]].decode(), rest[1 + rest[0]:]
                out.append((name, page, rest[2:].decode()))
        return out

    def tells(self, what, seconds=6, after=0):
        return wait(lambda: what in self.told(after), seconds, 0.05)

    def colour(self, x, y, wanted, seconds=5):
        return wait(lambda: near(self.screen().getpixel((x, y)), wanted, 6), seconds, 0.1)


def ready(**more):
    """Game palsu dengan fail halaman macam dalam app; None = halaman mcui tak terbuka."""
    pages = pathlib.Path(tempfile.mkdtemp(prefix="mc_pages_"))
    shutil.copytree(UI, pages, dirs_exist_ok=True)
    (pages / "cef").mkdir()
    shutil.copy(CEF_SCRIPT, pages / "cef/cef.js")
    p = ServerPages(8, pages, **more)
    if not check(p.answer(GAME_PAGE, 60), "the game's page opens"):
        p.end()
        return None
    p.focus()
    p.order("send conn 1")
    time.sleep(3)
    p.order("server 0001010002000000")
    check(p.answer(r"TO SERVER 000101000301000200000", 3), "the app answers the plugin: PC, build 1, CEF")
    return p


def server_pages():
    site = http.server.ThreadingHTTPServer(("127.0.0.1", 0), Site)
    threading.Thread(target=site.serve_forever, daemon=True).start()
    at_site = f"http://127.0.0.1:{site.server_port}/"
    p = ready()
    if not p:
        return
    at = len(p.lines)
    p.open(1, at_site + "first")
    check(p.tells(("loaded", 1, 200), 20, at), "a page from a web server opens", str(p.told(at)))
    check(p.answer(r"PAGE HOLDS 1", 2, at), "it holds the mouse and the keyboard")
    check(p.colour(450, 350, PINK), "it is on the screen", str(p.screen().getpixel((450, 350))))
    check(p.colour(900, 600, GAME), "and the game behind its empty parts", str(p.screen().getpixel((900, 600))))
    p.event("size")
    check(p.tells(("size", 1, "1280 720 1 visible"), 3, at), "one pixel of the page is one pixel of the window", str(p.told(at)))
    p.event("say", "hello", 'a "b" <c>')
    check(p.tells(("heard", 1, 'hello a "b" <c>'), 3, at), "an event of the script comes back from the page", str(p.told(at)))

    at = len(p.lines)
    p.click_at(190, 145)
    check(p.tells(("click", 1, "1"), 3, at), "a click on its button", str(p.told(at)))
    p.double_click_at(450, 350)
    check(p.tells(("double", 1, ""), 3, at), "a double click", str(p.told(at)))
    drive.press("mouse right")
    check(p.tells(("right", 1, ""), 3, at), "the right button", str(p.told(at)))
    p.point(900, 600)
    wheel(-3)
    check(p.tells(("scrolled", 1, "1"), 3, at), "the wheel", str(p.told(at)))
    p.click_at(900, 600)
    time.sleep(0.5)
    check(not p.game(at), "the game sees none of it", str(p.game(at)))

    at = len(p.lines)
    p.click_at(250, 220)
    time.sleep(0.4)
    typing("Two Words")
    check(p.tells(("typed", 1, "Two Words"), 4, at), "typing, with the T that opens the chat in the game", str(p.told(at)))
    tap("esc")
    check(p.tells(("key", 1, "Escape"), 3, at), "ESC is a key of the page")
    time.sleep(0.5)
    check(not p.game(at) and not p.answer(r"FROM PAGE panel", 0.2, at), "no chat, no pause menu, no key for the game", str(p.game(at)))
    at = len(p.lines)
    tap("f7")
    check(p.answer(r"SA-MP KEY f7 down", 3, at), "F7 still reaches SA-MP")
    tap("f8")
    saved = p.answer(r"NOTE Screenshot saved \| (\S+)", 6, at)
    file = pathlib.Path(p.files) / (saved.group(1) if saved else "none")
    if check(saved and file.is_file(), "F8 saves a picture", saved.group(0) if saved else "no answer"):
        image = Image.open(file).convert("RGB")
        image.save(PICTURES / "6_server_page.png")
        check(near(image.getpixel((450, 350)), PINK, 6) and near(image.getpixel((900, 600)), GAME, 6), "with the page in it", f"{image.getpixel((450, 350))} {image.getpixel((900, 600))}")
    key("lalt", True)
    press("enter", 0.05)
    key("lalt", False)
    check(p.answer(r"WINDOW SWITCH", 3, at), "ALT+ENTER changes the window")

    # dialog SA-MP di atas halaman
    at = len(p.lines)
    p.order('send dlg {"id": 7, "st": 1, "t": "Password", "m": "Type it:", "b1": "OK", "b2": "Cancel"}')
    check(p.answer(r"FROM PAGE panel \[1\]", 5, at), "a dialog of the server opens over the page")
    time.sleep(0.8)
    typing("secret")
    tap("enter")
    answer = p.answer(r"FROM PAGE dlg\S* (.*)", 4, at)
    check(answer and "secret" in answer.group(1), "what is typed goes to the dialog", answer.group(0) if answer else str(p.told(at)))
    check(not any(t[0] in ("typed", "key") for t in p.told(at)), "not to the page", str(p.told(at)))
    time.sleep(0.8)
    at = len(p.lines)
    p.click_at(250, 220)
    time.sleep(0.3)
    typing("x")
    check(p.tells(("typed", 1, "Two Wordsx"), 4, at), "when it is closed the page has the keys again", str(p.told(at)))

    # dua halaman
    at = len(p.lines)
    p.open(2, at_site + "second", focused=0)
    check(p.tells(("loaded", 2, 200), 15, at), "a second page")
    check(p.colour(600, 450, BLUE) and p.colour(450, 350, PINK), "the one that holds the input is on top", str(p.screen().getpixel((450, 350))))
    p.cef(5, 2, 1)  # mahu fokus: beratur
    p.event("loose")
    check(p.colour(450, 350, BLUE), "it gives the input back: the next page comes to the front", str(p.screen().getpixel((450, 350))))
    at = len(p.lines)
    p.click_at(450, 350)
    check(p.tells(("second", 2, ""), 3, at), "and gets the click", str(p.told(at)))
    p.cef(4, 2, 1)
    check(p.answer(r"PAGE HOLDS 0", 3, at) and p.colour(600, 450, GAME), "hidden: it is gone and the game has its input back")
    at = len(p.lines)
    press("w")
    check(p.answer(r"GAME KEY W down", 2, at) and p.answer(r"GAME KEY W up", 2, at), "the player walks")
    p.click_at(450, 350)
    check(p.answer(r"GAME MOUSE 1", 2, at) and not p.told(at), "and clicks, through the first page that is still shown", str(p.told(at)))
    at = len(p.lines)
    tap("t")
    typing("chat works")
    tap("enter")
    check(p.chat(at) == '["chat works"]', "and chats")
    time.sleep(0.6)

    # halaman menutup dirinya semasa W ditahan, menu GTA
    p.cef(5, 1, 1)
    p.answer(r"PAGE HOLDS 1", 3, at)
    time.sleep(0.4)
    at = len(p.lines)
    key("w", True)
    p.tells(("key", 1, "w"), 2, at)
    p.event("loose")
    check(p.answer(r"GAME KEY W down", 3, at), "W held while the page goes away: he walks at once", str(p.game(at)))
    key("w", False)
    p.cef(5, 1, 1)
    time.sleep(0.4)
    p.order("gta 1")
    check(p.colour(450, 350, GAME), "the GTA menu is open: no page over it")
    p.order("gta 0")
    check(p.colour(450, 350, PINK), "closed: the page is back")
    at = len(p.lines)
    p.click_at(250, 220)
    time.sleep(0.3)
    typing("y")
    check(wait(lambda: any(t[0] == "typed" for t in p.told(at)), 4, 0.05), "with the keyboard", str(p.told(at)))

    # alamat yang tak boleh dibuka
    at = len(p.lines)
    p.open(3, at_site + "missing", focused=0)
    p.open(4, "http://127.0.0.1:1/", focused=1)
    p.open(5, "index.html", focused=0)
    p.open(7, "http://127.0.0.1:8399/", focused=0)
    check(p.tells(("loaded", 3, 404), 10, at) and p.tells(("loaded", 4, 0), 30, at) and p.tells(("loaded", 5, 0), 10, at) and p.tells(("loaded", 7, 0), 30, at),
          "404, a forbidden port, not an address, no server", str(p.told(at)))
    at = len(p.lines)
    p.open(6, at_site + "first?hidden", hidden=1, focused=0)
    p.tells(("loaded", 6, 200), 10, at)
    p.event("size")
    check(p.tells(("size", 6, "1280 720 1 hidden"), 4, at), "a page that was never shown has the size of the window too", str(p.told(at)))
    for page in (3, 4, 5, 6, 7):
        p.cef(2, page)

    # proses Edge mati
    for kind in ("renderer", "browser"):
        at = len(p.lines)
        found = edge(kind)
        for pid in found:
            subprocess.run(["taskkill", "/f", "/pid", str(pid)], capture_output=True)
        check(found and p.tells(("loaded", 1, 200), 40, at), f"the {kind} process of Edge dies: the page opens again", f"{found} {p.told(at)}")
        check(p.colour(450, 350, PINK, 10), f"and is on the screen ({kind})", str(p.screen().getpixel((450, 350))))
        time.sleep(1.5)
        at = len(p.lines)
        p.click_at(190, 145)
        check(p.tells(("click", 1, "1"), 4, at), f"and takes clicks ({kind})", str(p.told(at)))

    at = len(p.lines)
    p.order("gone")
    check(p.colour(450, 350, GAME) and p.answer(r"PAGE HOLDS 0", 2, at), "the server is gone: the pages too")
    press("w")
    check(p.answer(r"GAME KEY W down", 2, at), "and the keys are the game's")
    check(not [l for l in p.lines if "page error" in l], "no script errors")
    p.end()


def titles():
    """Tajuk setiap tetingkap yang nampak."""
    found = []

    @ctypes.WINFUNCTYPE(ctypes.c_bool, ctypes.c_void_p, ctypes.c_void_p)
    def each(handle, _):
        title = ctypes.create_unicode_buffer(300)
        if drive.user32.IsWindowVisible(ctypes.c_void_p(handle)) and drive.user32.GetWindowTextW(ctypes.c_void_p(handle), title, 300):
            found.append(title.value)
        return True
    drive.user32.EnumWindows(each, None)
    return found


def microphone(p, page):
    at = len(p.lines)
    p.event("microphone")
    check(p.answer(r"FROM PAGE panel \[1\]", 6, at), "the player is asked about the microphone", str(p.told(at)))
    time.sleep(0.8)
    drive.show("9_microphone", p.screen(), 75)
    tap("enter")
    time.sleep(0.4)
    check(not any(t[0] == "microphone" for t in p.told(at)), "ENTER is not an answer", str(p.told(at)))
    p.click_at(777, 408)
    check(p.tells(("microphone", page, "live"), 8, at), "Allow", str(p.told(at)))
    at = len(p.lines)
    p.event("microphone")
    check(p.tells(("microphone", page, "live"), 8, at) and not p.answer(r"FROM PAGE panel", 0.2, at), "the answer is remembered", str(p.told(at)))
    p.open(3, "http://localhost:8377/first")
    p.tells(("loaded", 3, 200), 15, at)
    at = len(p.lines)
    p.event("microphone")
    p.answer(r"FROM PAGE panel \[1\]", 6, at)
    time.sleep(0.6)
    tap("esc")
    check(p.tells(("microphone", 3, "NotAllowedError"), 5, at), "another site, and ESC is no", str(p.told(at)))
    p.cef(2, 3)


def page_functions():
    """CEF C2 pada halaman yang sama dengan ujian telefon (tools/cef_check/site.py): kuat bunyi, senarai <select>, salin + tampal, alert, kekunci tanpa
    fokus, mikrofon, alat pembangun, cookie dan localStorage."""
    site = subprocess.Popen([sys.executable, "-I", str(REPO / "tools/cef_check/site.py"), "8377", "http://localhost:8378/"])
    browser = tempfile.mkdtemp(prefix="mc_ui_").replace("\\", "/")
    first, page_one = "http://127.0.0.1:8377/", 1
    p = ready(browser=browser, WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS="--use-fake-device-for-media-stream")
    if not p:
        return site.terminate()

    def asks(event, answer, seconds=5):
        at = len(p.lines)
        p.event(event)
        check(p.tells((event, page_one, answer), seconds, at), f"{event}: {answer}", str(p.told(at)))

    at = len(p.lines)
    p.open(20, first + "memory", hidden=1, focused=0)
    check(p.tells(("kept", 20, "nothing nothing"), 20, at), "nothing is kept yet", str(p.told(at)))
    p.open(page_one, first + "first")
    check(p.tells(("loaded", page_one, 200), 20, at) and p.colour(160, 490, PINK), "the page opens", str(p.told(at)))
    asks("sound", "playing 100")
    p.order("volume 50")
    time.sleep(0.5)
    asks("sound", "playing 50")
    p.order("volume 125")
    time.sleep(0.5)
    asks("sound", "playing 100")
    asks("tone", "0.5 -1")

    # senarai <select> ialah tetingkap Edge sendiri
    at = len(p.lines)
    p.click_at(384, 317)
    time.sleep(0.8)
    drive.show("7_select", p.screen(), 70)
    press("down")
    press("enter")
    check(p.tells(("chosen", page_one, "Two"), 4, at), "a list to choose from, with the keys", str(p.told(at)))
    at = len(p.lines)
    p.click_at(384, 317)
    time.sleep(0.8)
    p.click_at(250, 356)  # baris pertama
    check(wait(lambda: any(t[0] == "chosen" for t in p.told(at)), 4, 0.05), "and with the mouse", str(p.told(at)))

    at = len(p.lines)
    p.click_at(384, 432)
    time.sleep(0.4)
    typing("abc")
    for letter in "aca":
        key("lctrl", True)
        press(letter, 0.05)
        key("lctrl", False)
    typing("x")
    key("lctrl", True)
    press("v", 0.05)
    key("lctrl", False)
    check(p.tells(("typed", page_one, "xabc"), 4, at), "copy and paste", str(p.told(at)))
    at = len(p.lines)
    tap("f2")
    check(p.tells(("clip", page_one, "abc"), 4, at), "a page reads the clipboard when the player presses something", str(p.told(at)))
    time.sleep(7)  # izin yang datang dengan satu tekanan habis selepas 5 saat
    at = len(p.lines)
    p.event("clip")
    got = wait(lambda: [t[2] for t in p.told(at) if t[0] == "clip"], 5, 0.05)
    check(got in ([""], ["NotAllowedError"]), "and cannot read it by itself", str(p.told(at)))  # Edge: kosong, atau ditolak

    # alert, confirm, prompt: tetingkap Edge
    for event, keys, answer in (("alert", ["enter"], "closed"), ("confirm", ["enter"], "1"), ("confirm", ["esc"], "0"), ("prompt", ["a", "b", "u", "enter"], "abu")):
        at = len(p.lines)
        p.event(event)
        time.sleep(1.2)
        if keys[0] != "esc":
            drive.show(f"8_{event}", ImageGrab.grab(p.area(), all_screens=True).convert("RGB"), 60)
        check(not any(t[0] == event for t in p.told(at)), f"{event}: the page waits for the answer", str(p.told(at)))
        for name in keys:
            press(name) if name in drive.KEYS else typing(name)
        check(p.tells((event, page_one, answer), 4, at), f"{event}: {answer}", str(p.told(at)))
    time.sleep(0.5)
    at = len(p.lines)
    press("b")
    check(p.tells(("key", page_one, "b"), 3, at), "the keyboard is back with the page", str(p.told(at)))

    # halaman yang mendengar kekunci tanpa memegang input
    at = len(p.lines)
    p.open(2, first + "second", focused=0)
    p.tells(("loaded", 2, 200), 15, at)
    p.cef(7, 2, 1)
    press("y")
    time.sleep(0.5)
    check(("key", 2, "y 89") not in p.told(at), "a page holds the input: the others do not hear the keys", str(p.told(at)))
    p.event("loose")
    p.answer(r"PAGE HOLDS 0", 3, at)
    time.sleep(0.3)
    at = len(p.lines)
    press("y")
    check(p.tells(("key", 2, "y 89"), 3, at) and p.answer(r"GAME KEY Y down", 2, at), "a page that listens, and the game too", str(p.told(at)))
    tap("t")
    typing("hello")
    tap("enter")
    check(p.chat(at) == '["hello"]' and not any(t[2].startswith(("h ", "e ", "l ", "o ")) for t in p.told(at)), "what is typed in the chat is not for the page", str(p.told(at)))
    time.sleep(0.6)
    p.cef(2, 2)
    p.cef(5, page_one, 1)
    time.sleep(0.4)

    # mikrofon: pemain ditanya dalam kotak mcui. Mesin GitHub tiada mikrofon; yang palsu hanya ada dalam Edge lama (131 ya, 158 tidak)
    at = len(p.lines)
    p.event("camera")
    told = wait(lambda: [t[2] for t in p.told(at) if t[0] == "camera"], 8, 0.05)
    check(told in (["NotAllowedError"], ["NotFoundError"]), "the camera is refused, or there is none", str(p.told(at)))
    if told == ["NotFoundError"]:
        print("SKIP the microphone: this Edge does not see a fake one", flush=True)
    else:
        microphone(p, page_one)

    # alat pembangun
    p.cef(8, page_one, 1)
    mine = lambda: [t for t in titles() if t.startswith("DevTools") and "127.0.0.1:8377/first" in t]  # noqa: E731
    check(wait(mine, 15, 0.3), "the developer tools open", str(titles()))
    time.sleep(1)
    p.cef(8, page_one, 0)
    check(wait(lambda: not mine(), 8, 0.3), "and close", str(titles()))
    p.focus()
    check(not [l for l in p.lines if "page error" in l], "no script errors")
    p.end()
    time.sleep(2)

    p = ready(browser=browser)
    if p:
        at = len(p.lines)
        p.open(20, first + "memory", hidden=1, focused=0)
        check(p.tells(("kept", 20, "yes a=yes"), 20, at), "cookies and localStorage are still there in the next game", str(p.told(at)))
        p.end()
    site.terminate()


def no_browser():
    p = Proof(APP / "page", "index.html", WEBVIEW2_BROWSER_EXECUTABLE_FOLDER="C:\\there\\is\\nothing\\here")
    check(p.answer(r"NO PAGE|START FAILED", 20), "a PC without WebView2: a clear answer")
    at = len(p.lines)
    check(p.ask("speed 2", r"SPEED [1-9]", 6), "and the game keeps drawing", str(p.lines[at:]))
    check(p.end() == 0, "and ends normally")


def main():
    PICTURES.mkdir(parents=True, exist_ok=True)
    ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
    drive.big_screen()
    parts = (opening, page_layer, real_page, player_list, game_keys, samp_keys, changed_keys, server_pages, page_functions, no_browser)
    only = os.environ.get("MC_ONLY", "").split()
    for part in parts:
        if only and part.__name__ not in only:
            continue
        say(f"---------------- {part.__name__}")
        try:
            part()
        except Exception as e:  # noqa: BLE001  bahagian seterusnya tetap diuji
            import traceback
            traceback.print_exc()
            check(False, f"the test {part.__name__} itself", str(e))
        for name in ("ui_proof.exe", "keys_proof.exe"):
            subprocess.run(["taskkill", "/f", "/im", name], capture_output=True)
    print(f"\n{len(drive.failed)} failed" + "".join(f"\n  {f}" for f in drive.failed))
    return 1 if drive.failed else 0


if __name__ == "__main__":
    sys.exit(main())
