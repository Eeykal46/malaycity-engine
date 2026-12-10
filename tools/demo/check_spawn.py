# Python 3, tools/demo/check_spawn.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak skrin pilih kelas mcui SEBENAR (S2, mc/ui/mcui/index.html) lawan demo yang user pilih (A2 gaya launcher,
# tools/demo/demo_spawn.html ?v=A3). Setiap keadaan dipacu dengan MC.recv macam kod native (conn, players, spawn,
# note_srv). Saiz iPhone 13 Pro landskap @2x.
#
#   python3 -I tools/demo/check_spawn.py <folder hasil>
#
# Hasil: spawn_sebenar.png (rujukan demo + 4 keadaan sebenar).
import asyncio
import json
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
PLAYERS = {"srv": "MALAYCITY TEST S2", "me": 0, "p": [[0, "Haikal", "FF2E4D", 0, 32, 0]]}
CONNECTED = [["conn", 1], ["players", PLAYERS]]
STATES = [
    ("Actual: screen opened", CONNECTED + [["spawn", {"v": 1, "c": 1, "n": 3, "s": -1}]]),
    ("Actual: class 2, skin 280", CONNECTED + [["spawn", {"v": 1, "c": 2, "n": 3, "s": 280}]]),
    ("Actual: spawn denied", CONNECTED + [["spawn", {"v": 1, "c": 3, "n": 3, "s": 294}],
                                          ["note_srv", json.dumps({"k": "err", "t": "Spawn denied", "ms": 3000})]]),
    ("Actual: after spawn", CONNECTED + [["spawn", {"v": 1, "c": 2, "n": 3, "s": 280}], ["spawn", {"v": 0}]]),
]


async def page(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_spawn_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    image = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        # rujukan: demo pilihan user (A2 gaya launcher)
        h = await page(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=A3")
        t = work / "reference.png"
        await h.screenshot(path=str(t))
        image.append(("Reference: demo A2 (chosen)", t, True))
        await h.close()
        # latar malam + watak sama dengan demo, tanpa butang demo
        h = await page(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg")
        await h.evaluate("() => { const t = document.getElementById('tag'); if (t) t.remove(); }")
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        html = (work / "mcui/index.html").read_text(encoding="utf-8")
        html = html.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                            "#isl,#isl *{animation-play-state:paused!important}</style>\n</head>", 1)
        (work / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (work / "mcui/index.html").as_uri()
        for i, (label, ev) in enumerate(STATES):
            h = await page(browser, url)
            for e, d in ev:
                await h.evaluate("([e, d]) => MC.recv(e, d)", [e, d])
            await h.wait_for_timeout(250)
            t = work / f"actual_{i}.png"
            await h.screenshot(path=str(t))
            image.append((label, t, False))
            await h.close()
        await browser.close()

    gw, gh, lh = W * SCALE, H * SCALE, 70
    canvas = Image.new("RGB", (gw * 2, (gh + lh) * 3), (5, 7, 12))
    draw = ImageDraw.Draw(canvas)
    font = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 38)
    for i, (label, t, reference) in enumerate(image):
        x, y = (i % 2) * gw, (i // 2) * (gh + lh)
        draw.text((x + 24, y + lh // 2), label.upper(), font=font, anchor="lm",
                   fill=(255, 46, 77) if reference else (255, 255, 255))
        canvas.paste(Image.open(t), (x, y + lh))
    canvas.save(os.path.join(out, "spawn_actual.png"))
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_spawn.py <output folder>")
    asyncio.run(main(sys.argv[1]))
