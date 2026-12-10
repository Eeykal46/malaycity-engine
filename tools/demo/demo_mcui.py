# Python 3, tools/demo/demo_mcui.py, Linux/macOS (Playwright + Chrome, Pillow).
# Gambar demo UI dalam game (mcui) di saiz iPhone 13 Pro landskap (844x390 CSS px @3x = 2532x1170) guna
# mc/ui/mcui/index.html SEBENAR (fail sama dengan app Android), dipacu lewat MC.recv macam kod native. Cadangan baru
# (notis sambungan di atas) dilukis dengan CSS mcui sendiri. Untuk user pilih dulu sebelum kod ditulis (CLAUDE.md).
#
#   python3 -I tools/demo/demo_mcui.py <folder hasil> [folder ada gtaweap3.ttf]
#
# gtaweap3.ttf (fon ikon senjata SA-MP, kill feed) tak masuk repo; beri folder data SA-MP (contoh SAMP/fonts) supaya
# ikon senjata nampak. Latar = tools/demo/demo_spawn.html?v=bg (malam, tanpa UI).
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

PEMAIN = {"srv": "MALAYCITY UJI S1", "me": 0, "p": [
    [0, "Haikal", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0],
    [2, "Siti_Nur", "4ADE80", 42, 41, 0], [3, "Ah_Chong", "FFFFFF", 8, 96, 0]]}

# Keadaan pulau (atas tengah). Label English + penerangan Melayu (konvensyen UIA9 mcui, macam RECONNECTING).
# (nama, kelas, html) = cadangan baru; ("nama", None, [MC.recv ...]) = keadaan sedia ada mcui Android.
PULAU = [
    ("Cari server (WiFi)", "net",
     '<span class="dot c"></span><span class="nl">SEARCHING</span><span class="sub">· cari server dalam WiFi, port 7777</span>'),
    ("Tiada WiFi", "net",
     '<span class="dot"></span><span class="nl rd">NO WIFI</span><span class="sub">· sambung WiFi yang sama dengan laptop</span>'),
    ("Izin rangkaian", "net",
     '<span class="dot"></span><span class="nl rd">LOCAL NETWORK</span><span class="sub">· izinkan: Tetapan &gt; MalayCity</span>'),
    ("Menyambung", "net",
     '<span class="dot c"></span><span class="nl">CONNECTING</span><span class="sub">· MALAYCITY UJI S1 (172.20.10.2)</span>'),
    ("Bersambung (sedia ada)", None, [["conn", 1], ["players", PEMAIN]]),
    ("Putus (sedia ada)", None, [["conn", 1], ["net", 0]]),
    ("Gmx (sedia ada)", None, [["conn", 1], ["net", 2]]),
    ("Sambung semula (sedia ada)", None, [["conn", 1], ["net", 1]]),
]

# Mesej sambungan gaya chat SA-MP (atas kiri, macam app Android lama: addDebugMessage kelabu BEBEBE, info 00C8C8)
CHAT = [
    ("BEBEBE", "Connecting to Server..."),
    ("BEBEBE", "Mencari server dalam WiFi (port 7777)..."),
    ("00C8C8", "Jumpa server: MALAYCITY UJI S1 (172.20.10.2:7777)"),
    ("BEBEBE", "Connected. Joining the game..."),
    ("00C8C8", "Connected to MALAYCITY UJI S1"),
]
CHAT_CSS = """#mcChat{position:fixed;left:57px;top:8px;z-index:70;pointer-events:none;
  font:700 12.5px Arial,"Liberation Sans","DejaVu Sans",sans-serif;line-height:16px;letter-spacing:.1px}
#mcChat div{text-shadow:1px 0 0 #000,-1px 0 0 #000,0 1px 0 #000,0 -1px 0 #000,1px 1px 1px #000}"""


async def halaman_baru(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SKALA)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def pulau_cadangan(h, kelas, html):
    await h.evaluate("""([k, x]) => { const i = document.getElementById('isl'); i.className = k; i.innerHTML = x; }""",
                     [kelas, html])


async def recv(h, senarai):
    for ev, d in senarai:
        await h.evaluate("([e, d]) => MC.recv(e, d)", [ev, d])
    await h.wait_for_timeout(250)


async def utama(keluar, fon_samp):
    os.makedirs(keluar, exist_ok=True)
    kerja = pathlib.Path(tempfile.mkdtemp(prefix="demo_mcui_"))
    shutil.copytree(REPO / "mc/ui/mcui", kerja / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", kerja / "launcher/media/fonts")
    if fon_samp and (pathlib.Path(fon_samp) / "gtaweap3.ttf").exists():
        shutil.copy(pathlib.Path(fon_samp) / "gtaweap3.ttf", kerja / "mcui/f/gtaweap3.ttf")

    laluan = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=laluan, headless=True) if laluan else
                         p.chromium.launch(headless=True))
        # latar malam tanpa UI (WebView mcui lutsinar atas game)
        h = await halaman_baru(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.screenshot(path=str(kerja / "mcui/bg.png"))
        await h.close()
        html = (kerja / "mcui/index.html").read_text(encoding="utf-8")
        html = html.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                            + CHAT_CSS + "</style>\n</head>", 1)
        (kerja / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (kerja / "mcui/index.html").as_uri()

        def fail(nama):
            return os.path.join(keluar, nama)

        # 1. pilihan 1: mesej sambungan gaya chat SA-MP atas kiri (macam app Android), tiada kad tengah
        h = await halaman_baru(browser, url)
        baris = "".join(f'<div style="color:#{w}">{t}</div>' for w, t in CHAT)
        await h.evaluate("x => { const d = document.createElement('div'); d.id = 'mcChat'; d.innerHTML = x;"
                         " document.body.appendChild(d); }", baris)
        await h.screenshot(path=fail("1_Notis_pilihan1_chat_atas_kiri.png"))
        await h.close()

        # 2. pilihan 2: pulau atas tengah (notis gaya mcui Android), keadaan "tiada WiFi"
        h = await halaman_baru(browser, url)
        await pulau_cadangan(h, PULAU[1][1], PULAU[1][2])
        await h.screenshot(path=fail("2_Notis_pilihan2_pulau_atas.png"))
        await h.close()

        # 3. semua keadaan pulau: potong jalur atas setiap keadaan, susun dengan label
        jalur = []
        for nama, kelas, isi in PULAU:
            h = await halaman_baru(browser, url)
            if kelas is None:
                await recv(h, isi)
            else:
                await pulau_cadangan(h, kelas, isi)
            t = kerja / f"jalur_{len(jalur)}.png"
            await h.screenshot(path=str(t), clip={"x": 172, "y": 0, "width": 500, "height": 38})
            jalur.append((nama, kelas is None, t))
            await h.close()

        # 6-8. UI mcui sedia ada (fail sama dengan Android), dipacu macam kod native
        h = await halaman_baru(browser, url)
        await recv(h, [["conn", 1], ["players", PEMAIN],
                       ["kill", {"k": "Ali_Bakar", "kc": "3EE6FF", "v": "Ah_Chong", "vc": "FFFFFF", "r": 24, "me": 0}],
                       ["kill", {"k": "Siti_Nur", "kc": "4ADE80", "v": "Ali_Bakar", "vc": "3EE6FF", "r": 31, "me": 0}],
                       ["kill", {"k": "Haikal", "kc": "FF2E4D", "v": "Siti_Nur", "vc": "4ADE80", "r": 29, "me": 1}]])
        await h.screenshot(path=fail("6_UI_pulau_dan_kill_feed.png"))
        await h.close()

        h = await halaman_baru(browser, url)
        await recv(h, [["conn", 1], ["players", PEMAIN], ["sb_show", 1]])
        await h.screenshot(path=fail("7_UI_senarai_pemain.png"))
        await h.close()

        h = await halaman_baru(browser, url)
        await recv(h, [["conn", 1], ["players", PEMAIN],
                       ["dlg", {"id": 5, "st": 2, "t": "Pilih Kerja",
                                "m": "Polis\nDoktor\nMekanik\nPemandu Teksi\nNelayan", "b1": "Pilih", "b2": "Batal"}]])
        await h.screenshot(path=fail("8_UI_dialog.png"))
        await h.close()
        await browser.close()

    # susun jalur keadaan pulau: label kiri, jalur kanan
    lw, jw, jh = 900, 500 * SKALA, 38 * SKALA
    gambar = Image.new("RGB", (lw + jw, jh * len(jalur)), (5, 7, 12))
    lukis = ImageDraw.Draw(gambar)
    try:
        fon = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 44)
    except OSError:
        fon = ImageFont.load_default()
    for i, (nama, ada, t) in enumerate(jalur):
        y = i * jh
        gambar.paste(Image.open(t), (lw, y))
        lukis.text((40, y + jh // 2), nama.upper(), font=fon, anchor="lm",
                   fill=(142, 142, 147) if ada else (255, 255, 255))
        lukis.line([(0, y + jh - 1), (lw + jw, y + jh - 1)], fill=(40, 20, 26), width=2)
    gambar.save(os.path.join(keluar, "3_Notis_pilihan2_semua_keadaan.png"))
    shutil.rmtree(kerja, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit("guna: demo_mcui.py <folder hasil> [folder ada gtaweap3.ttf]")
    asyncio.run(utama(sys.argv[1], sys.argv[2] if len(sys.argv) == 3 else None))
