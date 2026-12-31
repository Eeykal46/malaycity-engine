#!/usr/bin/env python3
"""Python 3 + Playwright + Pillow, tools/demo/demo_pc_keys.py: gambar demo kekunci F1, F5, F11 dan voice di PC (fasa P4) untuk user pilih.

    python3 tools/demo/demo_pc_keys.py <folder gambar game 1920x1080> <fail keluar.jpg>

mcui sebenar (mod PC) atas gambar game sebenar dari workflow "PC screens" bahagian scenes. F1 = kotak dialog yang sedia ada, F5 (dua gaya) dan F11 =
CSS di sini, dipindah ke pc.css bila dia pilih.
"""
import asyncio
import json
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
SCENES, OUT = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
sys.path.insert(0, str(REPO / "tools/layout_check"))
import states  # noqa: E402

FONTS = REPO / "source/ui/mcui/f"
W = 1600
NATIVE = "window.mcNative={send(){},setModal(){},setHots(){},setHot(){},setPointer(){},takeKeys(){}}"
KEYS = [("T, `, F6", "Chat"), ("TAB", "Player list"), ("F1", "This list"), ("F4", "Choose another class after the next death"), ("F5", "Network statistics (hold)"),
        ("F7", "Chat: normal, no outline, hidden"), ("F8", "Save a picture"), ("F9", "Kill feed on or off"), ("F10", "Hide everything (hold)"),
        ("F11", "Voice settings"), ("PAGE UP / DOWN", "Older and newer chat lines"), ("G", "Enter a vehicle as passenger"), ("Y, N, H, 2, ALT", "Keys for the server's own scripts")]
STATS = [("Download", "18.42 KB/s"), ("Upload", "6.07 KB/s"), ("Ping", "38 ms"), ("Packet loss", "0.0 %"), ("Players near you", "14"), ("Vehicles", "87 (41 models)"),
         ("Objects", "612"), ("Lag compensation", "1"), ("On foot send rate", "30 ms"), ("Streaming memory", "214 / 512 MB"), ("Game memory", "912 MB"), ("FPS", "60")]
STYLE = """
#nsA,#nsB{position:fixed;z-index:6}
#nsA{left:23px;top:20px;font:700 13.4px/16.2px McSans,Arial,sans-serif;color:#fff;text-shadow:0 0 2px #000,0 0 2px #000,1px 1px 0 #000,-1px -1px 0 #000,1px -1px 0 #000,-1px 1px 0 #000}
#nsA b{color:var(--red)}
#nsB{left:23px;top:20px;width:300px;padding:0 0 8px;background:rgba(6,4,8,.86);clip-path:polygon(9px 0,100% 0,100% calc(100% - 9px),calc(100% - 9px) 100%,0 100%,0 9px)}
#nsB h4{margin:0 0 6px;padding:8px 14px 7px;background:var(--red);color:#fff;font:900 14px McTek,Impact,sans-serif;letter-spacing:.05em}
#nsB div{display:flex;justify-content:space-between;padding:3px 14px;font:700 12.6px McSans,Arial,sans-serif;color:#fff}
#nsB div span:first-child{color:#b9b5bf}
#vm .dim{position:fixed;inset:0;background:rgba(5,2,4,.5);z-index:44}
#vm .panel{position:fixed;z-index:45;left:50%;top:50%;transform:translate(-50%,-50%);width:560px;isolation:isolate}
#vm .panel::after{content:"";position:absolute;inset:0;z-index:-2;background:rgba(8,6,10,.92);clip-path:polygon(14px 0,100% 0,100% calc(100% - 14px),calc(100% - 14px) 100%,0 100%,0 14px)}
#vm .gahd{display:flex;align-items:center;justify-content:space-between;height:46px;padding:0 18px;border-bottom:1px solid rgba(255,46,77,.55)}
#vm .gat{font:900 16px McTek,Impact,sans-serif;letter-spacing:.05em;color:#fff}
#vm .gatag{font:11px McMono,monospace;letter-spacing:.14em;color:rgba(255,255,255,.45)}
#vm .vmb{padding:12px 18px 0;display:flex;flex-direction:column;gap:12px}
#vm table{width:100%;border-spacing:0 3px}
#vm td{height:35px;padding:0 12px;font:600 13px LInter,Inter,sans-serif;color:rgba(255,255,255,.86);background:rgba(255,255,255,.04);border:0;border-radius:0}
#vm tr.on td{background:rgba(255,46,77,.17);color:#fff;box-shadow:inset 3px 0 0 var(--red),inset -1px 0 0 rgba(255,46,77,.9),inset 0 1px 0 rgba(255,46,77,.9),inset 0 -1px 0 rgba(255,46,77,.9)}
#vm .vml{display:flex;align-items:center;gap:14px;font:600 13px LInter,Inter,sans-serif;color:rgba(255,255,255,.86)}
#vm .vml span{width:64px}#vm .vml span:last-child{text-align:right;color:rgba(255,255,255,.5)}
#vm .vms{flex:1;height:4px;background:rgba(255,255,255,.16);position:relative}#vm .vms i{position:absolute;left:0;top:0;bottom:0;background:var(--red)}
#vm .vms b{position:absolute;top:-7px;width:11px;height:18px;margin-left:-5px;background:#fff;clip-path:polygon(4px 0,100% 0,calc(100% - 4px) 100%,0 100%)}
#vm .vmm{flex:1;display:flex;gap:4px}#vm .vmm i{flex:1;height:14px;background:rgba(255,255,255,.12);clip-path:polygon(3px 0,100% 0,calc(100% - 3px) 100%,0 100%)}#vm .vmm i.on{background:var(--red)}
#vm .gaft{display:flex;justify-content:flex-end;padding:16px 18px;gap:10px}
#vm .gabtn{display:flex;align-items:center;justify-content:center;height:36px;min-width:104px;padding:0 22px;font:700 12px LInter,Inter,sans-serif;letter-spacing:.08em;text-transform:uppercase;color:#fff;
  background:rgba(255,255,255,.07);clip-path:polygon(8px 0,100% 0,100% calc(100% - 8px),calc(100% - 8px) 100%,0 100%,0 8px)}
#vm .gabtn.p{background:var(--red)}"""


def label(d, y, text):
    font = ImageFont.truetype(str(FONTS / "LiberationSans-Bold.ttf"), 34)
    d.rectangle([0, y, d.textlength(text, font=font) + 56, y + 58], fill=(255, 46, 77))
    d.text((28, y + 9), text, font=font, fill="white")


async def main():
    temp = pathlib.Path(tempfile.mkdtemp())
    path = shutil.which("google-chrome") or shutil.which("chromium")
    pictures = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path) if path else p.chromium.launch())

        async def shot(name, text, script, events=(), hud=True):
            page = await browser.new_page(viewport={"width": 1351, "height": 760}, device_scale_factor=W / 1351)
            page.on("pageerror", lambda e: print("PAGE ERROR", e))
            await page.add_init_script(NATIVE)
            await page.goto((REPO / "source/ui/mcui/index.html").as_uri() + "?pc=1")
            await page.evaluate("document.fonts.ready")
            picture = SCENES / f"los_santos_day{'' if hud else '_clean'}.jpg"
            await page.evaluate("([u,css])=>{document.documentElement.style.background='#000 url('+JSON.stringify(u)+') center/100% 100%';"
                                "document.body.style.background='none';document.head.insertAdjacentHTML('beforeend','<style>'+css+'</style>')}", [picture.as_uri(), STYLE])
            for ev, d in events:
                await page.evaluate("([e,d])=>MC.recv(e,d)", [ev, d])
            if script:
                await page.evaluate(script)
            await page.wait_for_timeout(900)
            file = temp / f"{name}.png"
            await page.screenshot(path=str(file))
            pictures.append((text, Image.open(file)))
            await page.close()

        lines = "\n".join(f"{{FF2E4D}}{k}{chr(9) * (1 if len(k) > 9 else 2)}{{FFFFFF}}{t}" for k, t in KEYS)
        play = states.PLAY
        await shot("f1", "F1 = senarai kekunci (kotak dialog yang sama)", None, [*play, ["dlg", {"id": -1, "st": 0, "t": "SA-MP Keys", "m": lines, "b1": "OK", "b2": ""}]])
        text = "".join(f"<br>{a}: {b}" for a, b in STATS)
        rows = "".join(f"<div><span>{a}</span><span>{b}</span></div>" for a, b in STATS)
        hide = "document.body.insertAdjacentHTML('beforeend',%s);document.querySelectorAll('#ch,#kf,#isl').forEach(e=>e.style.display='none')"
        await shot("f5a", "F5 (tahan): gaya 1 = teks sahaja, macam SA-MP asal", hide % json.dumps(f'<div id="nsA"><b>Client Network Stats</b>{text}</div>'), play, hud=False)
        await shot("f5b", "F5 (tahan): gaya 2 = kotak gaya MALAYCITY", hide % json.dumps(f'<div id="nsB"><h4>NETWORK STATS</h4>{rows}</div>'), play, hud=False)
        devices = ["Default device", "Headset (Logitech G435)", "Microphone (Realtek Audio)", "Webcam C270"]
        rows = "".join(f'<tr{" class=on" if i == 1 else ""}><td>{d}</td></tr>' for i, d in enumerate(devices))
        bars = "".join(f'<i class="{"on" if i < 13 else ""}"></i>' for i in range(20))
        panel = f"""<div id="vm"><div class="dim"></div><div class="panel"><div class="gahd"><div class="gat gx">VOICE</div><span class="gatag">MICROPHONE</span></div>
          <div class="vmb"><div class="dlist"><table>{rows}</table></div><div class="vml"><span>Volume</span><div class="vms"><i style="width:80%"></i><b style="left:80%"></b></div><span>80%</span></div>
          <div class="vml"><span>Level</span><div class="vmm">{bars}</div><span>LIVE</span></div></div>
          <div class="gaft"><div class="gabtn">Test</div><div class="gaglow"><div class="gabtn p">Close</div></div></div></div></div>"""
        await shot("f11", "F11 = pilih mikrofon (gaya kotak dialog)", "document.body.classList.add('mdl');document.body.insertAdjacentHTML('beforeend',%s)" % json.dumps(panel), play)
        await browser.close()
    h = W * 9 // 16
    sheet = Image.new("RGB", (W, 210 + len(pictures) * (h + 74)), (11, 5, 8))
    d = ImageDraw.Draw(sheet)
    d.text((36, 26), "PC: F1, F5, F11", font=ImageFont.truetype(str(FONTS / "tektur900y.ttf"), 92), fill="white")
    d.text((40, 142), "Yang lain (F4, F6 - F10, B) tiada kotak baru.", font=ImageFont.truetype(str(FONTS / "LiberationSans-Bold.ttf"), 38), fill=(200, 200, 208))
    y = 210
    for text, picture in pictures:
        label(d, y, text)
        sheet.paste(picture.convert("RGB").resize((W, h), Image.LANCZOS), (0, y + 58))
        y += h + 74
    sheet.save(OUT, quality=88)
    print(OUT, sheet.size, f"{OUT.stat().st_size // 1024} KB")


asyncio.run(main())
