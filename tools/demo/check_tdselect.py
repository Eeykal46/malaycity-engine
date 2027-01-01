# Python 3, tools/demo/check_tdselect.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak mod pilih TextDraw mcui SEBENAR (source/ui/mcui/index.html, S11c gaya C2 yang user setuju 18 Dis 2026) lawan demo
# C2 (tools/demo/demo_tdselect.py, tdselect_C2.png):
#   1. rupa: 5 keadaan demo C2 dipacu MC.recv macam native ("conn", "kp", "tds"), kekunci ESC dari index.html sendiri
#      (demo suntik ESC + CSS); purata beza piksel setiap keadaan;
#   2. tingkah laku dengan window.mcNative palsu: "tds" 1 = setModal(true) + ESC nampak + #tds nampak; sentuhan #tds =
#      td_touch [fasa, x, y] (jari pertama sahaja, gerak sekali setiap frame); ketik teks chat = bar chat (bukan
#      td_touch); ESC = td_cancel; belum spawn / skrin pilih kelas = panel tetap nampak; dialog = panel tersorok, modal
#      kekal; "tds" 0 = semua pulih.
#
#   python3 -I tools/demo/check_tdselect.py <folder hasil>
#
# Hasil: tdselect_check.png (kiri demo C2, kanan mcui sebenar, setiap keadaan) + PASS / FAIL setiap semakan. Keluar 1
# kalau ada yang gagal.
import asyncio
import importlib.util
import json
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageFont, ImageStat
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True  # tiada tools/demo/__pycache__
_spec = importlib.util.spec_from_file_location("demo_tdselect", REPO / "tools/demo/demo_tdselect.py")
demo = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(demo)

W, H, SCALE = demo.W, demo.H, demo.SCALE
JS_TDS_ON = "() => MC.recv('tds', 1)"
# keadaan mcui sebenar: sama dengan demo C2 tetapi ESC datang dari index.html (tiada JS_ESC_ADD / CSS_C2)
REAL_STATES = [
    [demo.JS_KP_ON, JS_TDS_ON],
    [demo.JS_KP_ON, JS_TDS_ON, demo.js_press("#kpOpen")],
    [demo.JS_KP_ON, JS_TDS_ON, demo.JS_KP_OPEN],
    [demo.JS_KP_ON, JS_TDS_ON, demo.JS_KP_OPEN, demo.JS_HOVER],
    [demo.JS_KP_ON, JS_TDS_ON, demo.JS_KP_OPEN, demo.js_press('#kpRow [data-k="esc"]')],
]

MOCK = ("<script>window.__calls=[];window.mcNative={send:function(e,j){__calls.push(['send',e,JSON.parse(j)])},"
        "setModal:function(m){__calls.push(['modal',!!m])},setHots:function(j){__calls.push(['hots',JSON.parse(j)])},"
        "setHot:function(){},showIme:function(){}};</script>\n</head>")

FAILS = []


def check(name, ok, detail=""):
    print(("PASS " if ok else "FAIL ") + name + (": " + detail if detail else ""))
    if not ok:
        FAILS.append(name)


async def calls(h, kind=None):
    c = await h.evaluate("() => window.__calls.splice(0)")
    return [x for x in c if kind is None or x[0] == kind]


async def visible(h, sel):
    return await h.evaluate("(s) => { const e = document.querySelector(s); return !!e && getComputedStyle(e).display"
                            " !== 'none' && !e.classList.contains('hide') && e.getBoundingClientRect().width > 0 }", sel)


async def behaviour(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=1)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.evaluate("() => MC.recv('conn', 1)")
    await calls(h)
    # pemain belum spawn (skrin log masuk biasanya sebelum spawn): panel tersorok sampai mod pilih
    check("key panel hidden before select (not spawned)", not await visible(h, "#kp"))
    await h.evaluate(JS_TDS_ON)
    c = await calls(h)
    check("tds 1: native modal on", ["modal", True] in c, json.dumps(c))
    check("tds 1: body.tds + #tds shown", await h.evaluate("() => document.body.classList.contains('tds')")
          and await visible(h, "#tds"))
    check("tds 1: key panel shown although not spawned", await visible(h, "#kp"))
    check("tds 1: no island notice", not await visible(h, "#isl"))
    check("ESC hidden while the panel is closed", not await visible(h, '#kpRow [data-k="esc"]'))
    await h.click("#kpOpen")
    check("panel opened: ESC right after TAB",
          await h.evaluate("() => { const k = [...document.querySelectorAll('#kpRow .k13')].filter(e =>"
                           " getComputedStyle(e).display !== 'none').map(e => e.dataset.k); return k.join(' ') }")
          == "close tab esc alt h f y n 2")
    await calls(h)
    # sentuhan tempat kosong = td_touch; jari kedua diabaikan; gerak dihantar setiap frame
    await h.mouse.move(487, 188)
    await h.mouse.down()
    await h.mouse.move(470, 230, steps=4)
    await h.wait_for_timeout(120)
    await h.mouse.up()
    c = [x[2] for x in await calls(h, "send") if x[1] == "td_touch"]
    phases = [x[0] for x in c]
    check("touch: down, moves, up as td_touch", phases[:1] == [0] and phases[-1:] == [2] and 1 in phases,
          json.dumps(c))
    check("touch: fractions of the screen", abs(c[0][1] - 487 / W) < 1e-3 and abs(c[0][2] - 188 / H) < 1e-3,
          json.dumps(c[0]))
    await h.evaluate("() => { const t = document.getElementById('tds');"
                     " t.dispatchEvent(new PointerEvent('pointerdown', {pointerId: 5, clientX: 100, clientY: 300,"
                     " bubbles: true, cancelable: true}));"
                     " t.dispatchEvent(new PointerEvent('pointerdown', {pointerId: 6, clientX: 600, clientY: 300,"
                     " bubbles: true, cancelable: true}));"
                     " t.dispatchEvent(new PointerEvent('pointerup', {pointerId: 6, clientX: 600, clientY: 300,"
                     " bubbles: true, cancelable: true}));"
                     " t.dispatchEvent(new PointerEvent('pointercancel', {pointerId: 5, clientX: 100, clientY: 300,"
                     " bubbles: true, cancelable: true})); }")
    c = [x[2] for x in await calls(h, "send") if x[1] == "td_touch"]
    check("second finger ignored, cancel = phase 3", [x[0] for x in c] == [0, 3], json.dumps(c))
    # ketik teks log chat = bar chat (sama kawasan panas macam biasa), bukan td_touch
    await h.evaluate("() => MC.recv('cmsg', {t: 'hello from the server', c: 'FFFFFF'})")
    box = await h.evaluate("() => { const r = document.querySelector('#ch .l').getBoundingClientRect();"
                           " return [r.left + 20, r.top + r.height / 2] }")
    await calls(h)
    await h.mouse.click(box[0], box[1])
    c = await calls(h, "send")
    check("chat text tap opens the chat bar, no td_touch",
          not any(x[1] == "td_touch" for x in c) and await visible(h, "#cb"), json.dumps(c))
    await h.evaluate("() => { document.getElementById('cbIn').blur(); MC.back() }")  # tutup bar chat
    await h.wait_for_timeout(100)
    check("chat bar closed again, key panel back", not await visible(h, "#cb") and await visible(h, "#kp"))
    await calls(h)
    # butang server di belakang baris chat: ketikan milik butang; latar sebesar skrin tak menutup chat
    for boxes, button, name in (([[0, .25, .9, .45]], True, "a TextDraw behind the chat text gets the tap"),
                                ([[0, 0, 1, 1]], False, "a background as big as the screen does not: the chat can still be opened"),
                                ([[.9, .9, 1, 1]], False, "a TextDraw somewhere else neither")):
        await h.evaluate("b => MC.recv('td_boxes', b)", boxes)
        await calls(h)
        await h.mouse.click(box[0], box[1])
        c = [x[2][0] for x in await calls(h, "send") if x[1] == "td_touch"]
        check(name, (c == [0, 2] and not await visible(h, "#cb")) if button else (not c and await visible(h, "#cb")), json.dumps(c))
        await h.evaluate("() => { document.getElementById('cbIn').blur(); MC.back() }")
        await h.wait_for_timeout(100)
        await calls(h)
    await h.evaluate("() => MC.recv('tds', 1)")
    await calls(h)
    # dialog semasa mod pilih: panel tersorok (body.mdl), modal kekal; tutup = panel kembali
    await h.evaluate("() => MC.recv('dlg', {id: 7, st: 0, t: 'Info', m: 'Hello', b1: 'OK', b2: ''})")
    check("dialog during select: key panel hidden", not await visible(h, "#kp"))
    await h.evaluate("() => MC.recv('dlg_hide', null)")
    c = await calls(h, "modal")
    check("dialog closed: key panel back, native modal still on", await visible(h, "#kp") and ["modal", False] not in c,
          json.dumps(c))
    # ESC = td_cancel (C++ balas "tds" 0)
    await h.click('#kpRow [data-k="esc"]')
    c = await calls(h, "send")
    check("ESC sends td_cancel", ["send", "td_cancel", []] in c, json.dumps(c))
    await h.evaluate("() => MC.recv('tds', 0)")
    c = await calls(h)
    check("tds 0: native modal off", ["modal", False] in c, json.dumps(c))
    check("tds 0: ESC + #tds gone, panel hidden again (not spawned)",
          not await visible(h, '#kpRow [data-k="esc"]') and not await visible(h, "#tds") and not await visible(h, "#kp"))
    # skrin pilih kelas (body.spw sorok panel biasa) + mod pilih = panel nampak
    await h.evaluate("() => { MC.recv('spawn', {v: 1, c: 1, n: 3, s: 0}); MC.recv('tds', 1) }")
    check("class selection + select mode: key panel shown", await visible(h, "#kp") and await visible(h, "#spw"))
    await h.evaluate("() => MC.recv('tds', 0)")
    check("class selection after select mode: key panel hidden", not await visible(h, "#kp"))
    # spawn + hidup: panel biasa tanpa ESC
    await h.evaluate("() => { MC.recv('spawn', {v: 0}); MC.recv('kp', 1) }")
    check("spawned, not selecting: panel without ESC", await visible(h, "#kp") and
          not await visible(h, '#kpRow [data-k="esc"]'))
    # putus sambungan semasa mod pilih: mcui pulih sendiri
    await h.evaluate("() => { MC.recv('tds', 1); MC.recv('conn', 0) }")
    check("disconnect clears select mode", not await h.evaluate("() => document.body.classList.contains('tds')"))
    await h.close()


async def shot(browser, url, steps, path):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    await h.evaluate("() => MC.recv('conn', 1)")
    await h.wait_for_timeout(80)
    for js in steps:
        await h.evaluate(js)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(500)
    await h.screenshot(path=str(path))
    await h.close()


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_tdselect_"))
    shutil.copytree(REPO / "source/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    base = (REPO / "source/ui/mcui/index.html").read_text(encoding="utf-8")
    small = ImageFont.truetype(str(REPO / "source/ui/mcui/f/tektur900y.ttf"), 22)
    rows = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await h.goto((REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.evaluate("document.fonts.ready")
        await h.wait_for_timeout(150)
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        demo_page = work / "mcui/demo_c2.html"
        demo_page.write_text(demo.concept_page(base, "C2", None, demo.CSS_C2), encoding="utf-8")
        real_page = work / "mcui/real.html"
        real_page.write_text(demo.concept_page(base, "C2", None, ""), encoding="utf-8")
        for i, ((label, steps), real) in enumerate(zip(demo.STATES_C2, REAL_STATES)):
            a, b = work / f"demo_{i}.png", work / f"real_{i}.png"
            await shot(browser, demo_page.as_uri(), steps, a)
            await shot(browser, real_page.as_uri(), real, b)
            ia, ib = Image.open(a).convert("RGB"), Image.open(b).convert("RGB")
            diff = sum(ImageStat.Stat(ImageChops.difference(ia, ib)).mean) / 3
            check(f"look {label[:40]}", diff < 0.5, f"mean pixel difference {diff:.3f}")
            rows.append((label, ia, ib, diff))
        mock_page = work / "mcui/mock.html"
        mock_page.write_text(base.replace("</head>", MOCK, 1), encoding="utf-8")
        await behaviour(browser, mock_page.as_uri())
        await browser.close()
    lh = 46
    sheet = Image.new("RGB", (W * 2, (H + lh) * len(rows)), (5, 7, 12))
    draw = ImageDraw.Draw(sheet)
    y = 0
    for label, ia, ib, diff in rows:
        draw.text((14, y + lh // 2), f"{label.upper()}  (DEMO LEFT, MCUI RIGHT, DIFF {diff:.3f})", font=small,
                  anchor="lm", fill=(170, 170, 178))
        sheet.paste(ia.resize((W, H), Image.LANCZOS), (0, y + lh))
        sheet.paste(ib.resize((W, H), Image.LANCZOS), (W, y + lh))
        y += H + lh
    sheet.save(os.path.join(out, "tdselect_check.png"))
    shutil.rmtree(work, ignore_errors=True)
    print(f"{len(FAILS)} failed" + (": " + ", ".join(FAILS) if FAILS else ""))
    return 1 if FAILS else 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_tdselect.py <output folder>")
    sys.exit(asyncio.run(main(sys.argv[1])))
