#!/usr/bin/env python3
"""Python 3, tools/android_screen_check/drive.py: main app Android sebenar dalam emulator, langkah demi langkah macam pemain.

    python3 tools/android_screen_check/drive.py <MALAYCITY.apk> <abi> <folder gambar> [--data] [--server <server.log>] [--cutout] [--old-webview]
                                                [--only-voice | --only-cef]

Tanpa --data: pasang app, buka launcher, semak halaman + tetapan + papan kekunci + butang Back. Dengan --data: launcher muat turun
semua fail (2 GB dari hosting, jadi jangan selalu), kemudian PLAY ke server ujian di mesin ni (10.0.2.2:7777), pilih kelas, jalan,
chat, dua jari serentak, Back, keluar masuk app, kunci skrin, /q.
Halaman HTML dibaca lewat Chrome DevTools (WebView dalam imej google_apis sentiasa boleh disemak); jari = sentuhan Android sebenar.
Setiap langkah: baris PASS / FAIL, dan gambar kecil dalam log (PICTURE nama base64), sebab artifact tak selalu boleh dimuat turun.
"""
import base64
import io
import json
import pathlib
import re
import struct
import subprocess
import sys
import threading
import time
import urllib.request

import websocket
from PIL import Image

APP = "com.eeykal46.malaycity"
FILES = f"/sdcard/Android/data/{APP}/files"
OPEN = f"monkey -p {APP} -c android.intent.category.LAUNCHER 1"  # macam tekan ikon app
MIDDLE = "(r=>r.width>0?[(r.left+r.width/2)*devicePixelRatio*visualViewport.scale,(r.top+r.height/2)*devicePixelRatio*visualViewport.scale]:null)"
SPAWN_SPOT = MIDDLE + "((document.getElementById('spGo')||document.getElementById('spw')).getBoundingClientRect())"
SYSTEM_LOG = pathlib.Path("logcat.txt")  # log Android penuh dari mula (penimbal Android sendiri cuma beberapa minit)
START = time.time()
failed = []


def say(text):
    print(f"[{time.time() - START:6.0f}s] {text}", flush=True)


def check(ok, text, detail=""):
    say(("PASS " if ok else "FAIL ") + text + (f": {detail}" if detail and not ok else ""))
    if not ok:
        failed.append(text)
    return ok


def adb(*args, binary=False, timeout=60):
    try:
        out = subprocess.run(["adb", *args], capture_output=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return b"" if binary else ""
    return out.stdout if binary else (out.stdout + out.stderr).decode("utf-8", "replace").replace("\r", "")


def shell(command, **more):
    return adb("shell", command, **more)


def keep_waiting():
    """Emulator yang tercekik: Android papar "isn't responding", dan ketikan pemandu ujian yang seterusnya boleh menekan "Close app". Tekan
    Wait, dan tulis apa thread utama app sedang buat (kod kita yang menahannya, atau mesin sahaja yang lambat)."""
    if f"Application Not Responding: {APP}" not in shell("dumpsys window windows"):
        return
    screen = shell("uiautomator dump /data/local/tmp/anr.xml >/dev/null 2>&1; cat /data/local/tmp/anr.xml", timeout=60)
    button = re.search(r'text="Wait"[^>]*bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"', screen)
    if button:
        x1, y1, x2, y2 = map(int, button.groups())
        shell(f"input tap {(x1 + x2) // 2} {(y1 + y2) // 2}")
    say(f"Android says the app is not responding, Wait {'pressed' if button else 'NOT found'}")
    trace = shell("cat /data/anr/$(ls -t /data/anr | head -1)", timeout=60)
    trace = trace[max(0, trace.find(f"Cmd line: {APP}")):]  # fail tu ada jejak proses sistem juga
    main_thread = trace.find('"main" prio')
    print("---- the app's main thread then\n" + trace[main_thread:main_thread + 2500].split("\n\n")[0], flush=True)


def wait(what, condition, seconds, every=1.0, quiet=False):
    end, look = time.time() + seconds, time.time() + 8
    while True:
        value = condition()
        if value:
            return value
        if time.time() > look:
            look = time.time() + 12
            keep_waiting()
        if time.time() > end:
            if not quiet:
                say(f"waited {seconds:.0f} s for {what}")
            return None
        time.sleep(every)


class Page:
    """Satu halaman WebView dalam app (Chrome DevTools Protocol)."""

    def __init__(self, part):
        self.part, self.ws, self.number = part, None, 0

    def connect(self):
        if self.ws:
            return True
        pid = shell(f"pidof {APP}").split()
        if not pid:
            return False
        adb("forward", "tcp:9222", f"localabstract:webview_devtools_remote_{pid[0]}")
        try:
            pages = json.load(urllib.request.urlopen("http://127.0.0.1:9222/json", timeout=5))
            page = next(p for p in pages if self.part in p.get("url", ""))
            self.ws = websocket.create_connection(page["webSocketDebuggerUrl"], timeout=20, suppress_origin=True)
            return True
        except Exception:
            self.ws = None
            return False

    def js(self, code, default=None):
        for _ in range(2):
            if not self.connect():
                time.sleep(1)
                continue
            try:
                self.number += 1
                self.ws.send(json.dumps({"id": self.number, "method": "Runtime.evaluate",
                                         "params": {"expression": code, "returnByValue": True, "awaitPromise": True}}))
                while True:
                    m = json.loads(self.ws.recv())
                    if m.get("id") == self.number:
                        r = m.get("result", {})
                        if "exceptionDetails" in r:
                            say("JS error: " + json.dumps(r["exceptionDetails"])[:300])
                            return default
                        return r.get("result", {}).get("value", default)
            except Exception:
                self.close()
        return default

    def close(self):
        if self.ws:
            try:
                self.ws.close()
            except Exception:
                pass
        self.ws = None

    def spot(self, selector):
        """Tengah elemen dalam piksel skrin, None = tak nampak."""
        return self.js("(()=>{const e=document.querySelector(%s);if(!e)return null;const r=e.getBoundingClientRect(),k=screenScale();"
                       "return r.width>0&&r.height>0?[(r.left+r.width/2)*k,(r.top+r.height/2)*k]:null;"
                       "function screenScale(){return devicePixelRatio*(visualViewport?visualViewport.scale:1)}})()" % json.dumps(selector))


FINGERS = None  # Fingers untuk arah skrin sekarang (dibuat bila app dah melintang)


def tap(x, y):
    """Ketikan jari 80 ms. `input tap` menunggu app habis mengurus setiap acara, jadi dalam emulator yang perlahan ia menjadi tekan lama."""
    if FINGERS and FINGERS.device:
        times = FINGERS.send(("down", 0, x, y), ("wait", .08), ("up", 0))
        if len(times) != 2 or times[1] - times[0] > .4:
            say(f"this touch was not a tap (emulator held up, not the app): {times}")
    else:
        shell(f"input tap {round(x)} {round(y)}")


def screen_size():
    """Saiz skrin melintang (piksel)."""
    found = re.findall(r"(\d+)x(\d+)", shell("wm size"))
    a, b = (int(v) for v in found[-1]) if found else (1170, 540)
    return max(a, b), min(a, b)


def touch(page, selector, what):
    spot = page.spot(selector)
    if not spot:
        return check(False, f"{what} is on the screen", selector)
    tap(*spot)
    return True


class Fingers:
    """Beberapa jari serentak: acara ditulis terus ke peranti sentuh emulator (perlu root). input tap / swipe satu jari sahaja.

    Setiap langkah = satu tulisan `print` shell itu sendiri, bukan `sendevent` (satu proses baru setiap nilai): dalam emulator 32-bit yang
    perlahan 11 proses untuk satu ketikan boleh ambil lebih setengah saat, dan WebView kira tu tekan lama (tiada click)."""

    def __init__(self, size):
        self.w, self.h = size
        listing = shell("getevent -pl")
        found = re.search(r"add device \d+: (\S+)\n\s+name:\s+\"virtio_input_multi_touch_1\"(.*?)(?=add device|\Z)", listing, re.S) \
            or re.search(r"add device \d+: (\S+)\n\s+name:\s+\"[^\"]*\"((?:(?!add device).)*?ABS_MT_POSITION_X.*?)(?=add device|\Z)", listing, re.S)
        self.device = found.group(1) if found else None
        top = re.search(r"ABS_MT_POSITION_X.*?max (\d+)", found.group(2)) if found else None
        self.max = int(top.group(1)) if top else 32767
        self.turn()
        # struct input_event: masa (2 long, diabaikan kernel) + jenis + kod + nilai; long ikut shell (32 atau 64-bit)
        self.time = 16 if shell("od -An -tx1 -j4 -N1 /system/bin/sh").strip() == "02" else 8
        say(f"touch device {self.device}, max {self.max}, rotation {self.rotation}, {self.time + 8}-byte events, "
            + shell("type print; type sleep").strip().replace("\n", ", "))

    def turn(self):
        """Arah skrin sekarang. Launcher dan game berpusing sendiri, peranti sentuh tidak: arah lama = ketikan jatuh di sebelah bertentangan."""
        turned = re.search(r"mCurrentRotation=ROTATION_(\d+)|mRotation=(?:ROTATION_)?(\d)", shell("dumpsys window displays"))
        self.rotation = {"90": 1, "270": 3, "1": 1, "3": 3}.get(next((g for g in turned.groups() if g), "1") if turned else "1", 1)

    def raw(self, x, y):
        fx, fy = x / self.w, y / self.h
        rx, ry = (1 - fy, fx) if self.rotation == 1 else (fy, 1 - fx)
        return round(rx * self.max), round(ry * self.max)

    def write(self, events):
        """Arahan shell yang menulis acara (jenis, kod, nilai) + SYN_REPORT sekali gus, kemudian cetak masanya."""
        data = b"".join(bytes(self.time) + struct.pack("<HHI", *e) for e in [*events, (0, 0, 0)])
        return "print -n '" + "".join(f"\\0{b:03o}" for b in data) + "' >&3\nprint $EPOCHREALTIME"

    def send(self, *steps):
        """steps: ("down", jari, x, y), ("move", jari, x, y), ("up", jari), ("wait", saat). Pulang masa (saat) setiap langkah selain wait."""
        self.turn()
        lines, held = [f"exec 3>{self.device}"], 0
        for step in steps:
            if step[0] == "wait":
                lines.append(f"sleep {step[1]}")
                continue
            events = [(3, 47, step[1])]
            if step[0] == "up":
                events.append((3, 57, 0xFFFFFFFF))
                held -= 1
                if held == 0:
                    events.append((1, 330, 0))
            else:
                if step[0] == "down":
                    events.append((3, 57, 100 + step[1]))
                    held += 1
                    if held == 1:
                        events.append((1, 330, 1))
                x, y = self.raw(step[2], step[3])
                events += [(3, 53, x), (3, 54, y), (3, 58, 1024)]
            lines.append(self.write(events))
        return [float(t) for t in re.findall(r"^\d+\.\d+$", shell("\n".join([*lines, "exec 3>&-"]), timeout=120), re.M)]


def grab():
    try:
        return Image.open(io.BytesIO(adb("exec-out", "screencap", "-p", binary=True, timeout=90))).convert("RGB")
    except Exception:
        return None


def picture(folder, name, width=720):
    image = grab()
    if not image:
        say(f"no screenshot for {name}")
        return None
    image.save(folder / f"{name}.png")
    small = image.resize((width, round(image.height * width / image.width)), Image.LANCZOS)
    out = io.BytesIO()
    small.save(out, "JPEG", quality=60)
    print(f"PICTURE {name} {base64.b64encode(out.getvalue()).decode()}", flush=True)
    return image


def changed(before, after):
    """Purata beza dua gambar (0-255): kamera yang diam < 15, kamera yang berpusing jauh lebih."""
    if not before or not after:
        return 255.0
    a, b = (i.convert("L").resize((160, 74), Image.BILINEAR).tobytes() for i in (before, after))
    return sum(abs(x - y) for x, y in zip(a, b)) / len(a)


def menu_open():
    """Menu jeda GTA terbuka sekarang? (GTA membukanya sendiri bila pemain balik ke app.)"""
    seen = re.findall(r"GTA menu (opened|closed)", log_text())
    return bool(seen) and seen[-1] == "opened"


def log_text(name="log.txt"):
    return shell(f"cat {FILES}/{name} 2>/dev/null", timeout=90)


def log_line(pattern, seconds, what=None):
    def look():
        found = re.findall(r"^.*(?:%s).*$" % pattern, log_text(), re.M)
        return found[-1] if found else None
    line = wait(what or pattern, look, seconds, 3)
    return line


def alive():
    return bool(shell(f"pidof {APP}").strip())


def top_activity():
    found = re.search(r"(?:topResumedActivity|mResumedActivity|ResumedActivity)[=:].*?(\S+/\S+)", shell("dumpsys activity activities"))
    return found.group(1) if found else "?"


def launcher(folder, options):
    extra = "--ez any_webview true" if "--old-webview" in options else ""
    say(shell(f"am start -W -n {APP}/.launcher.LauncherActivity {extra}").strip().replace("\n", " | "))
    page = Page("launcher/index.html")
    ready = wait("the launcher page", lambda: page.js("typeof S==='object'&&!!S.screen"), 90)
    time.sleep(1)
    picture(folder, "01_splash")
    if not check(ready, "the launcher opens (HTML page with its script)"):
        return None
    global FINGERS
    FINGERS = Fingers(screen_size())
    say("page: " + str(page.js("JSON.stringify({w:innerWidth,h:innerHeight,ratio:devicePixelRatio,pad:getComputedStyle(document.documentElement)"
                               ".getPropertyValue('--pad'),padr:getComputedStyle(document.documentElement).getPropertyValue('--padr'),agent:"
                               "navigator.userAgent.match(/Chrome.[0-9.]+/)[0],version:$('ver').textContent})")))
    if "--cutout" in options:
        pads = page.js("[getComputedStyle(document.documentElement).getPropertyValue('--pad'),getComputedStyle(document.documentElement).getPropertyValue('--padr')].join()")
        check(any(float(p.replace("px", "") or 0) > 18.5 for p in str(pads).split(",")), "the launcher keeps out of the cutout", str(pads))
    fonts = page.js("document.fonts.ready.then(()=>[...document.fonts].filter(f=>f.status==='loaded').map(f=>f.family).join(','))")
    check("Tektur" in (fonts or "") and "Mono" in (fonts or ""), "launcher fonts load", str(fonts))
    screen = wait("the first screen after the intro", lambda: page.js("['sMain','sDl'].includes(S.screen)&&S.screen"), 90)
    check(screen, "the intro ends (update check answered)", str(page.js("S.screen+' '+$('isTxt').textContent+' '+$('boot').textContent")))
    return page


def data_sizes():
    """Jumlah muat turun setiap jenis tekstur. Hanya angka dicetak: manifest ada alamat dan kata laluan server."""
    try:
        files = json.load(urllib.request.urlopen("https://malaycity.com/mobile/manifest.php", timeout=30))["files"]
    except Exception as e:
        say(f"manifest not read: {type(e).__name__}")
        return
    sums = {}
    for f in files:
        kind = next((t for t in ("dxt", "etc", "pvr") if f".{t}." in f["path"].lower()), "other")
        sums[kind] = sums.get(kind, 0) + f["size"] / 1048576
    always = sum(f["size"] for f in files if ".pvr." in f["path"].lower() and re.match(r"texdb/(menu|player|playerhi)/", f["path"].lower())) / 1048576
    say("game data: " + ", ".join(f"{k} {v:.0f} MB" for k, v in sorted(sums.items())) + f", PVR every phone needs {always:.0f} MB, all {sum(sums.values()):.0f} MB")


def download(folder, page):
    say("download screen: " + str(page.js("$('dlStat').textContent")))
    time.sleep(8)
    picture(folder, "02_download")
    # tukar app sekejap semasa muat turun: mesti terus jalan
    before = page.js("$('dlStat').textContent")
    shell("input keyevent HOME")
    time.sleep(20)
    shell(OPEN)
    time.sleep(3)
    after = page.js("$('dlStat').textContent")
    say(f"download before and after 20 s away: {before} -> {after}")
    last = 0
    end = time.time() + 5400
    while time.time() < end:
        state = page.js("JSON.stringify({s:S.screen,active:S.dlActive,stat:$('dlStat').textContent,island:$('isTxt').textContent,hint:$('dlHint').textContent})")
        state = json.loads(state) if state else {}
        if time.time() - last > 60:
            last = time.time()
            say("download: " + str(state.get("stat")))
        if state.get("s") == "sMain":
            break
        if state.get("s") == "sDl" and state.get("active") is False and "ready" not in str(state.get("island")):
            say("download stopped: " + json.dumps(state))
            break
        time.sleep(5)
    return check(page.js("S.screen") == "sMain", "every game file is downloaded and checked", str(page.js("$('isTxt').textContent+' '+$('dlHint').textContent")))


def type_name(folder, page):
    """Nama: papan kekunci tak boleh tutup kotak yang sedang ditaip. Tanpa nama PLAY tak membuka game."""
    touch(page, "#nick", "the name box")
    time.sleep(3)
    picture(folder, "05_keyboard")
    shell("input keyevent KEYCODE_MOVE_END " + " ".join(["67"] * 24))
    name = type_text(lambda: page.js("$('nick').value"), "Emu_Test")
    check(name == "Emu_Test", "typing a name works", str(name))


def launcher_screens(folder, page):
    time.sleep(3)
    picture(folder, "03_main")
    say("main screen: players " + str(page.js("$('srvMini').textContent")) + ", island " + str(page.js("$('isTxt').textContent")))
    touch(page, "#bSet", "the settings button")
    wait("settings", lambda: page.js("S.screen==='sSet'"), 10)
    check(page.js("S.screen") == "sSet", "a touch opens the settings")
    time.sleep(1.5)
    picture(folder, "04_settings")
    tabs = page.js("TABS.map(t=>t.opts.map(o=>o.k).join('+')).join(' | ')")
    check("sampAddress" in str(tabs) and "micVolume" in str(tabs) and "firstPerson" not in str(tabs), "SA-MP and Voice tabs added, unfinished settings hidden", str(tabs))
    settings = page.js("JSON.stringify(JSON.parse(MCNative.getSettings()))")
    say("settings: " + str(settings))
    # Back: tetapan -> utama
    shell("input keyevent BACK")
    check(wait("home", lambda: page.js("S.screen==='sMain'"), 10), "Back returns from the settings")
    shell("input keyevent BACK")
    time.sleep(1)
    check(page.js("$('modal').classList.contains('on')") and alive(), "Back on the main screen asks before closing")
    shell("input keyevent BACK")
    time.sleep(1)
    type_name(folder, page)
    shell("input keyevent BACK")
    time.sleep(1)


def voice_tab(folder, page, allow):
    """Tab Voice dengan jari sebenar. allow = False: pemain menolak soalan mikrofon Android di sini (butang TALK dalam game bertanya semula)."""
    say("---- voice tab")
    touch(page, "#bSet", "the settings button")
    wait("settings", lambda: page.js("S.screen==='sSet'"), 10)
    time.sleep(1.5)
    touch(page, "#tabs .tab:nth-child(2)", "the Voice tab")
    names = "[...document.querySelectorAll('.devs button')].map(b=>(b.classList.contains('on')?'*':'')+b.textContent).join(' | ')"
    wait("the microphones", lambda: "Built-in" in str(page.js(names)), 10)
    picture(folder, "06a_voice")
    check(page.js(names) == "*Default device | Built-in Microphone", "the phone's microphone is in the list", str(page.js(names)))
    touch(page, ".devs button:nth-child(2)", "the phone's microphone")
    time.sleep(1)
    check(page.js("JSON.parse(MCNative.getSettings()).microphone") == "Built-in Microphone", "a touch chooses it")
    page.js("document.getElementById('setBody').scrollTop=9999")
    time.sleep(.5)
    bar = page.js("(()=>{const r=document.querySelectorAll('.rng input')[1].getBoundingClientRect(),k=devicePixelRatio*(visualViewport?visualViewport.scale:1);"
                  "return [(r.left+r.width/4)*k,(r.top+r.height/2)*k]})()")
    if check(bar, "the last slider is on the screen"):
        tap(*bar)
        time.sleep(1)
        config = log_text("SAMP/sa-mp.cfg")
        volume = re.search(r"voicevolume=(\d+)", config)
        check(volume and 15 <= int(volume.group(1)) <= 35, "a tap on the bar sets Voices Volume in sa-mp.cfg", config[-200:])
        page.js("call('setSetting','voicesVolume','100')")
    state = "document.querySelector('.lvl .btn').textContent"

    def question(answer, what):
        touch(page, ".lvl .btn", "TEST")
        if not check(wait("Android's question", lambda: "GrantPermissions" in top_activity(), 20), f"TEST asks for the microphone ({what})", top_activity()):
            return False
        time.sleep(2)
        button = system_button(answer)
        if check(button, f"Android's question can be answered ({what})"):
            tap(*button)
        wait("the launcher", lambda: "LauncherActivity" in top_activity(), 15)
        return bool(button)

    if question("permission_deny_button", "no"):
        shown = wait("the message", lambda: page.js("$('modal').classList.contains('on')&&$('mT').textContent"), 10)
        picture(folder, "06b_blocked")
        check(shown == "Microphone Blocked" and page.js(state) == "TEST", "no: the launcher says where to allow it", str(shown))
        touch(page, "#modalBtns .btn", "OK")
        time.sleep(.5)
    if allow and question("permission_allow_foreground_only_button|permission_allow_button", "yes"):
        check(wait("SPEAK", lambda: page.js(state) == "SPEAK", 15, .2), "yes: the test starts by itself", str(page.js(state)))
        picture(folder, "06c_speak")
        check(log_line("microphone: open, Built-in Microphone, 48000 Hz", 5), "with the chosen microphone", str(log_line("microphone", 1)))
        check(wait("PLAYING", lambda: page.js(state) == "PLAYING", 15, .2), "four seconds later it is played back", str(page.js(state)))
        check(log_line(r"microphone: closed, 4\.[0-4] s recorded", 3), "after the microphone is closed", str(log_line("microphone", 1)))
        check(wait("TEST", lambda: page.js(state) == "TEST", 12, .2), "and then it is over", str(page.js(state)))
        touch(page, ".lvl .btn", "TEST again")
        wait("SPEAK", lambda: page.js(state) == "SPEAK", 10, .2)
        shell("input keyevent HOME")
        check(log_line(r"microphone: closed, [0-3]\.\d s recorded", 8), "leaving the app closes the microphone", str(log_line("microphone", 1)))
        shell(OPEN)
        time.sleep(3)
    touch(page, "#tabs .btn", "BACK")
    check(wait("home", lambda: page.js("S.screen==='sMain'"), 10), "BACK returns from the Voice tab")


def still_lit(image):
    """Hampir siap: wayar atas kanan, kanan dan bawah mesti menyala. (WebView 113 pernah hilangkan wayar yang dilukis awal.)"""
    w, h = image.size
    out = []
    for x1, y1, x2, y2 in ((.5, 0, .7, .28), (.72, .1, .99, .9), (.35, .74, .65, 1)):
        part = image.crop((int(x1 * w), int(y1 * h), int(x2 * w), int(y2 * h))).resize((160, 80)).tobytes()
        out.append(round(sum(part[i] > 130 and part[i] > 1.7 * part[i + 1] for i in range(0, len(part), 3)) / 12800, 3))
    return out


def loading_screen(folder, ui, name, begin, seconds):
    """Skrin muat "cip M" (source/ui/mcui/loading.js) sampai ia tutup sendiri: keluar dalam `begin` saat, peratus naik, tiga gambar di tengah jalan.
    Pulang senarai (saat, peratus), kosong = tak pernah keluar."""
    seen, start, shots = [], time.time(), 0
    while time.time() - start < seconds:
        look = json.loads(ui.js("JSON.stringify(window.McLoading?McLoading.look():{})") or "{}")
        if look.get("state") in ("run", "end"):
            seen.append((round(time.time() - start, 1), look["p"]))
            if shots < 3 and look["shown"] > (.08, .45, .8)[shots]:
                image = picture(folder, f"{name}_{shots}")
                shots += 1
                if shots == 3 and image and look["state"] == "run":
                    lit = still_lit(image)
                    check(min(lit) > .04, f"every lit wire stays lit ({name})", str(lit))
        elif seen and look.get("state"):
            break
        elif time.time() - start > begin:
            break
        time.sleep(.3)
    say(f"loading screen {name}: " + (" ".join(f"{t:.0f}s={p:.0%}" for t, p in seen[::max(1, len(seen) // 18)]) if seen else "never seen"))
    pause = max((b[0] - a[0] for a, b in zip(seen, seen[1:]) if b[1] - a[1] < .001), default=0)
    say(f"longest time without any movement: about {pause:.1f} s")
    return seen


def play(folder, page, options, server_log):
    page.js("MCNative.setSetting('sampAddress','10.0.2.2:7777');MCNative.setSetting('sampFps','60');S.settings.sampAddress='10.0.2.2:7777';call('query')")
    wait("the server status", lambda: "/" in str(page.js("$('srvMini').textContent")), 15)
    say("typed server: " + str(page.js("$('srvMini').textContent")))
    touch(page, "#btnPlay", "PLAY")
    opened = wait("the game activity", lambda: "GameActivity" in top_activity(), 90, 2)
    page.close()
    if not check(opened, "PLAY opens the game", top_activity() + " " + str(log_line("game data incomplete|no assetfile", 1))):
        picture(folder, "06_play_failed")
        return
    check(log_line("NVEventAppMain start", 60), "the engine starts")
    ui = Page("mcui/index.html")
    check(log_line("mcui: index.html loaded", 120), "the in-game interface loads")
    seen = loading_screen(folder, ui, "06_loading", 60, 900)
    check(len(seen) > 2, "our loading screen covers the start")
    check(all(b >= a for (_, a), (_, b) in zip(seen, seen[1:])), "its percentage only goes up", str(seen))
    say("loading screen in the log: " + " | ".join(re.findall(r"loading screen: (.*)", log_text())))
    check(log_line("first frame displayed", 300), "the first frame is displayed")
    joined = log_line(r"network: .* -> connected", 900, "the server")
    check(joined, "joins the open.mp server")
    say(str(joined))
    ready = wait("the class selection", lambda: ui.js("!document.getElementById('spw').classList.contains('hide')"), 900, 5)
    time.sleep(5)
    picture(folder, "07_class")
    check(ready, "class selection is shown")
    say("in-game page: " + str(ui.js("JSON.stringify({w:innerWidth,h:innerHeight,ratio:devicePixelRatio,scale:visualViewport.scale,el:getComputedStyle(document."
                                     "documentElement).getPropertyValue('--el'),er:getComputedStyle(document.documentElement).getPropertyValue('--er')})")))
    if "--cutout" in options:
        edge = ui.js("[getComputedStyle(document.documentElement).getPropertyValue('--el'),getComputedStyle(document.documentElement).getPropertyValue('--er')].join()")
        check(any(float(p.replace("px", "") or 0) > 1 for p in str(edge).split(",")), "the in-game interface keeps out of the cutout", str(edge))
    spawn = ui.js(SPAWN_SPOT)
    if "--only-cef" in options:  # halaman server menutup pilihan kelas: cef_pages menekan SPAWN sendiri
        return cef_pages(folder, ui, spawn, server_log)
    if check(spawn, "SPAWN button found"):
        tap(*spawn)
    spawned = wait("the spawn", lambda: ui.js("document.getElementById('spw').classList.contains('hide')"), 60)
    check(spawned, "SPAWN works (touch goes to the interface)")
    time.sleep(12)
    image = picture(folder, "08_spawned")
    if not check(image, "the game still runs after the spawn"):
        return
    say(str(log_line("status:", 30)))
    size = image.size

    if "--only-voice" in options:  # sebutan pendek: butang TALK sahaja
        voice_chat(folder, ui, size, server_log)
        return
    in_game(folder, ui, size, server_log)
    voice_chat(folder, ui, size, server_log)
    turned_over(folder, ui, options)
    leave_and_return(folder, ui, server_log)
    killed_and_played_again(folder, options)
    say("typing /q")
    chat(ui, "/q")
    check(wait("the app to close", lambda: not alive(), 30), "/q closes the app")
    offline(folder, options)
    check("no such file" in shell(f"ls {FILES}/crash.txt").lower(), "no crash report was written")
    crash_report()


def open_launcher(options):
    shell(f"am start -n {APP}/.launcher.LauncherActivity --ez any_webview true" if "--old-webview" in options else OPEN)


def in_game_again(ui):
    """Tunggu pilih kelas, SPAWN, tunggu dalam dunia."""
    wait("the class selection", lambda: ui.js("!document.getElementById('spw').classList.contains('hide')"), 900, 5)
    time.sleep(3)
    spot = ui.js(SPAWN_SPOT)
    if spot:
        tap(*spot)
    done = wait("the spawn", lambda: ui.js("document.getElementById('spw').classList.contains('hide')"), 60)
    time.sleep(10)
    return done


def killed_and_played_again(folder, options):
    """Android tutup app yang ditinggalkan (memori). Buka semula: launcher, bukan game yang rosak; PLAY mesti jalan lagi."""
    shell("input keyevent HOME")
    time.sleep(4)
    shell(f"kill -9 $(pidof {APP})")
    time.sleep(3)
    say(f"recent apps keep it: {APP in shell('dumpsys activity recents')}")
    open_launcher(options)
    wait("the launcher", lambda: "LauncherActivity" in top_activity(), 30)
    page = Page("launcher/index.html")
    main = wait("the main screen", lambda: page.js("S.screen==='sMain'"), 120, 2)
    picture(folder, "16_after_kill")
    if not check(main, "after Android closed the game in the background, the launcher opens", top_activity()):
        return
    touch(page, "#btnPlay", "PLAY after the kill")
    opened = wait("the game activity", lambda: "GameActivity" in top_activity(), 90, 2)
    page.close()
    check(log_line("mcui: index.html loaded", 120), "the interface loads again")
    ui = Page("mcui/index.html")
    # pemain tinggalkan app semasa skrin muat (balas mesej), kemudian balik: muatan mesti sambung sampai habis
    if check(wait("a third of the loading", lambda: (ui.js("McLoading.look().p") or 0) > .33, 300, .3), "the second start loads"):
        shell("input keyevent HOME")
        time.sleep(20)
        shell(OPEN)
        time.sleep(4)
        picture(folder, "16b_loading_left")
        say("loading screen after 20 s away: " + str(ui.js("JSON.stringify(McLoading.look())")))
        check(alive() and "GameActivity" in top_activity(), "leaving the app in the middle of the loading", top_activity())
    check(opened and log_line("first frame displayed", 300), "PLAY works again")
    check(in_game_again(ui), "joined and spawned again")
    say("loading screen in the log: " + " | ".join(re.findall(r"loading screen: (.*)", log_text())))
    picture(folder, "17_played_again")


STORY_CUTSCENES = ("anim/cuts.img", "audio/STREAMS/CUTSCENE.osw")


def offline(folder, options):
    """GTA asal tanpa server (SA-MP dimatikan dalam tetapan): menu utama GTA, Start Game, cutscene pembuka, main. Kali kedua fail cutscene
    disorok dari data: GTA mesti langkau cutscene tu dan terus ke misi, bukan crash."""
    w, h = screen_size()
    for number, hidden in ((20, False), (21, True)):
        what = "without the cutscene files" if hidden else "without a server"
        shell(f"am force-stop {APP}")
        open_launcher(options)
        page = Page("launcher/index.html")
        if not check(wait("the main screen", lambda: page.js("S.screen==='sMain'"), 120, 2), f"the launcher opens, GTA {what}"):
            break
        page.js("MCNative.setSetting('samp','false')")
        if hidden:
            for file in STORY_CUTSCENES:
                say(shell(f"mv {FILES}/{file} {FILES}/{file}.away && ls {FILES}/{file}.away").strip())
        touch(page, "#btnPlay", "PLAY")
        wait("the game activity", lambda: "GameActivity" in top_activity(), 90, 2)
        page.close()
        ui = Page("mcui/index.html")
        check(log_line("mcui: index.html loaded", 120), f"the interface layer is there {what}")
        check(log_line("first frame displayed", 300), f"GTA starts {what}")
        time.sleep(25)
        picture(folder, f"{number}a_menu")
        check(ui.js("McLoading.look().state") == "off", f"nothing covers GTA's main menu {what}")
        # menu utama GTA: Start Game di tengah (telefon baru tiada simpanan)
        for press in range(4):
            if press < 3:
                tap(w * .5, h * .88)
            else:
                shell("input keyevent ENTER")
            seen = loading_screen(folder, ui, f"{number}b_loading", 15, 400)
            if seen or not alive():
                break
        check(seen, f"our loading screen covers the start {what}")
        asked = log_line(r"CUTS\.IMG", 150, "the first story cutscene")
        picture(folder, f"{number}b_started")
        ui.close()
        say(f"story cutscene file: {asked}")
        check(asked and alive(), f"a new game starts {what}")
        if hidden:
            check(log_line("story cutscenes are skipped", 60), "the missing cutscenes are skipped")
        for second in range(3):
            time.sleep(12)
            picture(folder, f"{number}c_cutscene_{second}")
        for skip in range(8):  # butang langkau GTA di penjuru kanan atas
            tap(w * .955, h * .076)
            time.sleep(10)
            if skip % 3 == 2:
                picture(folder, f"{number}d_skipped_{skip}")
        time.sleep(20)
        picture(folder, f"{number}e_playing")
        say(str(log_line("status:", 40)))
        check(alive() and "GameActivity" in top_activity(), f"GTA still runs {what}", top_activity())
    for file in STORY_CUTSCENES:
        shell(f"mv {FILES}/{file}.away {FILES}/{file} 2>/dev/null")
    shell(f"am force-stop {APP}")
    open_launcher(options)
    page = Page("launcher/index.html")
    if wait("the main screen", lambda: page.js("S.screen==='sMain'"), 120, 2):
        page.js("MCNative.setSetting('samp','true')")
    page.close()
    shell(f"am force-stop {APP}")


def crash_report():
    """Crash C++ sebenar (isyarat dari luar): crash.txt mesti ada nama fungsi."""
    shell(f"am start -W -n {APP}/.launcher.LauncherActivity --ez any_webview true")
    time.sleep(12)
    shell(f"kill -SEGV $(pidof {APP})")
    time.sleep(8)
    text = log_text("crash.txt")
    check("CRASH SIGSEGV" in text, "a native crash writes crash.txt", text[:200])
    say("crash.txt: " + " | ".join(text.splitlines()[:14])[:1500])


def type_text(read, text, seconds=25):
    """Papan kekunci: tunggu semua huruf sampai ke kotak. Dalam emulator yang perlahan `input text` kehilangan huruf: cubaan kedua satu huruf
    pada satu masa, huruf seterusnya hanya bila yang sebelumnya nampak."""
    shell("input text " + "'" + text.replace(" ", "%s") + "'")
    if wait(f"the text {text!r}", lambda: read() == text, seconds, 0.5):
        return text
    say(f"only {read()!r} arrived, typing it again letter by letter")
    shell("input keyevent KEYCODE_MOVE_END " + " ".join(["67"] * (len(read() or "") + 2)))
    wait("the empty box", lambda: not read(), seconds, 0.5)
    for n, letter in enumerate(text, 1):
        for _ in range(3):
            shell("input text " + "'" + letter.replace(" ", "%s") + "'")
            if wait("one letter", lambda: read() == text[:n], seconds, 0.3, quiet=True) or read() != text[:n - 1]:
                break
        if read() != text[:n]:
            break
    return read()


def chat(ui, text):
    ui.js("MC.recv('chat')")
    wait("the chat bar", lambda: ui.js("!document.getElementById('cb').classList.contains('hide')"), 10)
    time.sleep(2)
    typed = type_text(lambda: ui.js("document.getElementById('cbIn').value"), text)
    shell("input keyevent ENTER")
    wait("the chat bar to close", lambda: ui.js("document.getElementById('cb').classList.contains('hide')"), 10, 0.5)
    return typed


def position(ui):
    """Kedudukan pemain seperti server nampak (/pos jawab satu baris chat)."""
    chat(ui, "/pos")
    time.sleep(2.5)
    line = ui.js("[...document.querySelectorAll('#ch .l')].map(e=>e.textContent).reverse().find(t=>t.includes('position:'))||''") or ""
    found = re.findall(r"-?\d+\.\d+", line.split("position:")[-1])
    return tuple(map(float, found[:3])) if len(found) >= 3 else None


def redraws():
    """Berapa kali Android melukis tetingkap app (lapisan UI; gambar game sendiri di SurfaceView, tak dikira)."""
    found = re.search(r"Total frames rendered: (\d+)", shell(f"dumpsys gfxinfo {APP}"))
    return int(found.group(1)) if found else 0


def server_text(server_log):
    return pathlib.Path(server_log).read_text(errors="replace") if server_log else ""


def in_game(folder, ui, size, server_log):
    w, h = size
    typed = chat(ui, "hello from Android")
    check(typed == "hello from Android", "typing in the chat bar", str(typed))
    check(wait("the chat line on the server", lambda: "hello from Android" in server_text(server_log), 20), "the server gets the chat line")
    time.sleep(3)
    picture(folder, "09_chat")
    # sentuh log chat (kawasan panas) = buka chat; sentuh tempat lain = game
    spot = ui.js("(()=>{const l=document.querySelector('#ch .l:last-child');if(!l)return null;const g=document.createRange();g.selectNodeContents(l);"
                 "const r=g.getBoundingClientRect(),k=devicePixelRatio*visualViewport.scale;return[(r.left+20)*k,(r.top+r.height/2)*k]})()")
    if check(spot, "chat lines are shown"):
        tap(*spot)
        opened = wait("the chat bar", lambda: ui.js("!document.getElementById('cb').classList.contains('hide')"), 10)
        if not opened:
            say(f"no chat bar after a touch at {spot}: " + str(ui.js("document.elementFromPoint(%f/devicePixelRatio,%f/devicePixelRatio).outerHTML.slice(0,200)" % tuple(spot))))
        check(opened, "a touch on the chat opens it")
        time.sleep(3)
        picture(folder, "10_chat_keyboard")
        say("keyboard: " + str(log_line("mcui: keyboard", 5)))
        for _ in range(2):  # pertama: papan kekunci, kedua: bar
            if ui.js("!document.getElementById('cb').classList.contains('hide')"):
                shell("input keyevent BACK")
                time.sleep(1.5)
        check(wait("the chat bar to close", lambda: ui.js("document.getElementById('cb').classList.contains('hide')"), 10), "Back closes the chat")
    # jalan ke depan dengan kayu bedik kiri; pada masa yang sama jari kedua buka chat (setiap jari milik tempat ia mula menyentuh)
    before = position(ui)
    fingers = FINGERS
    stick = (w * .14, h * .72)
    if fingers.device and spot:
        # GTA ambil tempat jari pada bingkai pertama sebagai tengah kayu bedik: jari bergerak perlahan macam jari orang, bukan dalam satu bingkai
        slide = [step for n in range(1, 5) for step in (("wait", .3), ("move", 0, stick[0], stick[1] - h * .06 * n))]
        fingers.send(("down", 0, *stick), *slide, ("wait", 4),
                     ("down", 1, *spot), ("wait", 0.15), ("up", 1), ("wait", 3), ("up", 0))
        check(ui.js("!document.getElementById('cb').classList.contains('hide')"), "a second finger opens the chat while the first one walks")
        picture(folder, "11_two_fingers")
        shell("input keyevent BACK")
        time.sleep(1)
        ui.js("MC.back()")
    after = position(ui)
    moved = sum((a - b) ** 2 for a, b in zip(after, before)) ** .5 if before and after else 0
    check(moved > 1.5, "the left stick walks", f"{before} -> {after}")
    say(f"walked {moved:.1f} m")
    wait("the keyboard to close", lambda: (re.findall(r"mcui: keyboard (\d+)%", log_text()) or ["0"])[-1] == "0", 20)
    time.sleep(12)  # kekunci di kiri log berdenyut tiga kali bila ia muncul semula
    # main biasa, tiada apa berubah pada UI: Android tak patut melukis semula lapisan UI (seluruh skrin) di atas game
    drawn = redraws()
    time.sleep(10)
    drawn = redraws() - drawn
    check(drawn < 60, "the interface is not redrawn while nothing on it changes", f"{drawn} times in 10 s")
    say(f"interface redrawn {drawn} times in 10 s of play; " + str(log_line("status:", 5)))
    # satu huruf pada papan kekunci Bluetooth / PC: kamera tak boleh berpusing sendiri, dan satu sentuhan pulangkan butang sentuh
    still = picture(folder, "11a_before_key")
    shell("input keyevent KEYCODE_K")
    time.sleep(8)
    keyed = picture(folder, "11a_after_key")
    check(changed(still, keyed) < 15, "the camera stays still after a key on a keyboard", f"{changed(still, keyed):.1f}")
    tap(w * .5, h * .35)
    time.sleep(4)
    picture(folder, "11a_touched")
    # skin 0 = CJ dibina dari fail baju (cj_gta.cpp). Rupanya: tengok gambar (panel kerusi dan cahaya senja menutup warna bajunya)
    chat(ui, "/keys skin 0")
    time.sleep(5)
    picture(folder, "11d_cj")
    check("skin 0 (CJ): built" in log_text() and "-> 0" in str(log_line(r"player skin \d+ -> 0", 5)), "skin 0 is CJ, built from his clothes")
    # dialog + textdraw dari server
    chat(ui, "/s10")
    shown = wait("a dialog", lambda: ui.js("!document.getElementById('dl').classList.contains('hide')"), 30)
    time.sleep(1)
    picture(folder, "11b_dialog")
    if check(shown, "a server dialog opens"):
        ok = ui.js(MIDDLE + "(document.getElementById('dlB1').getBoundingClientRect())")
        title = ui.js("document.getElementById('dlTag').textContent")
        tap(*ok)
        check(wait("the answer", lambda: ui.js("document.getElementById('dlTag').textContent") != title
                   or ui.js("document.getElementById('dl').classList.contains('hide')"), 20), "a touch on OK answers the dialog")
    end = time.time() + 120
    while "S10] step 9" not in server_text(server_log) and time.time() < end:  # baki dialog urutan /s10
        time.sleep(2)
        # "S10 Hide" ditutup oleh server sendiri: Back yang sampai lambat akan membuka menu jeda
        if ui.js("!document.getElementById('dl').classList.contains('hide')&&!document.getElementById('dl').textContent.includes('S10 Hide')"):
            shell("input keyevent BACK")
    time.sleep(3)
    if menu_open():
        shell("input keyevent BACK")
        time.sleep(5)
    chat(ui, "/s11a")
    time.sleep(9)
    picture(folder, "11c_textdraw")
    time.sleep(20)
    # Back tanpa panel = menu jeda GTA; Back sekali lagi = balik ke game
    shell("input keyevent BACK")
    time.sleep(6)
    picture(folder, "12_pause_menu")
    tap(w * .3, h * .45)  # "TAP MAP TO VIEW": peta penuh
    time.sleep(5)
    picture(folder, "12b_map", 1170)
    for _ in range(3):
        shell("input keyevent BACK")
        if wait("the pause menu to close", lambda: not menu_open(), 6, 1, quiet=True):
            break
    time.sleep(5)
    picture(folder, "13_after_menu")
    check(not menu_open(), "Back closes the map and the pause menu")


def system_button(names):
    """Tengah butang tetingkap Android (bukan app kita): resource-id atau teks yang padan, None = tiada."""
    shell("uiautomator dump /data/local/tmp/ui.xml > /dev/null 2>&1", timeout=90)
    found = re.search(r'<node[^>]*?(?:text|resource-id)="[^"]*(?:%s)"[^>]*?bounds="\[(\d+),(\d+)\]\[(\d+),(\d+)\]"' % names, shell("cat /data/local/tmp/ui.xml"))
    if not found:
        return None
    a, b, c, d = map(int, found.groups())
    return (a + c) / 2, (b + d) / 2


def voice_chat(folder, ui, size, server_log):
    """M4 butang TALK dengan jari sebenar: tekan pertama = soalan Android, kemudian ditahan sambil jari kedua berjalan, kemudian dikunci
    dengan ketik dua kali. Mikrofon emulator senyap, jadi yang disemak: peranti terbuka, suara dihantar, server nampak kekunci B."""
    w, h = size
    if not check(wait("the TALK button", lambda: ui.spot("#tk"), 20), "TALK is shown on a server with voice chat"):
        return
    talk = ui.spot("#tk")
    picture(folder, "18a_talk")
    tap(*talk)
    asked = wait("Android's question", lambda: "GrantPermissions" in top_activity(), 20)
    time.sleep(2)
    picture(folder, "18b_question")
    if not check(asked, "the first touch on TALK asks for the microphone", top_activity()):
        return
    allow = system_button("permission_allow_foreground_only_button|permission_allow_button")
    if not check(allow, "Android's question has a button to allow it"):
        return
    tap(*allow)
    check(log_line("microphone: the player allowed it", 20), "the answer reaches the game")
    check(wait("the game", lambda: "GameActivity" in top_activity(), 15), "the game is back after the question")
    time.sleep(2)
    picture(folder, "18c_allowed")
    before, stick = position(ui), (w * .14, h * .72)
    slide = [step for n in range(1, 5) for step in (("wait", .3), ("move", 1, stick[0], stick[1] - h * .06 * n))]
    # kalau sentuhan tak sampai ke butang: apa yang halaman nampak, supaya sebabnya dapat dicari tanpa ulang
    ui.js("window.seen=[];['pointerdown','pointerup','pointercancel','touchstart','touchend','touchcancel'].forEach(t=>addEventListener(t,e=>"
          "window.seen.push(t+' '+((e.target.closest&&e.target.closest('[id]')||{}).id||e.target.nodeName)+' '+Math.round(performance.now())),true))")
    hands = threading.Thread(target=lambda: say("fingers of the long press: " + str(FINGERS.send(
        ("down", 0, *talk), ("wait", 1), ("down", 1, *stick), *slide, ("wait", 5), ("up", 1), ("wait", .5), ("up", 0)))))
    hands.start()
    held = wait("TALK to light up", lambda: "on" in str(ui.js("document.getElementById('tk').className")).split(), 5, .2)
    if not held:
        say("TALK: " + str(ui.js("JSON.stringify({now:Math.round(performance.now()),seen:window.seen,tk:document.getElementById('tk').className,body:document.body.className,"
                                 "at:document.elementsFromPoint(%f/devicePixelRatio,%f/devicePixelRatio).slice(0,4).map(e=>e.id||e.nodeName),"
                                 "box:document.getElementById('tk').getBoundingClientRect(),w:innerWidth,h:innerHeight,focus:document.hasFocus()})" % tuple(talk))))
    time.sleep(2)
    picture(folder, "18d_talking")
    hands.join()
    after = position(ui)
    moved = sum((a - b) ** 2 for a, b in zip(after, before)) ** .5 if before and after else 0
    check(held, "TALK lights up while it is held")
    check(moved > 1.5, "the other hand walks meanwhile", f"{before} -> {after}")
    check(log_line("microphone: open", 5), "the phone's microphone opens", str(log_line("microphone", 1)))
    check(log_line("microphone: first sound", 5), "its sound arrives", str(log_line("microphone", 1)))
    sent = log_line("Microphone transmission stopped", 15)
    frames = re.search(r"frames=(\d+)", str(sent))
    check(frames and int(frames.group(1)) >= 20, "the voice is sent to the server", str(sent))
    check("holds key 0x42" in server_text(server_log), "the server sees the voice key B")
    check(wait("TALK to go out", lambda: "on" not in str(ui.js("document.getElementById('tk').className")).split(), 5, .2), "TALK goes out when it is let go")
    FINGERS.send(("down", 0, *talk), ("wait", .06), ("up", 0), ("wait", .1), ("down", 0, *talk), ("wait", .06), ("up", 0))
    locked = wait("the lock", lambda: "Locked" in str(ui.js("document.getElementById('isl').textContent")), 6, .3)
    time.sleep(1)
    picture(folder, "18e_locked")
    check(locked, "a double tap locks TALK", str(ui.js("document.getElementById('isl').textContent")))
    tap(*talk)
    check(wait("the lock to open", lambda: "lk" not in str(ui.js("document.getElementById('tk').className")).split(), 6, .3), "one more tap unlocks it")
    check(log_line(r"microphone: closed, [\d.]+ s recorded", 25), "the microphone closes when nobody talks", str(log_line("microphone", 1)))
    say(str(log_line("status:", 5)))


def rotation():
    found = re.search(r"mCurrentRotation=ROTATION_(\d+)", shell("dumpsys window displays"))
    return found.group(1) if found else "?"


def places():
    """Tempat pemain dari log app, satu baris setiap 5 saat bila ia bergerak."""
    return [tuple(map(float, p)) for p in re.findall(r"you are at (-?[\d.]+) (-?[\d.]+) (-?[\d.]+)", log_text())]


def cef_pages(folder, ui, spawn, server_log):
    """C1 + C2: server/web/cef_test.html dan cef_test_more.html dengan plugin server yang sebenar. Yang pertama terbuka sebaik sahaja app masuk, dan
    memegang setiap sentuhan."""
    page, second = Page("cef_test.html"), Page("cef_test_second.html")

    def text(name, of=page):
        return of.js(f"document.getElementById('{name}').textContent")

    def press(name, what, answer=None, seconds=20):
        page.js(f"document.getElementById('{name}').scrollIntoView({{block: 'center'}})")
        time.sleep(.3)
        touch(page, "#" + name, what)
        if answer:
            good = wait(what, lambda: page.js(f"document.getElementById('{answer}').className") == "good", seconds, .5)
            check(good, f"{what}: the answer", str(text(answer)))

    def second_shown():
        """Bingkai kotak halaman kedua (#2bd4c4) ada dalam gambar skrin. document.visibilityState WebView Android kekal "visible" bila ia disorok."""
        image = grab()
        if not image:
            return None
        part = image.crop((image.width * 3 // 4, image.height // 2, image.width, image.height)).tobytes()
        return sum(abs(part[i] - 43) < 14 and abs(part[i + 1] - 212) < 14 and abs(part[i + 2] - 196) < 14 for i in range(0, len(part), 3)) > 200

    def second_becomes(shown, name, what):
        """Emulator 32-bit mengambil beberapa saat dari ketikan sampai ke skrin."""
        good = wait(what, lambda: second_shown() is shown, 30, .5)
        picture(folder, name)
        check(good, what)

    def walk():
        """Kawalan kepada game selama 6 saat. Sentuhan sampai lewat dalam emulator: tunggu halaman betul-betul melepaskannya."""
        press("walk", "Walk for 6 seconds")
        return wait("the game to have the controls", lambda: page.js("document.hasFocus()") is False, 15, .1)

    opened = wait("the page of the server", lambda: page.js("document.getElementById('opened').className") == "good", 90)
    picture(folder, "30_page", 1170)
    if not check(opened, "the page of the server opens, and the script heard HTTP 200", str(text("opened"))):
        return
    say("the page: " + str(page.js("JSON.stringify({w:innerWidth,h:innerHeight,ratio:devicePixelRatio,screen:[screen.width,screen.height],scale:visualViewport.scale})")))
    press("values", "Ask the server", "values-out")
    press("text", "the text box")
    height = lambda: int((re.findall(r"mcui: keyboard (\d+)%", log_text()) or ["0"])[-1])
    check(wait("the keyboard", lambda: height() > 20, 20), "a touch on the box opens the keyboard")
    time.sleep(2)
    picture(folder, "31_keyboard", 1170)
    check(type_text(lambda: page.js("document.getElementById('text').value"), "Ali 123") == "Ali 123", "typing in the page", str(page.js("document.getElementById('text').value")))
    shell("input keyevent ENTER")
    check(wait("the answer", lambda: page.js("document.getElementById('text-out').className") == "good", 20, .5), "the text went to the script and back", str(text("text-out")))
    check("[test] type 0 Ali 123" in server_text(server_log), "the script got it", server_text(server_log)[-400:])
    shell("input keyevent BACK")
    wait("the keyboard to close", lambda: height() == 0, 20)
    press("second", "Second page", "second-out")
    clock = float(text("clock", second) or 0)
    press("tone", "Tone")
    check(wait("the tone", lambda: second.js("!!sound&&!sound.paused"), 15, .5), "the second page plays")
    second_becomes(True, "32_second", "it is on the screen beside the first one")
    press("hide", "Hide")
    second_becomes(False, "33_hidden", "Hide")
    check(float(text("clock", second) or 0) > clock, "a hidden page still runs", f"{clock} {text('clock', second)}")
    press("show", "Show")
    second_becomes(True, "33b_shown", "Show")
    press("tone", "Tone off")
    check(wait("silence", lambda: second.js("sound.paused"), 15, .5), "the second page stops playing")
    press("missing", "Page that does not exist", "missing-out", 30)
    press("nowhere", "Server that does not exist", "nowhere-out", 30)

    # enam saat tanpa fokus: SPAWN di bawah halaman, kemudian kayu bedik di bawah panelnya
    check(walk(), "the page gives the touches back")
    tap(*spawn)
    check(wait("the spawn", lambda: ui.js("document.getElementById('spw').classList.contains('hide')"), 30), "without the focus the touches reach SPAWN behind the page")
    check(wait("the page to take them back", lambda: text("walk-out") == "The page has the controls again", 30), "six seconds later the page has them again", str(text("walk-out")))
    time.sleep(8)
    picture(folder, "34_in_the_world", 1170)
    say(str(log_line("status:", 30)))
    w, h = screen_size()
    stick = (w * .14, h * .72)
    slide = [step for n in range(1, 5) for step in (("wait", .3), ("move", 0, stick[0], stick[1] - h * .06 * n))]
    still = places()
    FINGERS.send(("down", 0, *stick), *slide, ("wait", 4), ("up", 0))
    time.sleep(6)
    check(places()[-1:] == still[-1:], "a finger on the panel does not walk", f"{still[-1:]} {places()[-1:]}")
    walk()
    FINGERS.send(("down", 0, *stick), *slide, ("wait", 3.5), ("up", 0))
    time.sleep(7)
    moved = places()
    far = sum((a - b) ** 2 for a, b in zip(moved[-1], still[-1])) ** .5 if moved and still else 0
    check(far > 1.5, "the left stick walks under the page", f"{still[-1:]} {moved[-1:]}")

    def gone():
        page.close()
        return not page.connect()

    press("more", "More tests")
    check(wait("the page to close", gone, 30), "the first page is closed")
    more_tests(folder, ui, server_log)
    shell("input keyevent BACK")
    check(wait("the pause menu", menu_open, 20, 1), "Back belongs to the game again")
    second_becomes(False, "35_pause_menu", "no page over the GTA menu")
    shell("input keyevent BACK")
    wait("the pause menu to close", lambda: not menu_open(), 20, 1)
    second_becomes(True, "35b_after_menu", "the page is back after the menu")
    leave_and_return(folder, ui, server_log)
    second_becomes(True, "36_after_leaving", "the page is still there after leaving the app")
    say("memory: " + " | ".join(l.strip() for l in shell("dumpsys meminfo", timeout=90).splitlines() if re.search(r"^\s*[\d,]+K: .*(malaycity|webview)", l))[:900])
    say("pages in the log: " + " | ".join(re.findall(r"\] (?:\[SAMP\] )?(cef: .*)", log_text()))[:3000])
    say("typing /q")
    chat(ui, "/q")
    check(wait("the app to close", lambda: not alive(), 30), "/q closes the app")
    check("no such file" in shell(f"ls {FILES}/crash.txt").lower(), "no crash report was written")


def more_tests(folder, ui, server_log):
    """C2: bahagian HUD GTA, nombor pemain, kekunci, kotak Android di atas game, mikrofon dengan dua soalannya (kita, kemudian Android)."""
    page = Page("cef_test_more.html")
    text = lambda name: str(page.js(f"document.getElementById('{name}').textContent"))

    def press(name, what):
        page.js(f"document.getElementById('{name}').scrollIntoView({{block: 'center'}})")
        time.sleep(.3)
        touch(page, "#" + name, what)

    def part(name, seen):
        page.js(f"cef.emit('game:hud:setComponentVisible', '{name}', {'true' if seen else 'false'})")

    def view(name):
        """Game tanpa panel ujian: (radar di kiri, nombor di kanan)."""
        time.sleep(1.5)
        image = picture(folder, name, 1000)
        box = lambda left, right, bottom: image.crop((int(image.width * left), 0, int(image.width * right), int(image.height * bottom))) if image else None
        return box(0, .24, .42), box(.7, 1, .36)

    if not check(wait("the second test page", lambda: page.js("document.getElementById('kept').className") == "good", 40), "More tests opens", text("kept")):
        return
    press("stats", "Numbers of the player")
    check(wait("the numbers", lambda: re.match(r"health 100 / 100, armour \d+, breath 100%, wanted 0, weapon \d+, ammo ", text("stats-out")), 15, .5), "the numbers of the player", text("stats-out"))
    page.js("document.getElementById('panel').style.visibility = 'hidden'")
    full = view("37_hud")
    part("interface", False)
    without = view("37b_no_numbers")
    part("interface", True)
    part("radar", False)
    no_radar = view("37c_no_radar")
    part("radar", True)
    again = view("37d_hud_back")
    page.js("document.getElementById('panel').style.visibility = ''")
    radar, numbers = [[round(changed(full[i], v[i]), 1) for v in (without, no_radar, again)] for i in (0, 1)]
    say(f"radar changed {radar}, numbers changed {numbers} (without numbers, without radar, all back)")
    check(numbers[0] > numbers[1] + 1.5 and numbers[0] > numbers[2] + 1.5, "the numbers of GTA go and come back", str(numbers))
    check(radar[1] > radar[0] + 1.5 and radar[1] > radar[2] + 1.5, "the radar goes and comes back", str(radar))

    press("keys", "Walk for 10 seconds and press keys")
    wait("the game to have the controls", lambda: page.js("document.hasFocus()") is False, 15, .1)
    shell("input keyevent 53 42")  # Y, N
    check(wait("the keys", lambda: re.search(r"y +n", text("keys-out")), 10, .3), "the page hears the keys while the game has the controls", text("keys-out"))
    wait("the page to have them again", lambda: page.js("document.hasFocus()"), 20, .5)
    time.sleep(1)

    page.js("cef.emit('do', 'hide', 2, 1)")  # jamnya berubah sepuluh kali sesaat: uiautomator menunggu skrin yang diam
    for name, what, answer, out, wanted in (("list", "the list", "Sultan", "list-out", "You chose Sultan"), ("alert", "Alert", "android:id/button1", "asked", "OK"),
                                            ("confirm", "Confirm", "android:id/button2", "asked", "You pressed Cancel")):
        press(name, what)
        button = wait(what, lambda: system_button(answer), 20, 1)
        picture(folder, "38_" + name)
        if button:
            tap(*button)
        check(button and wait(what, lambda: text(out) == wanted, 10, .5), f"{what}: {wanted}", text(out))
    time.sleep(1)
    picture(folder, "38_z_after")

    press("microphone", "Microphone")
    box = wait("the question of the game", lambda: ui.spot("#waYes"), 20, .5)
    time.sleep(1)
    picture(folder, "39_question", 1000)
    if check(box, "the player is asked about the microphone", text("microphone-out")):
        tap(*box)
        allow = wait("Android's question", lambda: system_button("permission_allow_foreground_only_button|permission_allow_button"), 20, 1)
        picture(folder, "39b_android")
        if check(allow, "then by Android, the first time"):
            tap(*allow)
        check(wait("the microphone", lambda: text("microphone-out") in ("Speak now", "The microphone is off again"), 20, .2), "the page has the microphone", text("microphone-out"))
        check(wait("the microphone to close", lambda: text("microphone-out") == "The microphone is off again", 20, .5), "and lets it go", text("microphone-out"))
        check("GameActivity" in top_activity(), "the game is in front again", top_activity())
        press("microphone", "Microphone, again")
        check(wait("the microphone", lambda: text("microphone-out") == "Speak now", 10, .2), "the answer is remembered", text("microphone-out"))
        time.sleep(6)
    page.js("cef.emit('do', 'hide', 2, 0)")

    def gone():
        page.close()
        return not page.connect()

    press("end", "Close this page")
    check(wait("the page to close", gone, 30), "the page is closed")
    say("the script heard: " + " | ".join(re.findall(r"\[test\] do 0 note (.*)", server_text(server_log)))[:1500])


def turned_over(folder, ui, options):
    """Telefon dipusing 180 darjah: gambar ikut, takuk bertukar sisi, game terus jalan."""
    edges = "[getComputedStyle(document.documentElement).getPropertyValue('--el'),getComputedStyle(document.documentElement).getPropertyValue('--er')].join(' ')"
    before, side = rotation(), ui.js(edges)
    adb("emu", "rotate")
    time.sleep(1)
    adb("emu", "rotate")
    wait("the other side", lambda: rotation() != before, 20)
    time.sleep(6)
    picture(folder, "13b_turned_over")
    after = ui.js(edges)
    say(f"rotation {before} -> {rotation()}, covered edges {side} -> {after}")
    check(alive() and "GameActivity" in top_activity(), "the game goes on when the phone is turned over")
    if "--cutout" in options and rotation() != before:
        check(side != after, "the interface follows the cutout to the other side", f"{side} -> {after}")


def leave_and_return(folder, ui, server_log):
    before = server_text(server_log)
    for name, leave, come_back in (("14_home", "input keyevent HOME", OPEN),
                                   ("15_locked", "input keyevent POWER", "input keyevent WAKEUP; wm dismiss-keyguard")):
        shell(leave)
        time.sleep(25)
        shell(come_back)
        time.sleep(12)
        picture(folder, name)
        check(alive() and "GameActivity" in top_activity(), f"the game is back after {name}", top_activity())
        say(str(log_line("status:", 30)))
    after = server_text(server_log)[len(before):]
    check("[part]" not in after, "the server kept the player", after[-300:])
    if menu_open():
        shell("input keyevent BACK")
        check(wait("the pause menu to close", lambda: not menu_open(), 20, 2), "Back closes the pause menu that GTA opened")
        time.sleep(2)
        picture(folder, "15b_back_in_game")
    check(chat(ui, "back again") == "back again", "chat works after coming back")
    wait("the chat line", lambda: "back again" in server_text(server_log), 20)
    check("back again" in server_text(server_log), "still connected after coming back")


def main():
    apk, abi, folder = sys.argv[1], sys.argv[2], pathlib.Path(sys.argv[3])
    options = sys.argv[4:]
    server_log = options[options.index("--server") + 1] if "--server" in options else None
    folder.mkdir(parents=True, exist_ok=True)
    result = adb("install", "-r", "--abi", abi, apk, timeout=600)
    if not check("Success" in result, f"the APK installs as {abi}", result[-300:]):
        return 1
    adb("logcat", "-c")
    subprocess.Popen(["adb", "logcat", "-v", "time"], stdout=SYSTEM_LOG.open("wb"), stderr=subprocess.DEVNULL)
    if "--cutout" in options:
        say("cutout: " + shell("cmd overlay enable-exclusive --category com.android.internal.display.cutout.emulation.tall").strip()
            + shell("dumpsys display | grep -m1 -o 'DisplayCutout{insets=Rect([^)]*)'").strip())
        time.sleep(3)
    data_sizes()
    try:
        page = launcher(folder, options)
        if page:
            if page.js("S.screen") == "sDl":
                if "--data" in options:
                    page = page if download(folder, page) else None
                else:
                    time.sleep(6)
                    picture(folder, "02_download")
                    say("download: " + str(page.js("$('dlStat').textContent")))
                    shell("svc wifi disable; svc data disable")  # muat turun berhenti di sini: hosting bukan untuk ujian launcher
                    wait("the download to stop", lambda: page.js("S.dlActive===false"), 60)
                    say("download when it was cut: " + str(page.js("$('dlStat').textContent+' | '+$('isTxt').textContent")))
                    page.js("S.dlActive=false;goMain()")  # skrin utama tanpa menunggu 2 GB
        if page:
            if "--only-cef" in options:
                adb("reverse", "tcp:8080", "tcp:8080")  # halaman ujian: server.sh
            if "--only-voice" in options or "--only-cef" in options:
                type_name(folder, page)
                shell("input keyevent BACK")
                time.sleep(2)
            else:
                launcher_screens(folder, page)
                voice_tab(folder, page, allow="--data" not in options)
            if "--data" in options:
                play(folder, page, options, server_log)
        check("MALAYCITY" in shell("content query --uri content://com.eeykal46.malaycity.files/root"), "the data folder shows in the Files app")
    finally:
        report()
    say(f"{len(failed)} checks failed" + (": " + "; ".join(failed) if failed else ""))
    return 1 if failed else 0


def report():
    """Log app + Android selepas ujian: cukup untuk faham kenapa sesuatu gagal tanpa ulang."""
    for name in ("log.txt", "log_previous.txt", "log_previous_2.txt", "log_previous_3.txt", "crash.txt"):
        lines = log_text(name).splitlines()
        if not lines or "No such file" in lines[0]:
            continue
        shown, seen = [], 0
        for line in lines:
            seen += "] status: " in line
            if ("] status: " in line and seen % 6 != 1) or "download: " in line and "mc-progress" in line or "file read DATA\\MAPS" in line:
                continue
            shown.append(line[:420])
        print(f"---- {name}: {len(lines)} lines", flush=True)
        if len(shown) >= 700:  # tengah yang panjang: yang berkaitan dengan UI, menu dan prestasi sahaja
            middle = [l for l in shown[380:-320] if re.search(r"mcui|GTA (menu|picture)|status:|chat sent|dialog|screen|audio|keyboard|background|foreground|FAIL|error", l)]
            shown = shown[:380] + ["..."] + middle[:400] + ["..."] + shown[-320:]
        print("\n".join(shown), flush=True)
    logcat = SYSTEM_LOG.read_text(errors="replace").splitlines() if SYSTEM_LOG.exists() else []
    wanted = re.compile(r"AndroidRuntime\(|FATAL|F/libc|F/DEBUG|ActivityTaskManager.*malaycity|ActivityManager.*malaycity|linker|SDL|berberis|ndk_translation", re.I)
    lines = [l for l in logcat if (wanted.search(l) and not re.search(r" [DI]/AndroidRuntime\(", l)) or re.search(r"ANR in|not responding|timed out", l)]
    print(f"---- logcat: {len(lines)} of {len(logcat)} lines", flush=True)
    print("\n".join(l[:300] for l in lines[-200:]), flush=True)
    if "device" not in adb("get-state"):
        emulator = pathlib.Path("emulator.log")
        text = emulator.read_text(errors="replace").splitlines() if emulator.exists() else []
        print("---- the emulator is gone, emulator.log:\n" + "\n".join(l[:200] for l in text if "androidboot" not in l)[-6000:], flush=True)
        kernel = subprocess.run("sudo dmesg | tail -25; free -m; pgrep -fa qemu-system | cut -c1-200", shell=True, capture_output=True, text=True).stdout
        print("---- kernel:\n" + kernel, flush=True)


if __name__ == "__main__":
    sys.exit(main())
