# Python 3, tools/nametag_check/check_bubble.py, Linux (Playwright + Chrome, Pillow, numpy).
# Semak gelembung chat S4 + nametag B dari kod teras sebenar (nametag_check: nametags.cpp bubble_layout) lawan demo
# chat yang user pilih (tools/demo/demo_chat.html ?v=A&chat=0). Latar demo tanpa nametag/gelembung (&tags=0) dilukis
# semula oleh kod, kemudian kawasan atas kepala MC_Walker (gelembung + nametag) dibanding pada anjakan terbaik +-2 px.
#
#   python3 -I tools/nametag_check/check_bubble.py <nametag_check binary> <output folder>
import asyncio
import os
import pathlib
import shutil
import subprocess
import sys

import numpy as np
from PIL import Image
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 3


def chrome():
    for name in ("google-chrome", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    return None


async def render(out):
    html = (ROOT / "tools" / "demo" / "demo_chat.html").as_uri()
    async with async_playwright() as p:
        path = chrome()
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await page.goto(f"{html}?v=A&chat=0")
        await page.evaluate("document.fonts.ready")
        await page.screenshot(path=os.path.join(out, "bubble_demo.png"))
        players = await page.evaluate("P")
        box = await page.evaluate("""() => { const b = document.querySelector('.bub').getBoundingClientRect();
            const t = document.querySelector('.tag').getBoundingClientRect();
            return [Math.min(b.left, t.left), b.top, Math.max(b.right, t.right), t.bottom]; }""")
        await page.goto(f"{html}?v=A&chat=0&tags=0")
        await page.evaluate("document.fonts.ready")
        await page.screenshot(path=os.path.join(out, "bubble_bg.png"))
        await browser.close()
    return players, box


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: check_bubble.py <nametag_check binary> <output folder>")
    tool, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    players, box = asyncio.run(render(out))
    bg = Image.open(os.path.join(out, "bubble_bg.png")).convert("RGBA")
    raw = os.path.join(out, "bubble_bg.rgba")
    with open(raw, "wb") as f:
        f.write(bg.tobytes())
    tags = os.path.join(out, "bubble_tags.txt")
    with open(tags, "w") as f:
        for p in players:
            top = (p["y"] - 230 * p["s"] - 30) * SCALE
            color = int(p["c"].lstrip("#"), 16) << 8 | 0xFF
            f.write(f"{p['x'] * SCALE} {top} {p['hp']} 0 {color:08X} {p['name']} ({p['id']})\n")
            if p.get("bub"):
                f.write(f"bubble {p['x'] * SCALE} {top} FFFFFFFF {p['bub']}\n")
    code_raw = os.path.join(out, "bubble_code.rgba")
    subprocess.run([tool, str(ROOT / "source" / "ui"), raw, str(bg.width), str(bg.height), tags, code_raw], check=True)
    code = Image.frombytes("RGBA", bg.size, open(code_raw, "rb").read()).convert("RGB")
    code.save(os.path.join(out, "bubble_code.png"))
    demo = Image.open(os.path.join(out, "bubble_demo.png")).convert("RGB")
    crop = (int(box[0] * SCALE) - 12, int(box[1] * SCALE) - 12, int(box[2] * SCALE) + 12, int(box[3] * SCALE) + 12)
    a = np.asarray(demo.crop(crop)).astype(np.int32)
    c = np.asarray(code.crop(crop)).astype(np.int32)
    best = None
    for dy in range(-2, 3):
        for dx in range(-2, 3):
            err = np.abs(a[4:-4, 4:-4] - np.roll(np.roll(c, dy, 0), dx, 1)[4:-4, 4:-4]).mean()
            if best is None or err < best[0]:
                best = (err, dx, dy)
    print(f"bubble + tag {crop}: diff {best[0]:.2f} at shift ({best[1]:+d}, {best[2]:+d})")
    zoom = 3
    sheet = Image.new("RGB", ((crop[2] - crop[0]) * zoom, (crop[3] - crop[1]) * zoom * 2 + 18), (255, 46, 77))
    sheet.paste(demo.crop(crop).resize(((crop[2] - crop[0]) * zoom, (crop[3] - crop[1]) * zoom), Image.NEAREST), (0, 0))
    sheet.paste(code.crop(crop).resize(((crop[2] - crop[0]) * zoom, (crop[3] - crop[1]) * zoom), Image.NEAREST),
                (0, (crop[3] - crop[1]) * zoom + 18))
    sheet.save(os.path.join(out, "bubble_compare.png"))
    ok = best[0] <= 8.0 and abs(best[1]) <= 1 and abs(best[2]) <= 1
    print("bubble check:", "PASS" if ok else "FAIL")
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
