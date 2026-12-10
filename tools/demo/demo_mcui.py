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
W, H, SCALE = 844, 390, 3

PLAYERS = {"srv": "MALAYCITY TEST S1", "me": 0, "p": [
    [0, "Haikal", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0],
    [2, "Siti_Nur", "4ADE80", 42, 41, 0], [3, "Ah_Chong", "FFFFFF", 8, 96, 0]]}

# Keadaan pulau (atas tengah). Label + penerangan English.
# (nama, kelas, html) = cadangan baru; ("nama", None, [MC.recv ...]) = keadaan sedia ada mcui Android.
ISLANDS = [
    ("Server search (WiFi)", "net",
     '<span class="dot c"></span><span class="nl">SEARCHING</span><span class="sub">· searching server on WiFi, port 7777</span>'),
    ("No WiFi", "net",
     '<span class="dot"></span><span class="nl rd">NO WIFI</span><span class="sub">· join the same WiFi as the laptop</span>'),
    ("Network permission", "net",
     '<span class="dot"></span><span class="nl rd">LOCAL NETWORK</span><span class="sub">· allow: Settings &gt; MalayCity</span>'),
    ("Connecting", "net",
     '<span class="dot c"></span><span class="nl">CONNECTING</span><span class="sub">· MALAYCITY TEST S1 (172.20.10.2)</span>'),
    ("Connected (existing)", None, [["conn", 1], ["players", PLAYERS]]),
    ("Disconnected (existing)", None, [["conn", 1], ["net", 0]]),
    ("Gmx (existing)", None, [["conn", 1], ["net", 2]]),
    ("Reconnected (existing)", None, [["conn", 1], ["net", 1]]),
]

# Mesej sambungan gaya chat SA-MP (atas kiri, macam app Android lama: addDebugMessage kelabu BEBEBE, info 00C8C8)
CHAT = [
    ("BEBEBE", "Connecting to Server..."),
    ("BEBEBE", "Searching for a server on WiFi (port 7777)..."),
    ("00C8C8", "Found server: MALAYCITY TEST S1 (172.20.10.2:7777)"),
    ("BEBEBE", "Connected. Joining the game..."),
    ("00C8C8", "Connected to MALAYCITY TEST S1"),
]
CHAT_CSS = """#mcChat{position:fixed;left:57px;top:8px;z-index:70;pointer-events:none;
  font:700 12.5px Arial,"Liberation Sans","DejaVu Sans",sans-serif;line-height:16px;letter-spacing:.1px}
#mcChat div{text-shadow:1px 0 0 #000,-1px 0 0 #000,0 1px 0 #000,0 -1px 0 #000,1px 1px 1px #000}"""


async def new_page(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def island_proposal(h, css_class, html):
    await h.evaluate("""([k, x]) => { const i = document.getElementById('isl'); i.className = k; i.innerHTML = x; }""",
                     [css_class, html])


async def recv(h, events):
    for ev, d in events:
        await h.evaluate("([e, d]) => MC.recv(e, d)", [ev, d])
    await h.wait_for_timeout(250)


async def main(out, samp_font):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="demo_mcui_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    if samp_font and (pathlib.Path(samp_font) / "gtaweap3.ttf").exists():
        shutil.copy(pathlib.Path(samp_font) / "gtaweap3.ttf", work / "mcui/f/gtaweap3.ttf")

    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        # latar malam tanpa UI (WebView mcui lutsinar atas game)
        h = await new_page(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        html = (work / "mcui/index.html").read_text(encoding="utf-8")
        html = html.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                            + CHAT_CSS + "</style>\n</head>", 1)
        (work / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (work / "mcui/index.html").as_uri()

        def out_file(name):
            return os.path.join(out, name)

        # 1. pilihan 1: mesej sambungan gaya chat SA-MP atas kiri (macam app Android), tiada kad tengah
        h = await new_page(browser, url)
        rows = "".join(f'<div style="color:#{w}">{t}</div>' for w, t in CHAT)
        await h.evaluate("x => { const d = document.createElement('div'); d.id = 'mcChat'; d.innerHTML = x;"
                         " document.body.appendChild(d); }", rows)
        await h.screenshot(path=out_file("1_Notice_option1_chat_top_left.png"))
        await h.close()

        # 2. pilihan 2: pulau atas tengah (notis gaya mcui Android), keadaan "tiada WiFi"
        h = await new_page(browser, url)
        await island_proposal(h, ISLANDS[1][1], ISLANDS[1][2])
        await h.screenshot(path=out_file("2_Notice_option2_top_island.png"))
        await h.close()

        # 3. semua keadaan pulau: potong jalur atas setiap keadaan, susun dengan label
        strips = []
        for name, css_class, content in ISLANDS:
            h = await new_page(browser, url)
            if css_class is None:
                await recv(h, content)
            else:
                await island_proposal(h, css_class, content)
            t = work / f"strip_{len(strips)}.png"
            await h.screenshot(path=str(t), clip={"x": 172, "y": 0, "width": 500, "height": 38})
            strips.append((name, css_class is None, t))
            await h.close()

        # 6-8. UI mcui sedia ada (fail sama dengan Android), dipacu macam kod native
        h = await new_page(browser, url)
        await recv(h, [["conn", 1], ["players", PLAYERS],
                       ["kill", {"k": "Ali_Bakar", "kc": "3EE6FF", "v": "Ah_Chong", "vc": "FFFFFF", "r": 24, "me": 0}],
                       ["kill", {"k": "Siti_Nur", "kc": "4ADE80", "v": "Ali_Bakar", "vc": "3EE6FF", "r": 31, "me": 0}],
                       ["kill", {"k": "Haikal", "kc": "FF2E4D", "v": "Siti_Nur", "vc": "4ADE80", "r": 29, "me": 1}]])
        await h.screenshot(path=out_file("6_UI_island_and_kill_feed.png"))
        await h.close()

        h = await new_page(browser, url)
        await recv(h, [["conn", 1], ["players", PLAYERS], ["sb_show", 1]])
        await h.screenshot(path=out_file("7_UI_player_list.png"))
        await h.close()

        h = await new_page(browser, url)
        await recv(h, [["conn", 1], ["players", PLAYERS],
                       ["dlg", {"id": 5, "st": 2, "t": "Choose a Job",
                                "m": "Police\nDoctor\nMechanic\nTaxi Driver\nFisherman", "b1": "Select", "b2": "Cancel"}]])
        await h.screenshot(path=out_file("8_UI_dialog.png"))
        await h.close()
        await browser.close()

    # susun jalur keadaan pulau: label kiri, jalur kanan
    lw, jw, jh = 900, 500 * SCALE, 38 * SCALE
    image = Image.new("RGB", (lw + jw, jh * len(strips)), (5, 7, 12))
    draw = ImageDraw.Draw(image)
    try:
        font = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 44)
    except OSError:
        font = ImageFont.load_default()
    for i, (name, present, t) in enumerate(strips):
        y = i * jh
        image.paste(Image.open(t), (lw, y))
        draw.text((40, y + jh // 2), name.upper(), font=font, anchor="lm",
                   fill=(142, 142, 147) if present else (255, 255, 255))
        draw.line([(0, y + jh - 1), (lw + jw, y + jh - 1)], fill=(40, 20, 26), width=2)
    image.save(os.path.join(out, "3_Notice_option2_all_states.png"))
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit("usage: demo_mcui.py <output folder> [folder with gtaweap3.ttf]")
    asyncio.run(main(sys.argv[1], sys.argv[2] if len(sys.argv) == 3 else None))
