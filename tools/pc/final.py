"""Python 3, tools/pc/final.py: ujian akhir PC (fasa P7), dipanggil oleh tools/pc/drive.py --parts phases,connect,two,voice,tour (Windows CI: pc_screens.yml).

Setiap bahagian: server open.mp di mesin yang sama dengan mc_test.pwn (--scripts: mc_test.amx + mc_keys.amx dari tools/test_server/make_zip.sh), dan
malaycity.exe sebenar yang dimainkan dengan kekunci dan tetikus. Bunyinya didengar lewat paip (ears.py): mesin GitHub tiada kad bunyi. d = tools/pc/drive.py.
"""
import array
import ctypes
import json
import math
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time

from PIL import Image

import phases as tests
from ears import Ears

REPO = pathlib.Path(__file__).resolve().parents[2]
MINE = tests.PLAYER


def server_folder(d, scripts):
    """Server zip ujian, tapi dengan tetapan yang sama dengan ujian client tanpa gambar (samp_test.yml): mc_test sahaja, tanpa NPC."""
    folder = d.PICTURES.parent / "phase_server"
    if not folder.exists():
        shutil.copytree(pathlib.Path(d.option("--server")).resolve() / "Server", folder)
        built = pathlib.Path(d.option("--scripts")).resolve()
        shutil.copy(built / "mc_test.amx", folder / "gamemodes" / "mc_test.amx")
        shutil.copy(built / "mc_keys.amx", folder / "filterscripts" / "mc_keys.amx")
    c = json.loads((folder / "config.json").read_text(encoding="utf-8"))
    c.setdefault("pawn", {}).update(main_scripts=["mc_test 1"], side_scripts=[f"filterscripts/{s}" for s in scripts])
    c.setdefault("game", {}).update(lag_compensation_mode=1, use_zone_names=True, vehicle_respawn_time=30000)
    c.setdefault("rcon", {}).update(enable=True, password="mcrcon4")
    (folder / "config.json").write_text(json.dumps(c, indent=4), encoding="utf-8")
    return folder


def start_server(d, player, scripts=("mc_keys",)):
    if d.user32.GetSystemMetrics(0) < 1600:
        d.big_screen()
    server = d.Server(server_folder(d, scripts), player)
    d.check(server.says("Legacy Network started", 40), "the open.mp server starts", server.log()[-800:])
    return server


def ears(d, name, microphone=None):
    """Bunyi satu game. Bukan dalam folder gambar: bunyi GTA tak masuk artifact."""
    return Ears(d.PICTURES.parent / f"sound_{name}.raw", microphone)


def bot(d):
    return [str(pathlib.Path(d.option("--bot")).resolve())]


def join(d, game, server, name, spawn=True):
    """Tunggu pilih kelas; spawn = SHIFT (kelas pertama), macam SA-MP PC."""
    joined = game.line(r"network: .* -> connected", 420)
    if not d.check(bool(joined) and "connected" in joined, f"{name} joins the server", str(joined)):
        return False
    if not d.check(bool(game.line("class selection screen opened", 60)), f"{name}: the class selection opens"):
        return False
    time.sleep(6)
    game.focus()
    if not spawn:
        return True
    at = len(server.log())
    server.order("manual", "waits for its command", name=name)
    for _ in range(3):
        d.press("lshift", 0.2)
        if server.says("] [TEST S2] OnPlayerSpawn id", 8, at):
            break
        game.focus()
    good = d.check("OnPlayerSpawn id" in server.log()[at:], f"{name}: SHIFT spawns")
    server.order("sky 1 12", "another sky", name=name)
    time.sleep(6)
    return good


def tail(server, lines=250):
    print("======== server")
    asked = re.compile(r"\[KEYS\] \S+ (at|eye) ")  # jawapan kepada soalan ujian ni sendiri, beratus-ratus
    print("\n".join([l for l in server.log().splitlines() if not asked.search(l)][-lines:]), flush=True)


# ---- /s3 ... /s20

def helpers(d):
    """Radio dan pintu https ujian (S17, S19); akar sijil pintu tu ditambah pada senarai akar app."""
    work = d.PICTURES.parent / "phase_tls"
    log = open(d.PICTURES / "radio.log", "wb")
    out = [subprocess.Popen([sys.executable, "-I", str(REPO / "tools/net_test/radio_server.py"), "8017"], stdout=log, stderr=log)]
    tls = subprocess.Popen([sys.executable, "-I", str(REPO / "tools/stream_check/tls_server.py"), str(work), "8017", "tls13=8018", "expired=8019"],
                           stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    for line in tls.stdout:
        if line.startswith("ready"):
            break
    else:
        d.check(False, "the https test server starts", "it ended")
        return out
    roots = d.APP / "assets/mcui/ca/cacert.pem"
    kept = roots.with_name("cacert.kept")
    if not kept.exists():
        shutil.copy(roots, kept)
    roots.write_bytes(kept.read_bytes() + b"\n" + (work / "ca.pem").read_bytes())
    return out + [tls]


def phases(d, data):
    names = (d.option("--phases") or " ".join(tests.ORDER)).replace(",", " ").split()
    extra = helpers(d)
    server = start_server(d, MINE)
    walker = tests.Walker(bot(d), d.PICTURES / "walker.log", tests.walker_checks(names))
    d.check(server.says(f"walker {tests.OTHER} joined", 20), "the second player joins")
    config = data / "SAMP" / "sa-mp.cfg"
    late, left, sound = [], list(names), ears(d, "phases")
    for attempt in range(6):
        config.parent.mkdir(exist_ok=True)
        config.write_bytes(b"".join(l.encode("cp1252") + b"\r\n" for l in tests.Plan("s20").config))  # lalai yang /s20 jangka
        game = d.Game("--server", "127.0.0.1:7777", "--window", "960x540", "--name", MINE, data=data, env=sound.env())
        if not join(d, game, server, MINE):
            game.picture("p7_not_joined")
            game.stop()
            game.report(f"phases {attempt + 1}")
            break
        while left and game.alive():
            late += tests.run(d, game, server, walker, [left.pop(0)], d.sheet, sound)
        if game.alive():
            d.say(game.status())
            game.focus()
            d.press("t")
            time.sleep(0.3)
            d.typing("/q")
            d.press("enter")
            game.ended("/q ends the game")
            for name, check in late:
                d.check(tests.holds(check, game.log().splitlines(), data), f"{name} client, after leaving: {check}")
        else:
            d.check(False, "the game ended by itself", f"exit code {game.process.returncode}")
        game.stop()
        d.check("page error" not in game.log(), "no errors in the page", str(re.findall(r".*page error.*", game.log())[:5]))
        game.report(f"phases {attempt + 1}")
        if not left:
            break
    d.check(not left, "every phase was played", " ".join(left))
    results = walker.results()
    bad = [c for c, good in results if not good]
    d.say(f"the second player: {len(results) - len(bad)} of {len(results)} checks passed")
    for c in bad:
        d.check(False, f"second player: {c}")
    print("======== second player")
    print("\n".join(l for l in walker.file.read_text(encoding="utf-8", errors="replace").splitlines() if "Test_D" in l and "sync from" not in l)[-60000:])
    tail(server, 1500)
    server.process.kill()
    for p in extra:
        p.kill()


# ---- masuk, pilih kelas, mula semula, PC tidur

# semakan urutan S1 dan S2 dalam samp_test.yml, sebagai baris log
S1 = ["log:ClientCheck: type", "log:: score 77,", "line:hour 21", "log:ServerJoin: Test_B (id", "log:ServerQuit: Test_B (id",
      "log:armour 0 (server restarting or connection closed)", "count:2:class selection screen opened #", "log:RequestClass class 0: allowed 1, skin 106,"]
S2 = ["log:RequestClass class 0: allowed 1, skin 106,", "log:RequestClass class 1: allowed 1, skin 280,", "log:RequestClass class 2: allowed 1, skin 294,",
      "log:RequestSpawn denied", "count:2:: RPC 53 sent", "log:TogglePlayerControllable 0", "log:TogglePlayerControllable 1",
      "log:interior changed 0 -> 1: RPC 118 sent", "log:interior changed 1 -> 0: RPC 118 sent", "log:SetSpawnInfo: skin 105", "log:SpawnPlayer server",
      "log:respawn: spawn again", "log:ForceClassSelection", "log:respawn: class selection (ForceClassSelection)"]


def frozen(process, seconds):
    """Seluruh proses digantung: macam laptop ditutup dan dibuka semula."""
    nt = ctypes.WinDLL("ntdll")
    handle = ctypes.c_void_p(int(process._handle))
    nt.NtSuspendProcess(handle)
    time.sleep(seconds)
    nt.NtResumeProcess(handle)


def connect(d, data):
    server = start_server(d, "Test_A")
    game = d.Game("--server", "127.0.0.1:7777", "--window", "960x540", "--name", "Test_A", data=data)
    if join(d, game, server, "Test_A", spawn=False):
        other = subprocess.run([*bot(d), "127.0.0.1", "7777", "Test_B", "10", "bot_spawn", "connected", "join:Test_A", "client_check",
                                "log:class selection button ignored: the server has not allowed class 0"], cwd=REPO, capture_output=True, timeout=60)
        d.check(other.returncode == 0, "another player comes, sees us and leaves", other.stdout.decode("utf-8", "replace")[-600:])
        game.focus()
        d.press("tab")  # senarai pemain meminta markah dari server
        time.sleep(1.5)
        d.press("tab")
        server.order("cash 500", "money")  # mula semula server mesti mengosongkannya
        game.line("GivePlayerMoney 500", 5)
        at = len(game.log())
        server.order("restart", "the server restarts")
        d.check(bool(game.line(r"server restarting \(gmx\)", 20, at)), "the server restarts")
        time.sleep(1)
        game.picture("p7_restarting")
        d.check(bool(game.line("-> connected", 60, at)), "and we are back without doing anything")
        d.check(bool(game.line("class selection screen opened", 30, at)), "the class selection opens again")
        time.sleep(4)
        game.picture("p7_back_after_gmx")
        for c in S1:
            d.check(tests.holds(c, game.log().splitlines(), data), f"s1 client: {c}")
        game.close("in the class selection")
    game.stop()
    game.report("connect 1")

    server.player = "Test_C"
    game = d.Game("--server", "127.0.0.1:7777", "--window", "960x540", "--name", "Test_C", data=data)
    if join(d, game, server, "Test_C", spawn=False):
        started, client = len(server.log()), len(game.log())
        for name in ("right", "right"):
            d.press(name, 0.15)
            time.sleep(1.5)
        d.press("lshift", 0.2)
        d.check(bool(game.line("RequestSpawn denied", 10, client)), "a class the server does not allow is refused")
        time.sleep(0.6)
        game.picture("p7_denied")
        d.press("left", 0.15)
        time.sleep(1.5)
        d.press("lshift", 0.2)
        d.check(server.says("OnPlayerSpawn id", 12, started), "the class before it spawns")
        pictures, seen = [], 0
        end = time.time() + 130
        while time.time() < end and "ForceClassSelection" not in game.log()[client:]:
            step = max([0] + [int(n) for n in re.findall(r"\[TEST S2\] step (\d+):", server.log()[started:])])
            if step > seen:
                seen = step
                time.sleep(1.5)
                pictures.append((f"s2 {step}", game.grab()))
            time.sleep(0.2)
        opened = game.line(r"class selection screen opened #2", 40, client)
        d.check(bool(opened), "ForceClassSelection: the class selection opens after the next death")
        time.sleep(3)
        pictures.append(("s2 classes again", game.grab()))
        game.focus()
        d.press("lshift", 0.2)
        d.check(server.says("[TEST S2] done", 25, started), "the whole /s2 list ran")
        d.sheet("s2", [p for p in pictures if p[1]])
        for c in S2:
            d.check(tests.holds(c, game.log().splitlines(), data), f"s2 client: {c}")
        for line in tests.rows(tests.FOLDER / "s2.server"):
            count, text = line.split(" ", 1)
            d.check(tests.server_holds(count, text, server.log().splitlines()), f"s2 server: {count} {text}")

        d.say("-------- a PC that sleeps")
        time.sleep(3)
        at = len(game.log())
        frozen(game.process, 6)
        d.check(bool(game.line("network: still connected after 6", 20, at)), "6 seconds: still on the server", "\n".join(re.findall(r".*network: .*", game.log()[at:])))
        time.sleep(3)
        at, before = len(game.log()), len(server.log())
        frozen(game.process, 25)
        d.check(bool(game.line("-> connected", 60, at)), "25 seconds: joins again by itself", "\n".join(re.findall(r".*network: .*", game.log()[at:])))
        d.check(bool(game.line("class selection screen opened", 30, at)), "the class selection opens")
        time.sleep(4)
        game.focus()
        d.press("lshift", 0.2)
        d.check(server.says("OnPlayerSpawn id", 12, before), "SHIFT: back in the world")
        time.sleep(4)
        game.picture("p7_after_sleep")
        game.close("after sleeping")
    game.stop()
    game.report("connect 2")
    tail(server, 400)
    server.process.kill()


# ---- dua malaycity.exe

def twin(d, data):
    """Folder app kedua untuk pemain kedua: fail besar berkongsi (pautan keras), yang game tulis disalin."""
    app = d.APP.parent / "second"
    if app.exists():
        return app
    for f in d.APP.rglob("*"):
        to = app / f.relative_to(d.APP)
        if f.is_dir():
            to.mkdir(parents=True, exist_ok=True)
        elif f.stat().st_size > 4 << 20:
            to.parent.mkdir(parents=True, exist_ok=True)
            os.link(f, to)
        else:
            to.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(f, to)
    return app


def second_game(d, app, name, env=None):
    """Game kedua: kelas yang sama, folder app sendiri."""
    here = d.APP
    d.APP = app
    try:
        return d.Game("--server", "127.0.0.1:7777", "--window", "800x450", "--name", name, data=app / "data", env=env)
    finally:
        d.APP = here


def side_by_side(d, a, b):
    d.user32.SetWindowPos(a.window, None, 0, 0, 0, 0, 5)
    d.user32.SetWindowPos(b.window, None, 830, 0, 0, 0, 5)


def two(d, data):
    a_name, b_name = "Haikal_A", "Haikal_B"
    app = twin(d, data)
    server = start_server(d, a_name)
    a = d.Game("--server", "127.0.0.1:7777", "--window", "800x450", "--name", a_name, data=data)
    good = join(d, a, server, a_name)
    b = second_game(d, app, b_name)
    if good and join(d, b, server, b_name):
        side_by_side(d, a, b)
        ids = {n: int(m[1]) for n in (a_name, b_name) for m in [re.search(rf"\[TEST S1\] {n} \(id (\d+)\) joined", server.log())] if m}
        d.say(str(ids))
        pa, pb = tests.Player(d, a, server, None), tests.Player(d, b, server, None)
        pa.tag, pb.tag = "A", "B"

        def eye_of(player, name):
            """Player.eye memandang dari pemain yang dipegang."""
            def eye():
                at = len(server.log())
                if not server.order("eye", f"] {name} eye ", 6, name):
                    return None
                found = re.search(rf"\] {name} eye (.*)", server.log()[at:])
                return tests.Eye(found[1], 16 / 9) if found else None
            player.eye = eye
        eye_of(pa, a_name), eye_of(pb, b_name)
        pa.go(2490.0, -1682.0, 13.5, 270, a_name)
        pb.go(2495.0, -1682.0, 13.5, 90, b_name)
        time.sleep(4)
        for game, name in ((a, "p7_two_a_sees_b"), (b, "p7_two_b_sees_a")):
            game.focus()
            time.sleep(1)
            game.picture(name)
        d.check("StreamIn: " + b_name in a.log() and "StreamIn: " + a_name in b.log(), "each one sees the other")

        d.say("-------- chat")
        a.focus()
        pa.say("hello B")
        d.check(bool(b.line(f"chat: {a_name}: hello B", 8)), "the other one reads it")
        b.focus()
        pb.say("hello A")
        d.check(bool(a.line(f"chat: {b_name}: hello A", 8)), "and answers")

        d.say("-------- walking")
        a.focus()
        before, here = b.grab(), server.where(a_name)
        d.hold(["a"], 2)
        time.sleep(0.6)
        after, there = b.picture("p7_two_a_walked"), server.where(a_name)
        walked = math.dist((here["x"], here["y"]), (there["x"], there["y"])) if here and there else 0
        d.check(walked > 2 and d.changed(before, after) > 0.5, "B sees A walk away", f"{walked:.1f} m, picture {d.changed(before, after):.1f}")

        d.say("-------- one car")  # di landasan: di jalan Grove ada kereta lain yang G boleh pilih
        pa.go(380.0, 2502.0, 16.6, 90, a_name)
        pb.go(380.0, 2508.0, 16.6, 180, b_name)
        time.sleep(8)
        server.order("here 560", "is here", name=a_name)
        time.sleep(3)
        w = server.where(a_name)
        pb.go(w["x"], w["y"] + 3.2, w["z"], 180, b_name)
        time.sleep(2)
        b.focus()
        d.press("g", 0.25)
        d.check(d.wait(lambda: server.where(b_name).get("state") == 3, 20), "B gets in with G", str(server.where(b_name)))
        a.focus()
        start = server.where(b_name)
        d.key("w", True)
        time.sleep(4)
        b.picture("p7_two_passenger_view")
        d.key("w", False)
        d.hold(["s"], 1.5)
        end = server.where(b_name)
        moved = ((start["x"] - end["x"]) ** 2 + (start["y"] - end["y"]) ** 2) ** 0.5 if start and end else 0
        d.check(moved > 10, f"A drives and B comes along ({moved:.0f} m)", f"{start} {end}")
        a.picture("p7_two_driver_view")
        for game, name in ((a, a_name), (b, b_name)):  # kereta yang masih bergolek: GTA tak membuka pintunya
            for _ in range(6):
                game.focus()
                d.press("f", 0.25)
                if d.wait(lambda: server.where(name).get("state") == 1, 4):
                    break
            d.check(server.where(name).get("state") == 1, f"{name} gets out with F", str(server.where(name)))

        d.say("-------- hands up beside the car, and somebody who runs into him")
        w = server.where(a_name)
        server.order("action 10", "a special action", name=a_name)
        time.sleep(3)
        d.check(server.where(a_name).get("action") == 10, "the server sees his hands up beside a car", str(server.where(a_name)))
        pb.go(w["x"], w["y"] + 8.0, w["z"], 180, b_name)
        time.sleep(1.5)
        b.focus()
        d.hold(["w", "space"], 1.6)
        b.picture("p7_two_hands_up")
        time.sleep(1)
        d.check(server.where(a_name).get("action") == 10, "and still when B runs into him", str(server.where(a_name)))
        server.order("action 0", "a special action", name=a_name)

        d.say("-------- fists")
        server.order("remove", "", name=a_name)
        pa.go(2490.0, -1682.0, 13.5, 270, a_name)
        pb.go(2491.0, -1682.0, 13.5, 90, b_name)
        time.sleep(8)
        b.focus()
        health = server.where(a_name).get("health")
        for _ in range(4):
            pb.shoot(3, 0.1, 0.35)
            if server.where(a_name).get("health", health) < health:
                break
            d.hold(["w"], 0.15)
        b.picture("p7_two_fists")
        d.check(server.where(a_name).get("health", health) < health, "B's fists hurt A", f"{health} {server.where(a_name)}")

        d.say("-------- shooting")
        pa.go(2490.0, -1682.0, 13.5, 270, a_name)
        pb.go(2495.0, -1682.0, 13.5, 90, b_name)
        server.order("gun 24", "a weapon", name=b_name)
        time.sleep(2)
        b.focus()
        health = server.where(a_name).get("health")
        pb.aim((2490.0, -1682.0, 13.8), ("player", ids.get(a_name)))
        a.picture("p7_two_a_is_aimed_at")
        pb.shoot(1)
        d.check(d.wait(lambda: server.where(a_name).get("health", health) < health, 5), "a hit costs health", f"{health}")
        at = len(server.log())
        for _ in range(4):
            pb.shoot(1)
            if server.says(f"OnPlayerDeath: {a_name}", 1.0, at):
                break
        pb.lower()
        d.check(bool(re.search(rf"OnPlayerDeath: {a_name} killed by {b_name}, reason 24", server.log()[at:])), "A is killed by B with the Desert Eagle",
                "\n".join(re.findall(r".*OnPlayerDeath.*", server.log()[at:])))
        b.picture("p7_two_kill")
        time.sleep(9)
        a.focus()
        a.picture("p7_two_a_again")

        d.say("-------- player list")
        b.focus()
        at = len(server.log())
        d.press("tab")
        time.sleep(1.2)
        b.double_click_at(*tests.second_row(pb))
        d.check(server.says(f"OnPlayerClickPlayer: {b_name}", 6, at), "a double click on the other one", server.log()[at:][-300:])
        d.press("tab")
        d.say(a.status())
        d.say(b.status())
        pb.say("/q")
        b.ended("/q ends one game")
        d.check(bool(a.line(f"ServerQuit: {b_name}", 12)), "the other one sees him leave")
        d.check(a.alive(), "and plays on")
        a.close("the first of two")
    a.stop()
    b.stop()
    a.report("two A")
    b.report("two B")
    tail(server, 300)
    server.process.kill()


# ---- voice chat

STEPS = 12


def voice(d, data):
    """/voicetest dari source/samp/test/mc_voice.pwn, semakan yang sama dengan tools/net_test/voice_test.sh, tapi dua malaycity.exe: A menahan B (langkah 6: Z)
    dengan mikrofon = fail nada 440 Hz, B mendengar."""
    came = d.PICTURES.parent / "voice_microphone.raw"
    second = array.array("h", (round(9000 * math.sin(2 * math.pi * 440 * i / 48000)) for i in range(48000))).tobytes()
    came.write_bytes(second * 600)
    a_name, b_name = "Voice_A", "Voice_B"
    app = twin(d, data)
    server = start_server(d, a_name, ("mc_voice", "mc_keys"))
    d.check(server.says("[VOICE] ready, stream for everyone made", 10), "the SampVoice plugin is loaded", server.log()[-1500:])
    talks, hears = ears(d, "voice_a", came), ears(d, "voice_b")
    a = d.Game("--server", "127.0.0.1:7777", "--window", "800x450", "--name", a_name, data=data, env=talks.env())
    good = join(d, a, server, a_name)
    b = second_game(d, app, b_name, hears.env())
    if good and join(d, b, server, b_name):
        side_by_side(d, a, b)
        d.check(bool(a.line("voice: ready", 20)) and bool(b.line("voice: ready", 20)), "both have voice chat")
        b.focus()
        tests.Player(d, b, server, None).say("/voicetest")
        heard = {}
        for step in range(1, STEPS + 1):
            if not d.check(server.says(f"[VOICE] step {step}: {a_name}: ", 20), f"voice step {step} starts"):
                break
            a.focus()
            button = "z" if step == 6 else "b"
            d.key(button, True)
            time.sleep(1.5)
            start = hears.now()
            time.sleep(1.8)
            middle = hears.now()
            if step == 1:
                b.picture("p7_voice_listener")
                a.picture("p7_voice_talker")
            time.sleep(1.7)
            end = hears.now()
            d.key(button, False)
            heard[step] = hears.tone(440, start=start, end=middle), hears.tone(440, start=middle, end=end)
            d.say(f"voice step {step}: left %.2f%% right %.2f%%, then left %.2f%% right %.2f%%" % (*heard[step][0], *heard[step][1]))
        if len(heard) == STEPS:
            left, right = ({n: (h[0][side] + h[1][side]) / 2 for n, h in heard.items()} for side in (0, 1))
            both = {n: (left[n] + right[n]) / 2 for n in heard}
            text = " ".join(f"{n}: {left[n]:.2f}/{right[n]:.2f}" for n in heard)
            for good, what in (
                    (both[1] > 2 and 0.75 < left[1] / max(right[1], 1e-6) < 1.33, "step 1, 5 m in front: loud, in the middle"),
                    (left[2] > 1.5 * right[2] and both[2] > 0.8, "step 2: from the left"),
                    (right[3] > 1.5 * left[3] and both[3] > 0.8, "step 3: from the right"),
                    (0.05 < both[4] < both[1] * 0.6, "step 4, 30 m away: quiet"),
                    (both[5] < 0.1, "step 5, 100 m away: nothing"),
                    (both[6] > 2 and 0.9 < left[6] / max(right[6], 1e-6) < 1.1, "step 6, Z = everyone: loud, in the middle, from 100 m"),
                    (left[7] > 1.5 * right[7], "step 7: from the car on the left"),
                    (right[8] > 1.5 * left[8], "step 8: from the boombox on the right"),
                    (heard[9][0][0] > heard[9][0][1] and heard[9][1][1] > heard[9][1][0], "step 9: moves from left to right"),
                    (both[10] < 0.1, "step 10, muted by the server: nothing"),
                    (0.05 < both[11] < both[1] * 0.75, "step 11: quieter"),
                    (both[12] < 0.1, "step 12, another virtual world: nothing")):
                d.check(good, "voice " + what, text)
        d.check(server.says("test finished", 20), "the voice test ran to its end")
    a.close("after talking") if a.alive() else d.check(False, "the talking game runs to the end")
    b.close("after listening") if b.alive() else d.check(False, "the listening game runs to the end")
    a.report("voice A")
    b.report("voice B")
    tail(server, 200)
    server.process.kill()


# ---- keliling peta

PLACES = """Grove Street|2495 -1687 13.5 0;Idlewood|1833 -1842 13.6 0;Market|1129 -1489 15.8 0;Santa Maria beach|370 -1900 1 0;Vinewood|1405 -816 47 180
LS airport|1682 -2430 13.6 180;Docks|2720 -2450 13.7 90;Red County|1022 -330 74 90;Mount Chiliad|-2325 -1624 484 0;Angel Pine|-2152 -2460 30.6 0
Doherty|-2027 156 28.8 270;SF downtown|-1985 884 45.2 90;Gant Bridge|-2665 1410 55.8 0;SF airport|-1376 -245 14.2 315;Bayside|-2465 2240 4.8 0
El Quebrados|-1515 2536 55.8 0;The big ear|-311 1535 75.6 0;Area 69|213 1865 13.1 0;Verdant Meadows|400 2500 16.5 90;Sherman Dam|-794 2046 60.4 0
LV Strip|2027 1343 10.8 270;LV airport|1318 1257 10.8 0;Creek|2850 1291 11.4 90;Blueberry|195 -106 1.6 0"""


def tour(d, data):
    """Setiap tempat: model, peta dan tekstur baru. Yang dicari: memori yang naik tanpa henti, gambar beku, kosong atau hitam, crash."""
    rounds = int(d.option("--rounds", "2"))
    server, sound = start_server(d, "Test_T"), ears(d, "tour")
    game = d.Game("--server", "127.0.0.1:7777", "--window", "960x540", "--name", "Test_T", data=data, env=sound.env())
    if join(d, game, server, "Test_T"):
        places = [p.split("|") for p in PLACES.replace("\n", ";").split(";")]
        memory, loud = {}, []
        for number in range(rounds):
            pictures = []
            for name, spot in places:
                if not game.alive():
                    break
                game.focus()
                server.order("go " + spot, "moved")
                time.sleep(7)
                d.look(250, 0)
                image = game.grab()
                pictures.append((name, image))
                if image is not None and d.bright(image) < 6:
                    d.check(False, f"{name}: the picture is not black", f"{d.bright(image):.1f}")
                if number == 0 or name in ("LV Strip", "Doherty", "Market"):
                    server.order("here " + ("411" if number % 2 else "522"), "is here")
                    time.sleep(1.5)
                    d.hold(["w"], 4)
                    loud.append(sound.level())
                    server.order("remove", "")
                rate, used = (re.findall(r"status: ([\d.]+) FPS.*?memory (\d+) MB", game.log()) or [("0", "0")])[-1]
                memory.setdefault(number, []).append(int(used))
                d.say(f"round {number + 1}, {name}: {used} MB, {rate} FPS")
            d.sheet(f"tour_{number + 1}", [p for p in pictures if p[1] is not None], 320, 5)
        if d.check(game.alive(), f"{rounds} rounds of San Andreas"):
            # pusingan pertama mengisi simpanan (had streaming 512 MB); selepas tu tempat yang sama tak boleh menambah apa-apa
            last = memory[rounds - 1]
            part = max(1, len(last) // 4)
            first, end = sum(last[:part]) / part, sum(last[-part:]) / part
            d.check(rounds < 2 or end < first + 60, f"memory does not keep growing ({first:.0f} MB at the start of the last round, {end:.0f} MB at its end, highest {max(max(m) for m in memory.values())} MB)")
            d.check(min(loud) > 0.1, "every engine is heard", " ".join(f"{v:.2f}%" for v in loud))
            game.close("after the tour")
    game.stop()
    game.report("tour")
    server.process.kill()


# ---- kerja CPU sahaja

BUSY = """Grove Street|2495 -1687 13.5 0;Market|1129 -1489 15.8 0;Vinewood|1405 -816 47 180;SF downtown|-1985 884 45.2 90;LV Strip|2027 1343 10.8 270;Mount Chiliad|-2325 -1624 484 0"""


class ThreadEntry(ctypes.Structure):
    _fields_ = [("size", ctypes.c_uint32), ("usage", ctypes.c_uint32), ("id", ctypes.c_uint32), ("owner", ctypes.c_uint32), ("base", ctypes.c_int32),
                ("delta", ctypes.c_int32), ("flags", ctypes.c_uint32)]


def thread_seconds(process):
    """{id: (nama, saat CPU)} untuk setiap thread satu proses."""
    kernel = ctypes.WinDLL("kernel32")
    kernel.CreateToolhelp32Snapshot.restype = kernel.OpenThread.restype = ctypes.c_void_p
    kernel.LocalFree.argtypes = [ctypes.c_void_p]
    all_threads, entry, out = ctypes.c_void_p(kernel.CreateToolhelp32Snapshot(4, 0)), ThreadEntry(size=ctypes.sizeof(ThreadEntry)), {}
    more = kernel.Thread32First(all_threads, ctypes.byref(entry))
    while more:
        handle = ctypes.c_void_p(kernel.OpenThread(0x800, False, entry.id)) if entry.owner == process else None
        if handle:
            times, name = [ctypes.c_uint64() for _ in range(4)], ctypes.c_wchar_p()
            kernel.GetThreadTimes(handle, *map(ctypes.byref, times))
            kernel.GetThreadDescription(handle, ctypes.byref(name))
            out[entry.id] = name.value or "?", (times[2].value + times[3].value) / 1e7
            kernel.CloseHandle(handle)
        more = kernel.Thread32Next(all_threads, ctypes.byref(entry))
    kernel.CloseHandle(all_threads)
    return out


def speed(d, data):
    """Mesin GitHub melukis dengan CPU, jadi FPS di situ tak bermakna. Di sini setiap lukisan dibuang (tools/pc/gpu_check/d3d11.c, MC_TEST_NO_DRAW): apa yang
    tinggal ialah kerja game, GTA dan ANGLE setiap frame. Kalau itu pun lambat, kad grafik sekuat mana tak menolong."""
    test = pathlib.Path(d.option("--gpu", "none"))
    if not d.check(test.is_file(), "the test d3d11.dll is here", str(test)):
        return
    server = start_server(d, "Test_V")
    (data / "SAMP").mkdir(exist_ok=True)
    (data / "SAMP" / "sa-mp.cfg").write_bytes(b"fpslimit=120\r\n")
    shutil.copyfile(test, d.APP / "d3d11.dll")
    try:
        game = d.Game("--server", "127.0.0.1:7777", "--window", "1280x720", "--name", "Test_V", data=data, env={"MC_TEST_NO_DRAW": "1"})
        if join(d, game, server, "Test_V"):
            state = re.compile(r"status: ([\d.]+) FPS, frame (\d+)")
            slowest = 1000.0
            for name, spot in (p.split("|") for p in BUSY.split(";")):
                server.order("go " + spot, "moved")
                time.sleep(8)
                marks = []
                for _ in range(2):  # sebaik satu baris status keluar, supaya frame dan masa CPU diukur pada saat yang sama
                    seen = len(state.findall(game.log()))
                    if not d.wait(lambda: len(state.findall(game.log())) > seen + 1, 20, 0.02):
                        break
                    marks.append((int(state.findall(game.log())[-1][1]), thread_seconds(game.process.pid)))
                if not d.check(len(marks) == 2 and game.alive(), f"{name}: the game runs"):
                    break
                frames, before, after = max(1, marks[1][0] - marks[0][0]), marks[0][1], marks[1][1]
                work = sorted(((after[t][1] - before[t][1]) * 1000 / frames, after[t][0]) for t in after if t in before)[::-1][:4]
                rate = float(state.findall(game.log())[-1][0])
                slowest = min(slowest, rate)
                d.say(f"{name}: {rate:.0f} FPS; CPU for each frame: " + ", ".join(f"{who} {ms:.1f} ms" for ms, who in work))
            d.check(slowest > 50, f"without the work of a graphics card every place reaches the speed of this screen (slowest {slowest:.0f} FPS)")
            game.close("after the speed test")
        game.stop()
        game.report("speed")
    finally:
        server.process.kill()
        time.sleep(1)
        (d.APP / "d3d11.dll").unlink(missing_ok=True)


# ---- skala Windows

def windows_scale(d, steps):
    """Settings > Display > Scale: 0 = yang disyorkan (100% di sini), 1 = 125%, 2 = 150%. Pulang peratusnya sekarang."""
    d.user32.SystemParametersInfoW(0x9F, steps, None, 1)
    time.sleep(4)
    x, y = ctypes.c_uint(), ctypes.c_uint()
    ctypes.WinDLL("shcore").GetDpiForMonitor(ctypes.c_void_p(d.user32.MonitorFromWindow(None, 1)), 0, ctypes.byref(x), ctypes.byref(y))
    return round(x.value / 96 * 100)


def scaled(d, data):
    """Skala 150%, biasa di komputer riba: bahagian "ui" sekali lagi, dari launcher sampai setiap kotak dalam game. Setiap klik mesti kena tempatnya."""
    d.big_screen()
    now = windows_scale(d, 2)
    d.check(now == 150, "Windows shows everything at 150%", f"{now}%")
    try:
        d.ui(data)
    finally:
        d.say(f"Windows scale back to {windows_scale(d, 0)}%")


# ---- bahan objek server

# Tempat di tetingkap 16:9 selepas "go 380 2488 16.6 0" dan "walls" (mc_keys.pwn): pusat x, y (bahagian tetingkap) dan separuh lebar petak
SURFACES = {"wall": (0.026, 0.39, 0.01), "red wall": (0.135, 0.39, 0.03), "white pattern": (0.281, 0.43, 0.05), "pattern": (0.417, 0.43, 0.05),
            "green": (0.594, 0.39, 0.03), "text": (0.719, 0.36, 0.015), "dark wall": (0.865, 0.39, 0.03), "red dark wall": (0.97, 0.39, 0.01),
            "crate": (0.333, 0.585, 0.012), "red crate": (0.433, 0.585, 0.006), "bin": (0.558, 0.56, 0.008), "red bin": (0.667, 0.56, 0.008)}


def surfaces(image):
    """Warna purata setiap dinding, kotak dan tong: {nama: (r, g, b)}."""
    seen = {}
    for name, (x, y, half) in SURFACES.items():
        box = [round(v * image.width) for v in (x - half, 0, x + half)]
        y = round(y * image.height)
        part = image.convert("RGB").crop((box[0], y - max(2, (box[2] - box[0]) // 2), box[2], y + max(2, (box[2] - box[0]) // 2)))
        seen[name] = part.resize((1, 1), Image.BOX).getpixel((0, 0))
    return seen


def materials(d, data):
    """Dinding dan kotak dengan setiap jenis SetObjectMaterial: di skrin mesti ada warna yang server beri, dan kekal begitu."""
    server = start_server(d, "Test_M")
    game = d.Game("--server", "127.0.0.1:7777", "--window", "1280x720", "--name", "Test_M", data=data)
    if join(d, game, server, "Test_M"):
        server.order("go 380 2488 16.6 0", "moved")
        time.sleep(10)
        for number in range(2):  # kali kedua semua objek dibina semula
            server.order("walls", "the walls are here")
            time.sleep(5)
            game.picture(f"p7_materials_{number}", 960)
            shots = []
            for _ in range(20):
                shots.append(surfaces(game.grab()))
                time.sleep(0.7)
            seen = shots[-1]
            d.say(f"{seen}")
            moved = {name: max(abs(a - b) for shot in shots for a, b in zip(shot[name], seen[name])) for name in SURFACES}
            d.check(max(moved.values()) <= 25, "the objects keep their look for 14 seconds", f"{moved}")
            for name in ("wall", "dark wall", "crate", "bin"):
                plain, red = seen[name], seen["red " + name]
                d.check(min(plain) >= 8 and 0.6 * plain[0] <= red[0] <= 1.6 * plain[0] + 8 and max(red[1:]) <= 0.35 * max(plain[1:]) + 6,
                        f"{name}: red is the same surface without green and blue", f"{plain} and {red}")
            d.check(max(abs(a - b) for a, b in zip(seen["white pattern"], seen["pattern"])) <= 20 and max(seen["pattern"]) >= 60,
                    "another texture looks the same with and without the colour white", f"{seen['white pattern']} and {seen['pattern']}")
            d.check(seen["green"][1] >= 60 and seen["green"][0] + seen["green"][2] <= 30, "a white texture coloured green", f"{seen['green']}")
            d.check(seen["text"][2] >= 60 and seen["text"][0] + seen["text"][1] <= 30, "a text on blue", f"{seen['text']}")
        game.close("after the walls")
    game.stop()
    game.report("materials")
    tail(server, 200)
    server.process.kill()


PARTS = {"materials": materials, "speed": speed, "scaled": scaled, "phases": phases, "connect": connect, "two": two, "voice": voice, "tour": tour}
