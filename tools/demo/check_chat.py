# Python 3, tools/demo/check_chat.py, Linux (Playwright + Chrome, Pillow, numpy).
# Semak log chat S4 gaya A dalam mcui SEBENAR (source/ui/mcui/index.html, event "cmsg" macam source/samp/core/chat.cpp hantar)
# lawan demo yang user pilih (tools/demo/demo_chat.html ?v=A). mcui dirender lutsinar dan ditindih atas demo &chat=0,
# kemudian zon chat dibanding piksel demi piksel. Juga keadaan menaip: bar chat dibuka + papan kekunci 50%, dan tetapan
# S19b + S20 (event "chat_opts"): cap masa /timestamp, saiz tulisan /fontsize, bilangan baris /pagesize, fontface + fontweight.
#
#   python3 -I tools/demo/check_chat.py <output folder>   -> chat_demo_A.png, chat_mcui_A.png, chat_typing_A.png,
#                                                            chat_options.png
import asyncio
import json
import os
import pathlib
import re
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
    shutil.copytree(ROOT / "source" / "ui" / "mcui", os.path.join(tmp, "mcui"))
    shutil.copytree(ROOT / "source" / "ui" / "launcher", os.path.join(tmp, "launcher"))
    demo = (ROOT / "tools" / "demo" / "demo_chat.html").as_uri()
    mcui = pathlib.Path(tmp, "mcui", "index.html").as_uri()
    async with async_playwright() as p:
        path = chrome()
        # tanpa huruf LCD (warna di tepi huruf): demo ada latar, mcui telus, jadi di mesin GitHub hanya demo yang kena
        browser = await p.chromium.launch(headless=True, args=["--disable-lcd-text"], **({"executable_path": path} if path else {}))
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
        options, shots = [], []
        for ts, fs in ((1, 0), (1, -3), (1, 5), (0, 0)):
            await ui.evaluate(f"MC.recv('chat_opts', {json.dumps({'ts': ts, 'fs': fs})})")
            await ui.wait_for_timeout(100)
            options.append(await ui.evaluate("""() => {const ch=document.getElementById('ch'),l=ch.lastChild,i=l.querySelector('i'),
                b=ch.getBoundingClientRect(),q=l.getBoundingClientRect();
                return {size:parseFloat(getComputedStyle(l).fontSize),line:q.height,height:b.height,bottom:b.bottom,last:q.bottom,
                stamp:i.getBoundingClientRect().width>0?i.textContent:'',colour:getComputedStyle(i).color}}"""))
            shots.append(os.path.join(tmp, f"options{len(shots)}.png"))
            await ui.screenshot(path=shots[-1], omit_background=True)
        # S20: bilangan baris; panel kekunci terbuka betul-betul di bawah log dan dalam skrin; tertutup (satu kekunci di kiri log):
        # sama, tapi tak turun ke atas butang tembak kiri GTA (24 Dis); fon dari sa-mp.cfg
        pages = []
        await ui.add_style_tag(content="#kp{transition:none!important}")
        await ui.evaluate("MC.recv('conn', 1); MC.recv('kp', 1)")
        for is_open in (0, 1):
            if is_open:
                await ui.evaluate("MC.recv('sa', {f: 'PUT PHONE AWAY'})")
            for ps, fs in ((9, 0), (5, 0), (15, 0), (20, 0), (20, 5)):
                await ui.evaluate(f"MC.recv('chat_opts', {json.dumps({'ts': 0, 'fs': fs, 'ps': ps, 'fw': 700, 'ff': ''})})")
                pages.append([is_open, ps, fs] + await ui.evaluate("""() => {const b=document.getElementById('ch').getBoundingClientRect(),
                    k=document.getElementById('kp').getBoundingClientRect();
                    return [b.height, k.top - b.bottom, k.bottom]}"""))
        await ui.evaluate("MC.recv('chat_opts', {ts: 0, fs: 0, ps: 9, fw: 400, ff: 'Courier New'})")
        face = await ui.evaluate("""() => {const c=getComputedStyle(document.querySelector('#ch .l')); return [c.fontWeight, c.fontFamily]}""")
        await ui.evaluate("MC.recv('chat_opts', {ts: 0, fs: 0, ps: 9, fw: 400, ff: 'x\";}'})")
        face += [await ui.evaluate("getComputedStyle(document.querySelector('#ch .l')).fontFamily")]
        # saiz besar masa menaip: log masih di antara tepi atas dan bar chat
        await ui.evaluate("MC.recv('chat_opts', {ts: 1, fs: 5}); MC.recv('chat'); MC.recv('kbh', 0.5);")
        await ui.wait_for_timeout(300)
        typing_big = await ui.evaluate("""() => {const b=document.getElementById('ch').getBoundingClientRect(),
            c=document.querySelector('#cb .cbar').getBoundingClientRect(); return [b.top, b.bottom, c.top]}""")
        await ui.evaluate("MC.recv('chat_opts', {ts: 0, fs: 0}); MC.recv('chat_close')")
        await ui.evaluate("MC.recv('chat'); MC.recv('kbh', 0.5);")
        await ui.evaluate("document.getElementById('cbIn').value='hello everyone';document.getElementById('cbCnt').textContent='14/128'")
        await ui.wait_for_timeout(300)
        await ui.screenshot(path=os.path.join(tmp, "uik.png"), omit_background=True)
        # bar chat ditutup dengan tiga cara tanpa baris chat baru: ketikan pada baris terakhir mesti masih buka chat (27 Dis 2026)
        reopens = []
        for name, close in (("send", "document.getElementById('cbSend').click()"), ("Back", "MC.back()"),
                            ("touch outside", "document.getElementById('cbDim').click()")):
            await ui.evaluate("MC.recv('chat'); MC.recv('kbh', 0.5);")
            await ui.wait_for_timeout(200)
            await ui.evaluate(close + "; MC.recv('kbh', 0)")
            await ui.wait_for_timeout(300)
            reopens.append((name, await ui.evaluate("""() => {const g=document.createRange();
                g.selectNodeContents(document.getElementById('ch').lastElementChild);const r=g.getBoundingClientRect(),
                x=(r.left+10)/innerWidth,y=(r.top+r.height/2)/innerHeight;
                return JSON.parse(window.__hots||'[]').some(a=>x>=a[0]&&x<=a[0]+a[2]&&y>=a[1]&&y<=a[1]+a[3])}""")))
        # permainan biasa (bar chat tutup, log + kekunci nampak): tiada animasi yang tak berhenti, sebab setiap satu memaksa Android melukis
        # semula seluruh lapisan UI di atas game pada setiap bingkai skrin (27 Dis 2026)
        await ui.evaluate("MC.recv('sa', null)")  # special action = LED kekunci F memang berdenyut
        endless = await ui.evaluate("""() => document.getAnimations().filter(a => a.effect.getTiming().iterations === Infinity &&
            a.effect.target.getClientRects().length).map(a => (a.animationName || '?') + ' on ' + (a.effect.target.id || a.effect.target.className))""")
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
    ok = mean < 1.0 and big < 0.5
    print(f"nothing on the game screen moves forever: {'OK' if not endless else 'FAIL ' + ', '.join(endless)}")
    ok = ok and not endless
    for name, reached in reopens:
        print(f"a touch on the chat log after closing the bar ({name}): {'OK' if reached else 'FAIL'}")
        ok = ok and reached
    sheet = Image.new("RGB", (W * SCALE, 215 * SCALE * 3), (12, 12, 16))
    for i, name in enumerate(shots[:3]):
        picture = Image.open(os.path.join(tmp, "bg.png")).convert("RGBA")
        picture.alpha_composite(Image.open(name).convert("RGBA"))
        sheet.paste(picture.convert("RGB").crop((0, 0, W * SCALE, 215 * SCALE)), (0, 215 * SCALE * i))
    sheet.resize((W * 3 // 2, 215 * 9 // 2), Image.LANCZOS).save(os.path.join(out, "chat_options.png"))
    for (ts, k), o in zip(((1, 1.0), (1, 0.625), (1, 1.625), (0, 1.0)), options):
        good = (abs(o["size"] - 10 * k) < 0.1 and abs(o["line"] - 10.58 * k) < 0.2 and abs(o["height"] - 9 * o["line"]) < 0.5 and
                abs(o["last"] - o["bottom"]) < 1 and o["colour"] == "rgb(255, 255, 255)" and
                (re.fullmatch(r"\[\d\d:\d\d:\d\d\] ", o["stamp"]) is not None if ts else o["stamp"] == ""))
        print(f"time stamps {'on' if ts else 'off'}, size x{k}: {'OK' if good else 'FAIL'} {o}")
        ok = ok and good
    for is_open, ps, fs, height, gap, bottom in pages:
        line = 10.578 * (16 + 2 * fs) / 16
        want = line * min(ps, int((H - 9 - 89) / line + 0.01))  # baris penuh sahaja
        shoot = 0.5513 * H - 0.031875 * W  # tepi atas butang tembak kiri GTA (tools/layout_check/gta_buttons.py)
        place = 5.78 if is_open else min(5.78, shoot - 39 - (46 + want))
        good = abs(height - want) < 0.5 and abs(gap - place) < 0.3 and bottom <= (H - 1 if is_open else shoot)
        print(f"{ps} lines, size {fs:+d}, keys {'open' if is_open else 'closed'}: {'OK' if good else 'FAIL'} log {height:.1f} px, "
              f"key panel {gap:.1f} px below, ends at {bottom:.0f}")
        ok = ok and good
    good = face[0] == "400" and face[1].startswith('"Courier New"') and face[2].startswith("McSans")
    print(f"font face and weight: {'OK' if good else 'FAIL'} {face}")
    ok = ok and good
    good = typing_big[0] >= 0 and typing_big[1] <= typing_big[2] + 1
    print(f"biggest text while typing: log {typing_big[0]:.0f}-{typing_big[1]:.0f} px, chat bar from {typing_big[2]:.0f} px: "
          f"{'OK' if good else 'FAIL'}")
    ok = ok and good
    shutil.rmtree(tmp, ignore_errors=True)
    print("chat A check:", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_chat.py <output folder>")
    os.makedirs(sys.argv[1], exist_ok=True)
    sys.exit(asyncio.run(main(sys.argv[1])))
