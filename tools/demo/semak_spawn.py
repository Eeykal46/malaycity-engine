# Python 3, tools/demo/semak_spawn.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak skrin pilih kelas mcui SEBENAR (S2, mc/ui/mcui/index.html) lawan demo yang user pilih (A2 gaya launcher,
# tools/demo/demo_spawn.html ?v=A3). Setiap keadaan dipacu dengan MC.recv macam kod native (conn, players, spawn,
# note_srv). Saiz iPhone 13 Pro landskap @2x.
#
#   python3 -I tools/demo/semak_spawn.py <folder hasil>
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
W, H, SKALA = 844, 390, 2
PEMAIN = {"srv": "MALAYCITY UJI S2", "me": 0, "p": [[0, "Haikal", "FF2E4D", 0, 32, 0]]}
SAMBUNG = [["conn", 1], ["players", PEMAIN]]
KEADAAN = [
    ("Sebenar: skrin dibuka", SAMBUNG + [["spawn", {"v": 1, "c": 1, "n": 3, "s": -1}]]),
    ("Sebenar: kelas 2, skin 280", SAMBUNG + [["spawn", {"v": 1, "c": 2, "n": 3, "s": 280}]]),
    ("Sebenar: spawn ditolak", SAMBUNG + [["spawn", {"v": 1, "c": 3, "n": 3, "s": 294}],
                                          ["note_srv", json.dumps({"k": "err", "t": "Spawn denied", "ms": 3000})]]),
    ("Sebenar: lepas spawn", SAMBUNG + [["spawn", {"v": 1, "c": 2, "n": 3, "s": 280}], ["spawn", {"v": 0}]]),
]


async def halaman(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SKALA)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def utama(keluar):
    os.makedirs(keluar, exist_ok=True)
    kerja = pathlib.Path(tempfile.mkdtemp(prefix="semak_spawn_"))
    shutil.copytree(REPO / "mc/ui/mcui", kerja / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", kerja / "launcher/media/fonts")
    laluan = shutil.which("google-chrome") or shutil.which("chromium")
    gambar = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=laluan, headless=True) if laluan else
                         p.chromium.launch(headless=True))
        # rujukan: demo pilihan user (A2 gaya launcher)
        h = await halaman(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=A3")
        t = kerja / "rujukan.png"
        await h.screenshot(path=str(t))
        gambar.append(("Rujukan: demo A2 (pilihan)", t, True))
        await h.close()
        # latar malam + watak sama dengan demo, tanpa butang demo
        h = await halaman(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg")
        await h.evaluate("() => { const t = document.getElementById('tag'); if (t) t.remove(); }")
        await h.screenshot(path=str(kerja / "mcui/bg.png"))
        await h.close()
        html = (kerja / "mcui/index.html").read_text(encoding="utf-8")
        html = html.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                            "#isl,#isl *{animation-play-state:paused!important}</style>\n</head>", 1)
        (kerja / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (kerja / "mcui/index.html").as_uri()
        for i, (label, ev) in enumerate(KEADAAN):
            h = await halaman(browser, url)
            for e, d in ev:
                await h.evaluate("([e, d]) => MC.recv(e, d)", [e, d])
            await h.wait_for_timeout(250)
            t = kerja / f"sebenar_{i}.png"
            await h.screenshot(path=str(t))
            gambar.append((label, t, False))
            await h.close()
        await browser.close()

    gw, gh, lh = W * SKALA, H * SKALA, 70
    hasil = Image.new("RGB", (gw * 2, (gh + lh) * 3), (5, 7, 12))
    lukis = ImageDraw.Draw(hasil)
    fon = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 38)
    for i, (label, t, rujukan) in enumerate(gambar):
        x, y = (i % 2) * gw, (i // 2) * (gh + lh)
        lukis.text((x + 24, y + lh // 2), label.upper(), font=fon, anchor="lm",
                   fill=(255, 46, 77) if rujukan else (255, 255, 255))
        hasil.paste(Image.open(t), (x, y + lh))
    hasil.save(os.path.join(keluar, "spawn_sebenar.png"))
    shutil.rmtree(kerja, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("guna: semak_spawn.py <folder hasil>")
    asyncio.run(utama(sys.argv[1]))
