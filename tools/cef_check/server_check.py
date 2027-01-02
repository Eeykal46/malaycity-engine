#!/usr/bin/env python3
"""Python 3 + Playwright, tools/cef_check/server_check.py, Linux (CI: cef.yml): CEF dari hujung ke hujung, tanpa game.

    python3 tools/cef_check/server_check.py <folder server open.mp> <folder samp-cef>

skrip PAWN <-> open.mp + plugin malaycity.so <-> sambungan SA-MP <-> teras app (build/cef_test) <-> cef.js dalam Chromium sebenar. Yang dipalsukan
hanya lapisan WebView platform (pipe_web.cpp): program ni memainkan peranannya.
  server/test/cef_test.pwn      setiap fungsi C1, dipandu oleh halaman ujiannya sendiri
  examples/pwd-prompt asal      .amx yang dikompil dengan cef.inc asal, halaman asal, tanpa diubah
"""
import functools
import http.server
import json
import os
import pathlib
import queue
import re
import signal
import subprocess
import sys
import threading
import time

from playwright.sync_api import Error as PageError, sync_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
SERVER, ORIGINAL = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
CEF = (REPO / "source/malaycity/cef/page/cef.js").read_text()
failed = 0


def check(good, what, seen=""):
    global failed
    failed += not good
    print(("PASS " if good else "FAIL ") + what + ("" if good or seen == "" else f": {seen}"), flush=True)
    return good


class Files(http.server.SimpleHTTPRequestHandler):
    """server/web, dan contoh asal di alamat yang skripnya tulis (http://localhost:5000/cef2.html)."""

    def translate_path(self, path):
        name = path.split("?")[0].lstrip("/")
        return str(ORIGINAL / "examples/pwd-prompt/index.html" if name == "cef2.html" else REPO / "server/web" / name)

    def log_message(self, *_):
        pass


class Lines:
    """Keluaran satu program, baris demi baris."""

    def __init__(self, name, command, **more):
        self.name, self.lines, self.fresh = name, [], queue.Queue()
        self.process = subprocess.Popen(command, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, **more)
        threading.Thread(target=self.read, daemon=True).start()

    def read(self):
        for raw in self.process.stdout:
            line = raw.decode("cp1252", "replace").rstrip()
            self.lines.append(line)
            self.fresh.put(line)

    def say(self, text):
        self.process.stdin.write((text + "\n").encode())
        self.process.stdin.flush()

    def has(self, part, after=0):
        return any(part in line for line in self.lines[after:])

    def end(self):
        self.process.send_signal(signal.SIGTERM)
        try:
            self.process.wait(10)
        except subprocess.TimeoutExpired:
            self.process.kill()


class Player:
    """Client SA-MP kita, dan Chromium sebagai WebView-nya."""

    def __init__(self, browser, name, seconds=240, options=("bot_spawn",)):
        self.browser, self.pages, self.shown, self.focused, self.opened = browser, {}, {}, 0, []
        self.client = Lines(name, [str(REPO / "build/cef_test"), "127.0.0.1", "7777", name, str(seconds), *options], cwd=REPO)

    # ---- platform: pipe_web.cpp
    def obey(self, line):
        command, number, value, text = (line.split(" ") + [""])[1:5]
        number, value, text = int(number), int(value), bytes.fromhex(text).decode()
        if command == "open":
            context = self.browser.new_context(viewport={"width": 1280, "height": 720})
            page = context.new_page()
            page.expose_function("appSaid", functools.partial(self.said, number))
            page.add_init_script("if (window === window.top) window.mcWeb = {said: t => window.appSaid(t)}")
            page.add_init_script(CEF)
            page.route("https://unpkg.com/**", lambda route: route.abort())
            self.pages[number], self.shown[number] = page, False
            self.opened.append(number)
            self.go(number, text)
        elif command == "load":
            self.go(number, text)
        elif command == "close":
            self.pages.pop(number).context.close()
            self.shown.pop(number)
        elif command == "show":
            self.shown[number] = bool(value)
        elif command == "focus":
            self.focused = number if value else 0 if self.focused == number else self.focused
        elif command == "script":
            try:
                self.pages[number].evaluate("text => { window.eval(text) }", text)
            except PageError as e:
                print(f"     a script did not reach page {number}: {str(e).splitlines()[0]}", flush=True)

    def said(self, number, text):
        self.client.say(f"said {number} {text.encode().hex()}")

    def go(self, number, address):
        try:
            answer = self.pages[number].goto(address, wait_until="load", timeout=5000)
            status = answer.status if answer else 200
        except PageError:
            status = 0
        self.client.say(f"loaded {number} {status}")

    # ---- ujian
    def turn(self, seconds=0.0):
        end = time.time() + seconds
        while True:
            try:
                line = self.client.fresh.get_nowait()
            except queue.Empty:
                line = None
            if line is not None:
                if line.startswith("WEB "):
                    self.obey(line)
                continue
            for page in list(self.pages.values())[:1]:
                page.wait_for_timeout(5)  # cef.emit halaman dihantar di sini
            if not self.pages:
                time.sleep(0.005)
            if time.time() >= end:
                return

    def wait(self, what, seconds=12):
        end = time.time() + seconds
        while time.time() < end:
            self.turn()
            found = what()
            if found:
                return found
        return what()

    def page(self, which=-1):
        return self.pages.get(self.opened[which]) if self.opened else None

    def text(self, page, where):
        try:
            return page.text_content(where, timeout=2000) if page and not page.is_closed() else ""
        except PageError:
            return ""  # sedang bertukar alamat

    def end(self):
        self.client.end()
        for page in self.pages.values():
            page.context.close()


def start_server(script):
    config = SERVER / "config.json"
    c = json.loads(config.read_text()) if config.exists() else {}
    c.setdefault("pawn", {}).update({"main_scripts": [script + " 1"], "side_scripts": []})
    c.setdefault("rcon", {}).update({"password": "cef12345", "enable": False})
    c["announce"] = False
    config.write_text(json.dumps(c, indent=4))
    server = Lines("server", ["./omp-server"], cwd=SERVER)
    end = time.time() + 30
    while time.time() < end and not server.has("Legacy Network started"):
        time.sleep(0.1)
    return server


def own_script(browser):
    print("---- server/test/cef_test.pwn", flush=True)
    server = start_server("cef_test")
    check(server.has("[malaycity] cef: on"), "the plugin is loaded and CEF is on")
    p = Player(browser, "Test_Cef")
    wait, has = p.wait, server.has
    check(wait(lambda: has("[test] OnCefInitialize 0 1, has 1"), 30), "the app answers the plugin, OnCefInitialize 1")
    check(has("player 0 has the MALAYCITY app: PC, build 1, protocol 1"), "the server knows the platform and the build")
    check(wait(lambda: has("[test] OnCefBrowserCreated 0 1 200")), "OnCefBrowserCreated 200")
    menu = p.page()
    if not check(menu, "the page is open"):
        return finish(server, p)
    check(p.shown[p.opened[0]] and p.focused == p.opened[0], "it is shown and has the controls")
    check(wait(lambda: p.text(menu, "#opened") == "This page: HTTP 200"), "an event of the script is in the page", p.text(menu, "#opened"))
    menu.click("#values")
    check(wait(lambda: p.text(menu, "#values-out").startswith("PASS")), "text, numbers and decimals with their types, letters of the code page", p.text(menu, "#values-out"))
    for words in ("hello world", "Caf\u00e9 \u20ac5", "  two  spaces  ", '"quotes" \\ and <b>'):
        menu.fill("#text", words)
        menu.click("#send")
        check(wait(lambda: f'"{words}", {len(words)} letters' in p.text(menu, "#text-out")), f"typed: {words}", p.text(menu, "#text-out"))
    check(not has("the first callback of an event is still called"), "one callback for each event, the last one")

    menu.click("#second")
    check(wait(lambda: has("[test] OnCefBrowserCreated 0 2 200")), "a second page")
    second = p.page()
    check(wait(lambda: p.text(menu, "#second-out") == "Second page: HTTP 200"), "every page gets the event", p.text(menu, "#second-out"))
    check(p.focused == p.opened[0] and p.shown[p.opened[1]], "the first page keeps the controls, the second is shown")
    menu.click("#tone")
    check(wait(lambda: p.text(second, "#tone") == "tone"), "an event reaches the page that has no controls")
    menu.click("#hide")
    check(wait(lambda: not p.shown[p.opened[1]]), "hide")
    clock = second.inner_text("#clock")
    p.turn(1)
    check(second.inner_text("#clock") != clock, "a hidden page keeps running")
    menu.click("#show")
    check(wait(lambda: p.shown[p.opened[1]]), "show")
    menu.click("#close")
    check(wait(lambda: p.opened[1] not in p.pages), "close")

    menu.click("#missing")
    check(wait(lambda: p.text(menu, "#missing-out") == "PASS: HTTP 404"), "a page that does not exist: 404", p.text(menu, "#missing-out"))
    menu.click("#nowhere")
    check(wait(lambda: p.text(menu, "#nowhere-out") == "PASS: status 0"), "a server that does not exist: 0", p.text(menu, "#nowhere-out"))

    say = lambda *what: menu.evaluate("w => cef.emit('do', ...w)", [str(w) for w in what])
    menu.evaluate("window.nones = 0; cef.on('none', (...a) => { nones += a.length === 0 })")
    say("none")
    check(wait(lambda: menu.evaluate("nones") == 1), "an event without values")
    say("broken")
    check(wait(lambda: has("[test] broken 0")) and has("every value needs CEFSTR, CEFINT or CEFFLOAT"), "a value without its type is refused, with a line in the log")
    say("nobody")
    check(wait(lambda: has("[test] nobody 0 1")), "a player who is not there: nothing happens")

    opened = len(p.opened)
    say("create", 5, 0, 1, "cef_test_second.html")
    check(wait(lambda: len(p.opened) > opened and has("OnCefBrowserCreated 0 5 200")) and p.focused == p.opened[0], "a second page that wants the controls waits for its turn")
    menu.evaluate("cef.set_focus(false)")
    check(wait(lambda: p.focused == p.opened[-1]), "and has them when the first one gives them back")
    say("focus", 1, 1)
    say("destroy", 5)
    check(wait(lambda: p.focused == p.opened[0]), "closed: the controls go back to the first")
    menu.evaluate("cef.hide(true)")
    check(wait(lambda: p.focused == 0 and not p.shown[p.opened[0]]), "a hidden page does not hold the player")
    menu.evaluate("cef.hide(false)")
    check(wait(lambda: p.focused == p.opened[0]), "shown again")
    began = time.time()
    menu.click("#walk")
    check(wait(lambda: p.focused == 0), "the controls go to the game")
    check(wait(lambda: p.focused == p.opened[0]) and time.time() - began > 5, "cef_focus_browser from a timer")

    at = len(server.lines)
    old = p.opened[0]
    say("create", 1, 0, 1, "cef_test.html?again")
    check(wait(lambda: has("OnCefBrowserCreated 0 1 200", at)) and old not in p.pages and len(p.pages) == 3, "the same number again replaces the page", list(p.pages))
    menu = p.page()
    say = lambda *what: menu.evaluate("w => cef.emit('do', ...w)", [str(w) for w in what])
    at = len(server.lines)
    say("load", 1, "cef_test_second.html")
    check(wait(lambda: has("OnCefBrowserCreated 0 1 200", at)) and menu.url.endswith("second.html"), "cef_load_url", menu.url)
    at = len(server.lines)
    say("load", 1, "cef_test.html")
    check(wait(lambda: has("OnCefBrowserCreated 0 1 200", at)), "and back")

    print("---- gmx", flush=True)
    at = len(server.lines)
    server.say("gmx")
    check(wait(lambda: not p.pages, 15), "the gamemode starts again: every page is closed")
    check(wait(lambda: has("[test] OnCefInitialize 0 1", at), 40), "and the app is asked again")
    check(wait(lambda: has("OnCefBrowserCreated 0 1 200", at)) and p.text(p.page(), "#opened") != "", "the page is back")
    menu = p.page()
    menu.click("#values")
    check(wait(lambda: p.text(menu, "#values-out").startswith("PASS")), "and works")

    print("---- flood", flush=True)
    menu.evaluate("for (let i = 0; i < 3000; i++) cef.emit('do', 'none')")
    check(wait(lambda: has("CEF messages in one second"), 20), "a page that floods the server is cut")
    p.turn(2)
    menu.click("#values")
    check(wait(lambda: p.text(menu, "#values-out").startswith("PASS")), "and the player goes on afterwards")
    check(p.client.process.poll() is None and server.process.poll() is None, "server and client are still running")
    finish(server, p)


def plain_client():
    """Client SA-MP tanpa source/malaycity: macam SA-MP PC asal. Ia tak menjawab, dan tak rosak."""
    print("---- a client without the systems", flush=True)
    server = start_server("cef_test")
    client = Lines("Test_Plain", [str(REPO / "build/samp_test"), "127.0.0.1", "7777", "Test_Plain", "25", "bot_spawn", "connected"], cwd=REPO)
    end = time.time() + 24
    while time.time() < end and not server.has("[test] OnCefInitialize 0 0, has 0"):
        time.sleep(0.1)
    check(server.has("[test] OnCefInitialize 0 0, has 0"), "no answer for 5 seconds: OnCefInitialize 0")
    client.process.wait(40)
    check(client.process.returncode == 0, "and it plays on", client.lines[-3:])
    show(client)
    show(server)
    server.end()


def original_example(browser):
    """examples/pwd-prompt asal, dikompil dengan cef.inc asal: pemain yang betul kata laluannya masuk, yang menutup tetingkap dikick."""
    print("---- the original example, unchanged", flush=True)
    server = start_server("pwd_prompt")
    p = Player(browser, "Test_Pwd", 60)
    check(p.wait(lambda: p.page() and p.text(p.page(), "#res") == "None", 30), "the original page is open")
    page = p.page()
    page.fill("#pwd", "wrong")
    page.click("#try-btn")
    check(p.wait(lambda: p.text(page, "#res") not in ("None", "")) and page.is_enabled("#try-btn"), "a wrong password is refused by the script", p.text(page, "#res"))
    page.fill("#pwd", "mycoolpwd")
    page.click("#try-btn")
    check(p.wait(lambda: p.text(page, "#res") == "OK"), "the right one is accepted", p.text(page, "#res"))
    check(p.wait(lambda: p.focused == 0, 8), "and the page gives the controls back")
    page.evaluate("document.querySelector('#window').style.display = ''")
    page.click("[aria-label=Close]")
    check(p.wait(lambda: not p.pages, 15), "closing it: the script kicks the player, the page goes with him")
    finish(server, p)


def show(program):
    print(f"::group::{program.name}")
    for line in program.lines:
        print(re.sub(r"( [0-9a-f]{400})[0-9a-f]+$", r"\1...", line))
    print("::endgroup::", flush=True)


def finish(server, player):
    player.end()
    server.end()
    show(server)
    show(player.client)


def main():
    for port in (8080, 5000):
        threading.Thread(target=http.server.ThreadingHTTPServer(("127.0.0.1", port), Files).serve_forever, daemon=True).start()
    with sync_playwright() as chromium:
        browser = chromium.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"])
        own_script(browser)
        original_example(browser)
        browser.close()
    plain_client()
    print(f"{failed} checks failed", flush=True)
    os._exit(failed != 0)


if __name__ == "__main__":
    main()
