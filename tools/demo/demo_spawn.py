# Python 3, tools/demo/demo_spawn.py, Linux/macOS (Playwright + Chrome).
# Gambar demo skrin pilih kelas SA-MP (fasa S2) dari tools/demo/demo_spawn.html, saiz iPhone 13 Pro landskap
# (844x390 CSS px @3x = 2532x1170, sama tangkapan skrin user). Demo sahaja: user pilih dulu, baru kod mcui ditulis.
#
#   python3 -I tools/demo/demo_spawn.py <folder hasil>
#
# Hasil: spawn_A.png (sama app Android lama), spawn_A2.png (butang A + info kelas dalam pulau atas),
# spawn_B.png (butang tepi ikut ibu jari).
import asyncio
import os
import pathlib
import shutil
import sys

from playwright.async_api import async_playwright


def chrome():
    for nama in ("google-chrome", "chromium", "chromium-browser"):
        laluan = shutil.which(nama)
        if laluan:
            return laluan
    return None


async def utama(keluar):
    html = pathlib.Path(__file__).with_name("demo_spawn.html").resolve().as_uri()
    os.makedirs(keluar, exist_ok=True)
    async with async_playwright() as p:
        laluan = chrome()
        browser = await p.chromium.launch(executable_path=laluan, headless=True) if laluan else \
            await p.chromium.launch(headless=True)
        halaman = await browser.new_page(viewport={"width": 844, "height": 390}, device_scale_factor=3)
        for v in ("A", "A2", "B"):
            await halaman.goto(f"{html}?v={v}")
            await halaman.evaluate("document.fonts.ready")
            fail = os.path.join(keluar, f"spawn_{v}.png")
            await halaman.screenshot(path=fail)
            print(fail)
        await browser.close()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("guna: demo_spawn.py <folder hasil>")
    asyncio.run(utama(sys.argv[1]))
