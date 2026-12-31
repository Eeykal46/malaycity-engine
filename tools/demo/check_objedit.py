# Python 3, tools/demo/check_objedit.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak UI editor objek mcui SEBENAR (source/ui/mcui/index.html, S13 gaya A pilihan user 22 Dis 2026) lawan demo
# (tools/demo/demo_objedit.html ?v=A). Pemegang X / Y / Z + kurungan dilukis GTA, disemak tools/objedit_check/check.py.
#   1. rupa: bar bawah + pil nilai 3 keadaan demo (alih X, putar Z, skala Z) dipacu MC.recv macam native, atas dunia demo
#      yang sama; purata beza piksel dalam kawasan bar + pil;
#   2. tingkah laku dengan window.mcNative palsu: bukan modal, kawasan panas = bar sahaja (seret tempat kosong ke GTA),
#      baris chat panjang tak halang tengah skrin, butang = oe_btn 0-4, SCALE objek dilekat sahaja, dialog / chat / skrin
#      kelas sorok bar, panel kerusi G tersorok, ESC mod pilih objek = so_cancel (sebelum spawn juga), putus = semua tutup.
#
#   python3 -I tools/demo/check_objedit.py <folder hasil>
#
# Hasil: objedit_ui_check.png (kiri demo, kanan mcui sebenar) + PASS / FAIL setiap semakan. Keluar 1 kalau ada yang gagal.
import asyncio
import json
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageFont, ImageStat
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
STATES = [  # label, keadaan demo ?s=, mesej C++
    ("Move, X handle dragged", 1, [("oe", {"m": 0, "a": 0}), ("oev", "MOVE X|+0.85 m")]),
    ("Rotate, Z handle dragged", 2, [("oe", {"m": 1, "a": 0}), ("oev", "ROTATE Z|41.3\u00b0")]),
    ("Object on the player, scale Z", 3, [("oe", {"m": 2, "a": 1}), ("oev", "SCALE Z|1.20")]),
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
                            " !== 'none' && e.getBoundingClientRect().width > 0 }", sel)


async def recv(h, *messages):
    for event, data in messages:
        await h.evaluate("([e, d]) => MC.recv(e, d)", [event, data])


def inside(hots, x, y):
    # titik skrin kena kawasan panas terakhir yang dihantar ke native? (true = WebView, false = GTA)
    return any(r[0] <= x / W < r[0] + r[2] and r[1] <= y / H < r[1] + r[3] for r in hots)


async def last_hots(h):
    c = await calls(h, "hots")
    return c[-1][1] if c else []


async def behaviour(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=1)
    h.on("pageerror", lambda e: check("page error", False, str(e)))
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await recv(h, ("conn", 1), ("spawn", {"v": 0}), ("kp", 1))
    for i in range(9):
        await recv(h, ("cmsg", {"t": f"{i} a long line from the server that reaches far beyond the middle of the screen, ok",
                                "c": "FFFFFF"}))
    hots = await last_hots(h)
    check("chat text is hot in the middle before editing", inside(hots, 420, 130), json.dumps(hots))
    check("no bar before the server opens the editor", not await visible(h, "#oeB"))
    await recv(h, ("oe", {"m": 0, "a": 0}))
    c = await calls(h)
    check("editor open is not a modal (camera + stick stay with GTA)", not any(x[0] == "modal" for x in c), json.dumps(c))
    hots = [x for x in c if x[0] == "hots"][-1][1]
    check("bar shown: CANCEL MOVE ROTATE SAVE", await visible(h, "#oeB") and await h.evaluate(
        "() => [...document.querySelectorAll('#oeB .b')].filter(e => getComputedStyle(e).display !== 'none')"
        ".map(e => e.textContent).join(' ')") == "CANCEL MOVE ROTATE SAVE")
    check("value pill hidden until a handle is dragged", not await visible(h, "#oeV"))
    check("hot: bar buttons + captions", inside(hots, 422, 344) and inside(hots, 330, 374), json.dumps(hots))
    check("not hot: handles in the middle, left stick, right side", not any(
        inside(hots, x, y) for x, y in ((420, 130), (420, 215), (106, 298), (700, 250), (600, 344))), json.dumps(hots))
    check("not hot: chat lines right of a third of the screen, left part still opens the chat",
          inside(hots, 200, 130) and not inside(hots, 300, 130), json.dumps(hots))
    for sel, n in (('[data-n="1"]', 1), ('[data-n="2"]', 2), ('[data-n="0"]', 0), ('[data-n="4"]', 4)):
        await h.click("#oeB " + sel)
        c = await calls(h, "send")
        check(f"button {n} sends oe_btn [{n}]", c == [["send", "oe_btn", [n]]], json.dumps(c))
    # jurang antara butang + teks bawah butang = butang terdekat (tiada sentuhan sia-sia)
    box = await h.evaluate("() => { const r = document.querySelector('#oeB [data-n=\"2\"]').getBoundingClientRect();"
                           " return [r.left, r.top, r.width, r.height] }")
    await h.mouse.click(box[0] - 6, box[1] + 20)
    await h.mouse.click(box[0] + 22, box[1] + 52)
    c = [x[2] for x in await calls(h, "send")]
    check("gap left of ROTATE and its caption press ROTATE", c == [[2], [2]], json.dumps(c))
    await recv(h, ("oe", {"m": 1, "a": 0}))
    check("rotate mode: only ROTATE + SAVE are red", await h.evaluate(
        "() => [...document.querySelectorAll('#oeB .b.on .c')].map(e => e.textContent).join(' ')") == "ROTATE SAVE")
    await recv(h, ("oev", "ROTATE Z|41.3\u00b0"))
    check("value pill shows the axis and the value", await visible(h, "#oeV")
          and await h.evaluate("() => document.getElementById('oeV').textContent") == "ROTATE Z41.3\u00b0")
    await recv(h, ("oev", ""))
    check("value pill hides when the finger is lifted", not await visible(h, "#oeV"))
    await recv(h, ("oe", {"m": 0, "a": 1}))
    check("object on the player: SCALE is there", await visible(h, "#oeSc"))
    await h.click('#oeB [data-n="3"]')
    c = await calls(h, "send")
    check("SCALE sends oe_btn [3]", c == [["send", "oe_btn", [3]]], json.dumps(c))
    # panel kerusi G tersorok semasa edit
    await recv(h, ("gp", {"id": 3, "n": "Infernus", "s": 2, "f": 1, "d": 1, "t": 0, "near": 1, "e": 0, "ep": 0}))
    check("passenger seat button hidden while editing", not await visible(h, "#pb"))
    # dialog, bar chat, skrin pilih kelas: bar tersorok, kembali lepas ditutup
    await recv(h, ("dlg", {"id": 7, "st": 0, "t": "Info", "m": "Hello", "b1": "OK", "b2": ""}))
    check("dialog hides the bar", not await visible(h, "#oeB"))
    await recv(h, ("dlg_hide", None))
    check("dialog closed: bar is back", await visible(h, "#oeB"))
    await recv(h, ("spawn", {"v": 1, "c": 1, "n": 3, "s": 0}))
    check("class selection hides the bar", not await visible(h, "#oeB"))
    await recv(h, ("spawn", {"v": 0}))
    await calls(h)
    await h.evaluate("() => MC.back()")
    c = await calls(h, "send")
    check("back key cancels the edit", c == [["send", "oe_btn", [0]]], json.dumps(c))
    await recv(h, ("oe", 0))
    hots = await last_hots(h)
    check("editor closed: bar gone, chat fully hot again", not await visible(h, "#oeB") and inside(hots, 420, 130)
          and not inside(hots, 422, 344), json.dumps(hots))
    # mod pilih objek: tiada notis, tiada modal; ESC dalam panel kekunci
    await recv(h, ("gp", None), ("so", 1))
    c = await calls(h)
    check("select mode is not a modal", not any(x[0] == "modal" for x in c), json.dumps(c))
    check("select mode: no island notice, no bar", not await visible(h, "#oeB")
          and "select" not in (await h.evaluate("() => document.getElementById('isl').textContent")).lower())
    check("ESC hidden while the key panel is closed", not await visible(h, '#kpRow [data-k="esc"]'))
    await h.click("#kpOpen")
    check("key panel opened: ESC is there", await visible(h, '#kpRow [data-k="esc"]'))
    await calls(h)
    await h.click('#kpRow [data-k="esc"]')
    c = await calls(h, "send")
    check("ESC sends so_cancel only", c == [["send", "so_cancel", []]], json.dumps(c))
    await recv(h, ("tds", 1))
    await calls(h)
    await h.click('#kpRow [data-k="esc"]')
    c = await calls(h, "send")
    check("TextDraw select on too: ESC leaves both", c == [["send", "td_cancel", []], ["send", "so_cancel", []]],
          json.dumps(c))
    await recv(h, ("tds", 0), ("so", 0))
    check("select mode off: ESC gone", not await visible(h, '#kpRow [data-k="esc"]'))
    # belum spawn / skrin pilih kelas: panel (ESC) tetap boleh dicapai
    await recv(h, ("kp", 0), ("so", 1))
    check("not spawned: key panel shown for ESC", await visible(h, "#kp"))
    await recv(h, ("spawn", {"v": 1, "c": 1, "n": 3, "s": 0}))
    hots = await last_hots(h)
    kp = await h.evaluate("() => { const r = document.getElementById('kp').getBoundingClientRect();"
                          " return [r.left + r.width / 2, r.top + r.height / 2] }")
    check("class selection: key panel shown and hot", await visible(h, "#kp") and inside(hots, *kp), json.dumps(hots))
    await recv(h, ("spawn", {"v": 0}), ("oe", {"m": 0, "a": 0}), ("conn", 0))
    check("disconnect closes the editor and select mode", not await visible(h, "#oeB")
          and await h.evaluate("() => document.body.className.split(' ').filter(c => c === 'so' || c === 'oed').length") == 0)
    await h.close()


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_objedit_"))
    shutil.copytree(REPO / "source/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    base = (REPO / "source/ui/mcui/index.html").read_text(encoding="utf-8")
    small = ImageFont.truetype(str(REPO / "source/ui/mcui/f/tektur900y.ttf"), 22)
    rows = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        demo = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        for i, (label, s, messages) in enumerate(STATES):
            await demo.goto((REPO / "tools/demo/demo_objedit.html").as_uri() + f"?v=A&s={s}")
            await demo.evaluate("document.fonts.ready")
            await demo.wait_for_timeout(150)
            # jari contoh demo menutup pemegang, bukan bar; latar dunia yang sama dipakai untuk mcui
            await demo.evaluate("() => document.querySelectorAll('.tch').forEach(e => e.remove())")
            a, b = work / f"demo_{i}.png", work / f"real_{i}.png"
            await demo.screenshot(path=str(a))
            await demo.evaluate("() => document.querySelectorAll('.b,.val,.isl').forEach(e => e.remove())")
            await demo.screenshot(path=str(work / f"mcui/bg_{i}.png"))
            page = work / f"mcui/real_{i}.html"
            page.write_text(base.replace("</head>", "<style>html{background:#05070c url(bg_%d.png) 0 0/100%% 100%% no-repeat"
                                         "!important}*{animation-play-state:paused!important}</style>\n</head>" % i, 1),
                            encoding="utf-8")
            h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
            await h.goto(page.as_uri())
            await h.evaluate("document.fonts.ready")
            await recv(h, ("conn", 1), *messages)
            await h.evaluate("document.fonts.ready")
            await h.wait_for_timeout(400)
            await h.screenshot(path=str(b))
            rects = await h.evaluate("() => ['oeB', 'oeV'].map(i => { const r = document.getElementById(i)"
                                     ".getBoundingClientRect(); return [r.left, r.top, r.right, r.bottom] })")
            await h.close()
            ia, ib = Image.open(a).convert("RGB"), Image.open(b).convert("RGB")
            for name, (x0, y0, x1, y1) in zip(("bar", "pill"), rects):
                box = [int(v * SCALE) for v in ((x0 - 12, y0 - 8, x1 + 12, y1 + 18) if name == "bar" else
                                                (x0 - 4, y0 - 4, x1 + 4, y1 + 4))]
                d = sum(ImageStat.Stat(ImageChops.difference(ia.crop(box), ib.crop(box))).mean) / 3
                check(f"look {name}: {label}", d < 0.5, f"mean pixel difference {d:.3f}")
            rows.append((label, ia, ib))
        await demo.close()
        mock_page = work / "mcui/mock.html"
        mock_page.write_text(base.replace("</head>", MOCK, 1), encoding="utf-8")
        await behaviour(browser, mock_page.as_uri())
        await browser.close()
    lh = 46
    sheet = Image.new("RGB", (W * 2, (H + lh) * len(rows)), (5, 7, 12))
    draw = ImageDraw.Draw(sheet)
    for i, (label, ia, ib) in enumerate(rows):
        y = i * (H + lh)
        draw.text((14, y + lh // 2), f"{label.upper()}  (DEMO LEFT, MCUI RIGHT)", font=small, anchor="lm",
                  fill=(170, 170, 178))
        sheet.paste(ia.resize((W, H), Image.LANCZOS), (0, y + lh))
        sheet.paste(ib.resize((W, H), Image.LANCZOS), (W, y + lh))
    sheet.save(os.path.join(out, "objedit_ui_check.png"))
    shutil.rmtree(work, ignore_errors=True)
    print(f"{len(FAILS)} failed" + (": " + ", ".join(FAILS) if FAILS else ""))
    return 1 if FAILS else 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_objedit.py <output folder>")
    sys.exit(asyncio.run(main(sys.argv[1])))
