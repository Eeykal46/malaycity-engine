# Python 3, tools/demo/demo_menu.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo S18 menu server SA-MP (CreateMenu / ShowMenuForPlayer): gambar gaya A / B / C daripada demo_menu.html.
# Peraturan CLAUDE.md: tunjuk demo gambar dulu, user pilih, baru tulis kod.
#
#   python3 -I tools/demo/demo_menu.py <folder hasil>
#
# Hasil: menu_A.png, menu_B.png, menu_C.png (2 keadaan setiap satu).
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
LABELS = ["1 \u00b7 Shop, 2 columns (Rhino is switched off by the server)", "2 \u00b7 Full list, 12 rows (the most SA-MP allows)"]
STYLES = {
    "A": "STYLE A \u00b7 ORIGINAL GTA MENU (LIKE SA-MP ON PC) + 4 BUTTONS",
    "B": "STYLE B \u00b7 LAUNCHER FRAME (SAME AS YOUR DIALOGS)",
    "C": "STYLE C \u00b7 THUMB LIST ON THE RIGHT, TAP TWICE = SELECT",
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
        page.on("requestfailed", lambda r: print("not loaded:", r.url))
        for key, name in STYLES.items():
            lh, sh = 76, 46
            image = Image.new("RGB", (W * SCALE, lh + (H * SCALE + sh) * len(LABELS)), (5, 7, 12))
            draw = ImageDraw.Draw(image)
            draw.text((24, lh // 2), name, font=title, anchor="lm", fill=(255, 46, 77))
            for i, label in enumerate(LABELS):
                await page.goto((HERE / "demo_menu.html").as_uri() + f"?v={key}&s={i + 1}")
                await page.evaluate("document.fonts.ready")
                await page.wait_for_timeout(150)
                y = lh + i * (H * SCALE + sh)
                draw.text((24, y + sh // 2), label.upper(), font=small, anchor="lm", fill=(170, 170, 178))
                image.paste(Image.open(io.BytesIO(await page.screenshot())).convert("RGB"), (0, y + sh))
            image.save(os.path.join(out, f"menu_{key}.png"))
        await browser.close()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: demo_menu.py <output folder>")
    asyncio.run(main(sys.argv[1]))
