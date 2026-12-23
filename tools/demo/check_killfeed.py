# Python 3, tools/demo/check_killfeed.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak kill feed mcui SEBENAR (mc/ui/mcui/index.html #kf, gaya A yang user pilih 4 Dis 2026 untuk app lama dan 17 Dis
# untuk S9c, tanpa notifikasi pulau atas: baris serong gelap, garis merah serong kanan, ikon senjata fon SA-MP
# gtaweap3.ttf, nama warna pemain). Dipacu macam kod native S9c: MC.recv('wfont', base64 fon) kemudian
# MC.recv('kill', {k, kc, v, vc, r, me}) (RPC 55 SendDeathMessage). Saiz iPhone 13 Pro landskap.
#
#   python3 -I tools/demo/check_killfeed.py <folder hasil> [gtaweap3.ttf]
#
# gtaweap3.ttf (fon ikon senjata SA-MP) TAK masuk repo (fail SA-MP): beri laluan fail tempatan untuk gambar dengan ikon.
# Tanpa fon: gambar tunjuk rupa bila data tiada fon (nama senjata pendek ganti ikon).
# Hasil: killfeed_actual.png (atas: dengan fon, 2 keadaan; bawah: tanpa fon) + PASS / FAIL: 5 bunuh berturut = 3 baris
# terbaru nampak penuh, habis di atas 63% tinggi (24 Dis: kill feed bermula di bawah log chat; butang TALK M5 letak di bawah tu).
# Keluar 1 kalau gagal.
import asyncio
import base64
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
PLAYERS = {"srv": "MALAYCITY TEST S9", "me": 0, "p": [
    [0, "Haikal", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0],
    [2, "Siti_Nur", "4ADE80", 42, 41, 0], [3, "Ah_Chong", "FFFFFF", 8, 96, 0]]}
CONNECTED = [["conn", 1], ["players", PLAYERS]]


def kill(k, kc, v, vc, r, me=0):
    return ["kill", {"k": k, "kc": kc, "v": v, "vc": vc, "r": r, "me": me}]


STATES = [
    ("Kills: M4, drowned, you killed (Deagle)", CONNECTED + [
        kill("Ali_Bakar", "3EE6FF", "Siti_Nur", "4ADE80", 31),
        kill("", "FFFFFF", "Ah_Chong", "FFFFFF", 53),
        kill("Haikal", "FF2E4D", "Ali_Bakar", "3EE6FF", 24, 1)]),
    ("Join / leave icons (200 / 201), you died (MP5)", CONNECTED + [
        kill("", "FFFFFF", "Ah_Chong", "FFFFFF", 200),
        kill("", "FFFFFF", "Siti_Nur", "4ADE80", 201),
        kill("Ali_Bakar", "3EE6FF", "Haikal", "FF2E4D", 29, 2)]),
]


async def shot(browser, url, events, path, font_b64=None):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    if font_b64:
        await h.evaluate("(b) => MC.recv('wfont', b)", font_b64)
        await h.wait_for_function("document.fonts.check('20px McWeap')", timeout=5000)
    for e, d in events:
        await h.evaluate("([e, d]) => MC.recv(e, d)", [e, d])
        await h.wait_for_timeout(60)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(700)
    await h.screenshot(path=str(path))
    await h.close()


async def rows_visible(browser, url, height):
    # 5 bunuh serentak pada tinggi skrin ni: baris (teks, nampak penuh dalam #kf) + bawah kotak dalam % tinggi
    h = await browser.new_page(viewport={"width": W, "height": height})
    await h.goto(url)
    await h.evaluate("() => { MC.recv('conn', 1); for (let i = 1; i <= 5; i++)"
                     " MC.recv('kill', {k: 'Killer' + i, kc: '33CCFF', v: 'Victim' + i, vc: 'FFFFFF', r: 31, me: 0}) }")
    await h.wait_for_timeout(100)
    rows, bottom = await h.evaluate(
        "() => { const f = document.getElementById('kf').getBoundingClientRect(); return [[...document.querySelectorAll("
        "'#kf .kfp')].map(e => { const r = e.getBoundingClientRect(); return [e.firstChild.textContent, r.top >= f.top"
        " - .5 && r.bottom <= f.bottom + .5] }), f.bottom / innerHeight] }")
    await h.close()
    return rows, bottom


async def main(out, weapon_font):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_killfeed_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    shots = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await h.goto((REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.evaluate("document.fonts.ready")
        await h.wait_for_timeout(150)
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        html = (work / "mcui/index.html").read_text(encoding="utf-8")
        html = html.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                            "#isl,#isl *{animation-play-state:paused!important}</style>\n</head>", 1)
        (work / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (work / "mcui/index.html").as_uri()
        variants = []
        if weapon_font:
            variants.append(("with the SA-MP weapon font", True))
        variants.append(("without the font (data has no gtaweap3.ttf)", False))
        failed = 0
        for height in (390, 360):
            rows, bottom = await rows_visible(browser, url, height)
            ok = rows == [["Killer3", True], ["Killer4", True], ["Killer5", True]] and bottom < 0.63
            failed += not ok
            print(("PASS" if ok else "FAIL") + f" 5 kills, screen height {height}: {rows}, box ends at {bottom:.1%}")
        font_b64 = base64.b64encode(pathlib.Path(weapon_font).read_bytes()).decode("ascii") if weapon_font else None
        for name, with_font in variants:
            states = STATES if with_font else STATES[:1]
            for i, (label, events) in enumerate(states):
                t = work / f"{int(with_font)}_{i}.png"
                await shot(browser, url, events, t, font_b64 if with_font else None)
                shots.append((f"{label} · {name}", t))
        await browser.close()

    lh = 70
    image = Image.new("RGB", (W * SCALE, (H * SCALE + lh) * len(shots)), (5, 7, 12))
    draw = ImageDraw.Draw(image)
    font = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 30)
    for i, (label, t) in enumerate(shots):
        y = i * (H * SCALE + lh)
        draw.text((24, y + lh // 2), label.upper(), font=font, anchor="lm", fill=(255, 255, 255))
        image.paste(Image.open(t).convert("RGB"), (0, y + lh))
    image.save(os.path.join(out, "killfeed_actual.png"))
    shutil.rmtree(work, ignore_errors=True)
    return 1 if failed else 0


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit("usage: check_killfeed.py <output folder> [gtaweap3.ttf]")
    sys.exit(asyncio.run(main(sys.argv[1], sys.argv[2] if len(sys.argv) == 3 else None)))
