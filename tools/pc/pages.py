"""Python 3, tools/pc/pages.py: halaman CEF (fasa C1 + C2) dalam game penuh di Windows, dipanggil oleh tools/pc/drive.py --parts cef (CI: pc_screens.yml).

Server open.mp dengan plugin sebenar (--plugin: artifact MALAYCITY_server_plugin), gamemode server/test/cef_test.pwn, halaman server/web dari port
sendiri, malaycity.exe dengan tetikus dan papan kekunci sebenar. Tempat butang = piksel halaman dengan fon Windows (gambar 91_second_page), sama di
setiap saiz tetingkap kerana panelnya melekat di kiri atas. d = tools/pc/drive.py.
"""
import functools
import http.server
import json
import pathlib
import re
import shutil
import threading
import time

PLACES = {"values": (60, 100), "text": (80, 176), "second": (60, 253), "tone": (180, 253), "hide": (250, 253), "show": (320, 253),
          "walk": (60, 329), "missing": (60, 405), "nowhere": (60, 481), "more": (60, 558)}
# cef_test_more.html dimainkan dengan papan kekunci sahaja: TAB ikut susunan ni
MORE = ["radar", "interface", "health", "money", "weapon", "crosshair", "stats", "keys", "tone", "volume", "text", "paste", "list", "alert", "confirm", "prompt",
        "microphone", "tools", "end"]
GREEN = (62, 230, 168)  # output.good


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *_):
        pass


def server_folder(d):
    folder, plugin = pathlib.Path(d.option("--server")).resolve() / "Server", pathlib.Path(d.option("--plugin")).resolve()
    shutil.copy(plugin / "components/malaycity.dll", folder / "components")
    shutil.copy(plugin / "test/cef_test.amx", folder / "gamemodes")
    site = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=str(plugin / "web")))
    threading.Thread(target=site.serve_forever, daemon=True).start()
    (folder / "scriptfiles").mkdir(exist_ok=True)
    (folder / "scriptfiles/cef_site.txt").write_text(f"http://127.0.0.1:{site.server_port}/")
    c = json.loads((folder / "config.json").read_text(encoding="utf-8"))
    old = json.dumps(c, indent=4)
    c["pawn"]["main_scripts"] = ["cef_test 1"]
    (folder / "config.json").write_text(json.dumps(c, indent=4), encoding="utf-8")
    return folder, lambda: (folder / "config.json").write_text(old, encoding="utf-8")


def green(image, top, bottom):
    """Baris jawapan halaman hijau = betul."""
    part = image.crop((20, top, 440, bottom)) if image else None
    return part is not None and sum(all(abs(a - b) < 40 for a, b in zip(p, GREEN)) for p in part.getdata()) > 25


def run(d, data):
    d.big_screen()
    folder, put_back = server_folder(d)
    server = d.Server(folder)
    if not d.check(server.says("Legacy Network started", 40), "the open.mp server starts", server.log()[-800:]):
        return put_back()
    d.check("[malaycity] cef: on" in server.log(), "with the plugin malaycity", server.log()[-800:])
    game = d.Game("--server", "127.0.0.1:7777", "--window", "1280x720", "--name", "Pc_Test", data=data)
    try:
        play(d, game, server)
    finally:
        game.stop()
        game.report("server pages")
        print("======== server")
        print("\n".join(server.log().splitlines()[-200:]), flush=True)
        server.process.kill()
        put_back()


def play(d, game, server):
    def press(name):
        game.click_at(*PLACES[name])

    def hears(text, seconds=8, after=0):
        return server.says("[test] " + text, seconds, after)

    joined = game.line(r"network: .* -> connected", 420)
    if not d.check(joined and "connected" in joined, "joins an open.mp server", str(joined)):
        return
    if not d.check(hears("OnCefBrowserCreated 0 1 200", 90), "the page of the server opens", server.log()[-600:]):
        game.picture("90_page_missing")
        return
    time.sleep(6)
    game.focus()
    game.picture("90_page", 900)
    d.check(hears("OnCefInitialize 0 1, has 1", 1), "the script knows that he has the app")

    press("values")
    d.check(hears("do 0 values"), "a click on a button reaches the script")
    d.check(d.wait(lambda: green(game.grab(), 126, 150), 6), "text, numbers and decimals come back to the page")
    press("text")
    time.sleep(0.5)
    d.typing("Two Words")  # T membuka chat dalam game: di sini huruf biasa
    d.press("enter")
    d.check(hears("type 0 Two Words"), "typing in the page", server.log()[-300:])
    press("second")
    d.check(hears("OnCefBrowserCreated 0 2 200", 20), "a second page")
    press("tone")
    time.sleep(1.5)
    game.picture("91_second_page", 900)
    press("hide")
    time.sleep(1)
    press("show")
    press("missing")
    d.check(hears("OnCefBrowserCreated 0 3 404", 20), "404")
    press("nowhere")
    d.check(hears("OnCefBrowserCreated 0 4 0", 30), "a server that is not there")
    time.sleep(1)
    image = game.picture("92_answers", 900)
    d.check(green(image, 431, 455) and green(image, 507, 532), "and the page shows both")

    # enam saat tanpa fokus: SPAWN, kemudian W
    at = len(server.log())
    press("walk")
    time.sleep(0.6)
    game.click(.5, .9447)
    d.check(hears("spawned 0", 20, at), "without the focus the mouse reaches SPAWN", server.log()[at:][-300:])
    time.sleep(12)
    game.focus()
    still = game.place()
    d.hold(["w"], 3)
    time.sleep(6)
    d.check(game.place() == still, "the page has the keys again: W does not walk", f"{still} {game.place()}")
    with_page = game.fps(11)
    press("walk")
    time.sleep(0.5)
    d.hold(["w"], 4)
    time.sleep(7)
    now = game.place()
    far = sum((a - b) ** 2 for a, b in zip(now, still)) ** .5 if now and still else 0
    d.check(far > 2, "in the six seconds W walks", f"{still} {now}")
    game.picture("93_in_the_world", 900)

    at = len(game.log())
    d.press("f8")
    d.check(game.line(r"F8: .* saved", 10, at), "F8 saves a picture while the page has the keys")
    d.key("lalt", True)
    d.press("enter", 0.05)
    d.key("lalt", False)
    time.sleep(6)
    image = game.picture("94_whole_screen", 900)
    d.say(f"whole screen: {image.size if image else None}")
    at = len(server.log())
    press("values")
    d.check(hears("do 0 values", 8, at), "after ALT+ENTER the buttons are where they are drawn")
    d.key("lalt", True)
    d.press("enter", 0.05)
    d.key("lalt", False)
    time.sleep(5)

    begun = len(game.log())
    press("more")
    more_tests(d, game, server)
    at = len(server.log())
    time.sleep(2)
    d.press("t")
    time.sleep(0.8)
    d.typing("hello after the page")
    d.press("enter")
    d.check(server.says("hello after the page", 8, at), "the chat works again", server.log()[at:][-300:])
    time.sleep(1)
    d.press("esc")
    d.check(game.line("menu open", 10, begun), "and ESC opens the pause menu")
    time.sleep(3)
    game.picture("95_pause_menu", 900)
    d.press("esc")
    time.sleep(3)
    without = game.fps(11)
    d.check(with_page > without * 0.7, f"a page does not slow the game down ({with_page:.0f} FPS, {without:.0f} with the second page only)")
    game.picture("96_second_page_only", 900)
    d.say("pages in the log: " + " | ".join(re.findall(r"\] (?:\[SAMP\] )?(cef: .*)", game.log()))[:3000])
    game.close("with a page")


def changed(before, after):
    """Purata beza dua gambar, 0 - 255."""
    if not before or not after:
        return 0
    a, b = (i.convert("L").resize((160, 90)).tobytes() for i in (before, after))
    return sum(abs(x - y) for x, y in zip(a, b)) / len(a)


def more_tests(d, game, server):
    """C2: bahagian HUD GTA, nombor pemain, kekunci, senarai, kotak Edge, papan klip. Halamannya menulis setiap jawapan ke log server."""
    here = -1

    def go(name):
        nonlocal here
        steps, here = MORE.index(name) - here, MORE.index(name)
        for _ in range(abs(steps)):
            if steps < 0:
                d.key("lshift", True)
            d.press("tab", 0.05)
            if steps < 0:
                d.key("lshift", False)

    def press(name):
        go(name)
        d.press("space")

    def note(text, seconds=8):
        return server.says("[test] do 0 note " + text, seconds, at)

    def view(name):
        """Panel ujian lutsinar 2.5 saat selepas bahagian HUD ditekan: (kiri dengan radar, kanan atas dengan nombor)."""
        time.sleep(1.2)
        image = game.picture(name, 900)
        time.sleep(2)
        box = lambda left, top, right, bottom: image.crop([int(v * k) for v, k in zip((left, top, right, bottom), image.size * 2)]) if image else None
        return box(0, 0, .3, 1), box(.7, 0, 1, .36)

    at = len(server.log())
    if not d.check(server.says("[test] OnCefBrowserCreated 0 6 200", 20), "the second test page opens", server.log()[-400:]):
        return
    d.check(note("kept Opened 1 time") or note("kept Opened 2 time", 1), "cookie and localStorage agree", server.log()[at:][-300:])
    press("stats")
    d.check(note("stats-out health 100 / 100, armour"), "the numbers of the player", server.log()[at:][-300:])
    press("crosshair")
    full = view("97_hud")
    press("crosshair")
    time.sleep(3)
    press("interface")
    without = view("97b_no_numbers")
    press("interface")
    time.sleep(3)
    press("radar")
    no_radar = view("97c_no_radar")
    press("radar")
    again = view("97d_hud_back")
    radar, numbers = [[round(changed(full[i], v[i]), 1) for v in (without, no_radar, again)] for i in (0, 1)]
    d.say(f"radar changed {radar}, numbers changed {numbers} (without numbers, without radar, all back)")
    d.check(numbers[0] > numbers[1] + 1 and numbers[0] > numbers[2] + 1, "the numbers of GTA go and come back", str(numbers))
    d.check(radar[1] > radar[0] + 1 and radar[1] > radar[2] + 1, "the radar goes and comes back", str(radar))

    at = len(server.log())
    press("keys")
    time.sleep(1)
    still = game.place()
    d.press("y")
    d.hold(["s"], 3)  # ke belakang: di depannya ada pagar (run 53304743208)
    d.check(note("keys-out y  s"), "the page hears the keys while the game has the controls", server.log()[at:][-300:])
    time.sleep(8)
    now = game.place()
    far = sum((a - b) ** 2 for a, b in zip(now, still)) ** .5 if now and still else 0
    d.check(far > 1.5, "and the same S walks", f"{still} {now}")

    go("text")
    for letter in "ac":
        d.key("lctrl", True)
        d.press(letter, 0.05)
        d.key("lctrl", False)
    press("paste")
    d.check(note("text-out Pasted"), "a page reads the clipboard after a press", server.log()[at:][-300:])
    go("list")
    d.press("down")
    d.check(note("list-out You chose Sultan"), "the list", server.log()[at:][-300:])
    for name, keys, wanted in (("alert", ["enter"], "OK"), ("confirm", ["esc"], "You pressed Cancel"), ("prompt", ["a", "l", "i", "enter"], "Hello ali")):
        at = len(server.log())
        press(name)
        time.sleep(1.5)
        game.picture("98_" + name, 700)
        for k in keys:
            d.press(k) if k in d.KEYS else d.typing(k)
        d.check(note("asked " + wanted), f"{name}: {wanted}", server.log()[at:][-300:])
        time.sleep(0.5)
    d.check("menu open" not in game.log()[-3000:], "ESC in a box of the page is not for the game")
    at = len(server.log())
    press("microphone")
    d.check(note("microphone-out Waiting for your answer"), "the page asks for the microphone")
    time.sleep(4)
    d.say("microphone: " + " | ".join(re.findall(r"note microphone-out (.*)", server.log()[at:])))  # mesin GitHub tiada mikrofon
    press("end")
    d.check(server.says("[test] do 0 destroy 6", 8, at), "the page closes itself", server.log()[at:][-300:])
