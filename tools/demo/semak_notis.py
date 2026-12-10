# Python 3, tools/demo/semak_notis.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak notis pulau mcui SEBENAR (mc/ui/mcui/index.html selepas tukar ke gaya launcher + English, 10 Dis 2026):
# setiap keadaan dipacu dengan MC.recv macam kod native (cst, conn, net, players, kill, note_srv, sb_show), dipotong
# jalur atas tengah dan disusun dengan baris rujukan pulau launcher sebenar. Saiz iPhone 13 Pro landskap @3x.
#
#   python3 -I tools/demo/semak_notis.py <folder hasil>
#
# Hasil: notis_sebenar.png (jalur semua keadaan), notis_sebenar_penuh.png (skrin penuh "Searching for server").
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
W, H, SKALA = 844, 390, 3
KLIP = {"x": 172, "y": 0, "width": 500, "height": 48}
PEMAIN = {"srv": "MALAYCITY UJI S1", "me": 0, "p": [
    [0, "Haikal", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0],
    [2, "Siti_Nur", "4ADE80", 42, 41, 0], [3, "Ah_Chong", "FFFFFF", 8, 96, 0]]}


def cst(k, t, s=None):
    d = {"k": k, "t": t}
    if s:
        d["s"] = s
    return ["cst", d]


SAMBUNG = [["conn", 1], ["players", PEMAIN]]
KEADAAN = [
    ("Cari server", [["conn", 0], cst("spin", "Searching for server…")]),
    ("Tiada WiFi", [["conn", 0], cst("err", "No WiFi: join the same WiFi as the laptop")]),
    ("Izin rangkaian", [["conn", 0], cst("warn", "Allow Local Network: Settings > MalayCity")]),
    ("Server tak jawab", [["conn", 0], cst("err", "Server offline")]),
    ("Menyambung", [["conn", 0], cst("spin", "Connecting to server…")]),
    ("Masuk game", [["conn", 0], cst("spin", "Joining the game…")]),
    ("Bersambung", [["conn", 0], cst("ok", "Connected", "MALAYCITY UJI S1")] + SAMBUNG),
    ("Kiraan pemain", SAMBUNG),
    ("Putus", SAMBUNG + [["net", 0], ["conn", 0], cst("spin", "Reconnecting…")]),
    ("Gmx", SAMBUNG + [["net", 2], ["conn", 0], cst("spin", "Server restarting…")]),
    ("Sambung semula", SAMBUNG + [["net", 1]]),
    ("Kau bunuh", SAMBUNG + [["kill", {"k": "Haikal", "kc": "FF2E4D", "v": "Siti_Nur", "vc": "4ADE80", "r": 29, "me": 1}]]),
    ("Kau mati", SAMBUNG + [["kill", {"k": "Ali_Bakar", "kc": "3EE6FF", "v": "Haikal", "vc": "FF2E4D", "r": 24, "me": 2}]]),
    ("PM pemain", SAMBUNG + [["note_srv", json.dumps({"k": "pm", "n": "Ali_Bakar", "t": "jom lepak kat Grove", "r": 1})]]),
    ("Duit", SAMBUNG + [["note_srv", json.dumps({"k": "money", "v": 5000, "t": "Payday"})]]),
    ("Senarai pemain", SAMBUNG + [["sb_show", 1]]),
]


async def halaman(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SKALA)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def utama(keluar):
    os.makedirs(keluar, exist_ok=True)
    kerja = pathlib.Path(tempfile.mkdtemp(prefix="semak_notis_"))
    shutil.copytree(REPO / "mc/ui/mcui", kerja / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", kerja / "launcher/media/fonts")
    laluan = shutil.which("google-chrome") or shutil.which("chromium")
    jalur = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=laluan, headless=True) if laluan else
                         p.chromium.launch(headless=True))
        h = await halaman(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.screenshot(path=str(kerja / "mcui/bg.png"))
        await h.close()
        html = (kerja / "mcui/index.html").read_text(encoding="utf-8")
        # animasi dibekukan (gambar tetap), latar malam
        html = html.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                            "#isl,#isl *{animation-play-state:paused!important}</style>\n</head>", 1)
        (kerja / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (kerja / "mcui/index.html").as_uri()

        h = await halaman(browser, (REPO / "platform/ios/launcher/assets/launcher/index.html").as_uri() + "#main")
        await h.wait_for_timeout(2500)
        await h.evaluate("() => { island('spin', 'Connecting to server…'); }")
        await h.wait_for_timeout(600)
        t = kerja / "rujukan.png"
        await h.screenshot(path=str(t), clip=KLIP)
        jalur.append(("Rujukan: launcher", "rujukan", t))
        await h.close()

        for i, (label, ev) in enumerate(KEADAAN):
            h = await halaman(browser, url)
            for e, d in ev:
                await h.evaluate("([e, d]) => MC.recv(e, d)", [e, d])
            await h.wait_for_timeout(200)
            t = kerja / f"jalur_{i}.png"
            await h.screenshot(path=str(t), clip=KLIP)
            jalur.append((label, "sebenar", t))
            if i == 0:
                await h.screenshot(path=os.path.join(keluar, "notis_sebenar_penuh.png"))
            await h.close()
        await browser.close()

    lw, jw, jh = 900, KLIP["width"] * SKALA, KLIP["height"] * SKALA
    gambar = Image.new("RGB", (lw + jw, jh * len(jalur)), (5, 7, 12))
    lukis = ImageDraw.Draw(gambar)
    fon = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 44)
    for i, (label, jenis, t) in enumerate(jalur):
        y = i * jh
        gambar.paste(Image.open(t), (lw, y))
        lukis.text((40, y + jh // 2), label.upper(), font=fon, anchor="lm",
                   fill=(255, 46, 77) if jenis == "rujukan" else (255, 255, 255))
        lukis.line([(0, y + jh - 1), (lw + jw, y + jh - 1)], fill=(40, 20, 26), width=2)
    gambar.save(os.path.join(keluar, "notis_sebenar.png"))
    shutil.rmtree(kerja, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("guna: semak_notis.py <folder hasil>")
    asyncio.run(utama(sys.argv[1]))
