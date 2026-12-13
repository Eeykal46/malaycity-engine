# Python 3, tools/demo/demo_chat.py, Linux (Playwright + Chrome, Pillow).
# Render demo chat S4 (demo_chat.html) gaya A/B/C, setiap satu dua keadaan: main (atas) dan menaip (bawah). Keadaan
# menaip = demo &k=1 (papan kekunci tempat letak) + bar chat mcui SEBENAR (mc/ui/mcui/index.html, gaya A Okt 2026)
# dibuka dengan MC.recv('chat') + MC.recv('kbh', 0.5), dirender lutsinar dan ditindih. Susun atur folder macam bundle
# app (assets/mcui + assets/launcher) supaya fon McMono ../launcher/... dijumpai.
#
#   python3 -I tools/demo/demo_chat.py <output folder>      -> chat_A.png chat_B.png chat_C.png
import asyncio
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 3
KEYBOARD = 195 / 390  # tinggi papan kekunci tempat letak dalam demo (pecahan skrin)


def chrome():
    for name in ("google-chrome", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    return None


async def main(out):
    tmp = tempfile.mkdtemp(prefix="mc_demo_chat_")
    shutil.copytree(ROOT / "mc" / "ui" / "mcui", os.path.join(tmp, "mcui"))
    shutil.copytree(ROOT / "platform" / "ios" / "launcher" / "assets" / "launcher", os.path.join(tmp, "launcher"))
    demo = (ROOT / "tools" / "demo" / "demo_chat.html").as_uri()
    mcui = pathlib.Path(tmp, "mcui", "index.html").as_uri()
    async with async_playwright() as p:
        path = chrome()
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        # bar chat mcui sebenar (lutsinar)
        ui = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await ui.add_init_script("window.mcNative={send:function(){},setModal:function(){},setHot:function(){}};")
        await ui.goto(mcui)
        await ui.evaluate("document.fonts.ready")
        await ui.evaluate(f"MC.recv('chat'); MC.recv('kbh', {KEYBOARD});")
        await ui.evaluate("document.getElementById('cbIn').value='hello everyone';document.getElementById('cbCnt').textContent='14/128'")
        await ui.wait_for_timeout(300)
        bar = os.path.join(tmp, "bar.png")
        await ui.screenshot(path=bar, omit_background=True)
        for v in ("A", "B", "C"):
            shots = []
            for k in (0, 1):
                await page.goto(f"{demo}?v={v}&k={k}")
                await page.evaluate("document.fonts.ready")
                await page.wait_for_timeout(150)
                shot = os.path.join(tmp, f"{v}{k}.png")
                await page.screenshot(path=shot)
                img = Image.open(shot).convert("RGBA")
                if k:
                    img.alpha_composite(Image.open(bar).convert("RGBA"))
                shots.append(img)
            sheet = Image.new("RGB", (W * SCALE, H * SCALE * 2 + 12), (255, 46, 77))
            sheet.paste(shots[0].convert("RGB"), (0, 0))
            sheet.paste(shots[1].convert("RGB"), (0, H * SCALE + 12))
            d = ImageDraw.Draw(sheet)
            sheet.save(os.path.join(out, f"chat_{v}.png"))
            print(os.path.join(out, f"chat_{v}.png"))
        await browser.close()
    shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: demo_chat.py <output folder>")
    os.makedirs(sys.argv[1], exist_ok=True)
    asyncio.run(main(sys.argv[1]))
