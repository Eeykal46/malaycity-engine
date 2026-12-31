#!/usr/bin/env python3
"""Python 3 + Playwright + Pillow, tools/demo/demo_pc.py: gambar demo UI PC (fasa P3) untuk user pilih.

    python3 tools/demo/demo_pc.py <folder gambar game 1920x1080> <folder keluar>

Gambar game datang dari workflow "PC screens" bahagian scenes (nama.jpg = dengan HUD, nama_clean.jpg = tanpa). Tak masuk repo.
Keluar: PC_1..4.jpg (susun atur dalam game: masa main + senarai pemain), PC_1_radar.jpg (pilihan 1 dengan radar di dua kedudukan asal) dan
PC_launcher.jpg (launcher sebenar mod PC + tab tetapan baru).
"""
import asyncio
import pathlib
import shutil
import sys
import tempfile
import urllib.parse

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

HERE = pathlib.Path(__file__).resolve().parent
REPO = HERE.parents[1]
SCENES, OUT = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
NAMES = {1: ("KLASIK SA-MP", "Chat atas kiri, kotak taip di bawahnya. TAB = kotak tengah."),
         2: ("CHAT BAWAH", "Chat sebelah radar. TAB = panel kanan, game masih nampak."),
         3: ("PAPAN PENUH", "Chat dalam kotak. TAB = 100 pemain sekali nampak."),
         4: ("BERSIH", "Chat kecil dan pudar sendiri, taip di bawah tengah. TAB turun dari atas.")}
TEKTUR, INTER = REPO / "source/ui/mcui/f/tektur900y.ttf", REPO / "source/ui/mcui/f/LiberationSans-Bold.ttf"
SCENE = {"play": "los_santos_day", "tab": "san_fierro_drive"}  # latar yang sama untuk semua pilihan, supaya adil dibanding
W = 1600

# Launcher sebenar (source/ui/launcher, mod PC), dengan tab yang PC perlu dan telefon tiada. Gaya baris dari launcher sendiri
TABS = """(() => {
  IC.s = '<path d="M4 6h16v5H4zM4 13h16v5H4zM8 8.5h.01M8 15.5h.01"/>';
  IC.v = '<rect x="3" y="4" width="18" height="12"/><path d="M8 20h8M12 16v4"/>';
  IC.k = '<rect x="2" y="6" width="20" height="12"/><path d="M6 10h.01M10 10h.01M14 10h.01M18 10h.01M8 14h8"/>';
  const old = Object.fromEntries(TABS_PC.map(t => [t.id, t]));
  TABS_PC = [{id: 's', name: 'SA-MP', opts: []},
    {id: 'v', name: 'Graphics', opts: [
      {k: 'display', n: 'Display Mode', d: 'Full Screen uses the whole monitor. ALT+TAB works in both.', t: 'seg', v: ['Full Screen', 'Window']},
      {k: 'resolution', n: 'Resolution', d: 'Size of the game picture. Lower gives more FPS.', t: 'seg', v: ['1280x720', '1600x900', '1920x1080']},
      {k: 'sampFps', n: 'FPS Limit', d: '90 and more only when the monitor can show it.', t: 'seg', v: [30, 60, 90, 120]},
      {k: 'aa', n: 'Anti-Aliasing', d: 'Smooth edges. Choose Off on a slow PC.', t: 'seg', v: ['Off', '2x', '4x']},
      {k: 'far', n: 'Draw Distance', d: 'How far away buildings are drawn.', t: 'range', at: 70}]},
    {id: 'k', name: 'Controls', opts: [
      {k: 'mouse', n: 'Mouse Sensitivity', d: 'Speed of the camera and of aiming.', t: 'range', at: 45},
      {k: 'fly', n: 'Fly With Mouse', d: 'Aircraft follow the mouse.', t: 'sw'},
      {k: 'steer', n: 'Steer With Mouse', d: 'Cars follow the mouse.', t: 'sw'}]},
    old.l, old.f];
  Object.assign(S.settings, {display: 'Full Screen', resolution: '1920x1080', sampFps: 60, aa: '2x', fly: true, steer: false});
  document.head.insertAdjacentHTML('beforeend', `<style>
    .rng{width:300px;display:flex;align-items:center;gap:14px;flex:none;font:400 14px Mono,monospace}
    .rng div{flex:1;height:4px;background:rgba(255,255,255,.16);position:relative}
    .rng div i{position:absolute;left:0;top:0;bottom:0;background:var(--red)}
    .rng div b{position:absolute;top:-8px;width:12px;height:20px;margin-left:-6px;background:#fff;clip-path:polygon(4px 0,100% 0,calc(100% - 4px) 100%,0 100%)}
    .keys{display:grid;grid-template-columns:repeat(3,1fr);gap:7px 26px;padding:13px 0 4px}
    .keys div{display:flex;justify-content:space-between;align-items:center;font:600 13.5px Inter,sans-serif;color:rgba(255,255,255,.82)}
    .keys kbd{min-width:76px;height:29px;padding:0 10px;display:flex;align-items:center;justify-content:center;font:400 13px Mono,monospace;letter-spacing:.06em;color:#fff;
      background:rgba(255,255,255,.07);box-shadow:inset 0 0 0 1px rgba(255,46,77,.5);clip-path:polygon(6px 0,100% 0,100% calc(100% - 6px),calc(100% - 6px) 100%,0 100%,0 6px)}
    .keys .new kbd{background:var(--red);color:#fff}</style>`);
  const draw = renderTab;
  renderTab = id => {
    draw(id);
    const tab = tabsList().filter(t => t.id === S.tab)[0], rows = document.querySelectorAll('#setBody .opt');
    tab.opts.forEach((o, i) => { if (o.t === 'range') rows[i].insertAdjacentHTML('beforeend',
      `<div class="rng"><div><i style="width:${o.at}%"></i><b style="left:${o.at}%"></b></div>${o.at}%</div>`); });
    if (id === 'k') document.getElementById('setBody').insertAdjacentHTML('beforeend', '<div class="keys">' +
      [['Forward', 'W'], ['Backward', 'S'], ['Left', 'A'], ['Right', 'D'], ['Sprint', 'SPACE'], ['Jump', 'L SHIFT'], ['Crouch', 'C'], ['Aim', 'MOUSE R'], ['Fire', 'MOUSE L'],
       ['Enter / Exit Car', 'F'], ['Passenger', 'G'], ['Look Back', 'MOUSE M'], ['Chat', 'T'], ['Player List', 'TAB'], ['Voice', 'B']]
        .map(([n, k]) => `<div>${n}<kbd>${k}</kbd></div>`).join('') + '</div>');
  };
})()"""


def radar(folder):
    """Radar GTA dari setiap gambar: bulatan + tanda N, tanpa latar."""
    for name in SCENE.values():
        crop = Image.open(SCENES / f"{name}.jpg").convert("RGB").crop((0, 0, 292, 312))
        mask = Image.new("L", (292 * 4, 312 * 4))
        d = ImageDraw.Draw(mask)
        for x, y, r in ((148, 169, 134.5), (148, 34, 24.5)):
            d.ellipse([(x - r) * 4, (y - r) * 4, (x + r) * 4, (y + r) * 4], fill=255)
        crop.putalpha(mask.resize(crop.size, Image.LANCZOS))
        crop.save(folder / f"radar_{name}.png")
        # latar: gambar tanpa HUD; HUD kanan atas datang dari gambar yang ada HUD


def label(d, y, text):
    font = ImageFont.truetype(str(INTER), 34)
    width = d.textlength(text, font=font)
    d.rectangle([0, y, width + 56, y + 58], fill=(255, 46, 77))
    d.text((28, y + 9), text, font=font, fill="white")


def board(title, line, pictures, file):
    """Satu gambar tegak untuk skrin telefon: tajuk besar, kemudian skrin 16:9 satu demi satu."""
    h = W * 9 // 16
    sheet = Image.new("RGB", (W, 210 + len(pictures) * (h + 74)), (11, 5, 8))
    d = ImageDraw.Draw(sheet)
    d.text((36, 26), title, font=ImageFont.truetype(str(TEKTUR), 92), fill="white")
    d.text((40, 142), line, font=ImageFont.truetype(str(INTER), 38), fill=(200, 200, 208))
    y = 210
    for text, picture in pictures:
        label(d, y, text)
        sheet.paste(picture.convert("RGB").resize((W, h), Image.LANCZOS), (0, y + 58))
        y += h + 74
    sheet.save(file, quality=90)
    print(file, sheet.size, f"{file.stat().st_size // 1024} KB")


async def launcher(browser, temp):
    page = await browser.new_page(viewport={"width": 1280, "height": 720}, device_scale_factor=1.5)
    page.on("pageerror", lambda e: print("PAGE ERROR", e))
    await page.goto((REPO / "source/ui/launcher/index.html").as_uri() + "?pc=1#main")
    await page.wait_for_function("S.screen === 'sMain'", timeout=30000)
    await page.wait_for_timeout(4500)  # kesan glitch sekali masa skrin dibuka mesti habis dulu
    await page.evaluate(TABS)
    pictures = []
    for script, text in (("0", "HOME (rupa sekarang)"), ("openSettings(); renderTab('v')", "BARU: tab GRAPHICS"), ("renderTab('k')", "BARU: tab CONTROLS")):
        await page.evaluate(script)
        await page.wait_for_timeout(3000 if "open" in script else 900)
        file = temp / f"launcher_{len(pictures)}.png"
        await page.screenshot(path=str(file))
        pictures.append((text, Image.open(file)))
    board("LAUNCHER PC", "Rupa launcher kau yang sedia ada, tambah dua tab untuk PC.", pictures, OUT / "PC_launcher.jpg")
    await page.close()


async def main():
    OUT.mkdir(parents=True, exist_ok=True)
    temp = pathlib.Path(tempfile.mkdtemp())
    radar(temp)
    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path) if path else p.chromium.launch())
        page = await browser.new_page(viewport={"width": 1920, "height": 1080})
        page.on("pageerror", lambda e: print("PAGE ERROR", e))

        async def shot(v, state, at=""):
            name = SCENE[state]
            query = urllib.parse.urlencode({"v": v, "s": state, "at": at, "bg": (SCENES / f"{name}_clean.jpg").as_uri(), "hud": (SCENES / f"{name}.jpg").as_uri(),
                                            "radar": (temp / f"radar_{name}.png").as_uri()})
            await page.goto((HERE / "demo_pc.html").as_uri() + "?" + query)
            await page.evaluate("document.fonts.ready")
            await page.wait_for_timeout(400)
            file = temp / f"{v}_{state}_{at}.png"
            await page.screenshot(path=str(file))
            return Image.open(file)

        for v, (title, line) in NAMES.items():
            board(f"{v}  {title}", line, [("MASA MAIN (tekan T untuk menaip)", await shot(v, "play")), ("TEKAN TAB", await shot(v, "tab"))], OUT / f"PC_{v}.jpg")
        board("1  KLASIK: RADAR", "Susun atur 1, radar di dua kedudukan asal.",
              [("A   MACAM ANDROID: radar atas kiri, chat di sebelahnya", await shot(1, "play", "top")),
               ("B   MACAM SA-MP PC: radar bawah kiri, chat atas kiri", await shot(1, "play", "bottom"))], OUT / "PC_1_radar.jpg")
        await page.close()
        await launcher(browser, temp)
        await browser.close()


asyncio.run(main())
