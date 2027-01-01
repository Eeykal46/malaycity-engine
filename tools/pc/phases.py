#!/usr/bin/env python3
"""Python 3 (pustaka standard), tools/pc/phases.py: ujian SA-MP S3 sampai S20 dalam malaycity.exe yang sebenar, dengan papan kekunci dan tetikus.

Skrip PAWN yang sama dengan telefon (/s3 ... /s20, source/samp/test/mc_test.pwn) dan semakan yang sama dengan client ujian tanpa gambar
(tools/net_test/phase/<fasa>.client, .server, .walker). Yang berbeza di PC ditulis dalam jadual PC di bawah: semakan yang hanya bermakna untuk game
palsu ditinggalkan, dan setiap langkah yang menyuruh pemain berbuat sesuatu dibuat dengan kekunci dan tetikus sebenar. Pemain kedua, MC_Walker,
ialah samp_bot.exe (tools/pc/samp_bot): protokol SA-MP sebenar tanpa gambar, jadi apa yang ia laporkan = apa yang pemain lain nampak pada kita.

Dijalankan oleh tools/pc/drive.py --parts phases. Sendiri:
    python3 -I tools/pc/phases.py check <folder kerja phase_test.sh> <fasa ...>    penilai ni lawan keputusan bot dan check_server_log.sh
    python3 -I tools/pc/phases.py list [fasa ...]                                  apa yang disemak di PC
"""
import math
import pathlib
import re
import sys
import time

REPO = pathlib.Path(__file__).resolve().parents[2]
FOLDER = REPO / "tools/net_test/phase"
ORDER = ("s3 s4 s5 s5b s5c s6 s6b s6c s7 s7b s8 s8b s8c s8d s8e s9a s9b s9c s9d s9e s9f s9g s9h s9i s9j s9k s9l s10 s11a s11b s11c s11d "
         "s12a s12b s12c s12d s12e s12f s13 s14 s15 s16 s17 s18 s19 s20").split()
PLAYER, OTHER, PORT = "Test_D", "MC_Walker", "7777"
# game palsu, halaman yang bot tangkap, butang skrin telefon, kerja bot sendiri: tiada dalam log malaycity.exe
FAKE = ("FAKE", "UI ", "BOT ", "LABEL ", "key panel: ", "QUIT", '"t":"')


# ---- semakan (makna yang sama dengan check() dalam tools/net_test/samp_test.cpp dan check_server_log.sh)

def has(line, text):
    return all(part in line for part in text.split("|"))


def number(value):
    n, _, rest = value.partition(":")
    return int(n), rest


def holds(check, lines, folder):
    """Satu semakan client pada baris log; folder = data/ (sa-mp.cfg, chatlog.txt ...)."""
    kind, _, value = check.partition(":")
    if kind == "connected":
        return any("-> connected" in l for l in lines)
    if kind == "fake":
        return any("FAKE " + value in l for l in lines)
    if kind == "log":
        return any(value in l for l in lines)
    if kind == "line":
        return any(has(l, value) for l in lines)
    if kind == "none":
        return not any(has(l, value) for l in lines)
    if kind == "count":
        n, text = number(value)
        return sum(text in l for l in lines) >= n
    if kind == "exact":
        n, text = number(value)
        return sum(has(l, text) for l in lines) == n
    if kind == "burst":
        n, text = number(value)
        times = [float(m[1]) for l in lines if text in l for m in [re.match(r"\[\s*([\d.]+)", l)] if m]
        return len(times) == n and times[-1] - times[0] <= 0.1
    if kind == "order":
        a, _, b = value.partition("|")
        first = [next((i for i, l in enumerate(lines) if t in l), None) for t in (a, b)]
        return None not in first and first[0] < first[1]
    if kind == "between":
        at, found = 0, []
        for part in value.split("|")[:1]:
            at = next((i for i, l in enumerate(lines) if part in l), None)
        for part in value.split("|")[1:]:
            found.append(at is not None and next((i for i in range(at, len(lines)) if part in lines[i]), None))
        return None not in found and False not in found and found[0] < found[1]
    if kind in ("file", "cfgfile", "chatlog"):
        name, text = value.split(":", 1) if kind == "file" else ("sa-mp.cfg" if kind == "cfgfile" else "chatlog.txt", value)
        try:
            data = (folder / "SAMP" / name).read_bytes().decode("cp1252", "replace")
        except OSError:
            return False
        found = data.splitlines()
        return text in found if kind == "cfgfile" else any(has(l, text) for l in found)
    raise ValueError(f"unknown check: {check}")


def pattern(basic):
    """Corak grep asas (check_server_log.sh) jadi corak Python."""
    out, i, inside = "", 0, False
    while i < len(basic):
        c = basic[i]
        if inside:
            out += c
            inside = c != "]" or basic[i - 1] == "["
        elif c == "\\" and i + 1 < len(basic):
            i += 1
            out += basic[i] if basic[i] in "(){}|+?" else "\\" + basic[i]
        elif c in "(){}|+?":
            out += "\\" + c
        else:
            out += c
            inside = c == "["
        i += 1
    return re.compile(out)


def server_holds(count, basic, lines):
    p = pattern(basic)
    n = sum(p.search(l) is not None for l in lines)
    return n >= int(count[:-1]) if count.endswith("+") else n == int(count)


def rows(file):
    return [l for l in file.read_text(encoding="utf-8").splitlines() if l and l[0] not in "#%"] if file.exists() else []


class Pc:
    """Perbezaan satu fasa dalam game sebenar. drop: semakan yang mengandungi teks ni ditinggalkan; swap: teks -> teks PC; more: tambahan. Sama untuk
    server dan walker. setup(p): sebelum /sN. play: {langkah: [(saat selepas baris langkah, kerja)]}. after(p): selepas "done"."""

    def __init__(self, drop=(), swap=None, more=(), server_drop=(), server_swap=None, server_more=(), walker_drop=(), walker_swap=None, setup=None, play=None,
                 after=None, late=(), limit=0):
        self.drop, self.swap, self.more = drop, swap or {}, more
        self.server_drop, self.server_swap, self.server_more = server_drop, server_swap or {}, server_more
        self.walker_drop, self.walker_swap = walker_drop, walker_swap or {}
        self.setup, self.play, self.after, self.late, self.limit = setup, play or {}, after, late, limit


def change(texts, drop, swap):
    out = []
    for t in texts:
        if any(d in t for d in drop):
            continue
        for old, new in swap.items():
            if old in t:
                t = new
                break
        if t not in out:
            out.append(t)
    return out


class Plan:
    def __init__(self, name):
        self.name, self.pc = name, PC.get(name, Pc())
        client = rows(FOLDER / f"{name}.client")
        self.typed = [l.split(":", 1)[1].replace("_", " ") for l in client if re.match(r"(say|cmd):", l)]
        self.config = [l[4:] for l in client if l.startswith("cfg:")]
        wanted = [l for l in client if not re.match(r"(on|say|cmd|wait|cfg|mic|micask):", l)]
        self.late = [l for l in wanted if any(t in l for t in self.pc.late)]
        self.client = change([l for l in wanted if not any(f in l for f in FAKE) and not l.startswith("fake:") and l not in self.late], self.pc.drop, self.pc.swap)
        self.client += self.pc.more
        server = change(rows(FOLDER / f"{name}.server"), self.pc.server_drop, self.pc.server_swap) + list(self.pc.server_more)
        self.server = [l.split(" ", 1) for l in server]
        self.walker = change(rows(FOLDER / f"{name}.walker"), self.pc.walker_drop, self.pc.walker_swap)
        waits = re.findall(r"^%wait (\d+)$", (FOLDER / f"{name}.client").read_text(encoding="utf-8"), re.M)
        self.seconds = self.pc.limit or int(waits[0]) + 30 if waits else 90
        self.tag = "TEST " + re.sub("radio$", "", name).upper()
        self.done = {"s17radio": "radio test done", "s19radio": "https radio test done"}.get(name, "done")


# ---- pemain

def unit(v):
    n = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / n for c in v)


def cross(a, b):
    return a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]


class Eye:
    """Kamera yang server nampak (paket 203). Paksi dunia GTA: x timur, y utara, z atas; sudut dalam radian."""

    def __init__(self, line, aspect):
        n = [float(v) for v in re.findall(r"-?\d+\.?\d*(?:e-?\d+)?", line)]
        self.at, self.front, self.mode, self.player, self.actor = tuple(n[0:3]), unit(n[3:6]), int(n[6]), int(n[7]), int(n[8])
        self.aspect = aspect

    def ray(self):
        """Arah peluru: titik (0.53, 0.40) skrin 4:3 (CCamera::Find3rdPersonCamTargetVector, FOV 70 masa membidik)."""
        t = math.tan(math.radians(35))
        right = unit(cross(self.front, (0, 0, 1)))
        up = cross(right, self.front)
        a, b = (0.53 - 0.5) * 2 * t, (0.5 - 0.4) * 2 * t / self.aspect
        return unit(tuple(f + a * r + b * u for f, r, u in zip(self.front, right, up)))

    def error(self, target, crosshair):
        """(kanan, bawah) yang kamera perlu berpusing supaya garisan tu melalui target."""
        now, want = self.ray() if crosshair else self.front, unit(tuple(t - a for t, a in zip(target, self.at)))
        turn = math.remainder(math.atan2(now[1], now[0]) - math.atan2(want[1], want[0]), 2 * math.pi)
        return turn, math.asin(now[2]) - math.asin(want[2])

    def spot(self, target, width, height):
        """Tempat satu titik dunia dalam gambar (piksel), None = di belakang kamera. CDraw::SetFOV membuka sudut untuk skrin lebar."""
        right = unit(cross(self.front, (0, 0, 1)))
        up = cross(right, self.front)
        d = tuple(t - a for t, a in zip(target, self.at))
        x, y, z = (sum(p * q for p, q in zip(d, axis)) for axis in (right, up, self.front))
        if z < 0.1:
            return None
        half = math.tan(math.radians(70 + (self.aspect - 4 / 3) * 24.75) / 2)
        return width * (0.5 + x / z / half / 2), height * (0.5 - y / z / half * self.aspect / 2)


class Player:
    """Tangan pemain di atas malaycity.exe. d = tools/pc/drive.py (kekunci, tetikus, gambar). ears = Ears, None = game tanpa bunyi."""

    AIM = 0.0025 * 2.5 * 70 / 80  # radian setiap unit tetikus, membidik dan berjalan kaki (source/controls/pc_camera.cpp)

    def __init__(self, d, game, server, walker, ears=None):
        self.d, self.game, self.server, self.walker, self.ears, self.base = d, game, server, walker, ears, (0.0, 0.0, 0.0)
        self.loud = {}

    # kekunci
    def press(self, name, seconds=0.12):
        self.d.press(name, seconds)

    def hold(self, names, seconds):
        self.d.hold(names, seconds)

    def down(self, name):
        self.d.key(name, True)

    def up(self, name):
        self.d.key(name, False)

    def say(self, text):
        """T, taip, ENTER: chat atau arahan."""
        self.d.press("t")
        time.sleep(0.25)
        self.d.typing(text)
        time.sleep(0.1)
        self.d.press("enter")

    # server
    def order(self, words, answer, name=PLAYER):
        return self.server.order(words, answer, 6, name)

    def where(self, name=PLAYER):
        return self.server.where(name)

    def go(self, x, y, z, angle, name=PLAYER):
        self.order(f"go {x:.2f} {y:.2f} {z:.2f} {angle:.0f}", "] " + name + " moved", name)

    def eye(self):
        at = len(self.server.log())
        if not self.order("eye", f"] {PLAYER} eye "):
            return None
        a = self.game.area() or (0, 0, 16, 9)
        found = re.search(rf"\] {PLAYER} eye (.*)", self.server.log()[at:])
        return Eye(found[1], (a[2] - a[0]) / (a[3] - a[1])) if found else None

    # tetikus
    def turn(self, right, below, rate=None):
        rate = rate or self.AIM
        self.d.look(right / rate, below / rate, 8)

    def look_at(self, target, crosshair=False, tries=6, rate=None, good=None):
        """Pusing kamera sampai target di tengah gambar (atau di bawah penyasar). good(eye) = sudah cukup."""
        eye = None
        for attempt in range(tries):
            time.sleep(0.25)
            eye = self.eye()
            if not eye:
                continue
            point = target() if callable(target) else target
            right, below = eye.error(point, crosshair)
            # di tepi badannya server sudah mengenalnya, tetapi peluru yang tersasar sedikit melepasinya: dekat ke tengah dahulu
            if good and good(eye) and (attempt > 3 or max(abs(right), abs(below)) < 0.015):
                return eye
            if abs(right) < 0.006 and abs(below) < 0.006:
                break
            self.turn(right, below, rate)
        return eye

    def chest(self, name):
        w = self.where(name)
        return (w["x"], w["y"], w["z"] + 0.25) if w else (0.0, 0.0, 0.0)

    def aim(self, target, wanted=None):
        """Butang kanan ditahan, penyasar pada target. wanted = ("player" atau "actor", id): server mesti kata sasarannya dia."""
        self.down("mouse right")
        time.sleep(0.7)
        good = (lambda e: getattr(e, wanted[0]) == wanted[1]) if wanted else None
        eye = self.look_at(target, True, 7, good=good)
        if good and not (eye and good(eye)):
            eye = self.eye()
        if good:
            self.d.check(bool(eye and good(eye)), f"{self.tag}: the server sees who is under the crosshair", str(eye and (eye.mode, eye.player, eye.actor)))
        return eye

    def lower(self):
        self.up("mouse right")

    def shoot(self, times=1, seconds=0.12, pause=0.5):
        for _ in range(times):
            self.press("mouse left", seconds)
            time.sleep(pause)

    def size(self):
        a = self.game.area()
        return a[2] - a[0], a[3] - a[1]

    def textdraw(self, x, y):
        """Tempat TextDraw (640 x 448) dalam piksel tetingkap."""
        w, h = self.size()
        return x * w / 640, y * h / 448

    def click_textdraw(self, x, y):
        self.game.click_at(*self.textdraw(x, y))

    def drag(self, a, b, steps=8):
        """Tekan di a, bawa ke b, lepas."""
        self.game.point(*a)
        self.d.mouse_button(2)
        time.sleep(0.15)
        for i in range(1, steps + 1):
            self.game.point(a[0] + (b[0] - a[0]) * i / steps, a[1] + (b[1] - a[1]) * i / steps, 0.04)
        self.d.mouse_button(4)
        time.sleep(0.2)

    def saw(self, text, seconds, after=0):
        return self.game.line(text, seconds, after)

    def mark(self):
        return len(self.game.log())


# ---- kerja setiap fasa

def other_stands(p):
    """Pemain kedua berhenti berjalan dalam bulatan: ia berdiri tepat di tempat server letak."""
    p.walker.do("walk:0")
    time.sleep(0.3)


def other_walks(p):
    p.walker.do("walk:1")


def near_spawn(p):
    """Dari jauh (landasan) balik ke jalan Grove: kebanyakan fasa bermula di situ, dan petanya mesti dimuat dahulu."""
    w = p.where()
    if w and math.dist((w["x"], w["y"]), (2495.0, -1687.0)) > 300:
        at_spawn(p)


def empty_hands(p):
    """Pemain kedua tanpa senjata: dalam fasa seterusnya ia menumbuk."""
    p.order("gun 0", "empty hands", OTHER)


def watch_other(p):
    """Pemain kedua berdiri diam, kita 6 m di selatannya memandang dia."""
    other_stands(p)
    w = p.where(OTHER)
    if w:
        p.go(w["x"], w["y"] - 6, w["z"], 0)
    time.sleep(1.5)


def open_field(p):
    """Landasan Verdant Meadows, muka ke utara: rata, tiada apa di antara kamera dan benda yang fasa tu cipta di depan kita. Pemain kedua di belakang."""
    far = abs(p.where().get("y", 0) - 2496) > 40
    p.go(390.0, 2486.0, 16.6, 0, OTHER)
    p.go(380.0, 2496.0, 16.6, 0)
    time.sleep(6 if far else 1.5)


def at_spawn(p):
    """Tempat spawn mc_test (SPAWN_X, SPAWN_Y): S17 - S19 mencipta bendanya di situ, bukan di tempat pemain berdiri."""
    p.go(2505.0, -1690.0, 13.5, 0, OTHER)
    p.go(2495.0, -1687.0, 13.5, 0)
    time.sleep(6)


def s5c_first(p):
    p.aim(p.chest(OTHER), ("player", p.other_id()))
    p.turn(0.35, -0.2)  # jangan bunuh dia: tiga tembakan ke udara di sebelahnya
    p.shoot(3)


def s7_crash(p):
    """Pandu sampai ada yang rosak: lurus, kemudian belok ke rumah."""
    at = p.mark()
    p.down("w")
    for key in ("", "a", "", "d", "a"):
        if key:
            p.down(key)
        hit = p.saw("damage changed", 1.4, at)
        if key:
            p.up(key)
        if hit:
            break
    p.up("w")


def s8_shop(p):
    """Bengkel mod GTA dengan papan kekunci macam GTA SA PC: anak panah, SPACE = pilih / cuba / beli, F = kembali / keluar."""
    at = p.mark()
    if not p.saw("enters ", 25, at):
        return
    time.sleep(4)
    p.game.picture("p7_s8_shop")
    p.press("down")
    time.sleep(1)
    p.press("up")
    time.sleep(1)
    p.press("space")  # jenis pertama
    time.sleep(2)
    p.game.picture("p7_s8_shop_list")
    p.press("space")  # barang pertama: dicuba pada kereta
    time.sleep(2)
    p.game.picture("p7_s8_shop_try")
    p.press("space")  # dibeli
    time.sleep(2.5)
    p.game.picture("p7_s8_shop_bought")
    for _ in range(6):
        if p.saw("leaves the mod shop", 3, at):
            break
        p.press("f")


def s8_taken_out(p):
    """Server mengeluarkan kita dari kereta di dalam bengkel: dulu skrin hitam tanpa kawalan sampai mati. Transfender menolak lowrider dan kereta
    lumba jalanan (Savanna, Sultan), jadi Premier. Kali kedua: bengkel mesti bermula dari langkah pertamanya semula."""
    for turn, tries in (("first", ("space",)), ("again", ("space", "space"))):
        p.go(1042.0, -1019.9, 32.0, 0)
        time.sleep(8)
        at = p.mark()
        p.order("here 426", "is here")
        if not p.d.check(bool(p.saw("enters Transfender", 25, at)), f"S8: our own car opens the Transfender ({turn})"):
            return
        time.sleep(4)
        for name in tries:
            p.press(name)
            time.sleep(1.5)
        p.game.picture(f"p7_s8_transfender_{turn}")
        p.go(2495.0, -1687.0, 13.5, 0)
        p.d.check(bool(p.saw("the shop is closed", 6, at)), f"S8: the server takes us out of the mod shop, and the shop ends ({turn})")
        time.sleep(6)
        a = p.where()
        p.hold(["w"], 1.5)
        b = p.where()
        p.game.picture(f"p7_s8_taken_out_{turn}")
        moved = math.dist((a["x"], a["y"]), (b["x"], b["y"])) if a and b else 0
        p.d.check(moved > 1, f"S8: outside we can walk again ({turn})", f"{moved:.1f} m")


def s8c_drive(p):
    for keys, seconds in ((["w"], 1.6), (["s"], 0.9), ([], 5), (["w"], 1.2), (["s"], 0.8)):
        p.hold(keys, seconds) if keys else time.sleep(seconds)


def s8e_brake(p):
    """Ditahan terlalu lama = keretapi berundur, dan GTA tak membenarkan keluar selagi ia bergerak (0.5 m/s)."""
    p.down("s")
    end = time.time() + 4
    while time.time() < end and (p.where() or {}).get("speed", 0) > 0.9:
        time.sleep(0.03)
    p.up("s")


def s8e_out(p):
    at, pedal, before = p.mark(), "s", 99.0
    for _ in range(8):
        speed = (p.where() or {}).get("speed", 0)
        if speed > 0.4:  # masih bergolek: ketuk brek; kalau ketukan tadi melajukannya, ia sudah berundur
            if speed > before:
                pedal = "w" if pedal == "s" else "s"
            before = speed
            p.press(pedal, 0.1)
            time.sleep(0.2)
        p.press("f", 0.25)
        if p.saw("exit train", 0.5, at):
            return


def s9a_shot(p):
    """MC_Walker menembak kita sekali: pembunuh dalam OnPlayerDeath ialah dia."""
    p.order("gun 24", "a weapon", OTHER)
    time.sleep(0.5)
    p.walker.do("hit")


def s9b_ready(p):
    p.aim((2504.0, -1682.0, 13.9), ("player", p.other_id()))


def s9b_wall(p):
    p.turn(1.2, 0.5)
    time.sleep(0.2)
    p.shoot()


def s9b_friend(p):
    p.look_at((2504.0, -1682.0, 13.9), True, 5, good=lambda e: e.player == p.other_id())
    p.shoot()
    p.lower()
    p.go(2501.1, -1682.0, 13.6, 90, OTHER)  # sebelah kita, muka ke barat


def s9b_punch(p):
    """Tumbukan yang kena menolak kita ke belakang, jadi dia didekatkan semula dulu, macam pemain yang melangkah."""
    w = p.where()
    if w:
        p.go(w["x"] + 1.0, w["y"], w["z"], 90, OTHER)
        time.sleep(0.4)
    p.walker.do("swing")


def s9d_punch(p):
    p.hold(["w"], 0.2)
    p.shoot(3, 0.1, 0.35)


def s9d_bat(p):
    """Kayu besbol sampai 1 m; skrip meletaknya 1.5 m di depan kita, cukup untuk game palsu sahaja."""
    w = p.where()
    if w:
        p.go(w["x"] + 1.0, w["y"], w["z"], 90, OTHER)


def s9d_driveby(p):
    """Lima meter di kiri kereta yang sebenar: kereta boleh bergerak sedikit selepas dicipta."""
    w = p.where()
    if w:
        a = math.radians(w["angle"])
        p.go(w["x"] - 5.0 * math.cos(a), w["y"] - 5.0 * math.sin(a), w["z"] + 0.4, 0, OTHER)
        time.sleep(0.6)
    p.down("q")
    time.sleep(0.5)
    p.hold(["mouse left"], 2.2)
    p.up("q")


def s9k_wheelie(p):
    p.down("w")
    time.sleep(0.8)
    p.hold(["down"], 2.0)
    p.up("w")
    p.hold(["s"], 0.8)


def s9l_through(p):
    a = p.where()
    p.hold(["w"], 1.6)
    b = p.where()
    if a and b:
        p.d.say(f"walked {math.dist((a['x'], a['y']), (b['x'], b['y'])):.1f} m towards {OTHER}")
        p.moved = math.dist((a["x"], a["y"]), (b["x"], b["y"]))


def s9l_solid(p):
    p.go(2470.0, -1680.0, 13.5, 0)
    time.sleep(1)
    s9l_through(p)
    p.solid = p.moved
    p.go(2470.0, -1680.0, 13.5, 0)


def s9l_ghost(p):
    s9l_through(p)
    p.d.check(p.solid < p.moved - 1.0, f"S9L: he stops us, as a ghost he does not ({p.solid:.1f} m, then {p.moved:.1f} m)")


def page(p):
    """Berapa besar halaman mcui dilukis di tetingkap ni (source/ui/mcui: zoom), 1 = 900 x 760 ke atas."""
    w, h = p.size()
    return max(0.9, min(h / 760, w / 900))


def second_row(p):
    """Baris kedua senarai pemain; pemain sendiri yang pertama (diukur dalam Chrome)."""
    return p.size()[0] / 2, 185 * page(p)


def s10_players(p):
    p.press("tab")
    time.sleep(1.2)
    p.game.picture("p7_s10_players")
    p.game.double_click_at(*second_row(p))
    time.sleep(0.6)
    p.press("tab")


def s10_table(p):
    w, h = p.size()
    p.press("down")
    p.press("enter")


def s11c_slide(p):
    a, b, c = p.textdraw(320, 210), p.textdraw(300, 250), p.textdraw(40, 420)
    p.game.point(*a)
    p.d.mouse_button(2)
    for x, y in (b, c):
        time.sleep(0.6)
        p.game.point(x, y)
    time.sleep(0.4)
    p.d.mouse_button(4)


def pointer_on(p, target, model):
    """Mod pilih objek: penunjuk pada objek. Tempatnya dikira dari kamera, kemudian dicari di sekelilingnya."""
    w, h = p.size()
    eye = p.eye()
    first = eye and eye.spot(target, w, h) or (w * 0.55, h * 0.55)
    for dx, dy in ((0, 0), (0, 20), (0, -20), (20, 0), (-20, 0), (0, 45), (0, -45), (45, 0), (-45, 0), (40, 40), (-40, 40), (40, -40), (-40, -40), (0, 80), (80, 0), (-80, 0)):
        at = p.mark()
        x, y = first[0] + dx, first[1] + dy
        if 5 < x < w - 5 and 5 < y < h - 5:
            p.game.point(x, y)
            time.sleep(0.15)
            if "under the pointer" in p.game.log()[at:]:
                return x, y
    p.d.say(f"no object under the pointer around {first}")
    return None


def s13_pick(offset, model):
    def run(p):
        spot = pointer_on(p, tuple(b + o for b, o in zip(p.base, offset)), model)
        p.d.check(bool(spot), f"S13: model {model} is marked under the pointer")
        if spot:
            p.game.click_at(*spot)
    return run


def handles(p):
    """Tempat pemegang editor dari log (ditulis sekali setiap kali editor dibuka): tengah, X, Y, Z."""
    at = p.game.log().rfind("editor open")
    line = p.saw("object editor: centre", 5, max(0, at))
    return [tuple(float(v) for v in s) for s in re.findall(r"\((-?\d+), (-?\d+)\)", line or "")]


def pull(p, spots, axis, pixels, moves=True):
    """Seret satu pemegang menjauhi tengah. Pulang tempat pemegang selepas tu: bila mengalih, semuanya ikut penunjuk."""
    centre, handle = spots[0], spots[axis]
    way = handle[0] - centre[0], handle[1] - centre[1]
    n = math.hypot(*way) or 1.0
    shift = way[0] / n * pixels, way[1] / n * pixels
    p.drag(handle, (handle[0] + shift[0], handle[1] + shift[1]))
    return [(x + shift[0], y + shift[1]) for x, y in spots] if moves else spots


def bar(p, button, attached=False):
    """Butang bar editor: 60 piksel setiap satu, 46 piksel dari bawah (source/ui/mcui, diukur dalam Chrome)."""
    names = ["cancel", "move", "rotate", "scale", "save"] if attached else ["cancel", "move", "rotate", "save"]
    w, h = p.size()
    p.game.click_at(w / 2 + 60 * page(p) * (names.index(button) - (len(names) - 1) / 2), h - 46 * page(p))
    time.sleep(0.4)


def s13_bin(p):
    spots = handles(p)
    if not p.d.check(len(spots) == 4, "S13: the editor tells where its handles are", str(spots)):
        return p.press("esc")
    spots = pull(p, spots, 1, 70)
    spots = pull(p, spots, 3, 30)
    p.game.picture("p7_s13_move")
    bar(p, "rotate")
    pull(p, spots, 1, 40, False)
    p.game.picture("p7_s13_rotate")
    bar(p, "save")


def s13_wall(p):
    spots = handles(p)
    if len(spots) == 4:
        pull(p, spots, 1, 50)
    bar(p, "cancel")


def s13_helmet(p):
    spots = handles(p)
    bar(p, "scale", True)
    if len(spots) == 4:
        pull(p, spots, 1, 40, False)
    p.game.picture("p7_s13_scale")
    bar(p, "save", True)


def s14_map(p):
    at = p.mark()
    p.press("esc")
    if not p.saw("menu open|GTA menu opened", 12, at):
        return
    time.sleep(1.5)
    p.game.click(0.35, 0.3)
    time.sleep(1.5)
    p.game.point_at(0.6, 0.4)
    p.press("mouse right")
    p.saw("ClickMap: waypoint placed", 6, at)
    p.game.picture("p7_s14_map")
    for _ in range(3):
        if not p.saw("menu closed", 1.5, at):
            p.press("esc")


def s16_target(p):
    x, y, z = p.base
    for target in ((x, y + 4.0, z - 0.4), (x + 0.5, y + 8.0, z + 0.2)):
        p.look_at(target, tries=4)
        time.sleep(0.6)


def s16_keys(p):
    p.hold(["mouse right", "mouse left"], 0.5)
    time.sleep(1.2)
    p.hold(["space"], 0.5)
    time.sleep(0.8)
    p.hold(["lshift"], 0.5)
    time.sleep(0.8)
    p.press("f", 0.3)


def s18_shoot(p):
    """Lelaki tu 2 m ke barat dan 5 m ke utara dari tempat mula."""
    actor = {}

    def seen(e):
        actor["id"] = e.actor
        return e.actor not in (65535, -1)
    x, y, z = p.base
    p.down("mouse right")
    time.sleep(0.7)
    eye = p.look_at((x - 2.0, y + 5.0, z + 0.2), True, 7, good=seen)
    p.d.check(bool(eye and seen(eye)), "S18: the server sees the actor under the crosshair", str(actor))
    p.shoot(3, 0.12, 0.7)
    p.lower()


def s18_menu(p):
    time.sleep(1)
    p.press("down")
    p.press("down")
    p.game.picture("p7_s18_menu")
    p.press("space", 0.2)


def s18_leave(p):
    p.press("down")
    time.sleep(0.5)
    p.game.picture("p7_s18_menu2")
    p.press("f", 0.2)


def s19_shoot(p):
    x, y, z = p.base
    p.down("mouse right")
    time.sleep(0.7)
    for target, text in (((x - 2.0, y + 6.0, z - 0.2), "you hit the crate"), ((x + 2.0, y + 6.0, z + 0.1), "you hit the bin")):
        at = p.mark()
        p.look_at(target, True, 4)
        for right, below in ((0, 0), (0.01, 0.015), (-0.02, 0)):
            p.turn(right, below)
            p.shoot(1, 0.12, 0.35)
            if text in p.game.log()[at:]:
                break
    p.lower()


def typed(*texts):
    def run(p):
        for t in texts:
            p.say(t)
            time.sleep(0.5)
    return run


def s20_f4(p):
    p.say("/f4")
    time.sleep(0.7)
    p.press("f4")


def spawn_again(p):
    """Kelas dipilih semula: SHIFT = SPAWN, macam SA-MP PC."""
    if p.saw("class selection screen opened", 15, p.phase_start):
        time.sleep(2)
        p.game.picture("p7_s20_class")
        p.press("lshift", 0.2)


def key(name, seconds=0.15):
    return lambda p: p.press(name, seconds)


def keys(names, seconds):
    return lambda p: p.hold(names, seconds)


def hears(frequency, text, seconds=5, least=2.0):
    """Nada stream ujian (tools/net_test/radio_server.py) keluar dari kedua-dua pembesar suara."""
    def run(p):
        if p.ears:
            good = p.d.wait(lambda: min(p.ears.tone(frequency)) >= least, seconds, 0.2)
            p.d.check(good, f"{p.tag}: {text}", "%d Hz: left %.2f%%, right %.2f%%" % (frequency, *p.ears.tone(frequency)))
    return run


def silent(p, frequency, text):
    if p.ears:
        p.d.check(max(p.ears.tone(frequency)) < 0.5, f"{p.tag}: {text}", "%d Hz: left %.2f%%, right %.2f%%" % (frequency, *p.ears.tone(frequency)))


def s17_menu(p):
    at = p.mark()
    p.press("esc")
    p.saw("menu open|GTA menu opened", 8, at)
    time.sleep(1.6)
    try:
        silent(p, 440, "no radio inside the GTA menu")
    finally:  # menu yang tertinggal terbuka menahan semua fasa selepas ni
        for _ in range(3):
            if not p.saw("menu closed", 1.5, at):
                p.press("esc")
    hears(440, "the radio again after the menu", 3)(p)


def s17_distance(step):
    def run(p):
        if not p.ears:
            return
        p.loud[step] = max(p.ears.tone(660))
        if step == 14:
            near, far, away = (p.loud.get(n, 0.0) for n in (12, 13, 14))
            p.d.check(near > far * 1.15 and far > 0.5 and away < 0.3, "S17: the song at a place gets softer with the distance, silent 45 m away",
                      f"10 m {near:.2f}%, 20 m {far:.2f}%, 45 m {away:.2f}%")
    return run


ANY = "[0-9.]*"
PC = {
    # wang mula 0 dalam GTA, 500 dalam game palsu
    "s3": Pc(limit=110, server_drop=("test sequence started",), swap={"stats: money 500": "log:stats: money 0"},
             server_swap={"money 500,": r"1+ \[TEST S3\] step 10: your sync: id [0-9]* at .*, money 0,"}),
    "s5": Pc(swap={"GivePlayerMoney 1000: money 500": "log:GivePlayerMoney 1000: money 0 -> 1000", "ResetPlayerMoney: money 1500": "log:ResetPlayerMoney: money 1000 -> 0"},
             server_swap={"server money 1500": r"1+ \[TEST S5\] step 13: .*server money 1000"}),
    # F dekat kereta membawa dia masuk, macam SA-MP PC: fasa ni jauh dari semua kereta
    "s5b": Pc(setup=open_field, play={1: [(1, keys(["space"], 0.6)), (2, keys(["w"], 2))], 3: [(2, key("f"))], 6: [(1.5, keys(["w"], 2))], 7: [(1, key("f"))],
                    8: [(1.5, key("mouse left"))], 11: [(2, key("f"))], 13: [(2, keys(["w"], 1)), (4, key("lshift")), (5, key("mouse left"))],
                    15: [(1, key("lalt"))], 16: [(1, key("y"))]}),
    "s5c": Pc(setup=watch_other, after=other_walks, play={1: [(0.8, s5c_first)], 2: [(0.0, Player.lower), (1.2, keys(["mouse right"], 4))]}),
    # Infernus di (2484, -1669.5) menghadap barat: pintu pemandu di selatan
    "s6": Pc(play={1: [(0.5, lambda p: p.go(2484.0, -1672.3, 13.4, 0)), (2, key("f", 0.25))], 2: [(1, keys(["w"], 3)), (4.2, keys(["s"], 0.6))],
                   10: [(1, key("f", 0.25))]}),
    "s6b": Pc(setup=lambda p: p.go(2500.0, -1684.0, 13.5, 0)),
    "s6c": Pc(drop=("passenger seat button: ",), swap={"passenger seat (button)": "line:passenger seat (G): vehicle 2 (model 560)|3 of 3 seats free: enter task given",
                                                      "passenger seat (G)": "count:2:passenger seat (G): vehicle 2 (model 560)"},
              play={2: [(2, key("g", 0.25))], 4: [(2, key("f", 0.25))]}, after=lambda p: (p.press("g", 0.25), time.sleep(5))),
    "s7": Pc(swap={"vehicle 4 damage changed": "line:vehicle 4 damage changed (panels|RPC 106 sent"},
             server_swap={"OnVehicleDamageStatusUpdate vehicle 4": r"1+ \[TEST S7\] OnVehicleDamageStatusUpdate vehicle 4 by id [0-9]*: panels",
                          "step 12: damage from": r"1+ \[TEST S7\] step 12: damage from the driver (OnVehicleDamageStatusUpdate [1-9]"},
             walker_drop=("panels 00310000",), play={11: [(1.5, s7_crash)]}),
    # penumpang dalam kereta tanpa pemandu: bot menolak keretanya, dalam game sebenar ia diam
    "s7b": Pc(drop=("vehicle 2 seat 1",), server_drop=("seat 1$", "vehicle 2 (model 560) by id", "from the Sultan passenger"),
              server_swap={"step 3: NRG-500 moved": r"1+ \[TEST S7B\] step 3: NRG-500 moved [0-9.]* m on the server, OnUnoccupiedVehicleUpdate [1-9]"},
              walker_drop=("vehicle 2 seat 1", "vehicle_unoccupied_apply id 2"), play={2: [(1.2, keys(["w"], 4))], 6: [(1, keys(["w"], 6)), (7.2, keys(["s"], 1.5))]}),
    "s8": Pc(drop=("component 1010, RPC 96", "component 1009", "paintjob 2, RPC", "colors 3/1, RPC"), more=("line:mod shop event: vehicle|, RPC 96 sent",),
             server_drop=("OnVehicleMod id [0-9]* vehicle", "OnVehiclePaintjob id [0-9]* vehicle", "OnVehicleRespray id [0-9]* vehicle"),
             server_swap={"step 9: mod shop": r"1+ \[TEST S8\] step 9: mod shop enter 1 / exit 1, "},
             server_more=(r"1+ \[TEST S8\] OnVehicleMod id\|\[TEST S8\] OnVehiclePaintjob id\|\[TEST S8\] OnVehicleRespray id",),
             walker_drop=("paintjob 2 set", "colors 3/1"), play={6: [(1, key("h"))], 8: [(0.0, s8_shop)]}, after=s8_taken_out, limit=220),
    "s8c": Pc(play={6: [(2, s8c_drive)]}),
    "s8d": Pc(play={2: [(2, key("h", 0.2))], 3: [(0.5, lambda p: p.turn(0.3, 0.05)), (1.5, keys(["mouse left"], 1.5))], 4: [(1, key("h", 0.2))]}),
    "s8e": Pc(swap={"moving: train speed 0.100 sent": "line:train|moving: train speed|sent in the in-car sync (packet 200)"},
              walker_swap={"in-car sync from Test_D": "line:in-car sync from Test_D (id|: train|moving, train speed",
                           "FAKE remote_train": "line:FAKE remote_train id|train speed"},
              play={2: [(2, keys(["w"], 4.5))], 3: [(0.3, s8e_brake)], 4: [(0.6, s8e_out)]}),
    "s9a": Pc(play={1: [(0.5, s9a_shot)]}, after=empty_hands),
    "s9b": Pc(swap={"GiveDamage to MC_Walker": "line:GiveDamage to MC_Walker (id|weapon 24, body part|(RPC 115 sent)",
                    "TakeDamage from MC_Walker": "line:TakeDamage from MC_Walker (id|weapon 0, body part|(RPC 115 sent)"},
              server_swap={"OnPlayerGiveDamage: Test_D": rf"2+ \[TEST S9B\] OnPlayerGiveDamage: Test_D -> MC_Walker {ANY} weapon 24 body part",
                           "OnPlayerTakeDamage: MC_Walker": rf"2+ \[TEST S9B\] OnPlayerTakeDamage: MC_Walker from Test_D {ANY} weapon 24 body part",
                           "OnPlayerTakeDamage: Test_D": rf"1+ \[TEST S9B\] OnPlayerTakeDamage: Test_D from MC_Walker {ANY} weapon 0 body part"},
              setup=other_stands, after=other_walks,
              play={1: [(0.4, s9b_ready)], 2: [(0.3, Player.shoot)], 3: [(0.2, s9b_wall)], 4: [(0.5, s9b_friend), (3.6, lambda p: p.walker.do("swing"))],
                    5: [(0.5, s9b_punch), (2.2, s9b_punch)]}),
    "s9c": Pc(swap={"weapon font SAMP": "line:kill feed: weapon font|gtaweap3.ttf|sent to mcui", "mcui: weapon font loaded": "line:mcui: weapon font loaded ["}),
    "s9d": Pc(swap={"TakeDamage from MC_Walker": "line:TakeDamage from MC_Walker (id|weapon 5, body part|(RPC 115 sent)",
                    "3.30, weapon 0": "line:GiveDamage to MC_Walker (id|weapon 0, body part|(RPC 115 sent)",
                    "9.90, weapon 28": "line:GiveDamage to MC_Walker (id|weapon 28, body part|(RPC 115 sent)"},
              server_swap={"TakeDamage: Test_D from MC_Walker": rf"1+ \[TEST S9B\] OnPlayerTakeDamage: Test_D from MC_Walker {ANY} weapon 5 body part",
                           "GiveDamage: Test_D -> MC_Walker 3.3": rf"1+ \[TEST S9B\] OnPlayerGiveDamage: Test_D -> MC_Walker {ANY} weapon 0 body part",
                           "TakeDamage: MC_Walker from Test_D 3.3": r"1+ \[TEST S9B\] OnPlayerTakeDamage: MC_Walker from Test_D 3.3 weapon 0 body part 3",
                           "GiveDamage: Test_D -> MC_Walker 9.9": rf"1+ \[TEST S9B\] OnPlayerGiveDamage: Test_D -> MC_Walker {ANY} weapon 28 body part",
                           "TakeDamage: MC_Walker from Test_D 9.9": r"1+ \[TEST S9B\] OnPlayerTakeDamage: MC_Walker from Test_D 9.9 weapon 28 body part 3"},
              setup=other_stands, after=other_walks, play={1: [(0.8, s9d_bat)], 3: [(0.4, s9d_punch)], 5: [(0.2, s9d_driveby)]}),
    "s9e": Pc(swap={"TakeDamage from MC_Walker": "line:TakeDamage from MC_Walker (id|weapon 24, body part|(RPC 115 sent)"},
              server_swap={"TakeDamage: Test_D from MC_Walker": rf"1+ \[TEST S9B\] OnPlayerTakeDamage: Test_D from MC_Walker {ANY} weapon 24 body part"},
              setup=other_stands, after=other_walks),
    "s9f": Pc(setup=other_stands, after=other_walks),
    # Hunter: CTRL senapang, tetikus roket. Hydra: tetikus flare, CTRL peluru berpandu, SPACE mengunci
    "s9g": Pc(play={2: [(1, keys(["lctrl"], 1.5))], 3: [(1, key("mouse left"))], 5: [(1, key("mouse left"))],
                    6: [(0.4, lambda p: (p.down("space"), time.sleep(2.2), p.press("lctrl"), p.up("space")))], 7: [(1, key("lctrl"))]},
              setup=other_stands, after=other_walks),
    "s9h": Pc(walker_swap={"aim camera mode 18, heading 90": "line:FAKE remote_vehicle_turret id|model 432: aim camera mode 18, heading",
                           "cannon shot": "line:FAKE remote_vehicle_turret id|model 432: cannon shot (camera mode 18, heading",
                           "model 407: water on": "line:FAKE remote_vehicle_turret id|model 407: water on",
                           "model 601: water on": "line:FAKE remote_vehicle_turret id|model 601: water on"},
              play={2: [(0.4, lambda p: p.d.look(-(math.pi / 2) / (0.0025 * 2 * 70 / 80), 0, 40))], 3: [(0.4, lambda p: p.d.look((math.pi / 2) / (0.0025 * 2 * 70 / 80), 0, 25))],
                    4: [(1, key("mouse left", 0.2))], 6: [(0.5, keys(["mouse left"], 2))], 8: [(0.5, keys(["lctrl"], 1.2))]}),
    "s9j": Pc(drop=("up / down toggle",), play={6: [(1.5, key("h", 0.3)), (3, keys(["num2"], 1.2))]}),
    "s9k": Pc(swap={"DisableInteriorEnterExits": "line:InitGame DisableInteriorEnterExits:|entry / exit markers disabled"},
              play={2: [(1, s9k_wheelie)], 3: [(1, s9k_wheelie)]}),
    "s9l": Pc(swap={"aiming 1 firing 1": "between:[TEST S9L] step 3|aims weapon 24 and fires|[TEST S9L] step 4"}, setup=other_stands, after=other_walks,
              play={1: [(0.3, s9l_solid)], 2: [(1, s9l_ghost)]}),
    "s10": Pc(drop=("dialog 1007 ignored",), limit=120,
              play={1: [(1.2, key("enter"))], 2: [(1.2, lambda p: (p.d.typing("hello MALAYCITY"), p.press("enter")))], 3: [(1.2, s10_table)],
                    4: [(1.2, lambda p: (p.d.typing("secret12"), p.press("esc")))], 5: [(1.2, s10_table)], 6: [(1.2, s10_table)], 9: [(1, s10_players)]}),
    "s11a": Pc(swap={"time held at 22:30": "line:TogglePlayerClock: off (HUD clock hidden, time held at 22:", "Press (FIRE) to shoot": 'line:GameText: style 3, 2000 ms: "Press MOUSE L to shoot" (cleaned like the old client)'}),
    "s11b": Pc(swap={"Press (FIRE) to fire": 'line:TextDraw set string: player textdraw 0 (id 2048): "Press MOUSE L to fire" (cleaned like the old client)'}),
    "s11c": Pc(drop=("TextDraw tap ignored",), limit=120,
               swap={"touch down at": "line:TextDraw touch down at (|: global textdraw|(hover colour)", "touch moved at": "line:TextDraw touch moved at (|: global textdraw|(hover colour)",
                     "tap at (80": "line:TextDraw tap at (|: no selectable textdraw there, nothing sent",
                     "(640, 337), RPC 83": "count:4:RPC 83 sent (server OnPlayerClickTextDraw)", "(600, 401), RPC": "count:4:RPC 83 sent (server OnPlayerClickTextDraw)",
                     "(1180, 173)": "count:4:RPC 83 sent (server OnPlayerClickTextDraw)", "(460, 482)": "count:4:RPC 83 sent (server OnPlayerClickTextDraw)",
                     "(1040, 514)": "line:TextDraw click: player textdraw 0 (id 2048) tapped at (|RPC 83 sent (server OnPlayerClickPlayerTextDraw)"},
               play={1: [(1.2, lambda p: p.click_textdraw(320, 210))], 2: [(1, lambda p: p.click_textdraw(300, 250))], 3: [(1, lambda p: p.click_textdraw(520, 320))],
                     4: [(1, lambda p: p.click_textdraw(590, 108))], 5: [(1, lambda p: p.click_textdraw(230, 300))], 6: [(0.5, s11c_slide)], 7: [(1, key("esc"))]}),
    "s12a": Pc(setup=open_field),
    "s12b": Pc(setup=open_field),
    "s12c": Pc(setup=open_field),
    "s12d": Pc(setup=open_field, swap={"LiberationSans-Bold.ttf 28.0": "log:material 1: text drawn 256x128, font Windows Arial 28.0 px, 1 line(s), 9 glyph(s), centre middle",
                     "LiberationSans-Bold.ttf 24.0": "log:material 1: text drawn 256x128, font Windows Arial 24.0 px, 1 line(s), 2 glyph(s), centre middle"}),
    "s12e": Pc(setup=open_field, swap={'font "Arial" ->': 'log:material text: font "Arial" -> Windows Arial (installed in Windows)',
                     "LiberationSans-Regular.ttf 28.0": "log:material 0: text drawn 256x128, font Windows Arial 28.0 px, 1 line(s), 12 glyph(s), centre middle",
                     "2 line(s), 14 glyph(s)": "log:material 0: text drawn 256x128, font Windows Arial 24.0 px, 2 line(s), 14 glyph(s), left top",
                     "LiberationMono": "log:material 0: text drawn 512x128, font Windows Courier New 40.0 px, 2 line(s), 9 glyph(s), right top",
                     "LiberationSerif": "log:material 0: text drawn 256x256, font Windows Times New Roman 36.0 px, 2 line(s), 13 glyph(s), centre middle",
                     'font "Webdings" -> nothing': 'log:material text: font "Webdings" -> Windows Webdings (installed in Windows)',
                     "background only": "log:material 0: text drawn 256x128, font Windows Webdings 100.0 px, 1 line(s), 1 glyph(s), centre middle",
                     "LiberationSans-Bold.ttf 30.0": "log:material 0: text drawn 256x128, font Windows Arial 30.0 px, 1 line(s), 6 glyph(s), centre middle",
                     "LiberationSans-Bold.ttf 200.0": "log:material 0: text drawn 512x512, font Windows Arial 200.0 px, 1 line(s), 2 glyph(s), centre middle",
                     "MC Unknown Font": 'line:material text: font "MC Unknown Font" bold -> Windows|(not installed, what Windows uses instead)',
                     "10 glyph(s)": "line:material 0: text drawn 256x128, font Windows|24.0 px, 1 line(s), 10 glyph(s), centre middle"}),
    "s12f": Pc(setup=at_spawn, swap={"model 615 at (0.00, 0.00, 0.00) radius 200000.00, 0": "line:RemoveBuildingForPlayer: model 615 at (0.00, 0.00, 0.00) radius 200000.00,|world entities hidden now (1 removals)",
                     "model 1315 at": "line:RemoveBuildingForPlayer: model 1315 at (|radius 300.00,|world entities hidden now (5 removals)",
                     "model -1 (all": "line:RemoveBuildingForPlayer: model -1 (all models) at (0.00, 0.00, -500.00) radius 5.00,|(6 removals)"},
               late=("disconnected, 6 removals undone",)),
    "s13": Pc(setup=open_field, drop=("left with ESC",), limit=200,
              swap={"rot (0.0, 0.0, 75.0): RPC 117": "line:EditObject: final (save), object|RPC 117 sent",
                    "scale (1.50, 1.00, 1.00)": "line:EditAttachedObject: final (save), slot 0 (model 18645, bone 2)|scale (|RPC 116 sent"},
              server_swap={"SAVED after": r"1 \[TEST S13\] OnPlayerEditObject id [0-9]*: global object [0-9]* SAVED after [1-9][0-9]* updates, moved .*, step 2$",
                           "CANCELLED after": r"1 \[TEST S13\] OnPlayerEditObject id [0-9]*: player object [0-9]* CANCELLED after [0-9]* updates, .*, step 4$",
                           "OnPlayerEditAttachedObject": r"1 \[TEST S13\] OnPlayerEditAttachedObject id [0-9]*: slot 0 SAVED, model 18645, bone 2, .*, step 5$"},
              walker_swap={"scale (1.50, 1.00, 1.00)": "line:SetPlayerAttachedObject: player|slot 0: model 18645 on bone 2 (head|scale ("},
              more=("line:SelectObject: |nothing sent like SA-MP",),
              play={1: [(1.5, s13_pick((1.0, 4.0, -0.3), 1337))], 2: [(1.5, s13_bin)], 3: [(1.5, s13_pick((-3.0, 5.0, 0.75), 19353))], 4: [(1.5, s13_wall)],
                    5: [(1.5, s13_helmet)], 8: [(1, lambda p: p.game.click(0.5, 0.08)), (3, key("esc"))]}),
    "s14": Pc(setup=open_field, swap={"placed at (2400.00": "line:ClickMap: waypoint placed at (|: RPC 119 sent", "placed at (0.00": "line:ClickMap: waypoint placed at (|: RPC 119 sent"},
              server_swap={"OnPlayerClickMap id": r"1+ \[TEST S14\] OnPlayerClickMap id [0-9]*: "}, play={24: [(1.5, s14_map)]}, limit=140),
    # Y dalam teks label = kekunci sebenar di PC. "behind the wall" dilukis satu frame sebelum temboknya dimuat
    "s15": Pc(setup=open_field, drop=('"behind the wall" drawn',), swap={'"Press (YES) here" drawn': 'line:3D text label|"Press Y here" drawn'}, server_swap={"without bounds": r"1 \[TEST S15\] player 1[45]\.[0-9] m east of the start without bounds$"},
              play={12: [(1, keys(["w"], 3))], 15: [(1, keys(["w"], 4))]}),
    # kotak dan Sultan: kamera lalu kedua-duanya, saat server bertanya tak sama setiap kali; apa yang dihantar disemak di client
    "s16": Pc(setup=open_field, more=("line:camera target: object 1, vehicle|RPC 168 sent",),
              server_swap={"behind the Sultan": r"1 \[TEST S16\] behind the Sultan: camera ", "after the glide": r"1 \[TEST S16\] after the glide: camera 2[4-6] m east, 2[4-6] m south of the start$",
                           "camera target: vehicle Sultan": r"1 \[TEST S16\] camera target: vehicle Sultan, object "}, play={5: [(1, s16_target)], 7: [(1.5, s16_keys)], 13: [(3, keys(["w"], 5))]}),
    "s17": Pc(setup=at_spawn, play={11: [(1.5, hears(440, "the internet radio is heard")), (5, s17_menu)], 12: [(3.2, s17_distance(12))], 13: [(2.2, s17_distance(13))], 14: [(1.8, s17_distance(14))],
                    15: [(1, hears(880, "the song behind the playlist is heard", 7))], 17: [(1, hears(440, "the radio is heard")), (9, hears(440, "and again after the connection broke", 2))],
                    18: [(1.5, lambda p: silent(p, 440, "the stream is stopped"))]}, late=("audio stream stopped: disconnected",)),
    "s18": Pc(setup=at_spawn, drop=("row 5 ignored", "row 0 ignored"), limit=150,
              swap={'row 2 "Sultan" picked': 'line:menu|: row 2 "Sultan" picked with the keyboard or gamepad, RPC 132 sent',
                    "25.00, weapon 22": "line:GiveDamage to actor|weapon 22, body part|(RPC 177 sent)", "|health 75.0": "count:2:SetActorHealth: id"},
              server_swap={"health now 75.0": r"3+ \[TEST S18\] OnPlayerGiveDamageActor: target ", "health now 50.0": r"3+ \[TEST S18\] OnPlayerGiveDamageActor: target ",
                           "health now 25.0": r"3+ \[TEST S18\] OnPlayerGiveDamageActor: target ", "has 25.0 health": r"1 \[TEST S18\] the target has [0-9.]* health after the shooting$"},
              play={3: [(0.5, s18_shoot)], 8: [(1, s18_menu)], 9: [(1, s18_leave)]}),
    "s19": Pc(setup=at_spawn, swap={"burst:40": "count:40:chat: [FFFFFF] [TEST S19] line", "https: 1 trusted": "line:https:|trusted root certificates loaded"},
              more=("log:Valid fontsize: -3 to 5", "log:NameTag Player Status: OFF", "log:Audio messages: Off", "log:Memory: 536870912"),
              server_swap={"hit type 3 id": r"1+ \[TEST S9B\] OnPlayerWeaponShot: Test_D weapon 24 hit type 3 id", "hit type 4 id": r"1+ \[TEST S9B\] OnPlayerWeaponShot: Test_D weapon 24 hit type 4 id",
                           "bullet hit the crate": r"1+ \[TEST S19\] bullet hit the crate: type 3, server object$", "bullet hit the bin": r"1+ \[TEST S19\] bullet hit the bin: type 4, player object$"},
              play={1: [(0.6, s19_shoot)], 4: [(0.5, typed("/dl", "/ctd"))], 5: [(0.5, typed("/dl", "/ctd"))],
                    6: [(0.2, hears(440, "the https radio is heard", 8)), (0.3, typed("/timestamp", "/fontsize 3", "/fontsize 9", "/nametagstatus", "/audiomsg", "/mem"))]},
              after=typed("/testdw", "/hudscalefix"), late=("audio stream stopped: disconnected",)),
    "s20": Pc(swap={"Returning to class selection": "order:F4: class selection after the next death|[TEST S20] the class list is open"}, more=("log:pagesize [5-20] (lines)", "log:-> Frame Limiter: 48", "log:-> Frame Limiter: valid amounts are 20-120"), limit=110,
              play={1: [(0.6, typed("/pagesize 15", "/pagesize 50", "/fpslimit 48", "/fpslimit 500", "/headmove"))], 2: [(0.6, s20_f4)], 3: [(1, spawn_again)]}),
}


class Walker:
    """Pemain kedua: samp_bot.exe, diarah lewat stdin. Keputusan semakannya ditulis bila ia keluar."""

    def __init__(self, bot, out, checks):
        import subprocess
        self.out = open(out, "wb")
        self.file = pathlib.Path(out)
        self.process = subprocess.Popen([*bot, "127.0.0.1", PORT, OTHER, "99999", "bot_spawn", "walk", "connected", "stdin", *checks], cwd=REPO, stdin=subprocess.PIPE,
                                        stdout=self.out, stderr=self.out)

    def do(self, action):
        self.process.stdin.write((action + "\n").encode())
        self.process.stdin.flush()

    def size(self):
        return self.file.stat().st_size

    def show(self, name, begin):
        with self.file.open("rb") as f:
            f.seek(begin)
            part = [l for l in f.read().decode("utf-8", "replace").splitlines() if "] UI players" not in l and "] UI cmsg" not in l]
        print(f"-------- {name}, second player")
        print("\n".join("| " + l[:220] for l in part[:160]), flush=True)

    def results(self):
        """[(semakan, lulus)]"""
        try:
            self.do("quit")
            self.process.wait(20)
        except Exception as e:
            print("the second player did not end by itself:", e)
            self.process.kill()
        text = self.file.read_text(encoding="utf-8", errors="replace")
        return [(m[1].rstrip(), m[2] == "PASS") for m in re.finditer(r"^CHECK (.*?) *(PASS|FAIL)\r?$", text, re.M)]


def run(d, game, server, walker, names, sheet=None, ears=None):
    """Taip /<fasa>, buat apa yang setiap langkah suruh, kemudian nilai log client dan server. sheet(nama, [(teks, gambar)]) = lembaran gambar."""
    p = Player(d, game, server, walker, ears)
    p.other_id = lambda: next((int(m[1]) for m in [re.search(rf"walker {OTHER} joined \(id (\d+)", server.log())] if m), 0)
    late = []
    for name in names:
        plan = Plan(name)
        d.say(f"-------- {name}")
        p.tag, p.solid, p.moved = name.upper(), 0.0, 0.0
        p.phase_start = client_from = len(game.log())
        server_from, other_from = len(server.log()), walker.size() if walker else 0
        game.focus()
        p.order("respawn", "every empty vehicle")  # fasa lepas mungkin memandu keretanya: setiap fasa bermula macam server yang baru dibuka
        if plan.pc.setup not in (open_field, at_spawn):
            near_spawn(p)
        if plan.pc.setup:
            plan.pc.setup(p)
        here = p.where()
        if here:
            p.base = here["x"], here["y"], here["z"]
        p.say("/" + name)
        begun = time.time()
        for text in plan.typed:
            p.say(text)
            time.sleep(0.6)
        seen, due, pictures, finished = 0, [], [], None
        while time.time() - begun < plan.seconds:
            new = [int(n) for n in re.findall(rf"\[{plan.tag}\] step (\d+):", server.log()[server_from:])]
            for step in sorted(set(new)):
                if step <= seen:
                    continue
                seen, now = step, time.time()
                due += [(now + delay, step, work) for delay, work in plan.pc.play.get(step, ())]
                due.append((now + (1.6 if step not in plan.pc.play else max(1.2, plan.pc.play[step][0][0] + 0.4)), step, None))
                due.sort(key=lambda t: t[0])
            while due and due[0][0] <= time.time():
                _, step, work = due.pop(0)
                if work:
                    try:
                        work(p)
                    except Exception as e:
                        d.check(False, f"{name}: the work of step {step}", repr(e))
                else:
                    pictures.append((f"{name} {step}", game.grab()))
            if finished is None and re.search(rf"\[{plan.tag}\] .*{plan.done}", server.log()[server_from:]):
                finished = time.time()
            if finished and not due or not game.alive():
                break
            time.sleep(0.05)
        if plan.pc.after and game.alive():
            plan.pc.after(p)
        time.sleep(1.2)
        for held in ("mouse right", "mouse left", "w", "s", "q", "space", "lctrl"):
            p.up(held)
        d.check(finished is not None and game.alive(), f"{name}: the whole test ran", f"last step {seen}, game {'runs' if game.alive() else 'ended'}")
        if sheet:
            sheet(name, [i for i in pictures if i[1] is not None])
        if not judge(d, plan, game.log(), client_from, server.log(), server_from, game.data) and walker:
            walker.show(name, other_from)
        late += [(name, c) for c in plan.late]
        if not game.alive():
            break
    return late


def judge(d, plan, client, client_from, server, server_from, folder):
    """Semakan pada bahagian log fasa ni. Yang keluar sekali sahaja masa masuk server (tetapan, fon) boleh datang dari awal log."""
    lines, whole, passed = client[client_from:].splitlines(), client.splitlines(), 0
    for c in plan.client:
        good = holds(c, lines, folder) or (c.split(":")[0] in ("line", "log", "count") and holds(c, whole, folder))
        passed += good
        if not good:
            word = max(re.split(r"\||:\d+:", c.partition(":")[2]), key=len)[:24]
            near = [l[l.find("] ") + 2:][:200] for l in lines if word[:14] in l][:3]
            d.check(False, f"{plan.name} client: {c}", " / ".join(near) or "no such line")
    lines, whole = server[server_from:].splitlines(), server.splitlines()
    mine = (re.findall(rf"\[TEST S1\] {PLAYER} \(id (\d+)\) joined", server) or ["0"])[-1]
    for count, text in plan.server:
        text = text.replace("for id 0$", f"for id {mine}$")  # fail fasa ditulis untuk server dengan seorang pemain
        good = server_holds(count, text, lines) or (count.endswith("+") and server_holds(count, text, whole))
        passed += good
        if not good:
            word = re.sub(r"[^\w -].*", "", text.split("\\] ", 1)[-1])[:22]
            d.check(False, f"{plan.name} server: {count} {text}", " / ".join(l[l.find("[TEST"):][:200] for l in lines if word and word in l)[:600] or "no such line")
    total = len(plan.client) + len(plan.server)
    d.say(f"{plan.name}: {passed} of {total} checks passed")
    if passed < total:
        for what, part in (("client", [l for l in client[client_from:].splitlines() if "] file read " not in l]), ("server", server[server_from:].splitlines())):
            print(f"-------- {plan.name}, {what} log")
            print("\n".join("| " + l[:260] for l in (part if len(part) <= 260 else part[:200] + ["..."] + part[-60:])), flush=True)
    return passed == total


def walker_checks(names):
    return [c for n in names for c in Plan(n).walker]


# ---- sendiri

def compare(folder, names):
    """Penilai ni lawan bot (C++) dan check_server_log.sh (grep) pada log yang sama."""
    wrong = total = 0
    client = (folder / "client_d.log").read_text(encoding="utf-8", errors="replace").splitlines()
    server = (folder / "server.log").read_text(encoding="cp1252", errors="replace").splitlines()
    told = {m[1].rstrip(): m[2] == "PASS" for m in re.finditer(r"^CHECK (?!server )(.*?) *(PASS|FAIL)$", "\n".join(client), re.M)}
    logged = [l for l in client if not l.startswith("CHECK ")]
    graded = {m[1]: m[2] == "PASS" for m in re.finditer(r'^CHECK server "(.*)" x\d+ .*?(PASS|FAIL)$', (folder / "checks.txt").read_text(encoding="utf-8"), re.M)}
    for name in names:
        for c in rows(FOLDER / f"{name}.client"):
            if re.match(r"(on|say|cmd|wait|cfg|mic|micask):", c):
                continue
            total += 1
            mine = holds(c, logged, pathlib.Path("/tmp/mc_samp_test") / PLAYER)
            if mine != told.get(c):
                wrong += 1
                print(f"DIFFERENT {name}: {c}: here {mine}, the bot {told.get(c)}")
        for line in rows(FOLDER / f"{name}.server"):
            total += 1
            count, text = line.split(" ", 1)
            if server_holds(count, text, server) != graded.get(text):
                wrong += 1
                print(f"DIFFERENT {name} server: {line}: here {server_holds(count, text, server)}, grep {graded.get(text)}")
    print(f"{total} checks compared, {wrong} different")
    return wrong


def main():
    if sys.argv[1:2] == ["check"]:
        return 1 if compare(pathlib.Path(sys.argv[2]), sys.argv[3:]) else 0
    for name in sys.argv[2:] or ORDER:
        plan = Plan(name)
        print(f"== {name}: {len(plan.client)} client, {len(plan.server)} server, {len(plan.walker)} for the second player, at most {plan.seconds} s; steps with work: {sorted(plan.pc.play)}")
        if sys.argv[2:]:
            print("\n".join("   " + c for c in plan.client + [" ".join(s) for s in plan.server] + ["walker " + w for w in plan.walker]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
