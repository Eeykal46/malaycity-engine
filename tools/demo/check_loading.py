# Python 3, tools/demo/check_loading.py, Linux (Playwright + Chrome).
# Skrin muat "cip M" dalam mcui SEBENAR (source/ui/mcui/index.html + loading.js), dengan event "ld" yang sama bentuk dengan
# platform/shared/loading/mc_loading.cpp. Jam halaman dikawal (McLoading.film), jadi masa yang diuji tepat dan ujian cepat.
#   python3 -I tools/demo/check_loading.py <folder output>     -> loading_<lebar>.jpg; keluar 1 kalau ada yang gagal
import json
import pathlib
import shutil
import sys
import tempfile

from playwright.sync_api import sync_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
NATIVE = "window.LOG=[];window.mcNative={send:function(e,j){LOG.push(e+' '+j)},setModal:function(m){LOG.push('modal '+m)},setHot:function(){},setHots:function(){},showIme:function(){}};"
SIZES = [(667, 375, 2), (844, 390, 3), (915, 412, 2.6), (1024, 768, 2), (1280, 720, 1), (2560, 1080, 1)]
failed = []


def check(ok, what, detail=""):
    print(("PASS " if ok else "FAIL ") + what + (f": {detail}" if detail and not ok else ""), flush=True)
    if not ok:
        failed.append(what)


class Screen:
    def __init__(self, browser, folder, size=(844, 390, 3)):
        self.page = browser.new_page(viewport={"width": size[0], "height": size[1]}, device_scale_factor=size[2])
        self.errors, self.t = [], 0.0
        self.page.on("pageerror", lambda e: self.errors.append(str(e)))
        self.page.on("console", lambda m: self.errors.append(m.text) if m.type == "error" else None)
        self.page.add_init_script(NATIVE)
        self.page.goto((folder / "mcui/index.html").as_uri())
        self.page.wait_for_timeout(300)
        self.page.evaluate("McLoading.film(0)")

    def send(self, event, data):
        self.page.evaluate(f"MC.recv({json.dumps(event)},{json.dumps(data)})")

    def run(self, seconds, step=1 / 30):
        """jam maju; pulang keadaan selepas setiap bingkai"""
        out = []
        for _ in range(max(1, round(seconds / step))):
            self.t += step
            out.append(self.page.evaluate(f"McLoading.film({self.t:.4f});McLoading.look()"))
        return out

    def until_off(self, limit):
        start = self.t
        while self.t - start < limit:
            if self.run(1 / 30)[-1]["state"] == "off":
                return self.t - start
        return None

    def js(self, code):
        return self.page.evaluate(code)


def online(browser, folder):
    s = Screen(browser, folder)
    check(s.js("McLoading.look().state") == "off" and not s.js("document.querySelectorAll('#ld').length"), "nothing covers the game before the first event")
    s.send("ld", {"p": 0, "samp": 1})
    check(s.js("McLoading.on()") and "modal true" in s.js("LOG"), "the first event covers the screen and takes the touches")
    check(s.js("MC.back()") is True, "Back does nothing while the game loads")
    seen = []
    for p in (.02, .10, .25, .24, .40, .40, .55, .70, .85, .97):
        s.send("ld", {"p": p, "samp": 1})
        seen += s.run(.3)
    check(all(b["shown"] >= a["shown"] - 1e-9 and b["lit"] >= a["lit"] for a, b in zip(seen, seen[1:])), "the light never goes back")
    s.run(1)
    look = s.js("McLoading.look()")
    check(look["tracks"] == 52 and abs(look["lit"] / 52 - look["p"]) < .05 and abs(look["shown"] - look["p"]) < .02, "wires, frame and logo show the same percentage", str(look))
    check(look["p"] < .9, "something is left for the server connection", str(look))
    before = look["lit"]
    s.page.set_viewport_size({"width": 780, "height": 360})
    s.page.wait_for_timeout(150)
    look = s.run(.1)[-1]
    check(look["lit"] >= before and look["w"] == 780, "a change of the screen size keeps the lit wires", str(look))
    s.send("ld", {"wait": 1})
    s.send("cst", {"k": "spin", "t": "Connecting to server"})
    look = s.run(2.5)[-1]
    check(look["state"] == "run" and .9 <= look["p"] < .99, "it stays until the server answers", str(look))
    s.send("conn", 1)
    s.send("spawn", {"v": 1, "c": 1, "n": 3, "s": 0})
    took = s.until_off(3)
    check(took is not None and took < 1.7, "it opens quickly once connected", str(took))
    check(not s.js("document.querySelectorAll('#ld').length"), "nothing of it is left in the page")
    check(s.js("LOG.filter(function(x){return x.indexOf('modal')===0}).pop()") == "modal false", "the touches go back to the game")
    check(s.js("getComputedStyle(document.getElementById('spw')).display") != "none", "the class selection below it is there")
    check(not s.errors, "no script error", str(s.errors))
    s.page.close()


def steps(browser, folder):
    """Langkah panjang GTA: cahaya bergerak sepanjang langkah tu, perlahan bila lambat, dan tak melepasi tanda seterusnya."""
    s = Screen(browser, folder)
    s.send("ld", {"p": .2, "to": .8, "in": 8, "samp": 1})
    seen = s.run(8)
    share = lambda look: (look["p"] - .03) / .87
    check(abs(share(seen[119]) - .455) < .02, "half way through a long step the light is half way", str(share(seen[119])))
    moves = [b["shown"] - a["shown"] for a, b in zip(seen[30:], seen[31:])]
    check(min(moves) > 0 and max(moves) < .01, "it moves all the time, without a jump", f"{min(moves)} {max(moves)}")
    late = s.run(60, .1)
    check(.7 < share(late[-1]) < .8 and late[-1]["p"] > late[300]["p"] > late[0]["p"], "a late step slows it down, it never passes the next mark", str(share(late[-1])))
    s.send("ld", {"p": .8, "to": .82, "in": .3, "samp": 1})
    s.send("ld", {"p": .95, "to": 1, "in": 1.5, "samp": 1})
    look = s.run(1.6)[-1]
    check(.9 < share(look) <= 1 and look["shown"] > .84, "the next marks carry it on", str(look))
    # setiap wayar yang menyala mesti ada dalam gambar, juga yang pertama (kanvas dilukis semula penuh)
    lit = s.js("(()=>{const c=document.querySelectorAll('#ld canvas')[1],g=c.getContext('2d'),w=c.width,h=c.height,n=(x,y,a,b)=>{const d=g.getImageData(x*w,y*h,a*w,b*h).data;"
               "let k=0;for(let i=3;i<d.length;i+=4)k+=d[i]>150;return k/(d.length/4)};return[n(.55,0,.3,.2),n(.75,.1,.2,.8),n(.4,.8,.2,.19),n(.05,.5,.2,.4)]})()")
    check(min(lit) > .02, "the wires that were lit first are still lit at the end, on every side", str(lit))
    check(not s.errors, "no script error in a long step", str(s.errors))
    s.page.close()


def problems(browser, folder):
    for name, event, data in (("a connection problem", "cst", {"k": "warn", "t": "Server not responding"}), ("a refused connection", "cst", {"k": "err", "t": "Wrong server password"})):
        s = Screen(browser, folder)
        s.send("ld", {"p": .8, "samp": 1})
        s.run(1)
        s.send("ld", {"wait": 1})
        s.run(.5)
        s.send(event, data)
        took = s.until_off(3)
        check(took is not None and took < 1.7, f"{name} is shown at once", str(took))
        s.page.close()
    s = Screen(browser, folder)
    s.send("ld", {"p": .8, "samp": 1})
    s.run(.5)
    s.send("ld", {"wait": 1})
    took = s.until_off(12)
    check(took is not None and 5.5 < took < 8.5, "a silent server does not keep it for ever", str(took))
    s.send("ld", {"p": .3, "samp": 1})
    s.run(80, .5)
    check(s.js("McLoading.look().state") == "run", "a slow phone may take its time")
    took = s.until_off(20)
    check(took is not None, "without any news from the game it closes by itself", str(took))
    check(not s.errors, "no script error in these cases", str(s.errors))
    s.page.close()


def offline(browser, folder):
    s = Screen(browser, folder)
    s.send("ld", {"p": 0, "samp": 0})
    s.run(1)
    s.send("ld", {"off": 1})
    check((s.until_off(3) or 9) < 1.7, "GTA without a server: it leaves for the main menu")
    s.send("ld", {"p": 0, "samp": 0})
    look = s.run(.2)[-1]
    check(look["state"] == "run" and look["p"] < .1 and look["lit"] == 0, "Start Game begins again at zero", str(look))
    for p in (.3, .6, .97):
        s.send("ld", {"p": p, "samp": 0})
        s.run(.4)
    s.send("ld", {"off": 1})
    s.run(.2)
    s.send("ld", {"p": 0, "samp": 0})  # muatan baru sebelum yang lama habis pudar
    look = s.run(.2)[-1]
    check(look["state"] == "run" and look["p"] < .1, "a new load can begin while the last one fades", str(look))
    s.send("ld", {"off": 1})
    s.until_off(3)
    check(s.js("MC.back()") is False and not s.js("McLoading.on()"), "Back belongs to the game again")
    check(not s.errors, "no script error without a server", str(s.errors))
    s.page.close()


def sizes(browser, folder, out):
    for size in SIZES:
        s = Screen(browser, folder, size)
        s.send("ld", {"p": .62, "samp": 0})
        s.run(2.2)
        r = s.js("(()=>{const b=e=>{const r=document.querySelector(e).getBoundingClientRect();return[r.left,r.top,r.right,r.bottom]};return{chip:b('#ld .ldChip'),logo:b('#ld .ldLogo'),"
                 "w:innerWidth,h:innerHeight,all:b('#ld'),px:[...document.querySelectorAll('#ld canvas')].reduce((n,c)=>n+c.width*c.height,0)}})()")
        chip, logo = r["chip"], r["logo"]
        middle = abs((chip[0] + chip[2]) / 2 - r["w"] / 2) < 1 and abs((chip[1] + chip[3]) / 2 - r["h"] / 2) < 1
        check(middle and chip[1] > 0 and logo[0] > chip[0] and logo[1] > chip[1] and logo[3] < chip[3] and r["all"][2] >= r["w"] and r["all"][3] >= r["h"],
              f"{size[0]}x{size[1]}: covers the screen, chip in the middle", str(r))
        check(r["px"] < 5.4e6, f"{size[0]}x{size[1]}: canvases stay small ({r['px'] * 4 / 1048576:.0f} MB)")
        s.page.screenshot(path=str(out / f"loading_{size[0]}.jpg"), type="jpeg", quality=85)
        s.page.close()


def speed(browser, folder):
    """satu bingkai dengan CPU 6 kali lebih perlahan (telefon lama): jauh di bawah 33 ms"""
    s = Screen(browser, folder)
    client = s.page.context.new_cdp_session(s.page)
    client.send("Emulation.setCPUThrottlingRate", {"rate": 6})
    s.send("ld", {"p": .97, "samp": 0})
    s.run(1.5)
    ms = s.js("(()=>{let t=performance.now(),x=McLoading.look();for(let i=1;i<=60;i++)McLoading.film(%f+i/30);return(performance.now()-t)/60})()" % s.t)
    print(f"one frame, processor 6 times slower: {ms:.1f} ms")
    check(ms < 25, "cheap enough for an old phone", f"{ms:.1f} ms")
    s.page.close()


def main():
    out = pathlib.Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    tmp = pathlib.Path(tempfile.mkdtemp(prefix="mc_check_loading_"))
    for part in ("mcui", "launcher"):
        shutil.copytree(ROOT / "source/ui" / part, tmp / part)
    with sync_playwright() as p:
        path = next((x for x in map(shutil.which, ("google-chrome", "chromium", "chromium-browser")) if x), None)
        browser = p.chromium.launch(**({"executable_path": path} if path else {}))
        online(browser, tmp)
        steps(browser, tmp)
        problems(browser, tmp)
        offline(browser, tmp)
        sizes(browser, tmp, out)
        speed(browser, tmp)
        browser.close()
    shutil.rmtree(tmp)
    print(f"{len(failed)} checks failed" + (": " + "; ".join(failed) if failed else ""))
    return 1 if failed else 0


sys.exit(main())
