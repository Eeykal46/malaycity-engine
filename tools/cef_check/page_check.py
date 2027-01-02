#!/usr/bin/env python3
"""Python 3 + Playwright, tools/cef_check/page_check.py: cef.js (source/malaycity/cef/page) dalam Chromium sebenar.

    python3 tools/cef_check/page_check.py [folder samp-cef]

App dipalsukan: window.mcWeb.said (Android), webkit.messageHandlers.mcWeb (iPhone), chrome.webview (PC). Dengan folder samp-cef (clone repo asal),
contoh pwd-prompt asal dijalankan juga, tanpa diubah.
"""
import functools
import http.server
import pathlib
import sys
import threading

from playwright.sync_api import sync_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
SCRIPT = REPO / "source/malaycity/cef/page/cef.js"
BRIDGES = {
    "Android": "window.mcWeb = {said: t => window.appSaid(t)}",
    "iPhone": "window.webkit = {messageHandlers: {mcWeb: {postMessage: t => window.appSaid(t)}}}",
    "PC": "window.chrome = Object.assign(window.chrome || {}, {webview: {postMessage: t => window.appSaid(t)}})",
}
# Nilai sebenar di belakang cef.js, untuk semakan
BEFORE = """(() => {
    const real = {}; for (const name of ['volume', 'muted']) real[name] = Object.getOwnPropertyDescriptor(HTMLMediaElement.prototype, name).get;
    window.real = e => [Math.round(real.volume.call(e) * 1000) / 1000, real.muted.call(e)];
    window.gains = []; const gain = BaseAudioContext.prototype.createGain;
    BaseAudioContext.prototype.createGain = function () { const made = gain.call(this); gains.push(made); return made; };
    window.level = i => Math.round(gains[i].gain.value * 1000) / 1000;
    window.tone = seconds => {  // gelombang segi empat penuh
        const size = 8000 * seconds, b = new DataView(new ArrayBuffer(44 + size)), t = (o, s) => [...s].forEach((c, i) => b.setUint8(o + i, c.charCodeAt(0)));
        t(0, 'RIFF'); b.setUint32(4, 36 + size, true); t(8, 'WAVEfmt '); b.setUint32(16, 16, true); b.setUint16(20, 1, true); b.setUint16(22, 1, true);
        b.setUint32(24, 8000, true); b.setUint32(28, 8000, true); b.setUint16(32, 1, true); b.setUint16(34, 8, true); t(36, 'data'); b.setUint32(40, size, true);
        for (let i = 0; i < size; i++) b.setUint8(44 + i, i & 8 ? 255 : 0);
        return URL.createObjectURL(new Blob([b.buffer], {type: 'audio/wav'}));
    };
    window.rest = ms => new Promise(r => setTimeout(r, ms));
    window.until = async (what, ms) => { const end = performance.now() + ms; while (performance.now() < end && !what()) await rest(5); return what(); };
    window.hear = async (node, ms) => {  // [paling kuat (peratus), jeda senyap paling panjang (ms)] dalam tempoh ms yang akan datang
        const a = node.context.createAnalyser(); a.fftSize = 32768; node.connect(a); await rest(ms);
        const d = new Float32Array(Math.min(a.fftSize, Math.round(node.context.sampleRate * ms / 1000))), all = new Float32Array(a.fftSize);
        a.getFloatTimeDomainData(all); d.set(all.subarray(all.length - d.length)); node.disconnect(a);
        let most = 0, quiet = 0, longest = 0;
        for (const x of d) { most = Math.max(most, Math.abs(x)); quiet = Math.abs(x) < .02 ? quiet + 1 : 0; longest = Math.max(longest, quiet); }
        return [Math.round(most * 100), Math.round(longest / node.context.sampleRate * 1000)];
    };
})()"""
SESSION = """Object.defineProperty(navigator, 'audioSession', {value: {type: 'auto'}}); window.starts = [];
    const start = AudioBufferSourceNode.prototype.start;
    AudioBufferSourceNode.prototype.start = function (when, at) { starts.push([performance.now(), Math.round(at * 100) / 100, this.loop]); return start.apply(this, arguments); }"""  # iOS 16.4+
PAGES = {
    "/plain.html": "<!doctype html><html><head><title>plain</title></head><body><script>window.early = typeof cef</script></body></html>",
    "/phone.html": "<!doctype html><html><head><meta name=viewport content='width=device-width, initial-scale=1'></head><body></body></html>",
    "/bare.html": "<p>no head, no body",
    "/outer.html": "<!doctype html><html><head></head><body><iframe src='{other}/inner.html'></iframe>"
                   "<script>window.heard = []; addEventListener('message', e => heard.push(e.data))</script></body></html>",
    "/inner.html": "<!doctype html><html><head></head><body><script>"
                   "cef.on('hello', (...a) => cef.emit('inner', ...a)); parent.postMessage({mine: 1}, '*')</script></body></html>",
    "/type.html": "<!doctype html><html><head><meta name=viewport content='width=device-width'></head>"
                  "<body style='margin:0'><input id=low style='position:absolute;top:80vh;height:10vh'></body></html>",
}
failed = 0


def check(what, good, seen=None):
    global failed
    failed += not good
    print(("PASS " if good else "FAIL ") + what + ("" if good else f": {seen!r}"), flush=True)


class Server(http.server.SimpleHTTPRequestHandler):
    def do_GET(self):
        path = self.path.split("?")[0]
        if path not in PAGES:
            return super().do_GET()
        body = PAGES[path].replace("{other}", self.server.other).encode()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, *_):
        pass


def serve(folder):
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Server, directory=folder))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    return server, f"http://127.0.0.1:{server.server_port}"


class App:
    """Satu halaman dengan app palsu di belakangnya."""

    def __init__(self, browser, bridge="Android", **device):
        self.said, self.errors = [], []
        self.context = browser.new_context(**device)
        self.page = self.context.new_page()
        self.page.expose_function("appSaid", lambda text: self.said.append(text))
        self.page.add_init_script(f"if (window === window.top) {{ {BRIDGES[bridge]} }}")
        self.page.add_init_script(BEFORE)
        self.page.add_init_script(path=str(SCRIPT))
        self.page.on("pageerror", lambda e: self.errors.append(str(e)))

    def open(self, address):
        self.page.goto(address)
        return self.page

    def waits(self, what, ms=3000):
        for _ in range(ms // 20):
            if what in self.said:
                return True
            self.page.wait_for_timeout(20)
        return what in self.said


def values(browser, site):
    for bridge in BRIDGES:
        app = App(browser, bridge)
        page = app.open(site + "/plain.html")
        check(f"{bridge}: cef is there before the first script of the page", page.evaluate("early") == "object")
        page.evaluate("cef.emit('try', 'a b', 5, 1.5, true, false, null, {a: 1}, [1], undefined)")
        check(f"{bridge}: the text the script gets", app.waits("emit\ntry\na b 5 1.5 1 0 CEF_NULL CEF_NULL CEF_NULL CEF_NULL"), app.said)
    page.evaluate("cef.emit('n', 1e21, 1e-7, -0.25, Infinity, NaN, 0, 4294967296); cef.emit('none'); cef.emit(5, 'x'); cef.emit('two\\nlines', 'a\\nb')")
    check("numbers are never written with an exponent", app.waits("emit\nn\n1000000000000000000000 0.0000001 -0.25 inf NaN 0 4294967296"), app.said)
    check("an event without values", app.waits("emit\nnone\n"), app.said)
    check("line breaks stay in the values, not in the name", app.waits("emit\ntwo lines\na\nb"), app.said)
    check("a name that is not a text is ignored", not any("x" in s for s in app.said), app.said)
    page.evaluate("cef.set_focus(false); cef.set_focus(true); cef.hide(true); cef.hide(false)")
    check("focus and hide", app.waits("hide\n0\n") and app.said[-4:] == ["focus\n0\n", "focus\n1\n", "hide\n1\n", "hide\n0\n"], app.said)
    check("version", page.evaluate("cef.version") == "0.1.0")

    page.evaluate("""() => {
        window.got = []; window.first = (...a) => got.push(['first', ...a]);
        cef.on('e', first); cef.on('e', (...a) => got.push(['second', ...a]));
        cef.on('e', 'not a function'); cef.on('bad', () => { throw new Error('page mistake') }); cef.on('bad', () => got.push('after'));
        __mcCef('e', ['x', 1, 0.5]); cef.off('e', first); cef.off('e', () => 0); __mcCef('e', []); __mcCef('unknown', [1]); __mcCef('toString', []);
        __mcCef('bad', []);
    }""")
    page.wait_for_timeout(100)
    check("events arrive in order with their types, off takes one away", page.evaluate("got") == [["first", "x", 1, 0.5], ["second", "x", 1, 0.5], ["second"], "after"], page.evaluate("got"))
    check("a mistake in the page reaches the log", any(s.startswith("error\n\n") and "page mistake" in s for s in app.said) and app.errors == ["page mistake"], (app.said, app.errors))


def frames(browser, site):
    app = App(browser)
    page = app.open(site + "/outer.html")
    page.wait_for_function("heard.length === 1")
    page.evaluate("__mcCef('hello', ['a', 2])")
    check("an iframe of another site has cef too", app.waits("emit\ninner\na 2"), app.said)
    check("the page does not see our own messages", page.evaluate("heard") == [{"mine": 1}], page.evaluate("heard"))


def screens(browser, site):
    for name, width, height in (("iPhone 13 Pro", 844, 390), ("iPhone SE", 667, 375), ("iPad", 1024, 768), ("Android 20:9", 915, 412)):
        phone = dict(viewport={"width": width, "height": height}, screen={"width": width, "height": height}, is_mobile=True, has_touch=True)
        for file in ("plain", "bare"):
            app = App(browser, **phone)
            size = app.open(f"{site}/{file}.html").evaluate("[innerWidth, innerHeight]")
            check(f"{name}: a page for the PC gets at least 1280 x 720 ({file}: {size[0]} x {size[1]})", size[0] >= 1280 and size[1] >= 715, size)
        app = App(browser, **phone)
        page = app.open(site + "/phone.html")
        size = page.evaluate("[innerWidth, innerHeight]")
        check(f"{name}: a page for phones keeps the size of the phone", size == [width, height], size)
        check(f"{name}: two quick taps do not zoom", page.evaluate("getComputedStyle(document.documentElement).touchAction") == "pan-x pan-y")
    app = App(browser)
    page = app.open(site + "/type.html")
    check("nobody is typing", page.evaluate("__mcCef.typing()") is None)
    page.focus("#low")
    low = page.evaluate("__mcCef.typing()")
    check("where the box is that is being typed in", abs(low[0] - 0.8) < 0.01 and low[1] > 0.89, low)
    page.evaluate("__mcCef.leave(); __mcCef.leave()")
    check("the keyboard of the phone is closed: nobody is typing", page.evaluate("__mcCef.typing()") is None)


def sound(browser, site):
    app = App(browser)
    page = app.open(site + "/plain.html")
    check("the page tells the app that it starts", app.waits("start\n\n"), app.said)
    result = page.evaluate("""async () => {
        const out = {}, loose = new Audio(tone(1)), inPage = document.body.appendChild(new Audio(tone(1))), quiet = document.body.appendChild(new Audio(tone(1)));
        const all = [loose, inPage, quiet], seen = () => all.map(e => [e.volume, e.muted]), truth = () => all.map(real);
        all.forEach(e => e.loop = true); quiet.muted = true; inPage.volume = 0.5;
        await Promise.all(all.map(e => e.play()));
        const context = new AudioContext(), source = new ConstantSourceNode(context); await context.resume();
        out.passes = source.connect(context.destination) === context.destination; source.start();
        out.before = [truth(), level(0)];
        __mcCef.volume(0.4); out.lower = [truth(), seen(), level(0)];
        inPage.volume = 1; quiet.muted = false; out.changed = [truth(), seen()];
        try { inPage.volume = 2; } catch (e) { out.wrong = [e.name, inPage.volume]; }
        __mcCef.silence(true); await rest(100);
        const late = new Audio(tone(1)); await late.play(); quiet.muted = true;
        out.hidden = [truth(), seen(), level(0), real(late), late.muted, loose.paused, context.state];
        __mcCef.silence(false); await rest(100);
        out.after = [truth(), level(0), real(late)];
        __mcCef.volume(0); out.none = [truth(), seen(), level(0)];
        __mcCef.volume(1); out.full = [truth(), seen(), level(0)];
        for (let i = 0; i < 50; i++) { loose.pause(); await rest(1); await loose.play(); }
        __mcCef.volume(0.5); out.again = real(loose);
        source.disconnect(context.destination);
        const offline = new OfflineAudioContext(1, 128, 8000), one = new ConstantSourceNode(offline), made = gains.length;
        one.connect(offline.destination); one.start();
        out.offline = [gains.length - made, (await offline.startRendering()).getChannelData(0)[64]];
        return out;
    }""")
    check("full sound in GTA: nothing in the page is touched", result["before"] == [[[1, False], [0.5, False], [1, True]], 1] and result["passes"], result["before"])
    check("GTA at 40%: every sound is 40% of what the page wants, and the page does not notice",
          result["lower"] == [[[0.4, False], [0.2, False], [0.4, True]], [[1, False], [0.5, False], [1, True]], 0.4], result["lower"])
    check("the page changes its own volume", result["changed"] == [[[0.4, False], [0.4, False], [0.4, False]], [[1, False], [1, False], [1, False]]], result["changed"])
    check("a wrong volume is the usual error", result["wrong"] == ["IndexSizeError", 1], result["wrong"])
    check("hidden: everything is silent and keeps running", [m for _, m in result["hidden"][0]] == [True] * 3 and result["hidden"][1:3] == [[[1, False], [1, False], [1, True]], 0]
          and result["hidden"][3][1] and result["hidden"][4:] == [False, False, "running"], result["hidden"])
    check("shown again: as it was", result["after"] == [[[0.4, False], [0.4, False], [0.4, True]], 0.4, [0.4, False]], result["after"])
    check("no sound in GTA: none in the page", [m for _, m in result["none"][0]] == [True] * 3 and result["none"][2] == 0, result["none"])
    check("full again", result["full"] == [[[1, False], [1, False], [1, True]], [[1, False], [1, False], [1, True]], 1], result["full"])
    check("a sound that was stopped and started many times", result["again"] == [0.5, False], result["again"])
    check("sound that is only calculated is left alone", result["offline"] == [0, 1], result["offline"])

    app = App(browser)
    page = app.open(site + "/outer.html")
    page.wait_for_function("heard.length === 1")
    page.evaluate("__mcCef.volume(0.25)")
    inner = next(f for f in page.frames if "inner" in f.url)
    volume = inner.evaluate("async () => { const a = new Audio(tone(1)); await a.play(); return real(a); }")
    check("an iframe has the same volume", volume == [0.25, False], volume)
    page.evaluate("src => document.body.appendChild(Object.assign(document.createElement('iframe'), {src}))", site + "/inner.html?late")
    page.wait_for_function("heard.length === 2")
    page.wait_for_timeout(100)
    late = next(f for f in page.frames if "late" in f.url)
    volume = late.evaluate("async () => { const a = new Audio(tone(1)); await a.play(); return real(a); }")
    check("an iframe that comes later too", volume == [0.25, False], volume)

    app = App(browser, "iPhone")
    page = app.open(site + "/plain.html")
    result = page.evaluate("""async other => {
        const out = {}, a = new Audio(tone(1)); a.loop = true; await a.play(); await rest(50);
        out.plain = [real(a), gains.length];
        a.volume = 0.3; await rest(200); out.lower = [a.volume, gains.length, level(0)];
        __mcCef.volume(0.5); out.both = level(0);
        a.muted = true; out.muted = level(0); a.muted = false;
        __mcCef.silence(true); out.hidden = level(0); __mcCef.silence(false); out.after = level(0);
        const far = new Audio(other); await far.play().catch(() => 0); await rest(50); out.far = [gains.length, real(far)];
        far.volume = 0; out.farNone = real(far); far.volume = 0.2; out.farSome = real(far);
        return out;
    }""", "http://localhost:1/tone.wav")
    check("iPhone: a sound at full volume plays the usual way", result["plain"] == [[1, False], 0], result)
    check("iPhone: lower volumes go through Web Audio", result["lower"] == [0.3, 1, 0.3] and result["both"] == 0.15 and [result["muted"], result["hidden"], result["after"]] == [0, 0, 0.15], result)
    check("iPhone: a sound of another site stays as it is, only 0 is silent", result["far"][0] == 1 and result["farNone"][1] and not result["farSome"][1], result)


def copies(browser, site):
    """iPhone: bunyi pendek dimainkan dari salinannya (elemen yang disambung ke Web Audio berbunyi sesaat lewat di WebKit). Chromium di sini, jadi
    yang diperiksa ialah cef.js; WebKit sebenar: phone_steps.h dalam simulator."""
    app = App(browser, "iPhone")
    app.page.add_init_script(SESSION)
    page = app.open(site + "/plain.html")
    got = page.evaluate("""async () => {
        const out = {}, a = new Audio(tone(.5)); a.loop = true; a.volume = .5; await a.play();
        await until(() => starts.length, 3000); await rest(50);
        out.loop = [a.volume, a.muted, real(a), gains.length, await hear(gains[0], 650), navigator.audioSession.type];
        await rest(1200); out.wraps = starts.length;
        __mcCef.volume(.4); await rest(50); out.lower = [(await hear(gains[0], 300))[0], real(a)];
        __mcCef.silence(true); await rest(50); out.hidden = (await hear(gains[0], 300))[0]; __mcCef.silence(false); __mcCef.volume(1);
        a.pause(); await rest(80); out.paused = (await hear(gains[0], 300))[0]; const place = a.currentTime;
        await a.play(); await rest(50); out.again = [(await hear(gains[0], 300))[0], Math.abs(starts[starts.length - 1][1] - place) < .02, starts.length];
        a.loop = false; await until(() => a.ended, 2000); await rest(100); out.ended = (await hear(gains[0], 300))[0];
        return out;
    }""")
    check("iPhone: a short sound at half volume, while the page sees its own values", got["loop"][:4] == [0.5, False, [1, True], 1] and 45 <= got["loop"][4][0] <= 68, got)
    check("it repeats without a gap, from one start", got["loop"][4][1] < 5 and got["wraps"] == 1, got)
    check("the silent switch of the phone does not silence it", got["loop"][5] == "playback", got)
    check("the volume of GTA, a hidden page", 17 <= got["lower"][0] <= 28 and got["hidden"] == 0, got)
    check("pause and play from the same place", got["paused"] == 0 and got["again"][0] >= 45 and got["again"][1:] == [True, 2], got)
    check("a page that stops the repeating", got["ended"] == 0, got)
    got = page.evaluate("""async () => {
        const out = {}, a = new Audio(tone(.12)); a.volume = .3; starts.length = 0;
        let t = performance.now(); await a.play(); await until(() => starts.length, 3000); out.first = [starts[0][0] - t, starts[0][1]];
        await until(() => a.ended, 2000); await rest(150); out.once = starts.length;
        t = performance.now(); a.play(); out.second = [starts.length, starts[1][0] - t < 5, starts[1][1]];
        await until(() => a.ended, 2000); a.dispatchEvent(new Event('playing')); await rest(200);
        const before = starts.length; a.currentTime = 0; a.play(); a.dispatchEvent(new Event('playing')); a.dispatchEvent(new Event('seeking'));  // urutan WebKit
        await rest(250); out.webkit = starts.length - before;
        const same = new Audio(a.src); same.volume = .3; await same.play(); await until(() => starts.length > before + 1, 1000); out.cloned = starts.length - before;
        return out;
    }""")
    check("a click is heard from its beginning", got["first"][1] == 0 and got["once"] == 1, got)
    check("the second click at once, and once", got["second"] == [2, True, 0] and got["webkit"] == 1 and got["cloned"] == 2, got)
    got = page.evaluate("""async () => {
        const out = {}, a = new Audio(tone(3)); a.volume = .5; starts.length = 0; const first = gains.length;
        await a.play(); await until(() => starts.length, 3000); await rest(300);
        a.currentTime = 2; await until(() => starts.length > 1, 1000); out.jump = starts.map(x => x[1]);
        a.pause(); a.currentTime = 1; await rest(100); out.still = starts.length; await a.play(); out.from = starts[starts.length - 1][1];
        a.playbackRate = 2; await rest(50); out.before = gains.length - first;
        a.src = tone(.4); a.play(); await until(() => starts.length > 3, 2000); out.other = [starts.length, gains.length - first, real(a)];
        const long = new Audio(tone(31)); long.volume = .5; await long.play(); await rest(500);
        out.long = [real(long), starts.length, (await hear(gains[gains.length - 1], 300))[0]]; long.pause();
        const closed = new Audio(tone(1)); closed.loop = true; closed.addEventListener('loadedmetadata', () => URL.revokeObjectURL(closed.src));
        await closed.play(); closed.volume = .5; await rest(700);
        out.closed = [real(closed), starts.length, (await hear(gains[gains.length - 1], 300))[0]]; closed.pause();
        const ready = new Audio(tone(.1)); ready.volume = .3; await rest(300); const t = performance.now(); ready.play(); out.ready = [starts.length, starts[4] && starts[4][0] - t < 5];
        return out;
    }""")
    check("a page that jumps within a sound", got["jump"] == [0, 2] and got["still"] == 2 and got["from"] == 1, got)
    check("another file in the same element", got["other"] == [4, 2, [1, True]], got)
    check("long music goes through Web Audio itself", got["long"][:2] == [[1, False], 4] and 45 <= got["long"][2] <= 68, got)
    check("the first click at once too, when the page made its sound earlier", got["ready"] == [5, True], got)
    check("a file that the page may not read: the same", got["closed"][:2] == [[1, False], 4] and 45 <= got["closed"][2] <= 68, got)
    got = page.evaluate("""async () => {
        const seen = [], ask = navigator.mediaDevices.getUserMedia({audio: true}).then(s => s.getTracks().length, e => e.name); seen.push(navigator.audioSession.type);
        await ask; const a = new Audio(tone(.3)); a.volume = .2; await a.play(); await rest(300); seen.push(navigator.audioSession.type); return seen;
    }""")
    check("the microphone: iOS chooses the kind of sound again", got[0] == "auto", got)
    check("nothing goes wrong inside", app.errors == [], app.errors)


def joined(browser, site):
    """Halaman yang menyambung elemennya sendiri ke Web Audio (visualizer): kuat GTA sekali sahaja, bukan dua kali."""
    for kind in BRIDGES:
        app = App(browser, kind)
        app.page.add_init_script(SESSION)
        got = app.open(site + "/plain.html").evaluate("""async () => {
            __mcCef.volume(.5); const a = new Audio(tone(1)), c = new AudioContext(), out = []; a.loop = true; a.volume = .8;
            const middle = c.createAnalyser(); c.createMediaElementSource(a).connect(middle); middle.connect(c.destination);
            await a.play(); await rest(300); out.push(real(a), (await hear(middle, 300))[0], level(0), a.volume);
            const other = new Audio(tone(40)); new MediaElementAudioSourceNode(c, {mediaElement: other}).connect(middle); other.volume = .8;
            out.push(await other.play().then(() => 'plays', e => String(e))); return out;
        }""")
        wanted = [1, False] if kind == "iPhone" else [0.8, False]
        check(f"{kind}: a page with its own Web Audio hears the volume of GTA once", got[0] == wanted and got[1] >= 70 and got[2] == 0.5 and got[3:] == [0.8, "plays"], got)


def hidden(browser, site):
    """iPhone: WebKit tak tahu halaman disorok, cef.js memberitahunya. Platform lain: WebView sendiri."""
    for kind, wanted in (("iPhone", [[True, "hidden"], [False, "visible"], ["hidden", "visible"]]), ("Android", [[False, "visible"], [False, "visible"], ["visible"]])):
        page = App(browser, kind).open(site + "/plain.html")
        got = page.evaluate("""() => {
            const heard = [], now = () => [document.hidden, document.visibilityState];
            addEventListener('visibilitychange', () => heard.push(document.visibilityState));
            __mcCef.silence(true); const during = now(); __mcCef.silence(true);
            document.dispatchEvent(new Event('visibilitychange', {bubbles: true}));  // sistem memberitahu perkara yang sama
            __mcCef.silence(false); return [during, now(), heard];
        }""")
        check(f"{kind}: what a page knows while it is hidden", got == wanted, got)


def camera(browser, site):
    page = App(browser).open(site + "/plain.html")
    got = page.evaluate("""async () => {
        const ask = wanted => navigator.mediaDevices.getUserMedia(wanted).then(() => 'live', e => e.message), out = [];
        for (const wanted of [{video: true}, {audio: true, video: {width: 640}}, {audio: true, video: false}]) out.push(await ask(wanted));
        return out;
    }""")
    check("no camera, and the player is not asked about the microphone for it", got[:2] == ["Pages in the game have no camera"] * 2 and got[2] != got[0], got)


def keys(browser, site):
    app = App(browser)
    page = app.open(site + "/plain.html")
    page.evaluate("""() => {
        window.got = [];
        for (const type of ['keydown', 'keypress', 'keyup'])
            addEventListener(type, e => { got.push([type, e.key, e.code, e.keyCode, e.which, e.charCode, e.location, e.shiftKey, e.repeat, e.target.tagName]); if (e.key === 'x') e.preventDefault(); });
    }""")
    page.evaluate("""() => {
        __mcCef.key(1, 'A', 'KeyA', 65, 1, 0); __mcCef.key(0, 'A', 'KeyA', 65, 1, 0);
        __mcCef.key(1, 'ArrowLeft', 'ArrowLeft', 37, 0, 1); __mcCef.key(1, 'Shift', 'ShiftRight', 16, 1, 0); __mcCef.key(1, 'x', 'KeyX', 88, 0, 0); __mcCef.key(1, '5', 'Numpad5', 101, 32, 0);
    }""")
    got = page.evaluate("got")
    check("keys for a page without the controls", got == [
        ["keydown", "A", "KeyA", 65, 65, 0, 0, True, False, "BODY"], ["keypress", "A", "KeyA", 65, 65, 65, 0, True, False, "BODY"], ["keyup", "A", "KeyA", 65, 65, 0, 0, True, False, "BODY"],
        ["keydown", "ArrowLeft", "ArrowLeft", 37, 37, 0, 0, False, True, "BODY"], ["keydown", "Shift", "ShiftRight", 16, 16, 0, 2, True, False, "BODY"],
        ["keydown", "x", "KeyX", 88, 88, 0, 0, False, False, "BODY"],
        ["keydown", "5", "Numpad5", 101, 101, 0, 3, False, False, "BODY"], ["keypress", "5", "Numpad5", 53, 53, 53, 3, False, False, "BODY"]], got)
    app = App(browser)
    page = app.open(site + "/outer.html")
    page.wait_for_function("heard.length === 1")
    inner = next(f for f in page.frames if "inner" in f.url)
    inner.evaluate("addEventListener('keydown', e => cef.emit('pressed', e.key))")
    page.evaluate("document.querySelector('iframe').focus(); __mcCef.key(1, 'y', 'KeyY', 89, 0, 0)")
    check("keys go to the iframe that is in use", app.waits("emit\npressed\ny"), app.said)


def original(browser, folder):
    """examples/pwd-prompt asal: kata laluan salah, kemudian betul, dan halaman melepaskan fokus sendiri."""
    server, site = serve(folder)
    server.other = ""
    app = App(browser)
    app.page.route("https://unpkg.com/**", lambda route: route.abort())  # CSS luar; tak diperlukan
    page = app.open(site + "/examples/pwd-prompt/index.html")
    page.fill("#pwd", "wrong")
    page.click("#try-btn")
    check("pwd-prompt: the password reaches the script", app.waits("emit\npwd:try\nwrong"), app.said)
    page.evaluate("__mcCef('pwd:response', [1])")
    check("pwd-prompt: the answer is in the page", page.inner_text("#res") != "None" and page.is_enabled("#try-btn"), page.inner_text("#res"))
    page.fill("#pwd", "mycoolpwd")
    page.click("#try-btn")
    page.evaluate("__mcCef('pwd:response', [0])")
    check("pwd-prompt: OK, and it gives the focus back", page.inner_text("#res") == "OK" and app.waits("focus\n0\n", 7000), app.said)
    page.evaluate("document.querySelector('#window').style.display = ''")
    page.click("[aria-label=Close]")
    check("pwd-prompt: closed", app.waits("emit\npwd:close\n"), app.said)


def main():
    first, site = serve(".")
    second, other = serve(".")
    first.other, second.other = other.replace("127.0.0.1", "localhost"), ""  # laman lain
    with sync_playwright() as p:
        browser = p.chromium.launch(args=["--autoplay-policy=no-user-gesture-required"])
        for test in (values, frames, screens, sound, copies, joined, hidden, camera, keys):
            print("----", test.__name__)
            test(browser, site)
        if len(sys.argv) > 1:
            print("---- original")
            original(browser, sys.argv[1])
        browser.close()
    print(f"{failed} checks failed")
    sys.exit(failed != 0)


if __name__ == "__main__":
    main()
