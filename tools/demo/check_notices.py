# Python 3, tools/demo/check_notices.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak notis pulau mcui SEBENAR (mc/ui/mcui/index.html selepas tukar ke gaya launcher + English, 10 Dis 2026):
# setiap keadaan dipacu dengan MC.recv macam kod native (cst, conn, net, players, kill, note_srv, sb_show), dipotong
# jalur atas tengah dan disusun dengan baris rujukan pulau launcher sebenar. Saiz iPhone 13 Pro landskap @3x.
#
#   python3 -I tools/demo/check_notices.py <folder hasil>
#
# Hasil: notices_actual.png (jalur semua keadaan), notices_actual_full.png (skrin penuh "Searching for server").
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
W, H, SCALE = 844, 390, 3
CLIP = {"x": 172, "y": 0, "width": 500, "height": 48}
PLAYERS = {"srv": "MALAYCITY TEST S1", "me": 0, "p": [
    [0, "Haikal", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0],
    [2, "Siti_Nur", "4ADE80", 42, 41, 0], [3, "Ah_Chong", "FFFFFF", 8, 96, 0]]}


def cst(k, t, s=None):
    d = {"k": k, "t": t}
    if s:
        d["s"] = s
    return ["cst", d]


CONNECTED = [["conn", 1], ["players", PLAYERS]]
STATES = [
    ("Server search", [["conn", 0], cst("spin", "Searching for server…")]),
    ("No WiFi", [["conn", 0], cst("err", "No WiFi: join the same WiFi as the laptop")]),
    ("Network permission", [["conn", 0], cst("warn", "Allow Local Network: Settings > MalayCity")]),
    ("Server not responding", [["conn", 0], cst("err", "Server offline")]),
    ("Connecting", [["conn", 0], cst("spin", "Connecting to server…")]),
    ("Joining game", [["conn", 0], cst("spin", "Joining the game…")]),
    ("Connected", [["conn", 0], cst("ok", "Connected", "MALAYCITY TEST S1")] + CONNECTED),
    ("Player count", CONNECTED),
    ("Disconnected", CONNECTED + [["net", 0], ["conn", 0], cst("spin", "Reconnecting…")]),
    ("Gmx", CONNECTED + [["net", 2], ["conn", 0], cst("spin", "Server restarting…")]),
    ("Reconnected", CONNECTED + [["net", 1]]),
    ("You killed", CONNECTED + [["kill", {"k": "Haikal", "kc": "FF2E4D", "v": "Siti_Nur", "vc": "4ADE80", "r": 29, "me": 1}]]),
    ("You died", CONNECTED + [["kill", {"k": "Ali_Bakar", "kc": "3EE6FF", "v": "Haikal", "vc": "FF2E4D", "r": 24, "me": 2}]]),
    ("Player PM", CONNECTED + [["note_srv", json.dumps({"k": "pm", "n": "Ali_Bakar", "t": "meet me at Grove", "r": 1})]]),
    ("Money", CONNECTED + [["note_srv", json.dumps({"k": "money", "v": 5000, "t": "Payday"})]]),
    ("Player list", CONNECTED + [["sb_show", 1]]),
]


async def page(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_notices_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    strips = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await page(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        html = (work / "mcui/index.html").read_text(encoding="utf-8")
        # animasi dibekukan (gambar tetap), latar malam
        html = html.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                            "#isl,#isl *{animation-play-state:paused!important}</style>\n</head>", 1)
        (work / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (work / "mcui/index.html").as_uri()

        h = await page(browser, (REPO / "platform/ios/launcher/assets/launcher/index.html").as_uri() + "#main")
        await h.wait_for_timeout(2500)
        await h.evaluate("() => { island('spin', 'Connecting to server…'); }")
        await h.wait_for_timeout(600)
        t = work / "reference.png"
        await h.screenshot(path=str(t), clip=CLIP)
        strips.append(("Reference: launcher", "reference", t))
        await h.close()

        for i, (label, ev) in enumerate(STATES):
            h = await page(browser, url)
            for e, d in ev:
                await h.evaluate("([e, d]) => MC.recv(e, d)", [e, d])
            await h.wait_for_timeout(200)
            t = work / f"strip_{i}.png"
            await h.screenshot(path=str(t), clip=CLIP)
            strips.append((label, "actual", t))
            if i == 0:
                await h.screenshot(path=os.path.join(out, "notices_actual_full.png"))
            await h.close()
        await browser.close()

    lw, jw, jh = 900, CLIP["width"] * SCALE, CLIP["height"] * SCALE
    image = Image.new("RGB", (lw + jw, jh * len(strips)), (5, 7, 12))
    draw = ImageDraw.Draw(image)
    font = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 44)
    for i, (label, kind, t) in enumerate(strips):
        y = i * jh
        image.paste(Image.open(t), (lw, y))
        draw.text((40, y + jh // 2), label.upper(), font=font, anchor="lm",
                   fill=(255, 46, 77) if kind == "reference" else (255, 255, 255))
        draw.line([(0, y + jh - 1), (lw + jw, y + jh - 1)], fill=(40, 20, 26), width=2)
    image.save(os.path.join(out, "notices_actual.png"))
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_notices.py <output folder>")
    asyncio.run(main(sys.argv[1]))
