# Python 3, tools/demo/demo_action.py, Linux (Playwright + Chrome, Pillow).
# Render demo butang special action S5b (demo_action.html) gaya 1-4. Setiap gaya satu gambar: menari (atas) dan
# pegang bir (bawah).
#
#   python3 -I tools/demo/demo_action.py <output folder>      -> action_1.png .. action_4.png
import asyncio
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
GAP = 8


def chrome():
    for name in ("google-chrome", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    return None


async def main(out):
    os.makedirs(out, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix="mc_demo_action_")
    demo = (ROOT / "tools" / "demo" / "demo_action.html").as_uri()
    async with async_playwright() as p:
        path = chrome()
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        for v in ("1", "2", "3", "4"):
            shots = []
            for s in ("dance", "beer"):
                await page.goto(f"{demo}?v={v}&s={s}")
                await page.evaluate("document.fonts.ready")
                await page.wait_for_timeout(150)
                shot = os.path.join(tmp, f"{v}{s}.png")
                await page.screenshot(path=shot)
                shots.append(Image.open(shot).convert("RGB"))
            img = Image.new("RGB", (W * SCALE, H * SCALE * 2 + GAP), (0, 0, 0))
            img.paste(shots[0], (0, 0))
            img.paste(shots[1], (0, H * SCALE + GAP))
            img.save(os.path.join(out, f"action_{v}.png"))
        await browser.close()
    shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    asyncio.run(main(sys.argv[1] if len(sys.argv) > 1 else "."))
