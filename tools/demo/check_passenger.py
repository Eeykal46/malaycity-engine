# Python 3, tools/demo/check_passenger.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak butang penumpang mcui SEBENAR (source/ui/mcui/index.html #pb, S6c) lawan demo yang user pilih (tools/demo/demo_g2.html ?c=2,
# 31 Dis 2026).
#   1. rupa: atas latar yang sama, di tempat yang C++ hantar untuk iPhone 844 x 390; purata beza piksel dalam petak butang;
#   2. tingkah laku dengan window.mcNative palsu: kawasan panas = butang sahaja bila nampak, tekan = "pseat" sekali + warna tekan
#      butang GTA (153, 204, 153), null = hilang, ikut tempat baru, tersorok bila chat / dialog / senarai pemain / pilih kelas / editor
#      objek / pilih TextDraw terbuka, putus = hilang, tiada di PC.
#
#   python3 -I tools/demo/check_passenger.py <folder hasil>
#
# Hasil: passenger_ui_check.png (kiri demo, kanan mcui sebenar) + PASS / FAIL setiap semakan. Keluar 1 kalau ada yang gagal.
import asyncio
import io
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageChops, ImageStat
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 3
PLACE = [528 / 640, 246 / 448, 20.5 / 640]  # kiri butang kereta GTA (607 - 26 unit takuk - 53)
MOCK = ("<script>window.__calls=[];window.mcNative={send:function(e,j){__calls.push(['send',e])},setModal:function(){},"
        "setHots:function(j){window.__hots=JSON.parse(j)},setHot:function(){},showIme:function(){}};</script>\n</head>")
FAILS = []


def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name + (": " + detail if detail else ""))
    if not ok:
        FAILS.append(name)


async def recv(h, event, data):
    await h.evaluate("([e, d]) => MC.recv(e, d)", [event, data])


async def shown(h):
    return await h.evaluate("() => { const s = getComputedStyle(document.querySelector('#pb')); return s.display !== 'none' && +s.opacity > .95 }")


async def hot(h, x, y):  # titik skrin milik WebView (true) atau GTA (false)?
    await h.wait_for_timeout(60)
    return await h.evaluate("([x, y]) => (window.__hots || []).some(r => r[0] <= x && x < r[0] + r[2] && r[1] <= y && y < r[1] + r[3])", [x, y])


async def look(browser, url, folder, out):
    ground = folder / "ground.png"
    Image.effect_noise((W, H), 30).convert("RGB").save(ground)
    size = {"viewport": {"width": W, "height": H}, "device_scale_factor": SCALE}
    demo, real = await browser.new_page(**size), await browser.new_page(**size)
    await demo.goto((REPO / "tools/demo/demo_g2.html").as_uri() + "?c=2&bg=" + ground.as_uri())
    await real.goto(url)
    await real.add_style_tag(content=f"html{{background:url({ground.as_uri()}) 0 0/{W}px {H}px!important}}")
    await recv(real, "conn", 1)
    await recv(real, "pb", PLACE)
    await real.wait_for_timeout(700)
    x, y, r = PLACE[0] * W, PLACE[1] * H, PLACE[2] * W + 3
    box = tuple(round(v * SCALE) for v in (x - r, y - r, x + r, y + r))
    a, b = [Image.open(io.BytesIO(await p.screenshot())).convert("RGB").crop(box) for p in (demo, real)]
    difference = sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3
    pair = Image.new("RGB", (a.width * 2 + 10, a.height), (255, 255, 255))
    pair.paste(a, (0, 0))
    pair.paste(b, (a.width + 10, 0))
    pair.save(out / "passenger_ui_check.png")
    check("looks like the chosen demo", difference < 3.0, f"average difference {difference:.2f} of 255")
    await demo.close()
    await real.close()


async def behaviour(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, has_touch=True)
    h.on("pageerror", lambda e: check("page error", False, str(e)))
    await h.goto(url)
    await recv(h, "conn", 1)
    await recv(h, "kp", 1)
    x, y = PLACE[0], PLACE[1]
    check("no vehicle: nothing on the screen, the touch is GTA's", not await shown(h) and not await hot(h, x, y))
    await recv(h, "pb", PLACE)
    await h.wait_for_timeout(500)
    check("near a vehicle: the button is there and takes the touch", await shown(h) and await hot(h, x, y))
    check("the touch beside it is GTA's", not await hot(h, x + PLACE[2] * 1.5, y) and not await hot(h, x - PLACE[2] * 1.5, y))
    await h.evaluate("window.__calls.splice(0)")
    point = {"clientX": x * W, "clientY": y * H, "pointerId": 5, "pointerType": "touch", "bubbles": True, "cancelable": True}
    down = "([t, d]) => document.querySelector('#pb').dispatchEvent(new PointerEvent(t, d))"
    await h.evaluate(down, ["pointerdown", point])
    pressed = await h.evaluate("() => getComputedStyle(document.querySelector('#pb img')).filter")
    await h.evaluate(down, ["pointerup", point])
    after = await h.evaluate("() => getComputedStyle(document.querySelector('#pb img')).filter")
    sent = [c for c in await h.evaluate("window.__calls") if c[1] == "pseat"]
    check("one press = one pseat", len(sent) == 1, str(sent))
    check("pressed: GTA's green tint, then white again", "sepia" in pressed and "sepia" not in after, pressed)
    await recv(h, "pb", [0.9, 0.3, PLACE[2]])
    check("it follows GTA's car button to another place", await hot(h, 0.9, 0.3) and not await hot(h, x, y))
    await recv(h, "pb", PLACE)
    dialog = {"id": 1, "st": 0, "t": "Rules", "m": "text", "b1": "OK", "b2": ""}
    for name, on, off in (("chat bar", ("chat", 0), None), ("dialog", ("dlg", dialog), None), ("player list", ("sb_show", 1), None),
                          ("TextDraw selection", ("tds", 1), ("tds", 0)), ("object editor", ("oe", {"m": 0, "a": 0}), ("oe", 0)),
                          ("class selection", ("spawn", {"v": 1, "c": 0, "n": 3, "s": 7}), ("spawn", {"v": 0}))):
        await recv(h, *on)
        await h.wait_for_timeout(400)
        hidden = not await shown(h)
        if off:
            await recv(h, *off)
        else:
            await h.evaluate("MC.back()")  # butang Kembali Android / ESC PC
        await h.wait_for_timeout(500)
        back = await shown(h)
        check(f"{name} open: hidden, closed: back", hidden and back, f"hidden {hidden}, back {back}")
    await recv(h, "pb", None)
    await h.wait_for_timeout(500)
    check("away from the vehicle: gone, the touch is GTA's", not await shown(h) and not await hot(h, x, y))
    await recv(h, "pb", PLACE)
    await recv(h, "reset", None)
    await h.wait_for_timeout(500)
    check("left the server: gone", not await shown(h))
    await h.close()
    pc = await browser.new_page(viewport={"width": 1280, "height": 720})
    await pc.goto(url + "?pc=1")
    await recv(pc, "conn", 1)
    await recv(pc, "pb", PLACE)
    await pc.wait_for_timeout(500)
    check("PC: no button (the G key does it)", not await shown(pc))
    await pc.close()


async def main(out):
    out = pathlib.Path(out)
    os.makedirs(out, exist_ok=True)
    folder = pathlib.Path(tempfile.mkdtemp(prefix="check_passenger_"))
    shutil.copytree(REPO / "source/ui/mcui", folder / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media", folder / "launcher/media")
    page = folder / "mcui/check.html"
    page.write_text((REPO / "source/ui/mcui/index.html").read_text(encoding="utf-8").replace("</head>", MOCK, 1), encoding="utf-8")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await p.chromium.launch(executable_path=path, args=["--allow-file-access-from-files"])
        await look(browser, page.as_uri(), folder, out)
        await behaviour(browser, page.as_uri())
        await browser.close()
    print(f"{len(FAILS)} failed")
    return 1 if FAILS else 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_passenger.py <output folder>")
    sys.exit(asyncio.run(main(sys.argv[1])))
