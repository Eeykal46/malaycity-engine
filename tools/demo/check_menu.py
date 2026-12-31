# Python 3, tools/demo/check_menu.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak menu server SA-MP mcui SEBENAR (source/ui/mcui/index.html #mn, S18) lawan demo gaya B yang user pilih 23 Dis 2026
# (demo_menu.html ?v=B, 2 keadaan), kemudian tingkah laku: ketik, SELECT, EXIT, kawasan sentuh, tatal, warna GTA, panel
# lain di atas menu, log chat, telefon kecil + tablet.
#
#   python3 -I tools/demo/check_menu.py <folder hasil>
#
# Hasil: menu_check.png (kiri demo B, kanan mcui sebenar) + menu_states.png + baris PASS / FAIL (keluar 1 bila gagal).
import asyncio
import io
import json
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageFont, ImageStat
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
DEMO = (REPO / "tools/demo/demo_menu.html").as_uri()
W, H, SCALE = 844, 390, 2
NATIVE = ("<script>window.__sent=[];window.mcNative={send:function(e,j){__sent.push([e,JSON.parse(j)])},setModal:function(v){window.__modal=v},"
          "setHot:function(){},setHots:function(j){window.__hots=JSON.parse(j)},showIme:function(){}}</script>\n")
SHOP = {"id": 5, "t": "Vehicle Shop", "two": 1, "on": 1, "h": ["Vehicle", "Price"],
        "r": [["Infernus", "$95,000", 1], ["Turismo", "$85,000", 1], ["Sultan", "$35,000", 1], ["NRG-500", "$20,000", 1],
              ["Sanchez", "$5,000", 1], ["Rhino", "Not for sale", 0]]}
PLACES = ["Los Santos Airport", "Grove Street", "Unity Station", "Santa Maria Beach", "Mount Chiliad", "San Fierro Airport",
          "Area 51", "Las Venturas Strip", "Bayside", "Palomino Creek", "Montgomery", "Blueberry"]
TELEPORT = {"id": 7, "t": "Teleport", "two": 0, "on": 1, "h": ["Choose a place", ""],
            "r": [[p, "", 0 if p == "Area 51" else 1] for p in PLACES]}
COLOURS = {"id": 9, "t": "~r~Ammu~w~Nation", "two": 1, "on": 1, "h": ["", ""],
           "r": [["~g~Desert_Eagle", "~g~~h~$1200", 1], ["", "", 0], ["~r~Sold out", "~y~soon", 0], ["<b>AK-47</b> & ammo", "$3500", 1],
                 ["A very long item name with 31 ch", "and a very long second column 32", 1]]}
failed = 0


def check(name, ok, detail=""):
    global failed
    failed += not ok
    print(("PASS " if ok else "FAIL ") + name + ("" if ok else f"  {detail}"))


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_menu_"))
    shutil.copytree(REPO / "source/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media/fonts", work / "launcher/media/fonts")
    base = (work / "mcui/index.html").read_text(encoding="utf-8")
    real = work / "mcui/check.html"
    real.write_text(base.replace("<head>", "<head>\n" + NATIVE, 1), encoding="utf-8")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    small = ImageFont.truetype(str(REPO / "source/ui/mcui/f/tektur900y.ttf"), 22)
    shots = {}
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else p.chromium.launch(headless=True))

        async def picture(page):
            await page.evaluate("document.fonts.ready")
            await page.wait_for_timeout(150)
            return Image.open(io.BytesIO(await page.screenshot())).convert("RGB")

        demo = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        for name, query in (("bg", "?v=bg&c=1"), ("demo1", "?v=B&s=1&c=1"), ("demo2", "?v=B&s=2&c=1")):
            await demo.goto(DEMO + query)
            shots[name] = await picture(demo)
        shots["bg"].save(work / "mcui/bg.png")
        await demo.close()

        errors = []

        async def open_page(w, h, look=True):
            context = await browser.new_context(viewport={"width": w, "height": h}, device_scale_factor=SCALE, has_touch=True)
            page = await context.new_page()
            page.on("pageerror", lambda e: errors.append(str(e)))
            await page.goto(real.as_uri())
            style = "html{background:url(bg.png) 0 0/100% 100%!important}"
            if look:  # keadaan sama dengan demo: garis mengalir berhenti di tempat sama, pulau + chat + panel kekunci tiada
                style += ("#mn .panel::before{animation:none!important;background-position:38% 0!important}"
                          "#isl,#ch,#kp{display:none!important}")
            await page.add_style_tag(content=style)
            await page.evaluate("MC.recv('conn',1)")
            return page

        async def recv(page, event, data):
            await page.evaluate("([e,d])=>MC.recv(e,d)", [event, data])

        async def sent(page):
            r = await page.evaluate("(()=>{var s=__sent.filter(function(x){return x[0].indexOf('menu')===0});__sent=[];return s})()")
            return [[e, *a] for e, a in r]

        async def sel(page):  # baris yang disorot, -1 = tiada
            return await page.evaluate("[].findIndex.call(mnRows.children,function(r){return r.classList.contains('on')})")

        async def tap_row(page, i):
            await page.locator(f"#mnRows .r[data-i='{i}']").tap()

        page = await open_page(W, H)
        await recv(page, "menu", SHOP)
        await page.wait_for_timeout(350)
        first = await sel(page)
        await tap_row(page, 2)
        shots["real1"] = await picture(page)
        check("first active row is highlighted, a tap moves the highlight and only tells the game where it is",
              first == 0 and await sel(page) == 2 and await sent(page) == [["menu_at", 5, 2]])
        await tap_row(page, 5)
        check("a row that the server switched off cannot be highlighted or picked", await sel(page) == 2 and await sent(page) == [])
        await tap_row(page, 2)
        check("second tap on the highlighted row picks it", await sent(page) == [["menu_row", 5, 2]])
        await page.locator("#mnPick").tap()
        await page.locator("#mnExit").tap()
        got = await sent(page)
        check("SELECT and EXIT send the row / exit with the menu id", got == [["menu_row", 5, 2], ["menu_exit", 5]], got)
        await page.evaluate("MC.back()")
        got = await sent(page)
        check("Back button of Android = exit", got == [["menu_exit", 5]], got)
        await recv(page, "menu", TELEPORT)
        await tap_row(page, 1)
        check("a fast double tap does not hit the menu that has just opened", await sel(page) == 0 and await sent(page) == [])
        await page.wait_for_timeout(350)
        await tap_row(page, 4)
        shots["real2"] = await picture(page)
        size = await page.evaluate("[mnRows.scrollHeight,mnRows.clientHeight]")
        check("12 rows scroll", size[0] > size[1] + 150, size)
        await page.evaluate("mnRows.scrollTop=9999")
        await page.wait_for_timeout(100)
        await tap_row(page, 11)
        bar = await page.evaluate("[mnSbT.getBoundingClientRect().bottom,mnSb.getBoundingClientRect().bottom,mnSbT.getBoundingClientRect().height]")
        check("last row can be reached, the red bar is at the end", await sel(page) == 11 and abs(bar[0] - bar[1]) < 2 and bar[2] > 60, bar)
        shots["scrolled"] = await picture(page)
        await recv(page, "menu_hide", 1)
        check("menu_hide closes it", await page.evaluate("getComputedStyle(mn).display==='none'&&!document.body.classList.contains('mno')"))
        await recv(page, "menu", {**SHOP, "on": 0})
        await page.wait_for_timeout(350)
        await tap_row(page, 1)
        pick = await page.evaluate("getComputedStyle(mnPick).display")
        await page.locator("#mnExit").tap()
        got = [s for s in await sent(page) if s[0] != "menu_at"]  # ketikan ujian sebelum ni
        check("menu for display only: no highlight, no SELECT, EXIT works", pick == "none" and await sel(page) == -1 and got == [["menu_exit", 5]], [pick, got])
        shots["display"] = await picture(page)
        await recv(page, "menu", COLOURS)
        await page.wait_for_timeout(350)
        shots["colours"] = await picture(page)
        info = await page.evaluate("""({title:mnTitle.textContent,head:getComputedStyle(mnHd).display,bold:mnRows.querySelectorAll('b').length,
            text:[].map.call(mnRows.children,function(r){return r.textContent}),gap:mnRows.children[1].className,
            red:getComputedStyle(mnTitle.querySelector('span')).color,off:mnRows.children[2].querySelectorAll('[style]').length,
            box:mnP.getBoundingClientRect().toJSON(),over:mnRows.scrollWidth-mnRows.clientWidth})""")
        check("GTA colours, blank row, no headers, text is never HTML",
              info["title"] == "AmmuNation" and info["head"] == "none" and info["bold"] == 0 and info["text"][0] == "Desert Eagle$1200" and
              info["text"][3] == "<b>AK-47</b> & ammo$3500" and info["gap"] == "r gap" and info["red"] == "rgb(255, 77, 87)" and info["off"] == 0, info)
        check("long texts make the panel wider, up to 440 px, nothing sticks out", 326 < info["box"]["width"] <= 440.5 and info["over"] <= 0, info["box"])

        # keadaan sebenar: pulau, chat, panel kekunci, kawasan sentuh
        page2 = await open_page(W, H, look=False)
        await page2.evaluate("MC.recv('cst',{k:'ok',t:'Connected',s:''});MC.recv('kp',1)")
        for i in range(9):
            await recv(page2, "cmsg", {"c": "A9C4E4", "t": f"Line {i}: welcome to the vehicle shop, use /buy to get a car or /help for more"})
        before = await page2.evaluate("[ch.getBoundingClientRect().left,getComputedStyle(kp).display]")
        await recv(page2, "menu", SHOP)
        await page2.wait_for_timeout(200)
        s = await page2.evaluate("({modal:window.__modal,hots:__hots,panel:mnP.getBoundingClientRect().toJSON(),chat:ch.getBoundingClientRect().toJSON(),kp:getComputedStyle(kp).display,mdl:document.body.classList.contains('mdl')})")
        pl = s["panel"]
        want = [pl["left"] / W, pl["top"] / H, pl["width"] / W, pl["height"] / H]
        inside = any(all(abs(a - b) < 1e-6 for a, b in zip(want, h)) for h in s["hots"])
        free = all(not (h[0] < x < h[0] + h[2] and h[1] < y < h[1] + h[3]) for h in s["hots"] for x, y in ((.05, .8), (.8, .6), (.62, .8)))
        check("not a modal: only the panel takes touches, stick and camera stay free", not s["modal"] and not s["mdl"] and inside and free, s)
        check("chat moves to the right of the panel, key panel hides", s["chat"]["left"] >= pl["right"] + 11 and s["chat"]["width"] > 150 and s["kp"] == "none" and before[1] != "none", [before, s["chat"], s["kp"]])
        shots["game"] = await picture(page2)
        await recv(page2, "dlg", {"id": 3, "st": 0, "t": "Rules", "m": "Hello", "b1": "OK", "b2": ""})
        await page2.wait_for_timeout(100)
        under = await page2.evaluate("[getComputedStyle(mn).display,window.__modal]")
        await page2.locator("#dlB1").tap()
        await page2.wait_for_timeout(100)
        after = await page2.evaluate("[getComputedStyle(mn).display,window.__modal,__hots.length]")
        check("a dialog hides the menu, closing the dialog brings it back", under == ["none", True] and after[0] != "none" and not after[1] and after[2] >= 2, [under, after])
        await page2.evaluate("MC.recv('chat')")
        await page2.wait_for_timeout(100)
        c = await page2.evaluate("[getComputedStyle(mn).display,ch.getBoundingClientRect().left]")
        await page2.evaluate("MC.back()")
        await page2.wait_for_timeout(600)
        d = await page2.evaluate("({mn:getComputedStyle(mn).display,left:ch.getBoundingClientRect().left,hot:__hots.some(function(h){return Math.abs(h[2]*innerWidth-mnP.getBoundingClientRect().width)<.01})})")
        check("chat bar on top of the menu, chat log back in its own place, then the menu returns with its touch area",
              c[0] == "none" and abs(c[1] - before[0]) < 1 and d["mn"] != "none" and d["left"] > pl["right"] and d["hot"], [c, d])
        await recv(page2, "conn", 0)
        check("connection lost = menu gone", await page2.evaluate("getComputedStyle(mn).display==='none'&&!document.body.classList.contains('mno')"))

        for w, h in ((667, 375), (1180, 820), (932, 430)):
            q = await open_page(w, h, look=False)
            for i in range(3):
                await recv(q, "cmsg", {"c": "FFFFFF", "t": f"Line {i}: welcome to the vehicle shop"})
            await recv(q, "menu", TELEPORT)
            await q.wait_for_timeout(200)
            b = await q.evaluate("({p:mnP.getBoundingClientRect().toJSON(),ch:ch.getBoundingClientRect().toJSON(),foot:mnExit.getBoundingClientRect().bottom,more:!mnSb.classList.contains('hide')})")
            ok = b["p"]["left"] >= w * .13 and b["p"]["right"] < w * .75 and b["p"]["bottom"] <= h - 5 and b["foot"] < b["p"]["bottom"] and \
                (b["ch"]["width"] == 0 or b["ch"]["left"] > b["p"]["right"] and b["ch"]["width"] > 135)
            check(f"screen {w} x {h}: panel fits, chat does not touch it", ok, b)
            shots[f"{w}x{h}"] = await picture(q)
            await recv(q, "spawn", {"v": 1, "c": 0, "s": 7})
            await q.wait_for_timeout(150)
            b = await q.evaluate("[mnP.getBoundingClientRect().bottom,spw.getBoundingClientRect().top,spw.getBoundingClientRect().height]")
            check(f"screen {w} x {h}: class selection buttons stay free", b[2] > 0 and b[0] <= b[1], b)
            await q.context.close()
        check("no page errors", not errors, errors)
        await browser.close()

    pair = Image.new("RGB", (W * SCALE * 2 + 20, (H * SCALE + 46) * 2), (5, 7, 12))
    draw = ImageDraw.Draw(pair)
    for i, name in enumerate(("Shop, 2 columns", "Full list, 12 rows")):
        a, b = shots[f"demo{i + 1}"], shots[f"real{i + 1}"]
        diff = sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3.0
        y = i * (H * SCALE + 46)
        draw.text((24, y + 23), f"{name.upper()}  -  DEMO B | REAL MCUI  -  MEAN DIFF {diff:.3f}", font=small, anchor="lm", fill=(170, 170, 178))
        pair.paste(a, (0, y + 46))
        pair.paste(b, (W * SCALE + 20, y + 46))
        check(f"same look as the demo picture: {name} (mean pixel difference {diff:.3f})", diff < 1.0)
    pair.save(os.path.join(out, "menu_check.png"))
    names = ["game", "scrolled", "colours", "display", "667x375", "932x430", "1180x820"]
    cells = [shots[n].resize((W, round(W * shots[n].height / shots[n].width)), Image.LANCZOS) for n in names]
    sheet = Image.new("RGB", (W * 2 + 20, sum(max(c.height for c in cells[i:i + 2]) + 40 for i in range(0, len(cells), 2))), (5, 7, 12))
    draw, y = ImageDraw.Draw(sheet), 0
    for i in range(0, len(cells), 2):
        for k, c in enumerate(cells[i:i + 2]):
            draw.text((k * (W + 20) + 12, y + 20), names[i + k].upper(), font=small, anchor="lm", fill=(170, 170, 178))
            sheet.paste(c, (k * (W + 20), y + 40))
        y += max(c.height for c in cells[i:i + 2]) + 40
    sheet.save(os.path.join(out, "menu_states.png"))
    shutil.rmtree(work, ignore_errors=True)
    print(f"{failed} checks failed")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_menu.py <output folder>")
    asyncio.run(main(sys.argv[1]))
