# Python 3, tools/demo/demo_nametag.py, Linux/macOS (Playwright + Chrome).
# Gambar demo nametag + bar health/armour pemain lain (fasa S3) dari tools/demo/demo_nametag.html, saiz iPhone 13 Pro
# landskap (844x390 CSS px @3x = 2532x1170). Demo sahaja: user pilih gaya dulu, baru kod ditulis.
#
#   python3 -I tools/demo/demo_nametag.py <output folder> [afk]
#
# Hasil: nametag_A.png (app Android lama), nametag_B.png (SA-MP asli), nametag_C.png (pulau launcher).
# Dengan "afk": afk_A.png, afk_B.png, afk_C.png = ikon AFK S19a atas nametag gaya B.
import asyncio
import os
import pathlib
import shutil
import sys

from playwright.async_api import async_playwright


def chrome():
    for name in ("google-chrome", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    return None


async def main(out, afk):
    html = pathlib.Path(__file__).with_name("demo_nametag.html").resolve().as_uri()
    os.makedirs(out, exist_ok=True)
    async with async_playwright() as p:
        path = chrome()
        browser = await p.chromium.launch(executable_path=path, headless=True) if path else \
            await p.chromium.launch(headless=True)
        page = await browser.new_page(viewport={"width": 844, "height": 390}, device_scale_factor=3)
        for v in ("A", "B", "C"):
            await page.goto(f"{html}?v=B&afk={v}" if afk else f"{html}?v={v}")
            await page.evaluate("document.fonts.ready")
            out_path = os.path.join(out, f"{'afk' if afk else 'nametag'}_{v}.png")
            await page.screenshot(path=out_path)
            print(out_path)
        await browser.close()


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3) or (len(sys.argv) == 3 and sys.argv[2] != "afk"):
        sys.exit("usage: demo_nametag.py <output folder> [afk]")
    asyncio.run(main(sys.argv[1], len(sys.argv) == 3))
