# Python 3, tools/demo/demo_notis.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo notis dalam game gaya PULAU LAUNCHER (permintaan user 10 Dis 10:58: "notification macam kat launcher game"):
# CSS sama dengan launcher (tools/demo/pulau_launcher.css, salinan .cb/#island/.dot/.spin), dilukis atas mcui sebenar
# (mc/ui/mcui/index.html) di saiz iPhone 13 Pro landskap 844x390 @3x. Baris pertama jalur = pulau launcher SEBENAR
# (fungsi island() launcher dipanggil) sebagai rujukan.
#
#   python3 -I tools/demo/demo_notis.py <folder hasil>
#
# Hasil: 1_Notis_gaya_launcher.png, 2_Notis_gaya_launcher_semua_keadaan.png, 3_Spawn_A2_gaya_launcher.png
import asyncio
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SKALA = 844, 390, 3
KLIP = {"x": 172, "y": 0, "width": 500, "height": 48}     # jalur atas tengah (pulau)

# (label Melayu, jenis launcher: spin / ok / warn / err, teks pulau, baru?)
KEADAAN = [
    ("Cari server (WiFi)", "spin", "Searching for server…", True),
    ("Tiada WiFi", "err", "No WiFi: sambung WiFi yang sama dengan laptop", True),
    ("Izin rangkaian", "warn", "Izinkan Local Network: Tetapan > MalayCity", True),
    ("Server tak jawab", "err", "Server offline", True),
    ("Menyambung", "spin", "Connecting to server…", True),
    ("Masuk game", "spin", "Joining the game…", True),
    ("Bersambung", "ok", "Connected · MALAYCITY UJI S1", True),
    ("Kiraan pemain", "ok", "4 Players", False),
    ("Putus", "spin", "Reconnecting…", False),
    ("Gmx", "spin", "Server restarting…", False),
    ("Sambung semula", "ok", "Reconnected", False),
    ("Notis kill", "ok", "Siti_Nur dibunuh oleh kau", False),
]

PASANG = """([jenis, teks]) => {
  let p = document.getElementById('lpulau');
  if (!p) { p = document.createElement('div'); p.id = 'lpulau'; document.body.appendChild(p); }
  p.className = 'lp-pulau lp-cb' + (jenis === 'err' ? ' err' : '');
  const ikon = jenis === 'spin' ? '<div class="lp-spin"></div>' : '<div class="lp-dot' + (jenis === 'warn' ? ' warn' : '') + '"></div>';
  p.innerHTML = ikon + '<div class="txt"></div>';
  p.querySelector('.txt').textContent = teks;
  const i = document.getElementById('isl'); if (i) i.classList.add('hide');   // pulau mcui lama disorok dalam demo
}"""


async def halaman(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SKALA)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def utama(keluar):
    os.makedirs(keluar, exist_ok=True)
    kerja = pathlib.Path(tempfile.mkdtemp(prefix="demo_notis_"))
    shutil.copytree(REPO / "mc/ui/mcui", kerja / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", kerja / "launcher/media/fonts")
    shutil.copy(REPO / "tools/demo/pulau_launcher.css", kerja / "mcui/pulau_launcher.css")
    laluan = shutil.which("google-chrome") or shutil.which("chromium")
    jalur = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=laluan, headless=True) if laluan else
                         p.chromium.launch(headless=True))
        h = await halaman(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.screenshot(path=str(kerja / "mcui/bg.png"))
        await h.close()
        html = (kerja / "mcui/index.html").read_text(encoding="utf-8")
        html = html.replace("</head>", '<link rel="stylesheet" href="pulau_launcher.css"><style>html{background:#05070c '
                            'url(bg.png) 0 0/100% 100% no-repeat!important}</style>\n</head>', 1)
        (kerja / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (kerja / "mcui/index.html").as_uri()

        # rujukan: pulau launcher sebenar (mod demo pelayar, tanpa MCNative)
        h = await halaman(browser, (REPO / "platform/ios/launcher/assets/launcher/index.html").as_uri() + "#main")
        await h.wait_for_timeout(2500)
        await h.evaluate("() => { island('spin', 'Connecting to server…'); }")
        await h.wait_for_timeout(600)
        t = kerja / "rujukan.png"
        await h.screenshot(path=str(t), clip=KLIP)
        jalur.append(("Rujukan: launcher", "rujukan", t))
        await h.close()

        for i, (label, jenis, teks, baru) in enumerate(KEADAAN):
            h = await halaman(browser, url)
            await h.evaluate(PASANG, [jenis, teks])
            await h.wait_for_timeout(100)
            t = kerja / f"jalur_{i}.png"
            await h.screenshot(path=str(t), clip=KLIP)
            jalur.append((label, "baru" if baru else "ada", t))
            if teks == "Connecting to server…":
                await h.screenshot(path=os.path.join(keluar, "1_Notis_gaya_launcher.png"))
            await h.close()

        h = await halaman(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=A3")
        await h.screenshot(path=os.path.join(keluar, "3_Spawn_A2_gaya_launcher.png"))
        await h.close()
        await browser.close()

    # jalur: label kiri (putih = baru, kelabu = notis mcui sedia ada dalam gaya baru, merah = rujukan launcher)
    lw, jw, jh = 900, KLIP["width"] * SKALA, KLIP["height"] * SKALA
    gambar = Image.new("RGB", (lw + jw, jh * len(jalur)), (5, 7, 12))
    lukis = ImageDraw.Draw(gambar)
    fon = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 44)
    warna = {"rujukan": (255, 46, 77), "baru": (255, 255, 255), "ada": (142, 142, 147)}
    for i, (label, jenis, t) in enumerate(jalur):
        y = i * jh
        gambar.paste(Image.open(t), (lw, y))
        lukis.text((40, y + jh // 2), label.upper(), font=fon, anchor="lm", fill=warna[jenis])
        lukis.line([(0, y + jh - 1), (lw + jw, y + jh - 1)], fill=(40, 20, 26), width=2)
    gambar.save(os.path.join(keluar, "2_Notis_gaya_launcher_semua_keadaan.png"))
    shutil.rmtree(kerja, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("guna: demo_notis.py <folder hasil>")
    asyncio.run(utama(sys.argv[1]))
