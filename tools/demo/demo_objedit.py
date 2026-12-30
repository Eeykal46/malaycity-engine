# Python 3, tools/demo/demo_objedit.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo S13 edit objek (EditObject 117, EditAttachedObject 116, SelectObject 27): gambar gaya A / B / C + mod pilih objek S
# daripada demo_objedit.html. Peraturan CLAUDE.md: tunjuk demo gambar dulu, user pilih, baru tulis kod.
#
#   python3 -I tools/demo/demo_objedit.py <folder hasil>
#
# Hasil: objedit_A.png, objedit_B.png, objedit_C.png (3 keadaan setiap satu) + objedit_S.png (2 keadaan).
import asyncio
import io
import os
import pathlib
import shutil
import sys

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

HERE = pathlib.Path(__file__).resolve().parent
W, H, SCALE = 844, 390, 2
EDIT = ["1 \u00b7 Move: finger drags X", "2 \u00b7 Rotate: finger turns Z", "3 \u00b7 Object on the player (hat): Scale is added"]
STYLES = {
    "A": ("STYLE A \u00b7 HANDLES ON THE OBJECT + BOTTOM BAR (OLD APP)", EDIT),
    "B": ("STYLE B \u00b7 3D ARROWS AND RINGS + THUMB BUTTONS", EDIT),
    "C": ("STYLE C \u00b7 PRECISE PANEL WITH SLIDERS", EDIT),
    "S": ("SELECT OBJECT \u00b7 SAME FOR ALL STYLES", ["1 \u00b7 Touch an object = selected",
                                                   "2 \u00b7 To cancel: open the key panel, ESC (like TextDraw select)"]),
}


async def main(out):
    os.makedirs(out, exist_ok=True)
    font = str(HERE.parents[1] / "source/ui/mcui/f/tektur900y.ttf")
    title, small = ImageFont.truetype(font, 34), ImageFont.truetype(font, 22)
    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await p.chromium.launch(executable_path=path, headless=True) if path else await p.chromium.launch()
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        page.on("pageerror", lambda e: print("page error:", e))
        for key, (name, labels) in STYLES.items():
            lh, sh = 76, 46
            image = Image.new("RGB", (W * SCALE, lh + (H * SCALE + sh) * len(labels)), (5, 7, 12))
            draw = ImageDraw.Draw(image)
            draw.text((24, lh // 2), name, font=title, anchor="lm", fill=(255, 46, 77))
            for i, label in enumerate(labels):
                await page.goto((HERE / "demo_objedit.html").as_uri() + f"?v={key}&s={i + 1}")
                await page.evaluate("document.fonts.ready")
                await page.wait_for_timeout(150)
                y = lh + i * (H * SCALE + sh)
                draw.text((24, y + sh // 2), label.upper(), font=small, anchor="lm", fill=(170, 170, 178))
                image.paste(Image.open(io.BytesIO(await page.screenshot())).convert("RGB"), (0, y + sh))
            image.save(os.path.join(out, f"objedit_{key}.png"))
        await browser.close()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: demo_objedit.py <output folder>")
    asyncio.run(main(sys.argv[1]))
