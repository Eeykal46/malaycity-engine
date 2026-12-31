#!/usr/bin/env python3
"""Python 3 + Pillow, tools/pc/launcher_check.py, Windows (CI: pc.yml): launcher malaycity.exe yang sebenar, macam pemain kali pertama.

    python -I tools/pc/launcher_check.py <folder MALAYCITY> <folder gambar>

Hosting dan server SA-MP palsu di mesin ni; tetikus dan papan kekunci sebenar (SendInput, tools/pc/drive.py). Tak perlu data game: PLAY dibawa
sampai tetingkap game dan halaman UI dalamnya terbuka. Halaman yang sama dalam Chrome: tools/demo/check_pc.py.
"""
import configparser
import ctypes
import hashlib
import json
import math
import os
import pathlib
import re
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import download_check  # noqa: E402  (baca argv yang sama; hosting palsu)
import drive  # noqa: E402
from drive import APP, PICTURES, check, key, press, say, typing, user32, wait  # noqa: E402

INI = APP / "malaycity.ini"
LOCAL = pathlib.Path(os.environ["LOCALAPPDATA"]) / "MALAYCITY"
# tempat pada halaman 1280 x 720 (source/ui/launcher, diukur dalam Chrome)
PLAY, NAME, SETTINGS, MINIMIZE, CLOSE, BAR = drive.Launcher.PLAY, (1077, 561), (1150, 29), (1196, 29), (1242, 29), (420, 27)
TAB_SAMP, TAB_GRAPHICS, TAB_CONTROLS, TAB_VOICE, BACK, ADDRESS = (113, 99), (113, 142), (113, 185), (113, 228), (113, 689), (1129, 96)
VOICE_SWITCH, SECOND_MICROPHONE, MICROPHONE_LOUD, TEST = (1221, 96), (995, 198), (1180, 257), (1198, 310)
IN_WINDOW, FPS_30, SMOOTH_4X, FAR_HALF, CLOSE_APP = (1211, 96), (1189, 203), (1227, 256), (1066, 309), (785, 393)  # skrin mesin GitHub 64 Hz: FPS 30 dan 60 sahaja
MOUSE_SPEED, STEER, KEY_FORWARD, KEY_FIRE, KEY_VOICE = (1127, 96), (1221, 203), (518, 257), (1206, 329), (1206, 401)
UPDATE, OK = (795, 403), (809, 403)  # kotak mesej di tengah
CONTENT = {"hero": {"label": "TEST HOSTING", "title": "YOUR CITY.", "title2": "YOUR STORY.", "text": "This text comes from the fake hosting server."},
           "social": [{"name": "discord", "url": "https://example.com"}], "update": [{"title": "News one", "title2": "", "text": "From launcher.json", "date": "31 DEC"}],
           "tips": [{"title": "TIP", "title2": "ONE", "text": "A tip from launcher.json."}]}


class SampServer:
    """Jawab pertanyaan 'i' SA-MP."""

    def __init__(self):
        self.asked, self.socket = 0, socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.socket.bind(("127.0.0.1", 0))
        self.port = self.socket.getsockname()[1]
        threading.Thread(target=self.answer, daemon=True).start()

    def answer(self):
        name = "Server ujian Mal\u00e1y".encode("cp1252")
        while True:
            packet, who = self.socket.recvfrom(100)
            if packet[:4] == b"SAMP" and packet[10:11] == b"i":
                self.asked += 1
                self.socket.sendto(packet[:11] + b"\0" + struct.pack("<HHI", 12, 100, len(name)) + name + struct.pack("<I", 0) * 2, who)


class Launcher(drive.Launcher):
    def show_log(self, what):
        print(f"======== log.txt ({what})")
        for line in self.log().splitlines():
            if "GL extensions" not in line:
                print("| " + line[:300])
        print("========", flush=True)


def ini(name, section="launcher"):
    c = configparser.ConfigParser()
    c.read_string(INI.read_text(encoding="utf-8") if INI.exists() else "[launcher]\n")
    return c.get(section, name, fallback=None)


def picture(launcher, name):
    launcher.picture(name, 900)


def ended(launcher, seconds=15):
    wait(lambda: not launcher.alive(), seconds, 0.2)
    code = launcher.process.poll()
    launcher.stop()
    return code


def first_time(hosting, server, data):
    began = time.time()
    launcher = Launcher("--manifest", hosting.url, "--data", str(data), data=data)
    if not check(wait(lambda: launcher.find_window(), 15, 0.1), "the launcher window opens"):
        launcher.stop()
        return launcher.show_log("first start")
    say(f"window after {time.time() - began:.1f} s")
    launcher.picture("1_window_at_once", 900)
    check(wait(lambda: "launcher/index.html is open" in launcher.log(), 60, 0.2), "its page opens")
    say(f"page after {time.time() - began:.1f} s")
    launcher.focus()
    time.sleep(3)
    picture(launcher, "1_splash")
    found = wait(lambda: re.search(r"download started: .*", launcher.log()), 40, 0.2)
    check(found, "a new PC starts to download by itself")
    time.sleep(3.5)
    picture(launcher, "2_download")
    check(launcher.line("download finished", 60) and not list(data.rglob("*.mcpart")), "the download finishes")
    check(all(download_check.same(data, n, c) for n, c in hosting.files.items()), "every file is right")
    if not check(launcher.home(30), "then the first page with PLAY"):
        picture(launcher, "3_not_home")
    time.sleep(2)
    picture(launcher, "3_home")
    area = launcher.area()
    say(f"window {area[2] - area[0]} x {area[3] - area[1]} at {area[:2]}")
    check(abs((area[2] - area[0]) * 9 - (area[3] - area[1]) * 16) < 40, "the window is 16:9")

    say("-------- the window itself")
    launcher.point(*launcher.spot(BAR))
    drive.mouse_button(2)
    time.sleep(0.2)
    drive.look(-120, 60, 12)
    drive.mouse_button(4)
    time.sleep(0.8)
    moved = launcher.area()
    check(moved[0] < area[0] - 60 and moved[1] > area[1] + 25, "the bar at the top moves the window", f"{area[:2]} -> {moved[:2]}")
    launcher.press_at(MINIMIZE)
    check(wait(lambda: user32.IsIconic(launcher.window), 5, 0.1), "the minimize button")
    user32.ShowWindow(launcher.window, 9)
    launcher.focus()
    check(launcher.home(10), "and back again")

    say("-------- settings")
    launcher.press_at(SETTINGS)
    time.sleep(1.2)
    launcher.press_at(TAB_SAMP)
    launcher.press_at(ADDRESS)
    key("lctrl", True)
    press("a")
    key("lctrl", False)
    typing(f"127.0.0.1:{server.port}")
    press("enter")
    check(wait(lambda: ini("address") == f"127.0.0.1:{server.port}", 5, 0.2), "a typed server address is saved", str(ini("address")))
    picture(launcher, "4_settings_samp")
    launcher.press_at(TAB_GRAPHICS)
    time.sleep(0.6)
    check(ini("fullscreen") == "1", "full screen until the player chooses otherwise", str(ini("fullscreen")))
    launcher.press_at(IN_WINDOW)
    check(wait(lambda: ini("fullscreen") == "0", 5, 0.2), "Display Mode: Window", str(ini("fullscreen")))
    time.sleep(0.5)
    launcher.press_at(FPS_30)
    config = data / "SAMP/sa-mp.cfg"
    check(wait(lambda: config.exists() and re.search(r"fpslimit=30\b", config.read_text()), 5, 0.2), "FPS Limit 30 goes to sa-mp.cfg")
    launcher.press_at(SMOOTH_4X)
    check(wait(lambda: ini("antialiasing") == "4", 5, 0.2), "Anti-Aliasing 4x", str(ini("antialiasing")))
    launcher.press_at(FAR_HALF)
    check(wait(lambda: ini("drawdistance") == "50", 5, 0.2), "Draw Distance in the middle", str(ini("drawdistance")))
    picture(launcher, "5_settings_graphics")

    launcher.press_at(TAB_CONTROLS)
    time.sleep(0.6)
    launcher.press_at(MOUSE_SPEED)
    check(wait(lambda: ini("mouse") and 72 <= int(ini("mouse")) <= 78, 5, 0.2), "Mouse Sensitivity three quarters", str(ini("mouse")))
    launcher.press_at(STEER)
    check(wait(lambda: ini("steerwithmouse") == "1", 5, 0.2), "Steer With Mouse", str(ini("steerwithmouse")))
    launcher.press_at(KEY_FORWARD)
    time.sleep(0.4)
    picture(launcher, "5_settings_controls_waiting")
    press("esc")
    launcher.press_at(KEY_FORWARD)
    press("e")
    check(wait(lambda: ini("forward", "keys") == "KeyE", 5, 0.2), "ESC, a second click, E: Forward is E", str(ini("forward", "keys")))
    launcher.press_at(KEY_FIRE)
    press("mouse middle")
    check(wait(lambda: (ini("fire", "keys"), ini("lookback", "keys")) == ("Mouse1", "Mouse0"), 5, 0.2), "Fire is the middle mouse button, Look Back took the left one",
          f'{ini("fire", "keys")} {ini("lookback", "keys")}')
    launcher.press_at(KEY_VOICE)
    press("lalt")
    check(wait(lambda: ini("voice", "keys") == "AltLeft", 5, 0.2), "ALT is a key like the others", str(ini("voice", "keys")))
    launcher.press_at(KEY_VOICE)
    press("mouse side")
    check(wait(lambda: ini("voice", "keys") == "Mouse3", 5, 0.2), "the side button of the mouse too", str(ini("voice", "keys")))
    time.sleep(0.4)
    picture(launcher, "5_settings_controls")
    launcher.press_at(TAB_VOICE)
    time.sleep(2)
    launcher.press_at(TEST)
    check(launcher.line("microphone: could not be opened", 10), "a PC without a microphone: TEST says so")
    time.sleep(0.7)
    picture(launcher, "5_settings_no_microphone")
    asked = server.asked
    launcher.press_at(BACK)
    check(launcher.home(10), "BACK to the first page")
    check(wait(lambda: server.asked > asked, 10, 0.2), "it asks that server for its players")
    time.sleep(1.5)
    launcher.press_at(NAME)
    key("lctrl", True)
    press("a")
    key("lctrl", False)
    typing("Haikal_Pc")
    press("enter")
    check(wait(lambda: ini("name") == "Haikal_Pc", 5, 0.2), "the typed name is saved", str(ini("name")))
    picture(launcher, "6_name_and_players")

    say("-------- PLAY")
    hosting.files["texdb/menu/menu.pvr.dat"] = download_check.blob(1000)  # tanda "data ada" untuk enjin; hosting baru dikemas kini
    launcher.press_at(PLAY)
    check(launcher.line("the game did not start", 20), "PLAY without complete game data")
    check(launcher.line("download finished", 40, launcher.log().find("the game did not start")), "the launcher stays, and fetches what is missing")
    check(launcher.home(30) and launcher.alive(), "back on the first page")
    time.sleep(1)
    picture(launcher, "7_after_the_update")
    check(not (data / "crash.txt").exists(), "no crash in the launcher")
    launcher.press_at(PLAY)
    page = launcher.line("UI: the page is ready|UI: still no page|UI: Microsoft Edge", 60)
    say(str(page))
    check(page and "ready" in page, "PLAY opens the game, with its page")
    time.sleep(1)
    log = launcher.log()
    check(re.search(r"PLAY: name Haikal_Pc, SA-MP ON, 1280x720", log), "with the chosen name and SA-MP", str(re.findall(r"PLAY: .*", log)))
    check(re.search(r"SDL GL window: .*, in a window", log) and "screen 1280x720 pixels" in log, "in a window of the chosen size", str(re.findall(r"(?:SDL GL window|screen ).*", log)))
    check("*** SLOW" not in log, "nothing took long on the way")
    keys = re.search(r"controls: changed keys (.*)", log)
    changed = json.loads(keys.group(1)) if keys else {}
    check(changed.get("87") == ["E", 69] and changed.get("69") == ["W", 87] and changed.get("66") == ["MOUSE 4", 0], "with his keys", str(changed))
    check(re.search(r"game: mouse speed 7\d, draw distance 50 %, picture 100 %, smooth edges 4x, mouse flies 1, mouse steers 1", log), "and his other settings",
          str(re.findall(r"game: .*", log)))
    launcher.window = None
    check(not launcher.find_window(), "and the launcher window is gone")
    launcher.stop()
    check("page error" not in log and "is not known" not in log, "no errors in the page", str(re.findall(r".*page error.*|.*is not known.*", log)[:5]))
    launcher.show_log("first start")  # hujungnya crash sebaik halaman siap: GTA tak tahan data yang tiada (models/coll/peds.col)


def voice_tab(hosting, data):
    """Mesin GitHub tiada kad bunyi: mikrofon dan pembesar suara = fail (SDL_AUDIODRIVER=disk, pemacu ujian SDL sendiri)."""
    came, went = data.parent / "microphone.raw", data.parent / "speaker.raw"
    tone = [round(8231 * math.sin(i * 440 * 2 * math.pi / 48000)) for i in range(48000 * 5)]
    came.write_bytes(struct.pack(f"<{len(tone)}h", *tone))
    os.environ.update(SDL_AUDIODRIVER="disk", SDL_DISKAUDIOFILEIN=str(came), SDL_DISKAUDIOFILE=str(went))
    config = data / "SAMP/sa-mp.cfg"
    launcher = Launcher("--manifest", hosting.url, "--data", str(data), data=data)
    check(launcher.home(60), "the launcher opens again")
    launcher.focus()
    time.sleep(1.5)
    launcher.press_at(SETTINGS)
    time.sleep(1.2)
    launcher.press_at(TAB_VOICE)
    time.sleep(2)
    picture(launcher, "8_voice")
    launcher.press_at(SECOND_MICROPHONE)
    check(wait(lambda: ini("microphone") == "System audio capture device", 5, 0.2), "a microphone is chosen and kept in malaycity.ini", str(ini("microphone")))
    launcher.press_at(TEST)
    check(launcher.line("microphone: open, disk, System audio capture device", 5), "TEST listens to the chosen one")
    time.sleep(1.5)
    picture(launcher, "8_voice_speak")
    loud, quiet = launcher.red(840, 303, 1050, 317), launcher.red(1080, 303, 1136, 317)
    check(loud > 0.4 and quiet < 0.1, "the bar shows how loud it is (a quarter of the most = 18 of 24)", f"{loud:.2f} {quiet:.2f}")
    check(launcher.line(r"microphone: closed, 4\.[0-2] s recorded, loudest 25%", 8), "for 4 seconds")
    time.sleep(6)
    heard = went.read_bytes() if went.exists() else b""
    peak = max(map(abs, struct.unpack(f"<{len(heard) // 2}h", heard)), default=0)
    check(len(heard) > 96000 * 3.9 and abs(peak - 8231) < 50, "then it is played back as it was", f"{len(heard) / 96000:.1f} s, peak {peak}")
    launcher.press_at(MICROPHONE_LOUD)
    check(wait(lambda: re.search(r"micvolume=(19\d|200)\b", config.read_text()), 5, 0.2), "Microphone Volume goes to sa-mp.cfg", config.read_text()[-200:])
    launcher.press_at(VOICE_SWITCH)
    check(wait(lambda: re.search(r"voicechat=0\b", config.read_text()), 5, 0.2), "Voice Chat off too")
    time.sleep(0.5)
    picture(launcher, "8_voice_off")
    launcher.press_at(VOICE_SWITCH)
    check(wait(lambda: re.search(r"voicechat=1\b", config.read_text()), 5, 0.2), "and on again")
    launcher.press_at(TEST)
    launcher.line("microphone: open", 5, launcher.log().rfind("microphone: closed"))
    launcher.press_at(BACK)
    check(launcher.home(10) and launcher.line("microphone: closed, [0-3]", 5, launcher.log().rfind("microphone: open")), "BACK during a test closes the microphone")
    check("page error" not in launcher.log(), "no errors in the page")
    launcher.show_log("voice")
    launcher.stop()
    for name in ("SDL_AUDIODRIVER", "SDL_DISKAUDIOFILEIN", "SDL_DISKAUDIOFILE"):
        del os.environ[name]


def app_update(hosting, data):
    """Butang Update: folder app yang diuji ni benar-benar dikemas kini, dan malaycity.exe yang baru membuka launcher semula."""
    new = {f.relative_to(APP).as_posix(): f.read_bytes() for f in APP.rglob("*") if f.is_file() and f.relative_to(APP).parts[0] not in ("data", "malaycity.ini")}
    new["malaycity.exe"] += b"the next build"
    new["KREDIT.md"] += b"\nthe next build\n"
    rows = [{"path": p, "size": len(d), "sha256": hashlib.sha256(d).hexdigest()} for p, d in new.items()]
    hosting.pages["pc_app/version.json"] = json.dumps({"build": 1000000, "minimum": 0, "folder": "next", "x64": rows, "x86": rows}).encode()
    hosting.pages.update({f"pc_app/next/{cpu}/{p}": d for p, d in new.items() for cpu in ("x64", "x86")})
    launcher = Launcher("--manifest", hosting.url, "--data", str(data), data=data)
    check(launcher.line(r"app update: build \d+ here, 1000000 on the hosting: 2 files", 60), "a new build of the app is seen", str(re.findall(r"app update: .*", launcher.log())))
    launcher.focus()
    check(wait(lambda: launcher.red(762, 390, 830, 416) > 0.5, 30, 0.3), "the launcher asks: New Version")
    time.sleep(0.5)
    picture(launcher, "9_new_version")
    launcher.press_at(UPDATE)
    time.sleep(0.2)
    picture(launcher, "9_updating")
    check(ended(launcher, 60) == 0, "Update: the old program ends by itself")
    check(wait(lambda: "app update: the old files are gone" in launcher.log(), 30, 0.2), "the new one starts, and removes the old files")
    check(wait(lambda: "launcher/index.html is open" in launcher.log(), 60, 0.2), "with its launcher")
    check(all((APP / p).read_bytes() == d for p, d in new.items()) and not list(APP.rglob("*.old*")) and not (APP / "update.tmp").exists(), "every file of the app is the new one")
    time.sleep(3)
    check(wait(lambda: re.search(r"app update: build \d+ here, 1000000 on the hosting: 0 files", launcher.log()), 30, 0.2), "and there is nothing more to update")
    launcher.show_log("after the update")
    subprocess.run(["taskkill", "/f", "/im", "malaycity.exe"], capture_output=True)
    del hosting.pages["pc_app/version.json"]


def after_a_driver_restart(hosting, data):
    """Program dibuka semula kerana peranti grafik hilang (SDL_pc.cpp McGraphicsLost): launcher menerangkannya."""
    launcher = Launcher("--manifest", hosting.url, "--data", str(data), "--graphics-lost", data=data)
    check(wait(lambda: "launcher/index.html is open" in launcher.log(), 60, 0.2), "opened again after the graphics driver restarted")
    launcher.focus()
    time.sleep(9)
    check(launcher.red(930, 640, 1000, 660) < 0.3, "a message is over the page")
    picture(launcher, "9_game_closed")
    launcher.press_at(OK)
    check(launcher.home(10), "OK: PLAY is there")
    check("page error" not in launcher.log(), "no errors in the page")
    launcher.stop()


def server_link(hosting, data):
    """malaycity.exe samp://host:port, macam bila pautan server dalam pelayar ditekan."""
    other = SampServer()
    saved = ini("address")
    launcher = Launcher("--manifest", hosting.url, "--data", str(data), f"samp://127.0.0.1:{other.port}/", data=data)
    check(launcher.home(60), "a samp:// link opens the launcher")
    check(wait(lambda: other.asked > 0, 15, 0.2), "with the players of that server")
    launcher.focus()
    time.sleep(1)
    launcher.press_at(PLAY)
    check(launcher.line("PLAY: name .*, SA-MP ON, opened by a samp:// link", 20), "PLAY goes there")
    launcher.stop()
    check(ini("address") == saved, "his own server address is not changed", f'{saved} {ini("address")}')
    for link in ("samp://", "samp://bad host:7777", "samp://127.0.0.1:99999", "samp://127.0.0.1:77x"):
        launcher = Launcher("--data", str(data), link, data=data)
        code = ended(launcher, 20)
        check(code == 1 and b"not a server address" in launcher.output, f"{link!r}: a clear message", f"exit code {code}: {launcher.output[-200:]}")


def without_internet(hosting, data):
    hosting.server.shutdown()
    hosting.server.server_close()
    launcher = Launcher("--manifest", hosting.url, "--data", str(data), data=data)
    check(launcher.home(60), "no internet, complete files: PLAY is there")
    check("list from last time" in launcher.log(), "from the file list of last time")
    launcher.focus()
    time.sleep(1.5)
    picture(launcher, "9_without_internet")
    launcher.press_at(CLOSE)
    time.sleep(1)
    picture(launcher, "9_close_question")
    launcher.press_at(CLOSE_APP)
    code = ended(launcher)
    check(code == 0, "X, then Close App ends the program", f"exit code {code}")
    launcher.show_log("without internet")

    launcher = Launcher("--manifest", hosting.url, "--data", str(data), data=data)
    launcher.home(60)
    launcher.focus()
    key("lalt", True)
    press("f4", 0.05)
    key("lalt", False)
    code = ended(launcher)
    check(code == 0, "ALT+F4 ends it too", f"exit code {code}")


def without_webview(hosting, data):
    os.environ["WEBVIEW2_BROWSER_EXECUTABLE_FOLDER"] = "C:\\there\\is\\nothing\\here"
    launcher = Launcher("--manifest", hosting.url, "--data", str(data), data=data)
    code = ended(launcher, 30)
    del os.environ["WEBVIEW2_BROWSER_EXECUTABLE_FOLDER"]
    text = launcher.output.decode("utf-8", "replace")
    check(code == 1 and "WebView2" in text, "a PC without WebView2: a clear message", f"exit code {code}: {text[-300:]}")


def secrets(data):
    found = []
    for folder in (data, LOCAL, APP):
        for f in folder.rglob("*"):
            try:
                text = f.read_bytes() if f.is_file() else b""
            except OSError:
                continue
            if download_check.SECRET_PASSWORD.encode() in text or download_check.SECRET_HOST.encode() in text:
                found.append(str(f))
    check(not found, "the address and password of the manifest's server are written nowhere", str(found))


def main():
    sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    PICTURES.mkdir(parents=True, exist_ok=True)
    ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
    drive.big_screen()
    INI.unlink(missing_ok=True)
    hosting, server = download_check.Hosting(), SampServer()
    hosting.files = {"models/big.img": download_check.blob(9_000_000), "data/ped.dat": download_check.blob(1234),
                     "texdb/gta3/gta3.dxt.dat": download_check.blob(200_000)}
    hosting.behave = {"models/big.img": "slow"}
    hosting.pages = {"launcher.json": json.dumps(CONTENT).encode()}
    data = pathlib.Path(tempfile.mkdtemp(prefix="mc_launcher_")) / "game data é 数据"  # nama folder Windows dalam bahasa lain
    data.mkdir()
    for part in (lambda: first_time(hosting, server, data), lambda: voice_tab(hosting, data), lambda: app_update(hosting, data),
                 lambda: after_a_driver_restart(hosting, data), lambda: server_link(hosting, data), lambda: without_internet(hosting, data), lambda: without_webview(hosting, data), lambda: secrets(data)):
        try:
            part()
        except Exception as e:  # noqa: BLE001  bahagian seterusnya tetap diuji
            import traceback
            traceback.print_exc()
            check(False, "the test itself", str(e))
        subprocess.run(["taskkill", "/f", "/im", "malaycity.exe"], capture_output=True)
    INI.unlink(missing_ok=True)
    print(f"\n{len(drive.failed)} failed" + "".join(f"\n  {f}" for f in drive.failed))
    return 1 if drive.failed else 0


if __name__ == "__main__":
    sys.exit(main())
