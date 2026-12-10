# Python 3, tools/demo/demo_notices.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo notis dalam game gaya PULAU LAUNCHER (permintaan user 10 Dis 10:58: "notification macam kat launcher game"):
# CSS sama dengan launcher (tools/demo/launcher_island.css, salinan .cb/#island/.dot/.spin), dilukis atas mcui sebenar
# (mc/ui/mcui/index.html) di saiz iPhone 13 Pro landskap 844x390 @3x. Baris pertama jalur = pulau launcher SEBENAR
# (fungsi island() launcher dipanggil) sebagai rujukan.
#
#   python3 -I tools/demo/demo_notices.py <folder hasil>
#
# Hasil: 1_Notices_launcher_style.png, 2_Notices_launcher_style_all_states.png, 3_Spawn_A2_launcher_style.png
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
CLIP = {"x": 172, "y": 0, "width": 500, "height": 48}     # jalur atas tengah (pulau)

# (label, jenis launcher: spin / ok / warn / err, teks pulau, baru?)
STATES = [
    ("Server search (WiFi)", "spin", "Searching for server…", True),
    ("No WiFi", "err", "No WiFi: join the same WiFi as the laptop", True),
    ("Network permission", "warn", "Allow Local Network: Settings > MalayCity", True),
    ("Server not responding", "err", "Server offline", True),
    ("Connecting", "spin", "Connecting to server…", True),
    ("Joining game", "spin", "Joining the game…", True),
    ("Connected", "ok", "Connected · MALAYCITY TEST S1", True),
    ("Player count", "ok", "4 Players", False),
    ("Disconnected", "spin", "Reconnecting…", False),
    ("Gmx", "spin", "Server restarting…", False),
    ("Reconnected", "ok", "Reconnected", False),
    ("Kill notice", "ok", "You killed Siti_Nur", False),
]

INSTALL_JS = """([kind, text]) => {
  let p = document.getElementById('lisland');
  if (!p) { p = document.createElement('div'); p.id = 'lisland'; document.body.appendChild(p); }
  p.className = 'lp-island lp-cb' + (kind === 'err' ? ' err' : '');
  const icon = kind === 'spin' ? '<div class="lp-spin"></div>' : '<div class="lp-dot' + (kind === 'warn' ? ' warn' : '') + '"></div>';
  p.innerHTML = icon + '<div class="txt"></div>';
  p.querySelector('.txt').textContent = text;
  const i = document.getElementById('isl'); if (i) i.classList.add('hide');   // pulau mcui lama disorok dalam demo
}"""


async def page(browser, url):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    return h


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="demo_notices_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    shutil.copy(REPO / "tools/demo/launcher_island.css", work / "mcui/launcher_island.css")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    strips = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await page(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        html = (work / "mcui/index.html").read_text(encoding="utf-8")
        html = html.replace("</head>", '<link rel="stylesheet" href="launcher_island.css"><style>html{background:#05070c '
                            'url(bg.png) 0 0/100% 100% no-repeat!important}</style>\n</head>', 1)
        (work / "mcui/index.html").write_text(html, encoding="utf-8")
        url = (work / "mcui/index.html").as_uri()

        # rujukan: pulau launcher sebenar (mod demo pelayar, tanpa MCNative)
        h = await page(browser, (REPO / "platform/ios/launcher/assets/launcher/index.html").as_uri() + "#main")
        await h.wait_for_timeout(2500)
        await h.evaluate("() => { island('spin', 'Connecting to server…'); }")
        await h.wait_for_timeout(600)
        t = work / "reference.png"
        await h.screenshot(path=str(t), clip=CLIP)
        strips.append(("Reference: launcher", "reference", t))
        await h.close()

        for i, (label, kind, text, is_new) in enumerate(STATES):
            h = await page(browser, url)
            await h.evaluate(INSTALL_JS, [kind, text])
            await h.wait_for_timeout(100)
            t = work / f"strip_{i}.png"
            await h.screenshot(path=str(t), clip=CLIP)
            strips.append((label, "new" if is_new else "existing", t))
            if text == "Connecting to server…":
                await h.screenshot(path=os.path.join(out, "1_Notices_launcher_style.png"))
            await h.close()

        h = await page(browser, (REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=A3")
        await h.screenshot(path=os.path.join(out, "3_Spawn_A2_launcher_style.png"))
        await h.close()
        await browser.close()

    # jalur: label kiri (putih = baru, kelabu = notis mcui sedia ada dalam gaya baru, merah = rujukan launcher)
    lw, jw, jh = 900, CLIP["width"] * SCALE, CLIP["height"] * SCALE
    image = Image.new("RGB", (lw + jw, jh * len(strips)), (5, 7, 12))
    draw = ImageDraw.Draw(image)
    font = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 44)
    color = {"reference": (255, 46, 77), "new": (255, 255, 255), "existing": (142, 142, 147)}
    for i, (label, kind, t) in enumerate(strips):
        y = i * jh
        image.paste(Image.open(t), (lw, y))
        draw.text((40, y + jh // 2), label.upper(), font=font, anchor="lm", fill=color[kind])
        draw.line([(0, y + jh - 1), (lw + jw, y + jh - 1)], fill=(40, 20, 26), width=2)
    image.save(os.path.join(out, "2_Notices_launcher_style_all_states.png"))
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: demo_notices.py <output folder>")
    asyncio.run(main(sys.argv[1]))
