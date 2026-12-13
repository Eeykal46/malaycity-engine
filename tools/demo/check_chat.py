# Python 3, tools/demo/check_chat.py, Linux (Playwright + Chrome, Pillow, numpy).
# Semak log chat S4 gaya A dalam mcui SEBENAR (mc/ui/mcui/index.html, event "cmsg" macam mc/samp/core/chat.cpp hantar)
# lawan demo yang user pilih (tools/demo/demo_chat.html ?v=A). mcui dirender lutsinar dan ditindih atas demo &chat=0,
# kemudian zon chat dibanding piksel demi piksel. Juga keadaan menaip: bar chat dibuka + papan kekunci 50%.
#
#   python3 -I tools/demo/check_chat.py <output folder>   -> chat_demo_A.png, chat_mcui_A.png, chat_typing_A.png
import asyncio
import json
import os
import pathlib
import shutil
import sys
import tempfile

import numpy as np
from PIL import Image
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 3
# sama dengan LINES demo_chat.html (nama + warna nama, atau mesej client dengan kod warna)
LINES = [
    {"c": "FFFFFF", "t": "{FFFFFF}[TEST] Welcome Eeykal. Type {3FBF5A}/s4{FFFFFF} to start the chat test."},
    {"n": "MC_Walker", "nc": "33CCFF", "c": "FFFFFF", "t": "hello from the NPC"},
    {"c": "FFFFFF", "t": "{FF2E4D}[ADMIN]{FFFFFF} Server restart in {3FBF5A}5{FFFFFF} minutes."},
    {"c": "FFFFFF", "t": "{C2A2DA}* Siti_Nur waves at everyone."},
    {"n": "Siti_Nur", "nc": "B36BFF", "c": "FFFFFF",
     "t": "this is a long message to show how the chat wraps onto the next line when one line is too long for the chat box"},
    {"c": "FFFFFF", "t": "{A9C4E4}[PM] from Ali_Bakar: see you at Grove Street"},
    {"c": "FFFFFF", "t": "{FFFFFF}SERVER: Unknown command."},
    {"n": "Eeykal", "nc": "3FBF5A", "c": "FFFFFF", "t": "ok, the S4 chat works"},
]


def chrome():
    for name in ("google-chrome", "chromium", "chromium-browser"):
        path = shutil.which(name)
        if path:
            return path
    return None


async def main(out):
    tmp = tempfile.mkdtemp(prefix="mc_check_chat_")
    shutil.copytree(ROOT / "mc" / "ui" / "mcui", os.path.join(tmp, "mcui"))
    shutil.copytree(ROOT / "platform" / "ios" / "launcher" / "assets" / "launcher", os.path.join(tmp, "launcher"))
    demo = (ROOT / "tools" / "demo" / "demo_chat.html").as_uri()
    mcui = pathlib.Path(tmp, "mcui", "index.html").as_uri()
    async with async_playwright() as p:
        path = chrome()
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        for name, url in (("demo", f"{demo}?v=A"), ("bg", f"{demo}?v=A&chat=0"), ("bgk", f"{demo}?v=A&chat=0&k=1")):
            await page.goto(url)
            await page.evaluate("document.fonts.ready")
            await page.wait_for_timeout(150)
            await page.screenshot(path=os.path.join(tmp, name + ".png"))
        ui = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await ui.add_init_script("window.mcNative={send:function(){},setModal:function(){},setHot:function(){},"
                                 "setHots:function(j){window.__hots=j}};")
        await ui.goto(mcui)
        await ui.evaluate("document.fonts.ready")
        for line in LINES:
            await ui.evaluate(f"MC.recv('cmsg', {json.dumps(line)})")
        await ui.wait_for_timeout(200)
        await ui.screenshot(path=os.path.join(tmp, "ui.png"), omit_background=True)
        hots = await ui.evaluate("window.__hots || '[]'")
        await ui.evaluate("MC.recv('chat'); MC.recv('kbh', 0.5);")
        await ui.evaluate("document.getElementById('cbIn').value='hello everyone';document.getElementById('cbCnt').textContent='14/128'")
        await ui.wait_for_timeout(300)
        await ui.screenshot(path=os.path.join(tmp, "uik.png"), omit_background=True)
        await browser.close()

    demo_img = Image.open(os.path.join(tmp, "demo.png")).convert("RGB")
    code = Image.open(os.path.join(tmp, "bg.png")).convert("RGBA")
    code.alpha_composite(Image.open(os.path.join(tmp, "ui.png")).convert("RGBA"))
    code = code.convert("RGB")
    typing = Image.open(os.path.join(tmp, "bgk.png")).convert("RGBA")
    typing.alpha_composite(Image.open(os.path.join(tmp, "uik.png")).convert("RGBA"))
    demo_img.save(os.path.join(out, "chat_demo_A.png"))
    code.save(os.path.join(out, "chat_mcui_A.png"))
    typing.convert("RGB").save(os.path.join(out, "chat_typing_A.png"))
    zone = (int(131.7 * SCALE) - 6, 46 * SCALE - 6, int((131.7 + 494.5) * SCALE) + 6, int((46 + 95.22) * SCALE) + 6)
    a = np.asarray(demo_img.crop(zone)).astype(np.int32)
    b = np.asarray(code.crop(zone)).astype(np.int32)
    diff = np.abs(a - b)
    mean, big = diff.mean(), (diff.max(axis=2) > 48).mean() * 100
    print(f"chat zone {zone}: mean diff {mean:.3f}, pixels > 48: {big:.3f}%")
    print("hot rects (fraction of screen):", hots)
    shutil.rmtree(tmp, ignore_errors=True)
    ok = mean < 1.0 and big < 0.5
    print("chat A check:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_chat.py <output folder>")
    os.makedirs(sys.argv[1], exist_ok=True)
    sys.exit(asyncio.run(main(sys.argv[1])))
