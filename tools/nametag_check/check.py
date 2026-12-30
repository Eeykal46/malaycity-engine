# Python 3, tools/nametag_check/check.py, Linux (Playwright + Chrome, Pillow).
# Semak nametag S3 gaya B: kod teras sebenar (nametag_check, atlas stb_truetype Liberation Sans Bold) lawan demo yang
# user pilih (tools/demo/demo_nametag.html ?v=B&afk=B, Chrome; dua pemain dengan ikon AFK S19a gaya B). Latar demo tanpa nametag (&tags=0) dilukis semula dengan
# nametag dari kod, kemudian dibanding piksel demi piksel dalam kawasan setiap tag.
#
#   python3 -I tools/nametag_check/check.py <nametag_check binary> <output folder>
#
# Hasil: demo_B.png, code_B.png, compare_B.png (setiap tag: atas demo, bawah kod, besar x3), side_B.png (demo kiri, kod
# kanan, untuk user; kotak ZOOM demo tak dilukis kod jadi dipotong), baris "tag N: ..." dengan
# beza purata. Chrome letak tag pada kedudukan pecahan piksel (transform translateX(-50%)), jadi teks dan bar setiap
# tag dibanding pada anjakan terbaik dalam +-2 px. Keluar 1 kalau anjakan > 1 px atau beza masih besar (susun atur lari).
import asyncio
import numpy as np
import os
import pathlib
import shutil
import subprocess
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFont
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
SCALE = 3
W, H = 844, 390


def chrome():
    for name in ("google-chrome", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    return None


async def render(out):
    html = (ROOT / "tools" / "demo" / "demo_nametag.html").as_uri()
    async with async_playwright() as p:
        path = chrome()
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await page.goto(f"{html}?v=B&afk=B")
        await page.evaluate("document.fonts.ready")
        await page.screenshot(path=os.path.join(out, "demo_B.png"))
        players = await page.evaluate("P")
        boxes = await page.evaluate("""() => [...document.querySelectorAll('#scene .tag')].map(t => {
            const r = t.getBoundingClientRect(); return [r.left, r.top, r.right, r.bottom]; })""")
        icons = await page.evaluate("""() => [...document.querySelectorAll('#scene .tag')].map(t => {
            const i = t.querySelector('.iB'), r = i && i.getBoundingClientRect(); return r ? [r.left, r.top, r.right, r.bottom] : null; })""")
        await page.goto(f"{html}?v=B&tags=0")
        await page.evaluate("document.fonts.ready")
        await page.screenshot(path=os.path.join(out, "background_B.png"))
        await browser.close()
    return players, boxes, icons


def side(demo, code, near, path):
    scene = (0, 0, demo.width, int(270 * SCALE) - 10)  # atas kotak ZOOM demo (demo sahaja)
    sw, sh = scene[2] // 2, scene[3] // 2
    ttf = str(ROOT / "source" / "ui" / "mcui" / "f" / "LiberationSans-Bold.ttf")
    big, small = ImageFont.truetype(ttf, 30), ImageFont.truetype(ttf, 24)
    box = (int(near[0] * SCALE) - 22 - 24 * SCALE, int(near[1] * SCALE) - 20, int(near[2] * SCALE) + 22, int(near[3] * SCALE) + 18)
    zw, zh = (box[2] - box[0]) * 2, (box[3] - box[1]) * 2
    sheet = Image.new("RGB", (sw * 2 + 30, 50 + sh + 50 + zh + 10), (12, 12, 16))
    d = ImageDraw.Draw(sheet)
    d.text((10, 8), "DEMO B (CHROME)", font=big, fill=(255, 255, 255))
    d.text((sw + 30, 8), "CODE (GAME RENDERER, SAME LAYOUT)", font=big, fill=(255, 46, 77))
    sheet.paste(demo.crop(scene).resize((sw, sh), Image.LANCZOS), (0, 50))
    sheet.paste(code.crop(scene).resize((sw, sh), Image.LANCZOS), (sw + 30, 50))
    y = 50 + sh + 50
    for x in (10, sw + 30):
        d.text((x, y - 36), "NEAREST TAG x2", font=small, fill=(200, 200, 200))
    sheet.paste(demo.crop(box).resize((zw, zh), Image.NEAREST), (0, y))
    sheet.paste(code.crop(box).resize((zw, zh), Image.NEAREST), (sw + 30, y))
    sheet.save(path)
    print("side by side:", path)


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: check.py <nametag_check binary> <output folder>")
    tool, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    players, boxes, icons = asyncio.run(render(out))

    bg = Image.open(os.path.join(out, "background_B.png")).convert("RGBA")
    bg_raw = os.path.join(out, "background_B.rgba")
    with open(bg_raw, "wb") as f:
        f.write(bg.tobytes())
    tags = os.path.join(out, "tags_B.txt")
    with open(tags, "w") as f:
        for p, icon in zip(players, icons):
            head = p["y"] - 230 * p["s"]
            ax, ay = p["x"] * SCALE, (head - 30) * SCALE   # demo: .tag tengah p.x, atas = kepala - 30 px CSS
            color = int(p["c"].lstrip("#"), 16) << 8 | 0xFF
            f.write(f"{'idle ' if icon else ''}{ax} {ay} {p['hp']} {p['ar']} {color:08X} {p['name']} ({p['id']})\n")
    code_raw = os.path.join(out, "code_B.rgba")
    subprocess.run([tool, str(ROOT / "source" / "ui"), bg_raw, str(bg.width), str(bg.height), tags, code_raw], check=True)
    code = Image.frombytes("RGBA", bg.size, open(code_raw, "rb").read())
    code.save(os.path.join(out, "code_B.png"))
    demo = Image.open(os.path.join(out, "demo_B.png")).convert("RGBA")

    crops = []
    failed = False
    text_rows = int(round(13 * SCALE))  # kotak nama 11 px + 2 px: atas = teks, bawah = bar
    for i, (l, t, r, b) in enumerate(boxes):
        box = (int(l * SCALE) - 9, int(t * SCALE) - 9, int(r * SCALE) + 9, int(b * SCALE) + 9)
        a, c = demo.crop(box).convert("RGB"), code.crop(box).convert("RGB")
        da, dc = np.asarray(a).astype(np.int32), np.asarray(c).astype(np.int32)
        parts = []
        for name, rows in (("text", slice(0, 9 + text_rows)), ("bars", slice(9 + text_rows, None))):
            pa, pc = da[rows], dc[rows]
            best = None
            for dy in range(-2, 3):
                for dx in range(-2, 3):
                    shifted = np.roll(np.roll(pc, dy, axis=0), dx, axis=1)
                    err = np.abs(pa[3:-3, 3:-3] - shifted[3:-3, 3:-3]).mean()
                    if best is None or err < best[0]:
                        best = (err, dx, dy)
            limit = 12.0 if name == "text" else 3.0
            ok = best[0] <= limit and abs(best[1]) <= 1 and abs(best[2]) <= 1
            failed = failed or not ok
            parts.append(f"{name} diff {best[0]:.2f} at shift ({best[1]:+d}, {best[2]:+d}) {'OK' if ok else 'FAIL'}")
        if icons[i]:
            ibox = [int(round(v * SCALE)) for v in icons[i]]
            ibox = (ibox[0] - 6, ibox[1] - 6, ibox[2] + 6, ibox[3] + 6)
            pa, pc = (np.asarray(im.crop(ibox).convert("RGB")).astype(np.int32) for im in (demo, code))
            # Chrome letak ikon pada pecahan piksel: garis nipis boleh beza separuh piksel
            best = min(((np.abs(pa[3:-3, 3:-3] - np.roll(np.roll(pc, dy, axis=0), dx, axis=1)[3:-3, 3:-3]).mean(), dx, dy)
                        for dy in range(-2, 3) for dx in range(-2, 3)))
            ok = best[0] <= 8.0 and abs(best[1]) <= 1 and abs(best[2]) <= 1
            failed = failed or not ok
            parts.append(f"idle icon diff {best[0]:.2f} at shift ({best[1]:+d}, {best[2]:+d}) {'OK' if ok else 'FAIL'}")
        diff = ImageChops.difference(a, c).convert("L")
        hist = diff.histogram()
        mean = sum(v * k for k, v in enumerate(hist)) / sum(hist)
        print(f"tag {i} {players[i]['name']}: box {box}, mean diff {mean:.2f}; " + "; ".join(parts))
        crops.append((a, c))

    zoom = 3
    width = max(a.width for a, _ in crops) * zoom
    height = sum((a.height * 2 + 6) * zoom for a, _ in crops)
    sheet = Image.new("RGB", (width, height), (40, 40, 40))
    y = 0
    draw = ImageDraw.Draw(sheet)
    for a, c in crops:
        sheet.paste(a.resize((a.width * zoom, a.height * zoom), Image.NEAREST), (0, y))
        y += a.height * zoom
        sheet.paste(c.resize((c.width * zoom, c.height * zoom), Image.NEAREST), (0, y))
        y += c.height * zoom
        draw.rectangle((0, y, width, y + 6 * zoom - 1), fill=(255, 46, 77))
        y += 6 * zoom
    sheet.save(os.path.join(out, "compare_B.png"))
    print("compare:", os.path.join(out, "compare_B.png"))
    side(demo.convert("RGB"), code.convert("RGB"), boxes[0], os.path.join(out, "side_B.png"))
    print("nametag B check:", "FAIL" if failed else "PASS")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
