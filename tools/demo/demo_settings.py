# Python 3, tools/demo/demo_settings.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo S20: tempat tetapan SA-MP (sa-mp.cfg) + kekunci F4 (pilih kelas semula lepas mati). mcui dan launcher SEBENAR,
# hanya bahagian baru dilukis di sini. CLAUDE.md: tunjuk demo gambar dulu, user pilih, baru tulis kod.
#   A = panel tengah (kekunci gear) + kekunci F4 dalam panel kekunci
#   B = laci kanan (kekunci gear), log chat berubah terus, F4 = butang pertama dalam laci
#   C = tetapan dalam launcher sahaja, F4 = butang dalam senarai pemain
#   launcher = tab baru "SA-MP" (alamat server), sama untuk A dan B
#
#   python3 -I tools/demo/demo_settings.py <folder hasil>
import asyncio
import functools
import http.server
import io
import json
import os
import pathlib
import re
import shutil
import sys
import tempfile
import threading

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
CHAT = [
    {"c": "FFFFFF", "t": "{FFFFFF}SA-MP {B9C9BF}0.3.7{FFFFFF} Started"},
    {"c": "FFFFFF", "t": "Connected to {B9C9BF}Los Santos Roleplay"},
    {"n": "Siti_Nur", "nc": "B36BFF", "c": "FFFFFF", "t": "anyone near Grove Street?"},
    {"c": "FFFFFF", "t": "{FF2E4D}[ADMIN]{FFFFFF} Server restart in {3FBF5A}5{FFFFFF} minutes."},
    {"n": "Ali_Bakar", "nc": "33CCFF", "c": "FFFFFF", "t": "yes, at the pizza shop"},
    {"c": "FFFFFF", "t": "{C2A2DA}* Siti_Nur waves at everyone."},
    {"n": "Haikal", "nc": "3FBF5A", "c": "FFFFFF", "t": "on my way"},
]
PLAYERS = {"srv": "Los Santos Roleplay", "me": 0, "p": [
    [0, "Haikal", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0], [2, "Siti_Nur", "4ADE80", 42, 41, 0],
    [3, "Ah_Chong", "FFFFFF", 8, 96, 0], [7, "Kumar_R", "FF8AD8", 120, 63, 0]]}
GEAR = re.search(r'id="bSet"[^>]*>(<svg.*?</svg>)', (ROOT / "platform/ios/launcher/assets/launcher/index.html").read_text(encoding="utf-8")).group(1)
CSS = """
#set,#set *,#set *:before,#set *:after,.cc{
  --cut:polygon(var(--k) 0,100% 0,100% calc(100% - var(--k)),calc(100% - var(--k)) 100%,0 100%,0 var(--k));
  --ring:polygon(evenodd,var(--k) 0,100% 0,100% calc(100% - var(--k)),calc(100% - var(--k)) 100%,0 100%,0 var(--k),var(--k) 0,
    calc(var(--k) + .41px) 1px,1px calc(var(--k) + .41px),1px calc(100% - 1px),calc(100% - var(--k) - .41px) calc(100% - 1px),
    calc(100% - 1px) calc(100% - var(--k) - .41px),calc(100% - 1px) 1px,calc(var(--k) + .41px) 1px,var(--k) 0)}
#set{--k:14px;position:fixed;z-index:40;isolation:isolate;clip-path:var(--cut);display:flex;flex-direction:column;color:#F5F5F7}
#set:before{content:"";position:absolute;inset:0;z-index:4;pointer-events:none;clip-path:var(--ring);
  background:linear-gradient(110deg,rgba(255,46,77,.55) 0 38%,#ff6a80 47%,#fff 50%,#ff6a80 53%,rgba(255,46,77,.55) 62% 100%) 38% 0/320% 100%}
#set:after{content:"";position:absolute;inset:0;z-index:-1;background:rgba(8,6,10,.88)}
#set .hd{flex:none;height:40px;padding:0 8px 0 16px;display:flex;align-items:center;font:900 16px McTek;letter-spacing:.05em;text-transform:uppercase;
  background:linear-gradient(90deg,rgba(255,46,77,.8),rgba(255,46,77,.15) 55%,rgba(255,46,77,0)) left bottom/100% 1px no-repeat}
#set .hd:before{content:"";width:9px;height:14px;margin-right:10px;background:#FF2E4D;clip-path:polygon(35% 0,100% 0,65% 100%,0 100%)}
#set .x{--k:7px;margin-left:auto;width:30px;height:28px;display:flex;align-items:center;justify-content:center;background:rgba(255,255,255,.07);clip-path:var(--cut)}
#set svg{width:15px;height:15px;stroke:#fff;fill:none;stroke-width:2.2;stroke-linecap:round}
#set .o{flex:none;height:var(--rh,34px);margin:0 16px;display:flex;align-items:center;gap:10px;border-bottom:1px solid rgba(255,255,255,.07);
  font:600 12.5px LInter,Inter,sans-serif}
#set .o:last-child{border-bottom:0}
#set .o>span{flex:1;min-width:0}#set .o small{display:block;font:400 9.8px LInter,Inter,sans-serif;color:rgba(255,255,255,.5);margin-top:1px}
#set .sw{--k:5px;width:42px;height:22px;border-radius:0;background:rgba(255,255,255,.16);clip-path:var(--cut);position:relative;flex:none}
#set .sw:after{--k:4px;content:"";position:absolute;left:3px;top:3px;width:16px;height:16px;border-radius:0;background:#fff;clip-path:var(--cut)}
#set .sw.on{background:#FF2E4D}#set .sw.on:after{left:23px}
#set .sg{display:flex;gap:4px}#set .sg b{--k:5px;min-width:34px;height:24px;padding:0 8px;display:flex;align-items:center;justify-content:center;
  font:700 11px LInter,Inter,sans-serif;background:rgba(255,255,255,.08);color:rgba(255,255,255,.75);clip-path:var(--cut)}
#set .sg b.on{background:#FF2E4D;color:#fff}
#set .st{display:flex;align-items:center;gap:4px;font:400 13px McMono,monospace}#set .st i{font-style:normal;width:28px;text-align:center}
#set .st b{--k:5px;width:28px;height:24px;display:flex;align-items:center;justify-content:center;background:rgba(255,255,255,.1);clip-path:var(--cut);font:700 15px LInter}
.cc{--k:8px;position:relative;height:32px;padding:0 14px;display:flex;align-items:center;justify-content:center;gap:8px;white-space:nowrap;background:#FF2E4D;
  color:#fff;font:700 11.5px LInter,Inter,sans-serif;letter-spacing:.06em;clip-path:var(--cut)}
.cc.w{background:rgba(255,255,255,.08)}.cc.w:before{content:"";position:absolute;inset:0;background:rgba(255,46,77,.75);clip-path:var(--ring)}
.tch{position:fixed;z-index:99;width:30px;height:30px;margin:-15px 0 0 -15px;border-radius:50%;background:rgba(255,255,255,.2);box-shadow:0 0 0 1.5px rgba(255,255,255,.85)}
"""


def rows(fps90, chat_lines, size, stamps, small):
    note = (lambda t: f"<small>{t}</small>") if small else (lambda t: "")
    step = lambda v: f'<div class="st"><b>&minus;</b><i>{v}</i><b>+</b></div>'
    sw = lambda on: f'<div class="sw{" on" if on else ""}"></div>'
    seg = "".join(f'<b{" class=on" if v == 60 else ""}>{v}</b>' for v in ([30, 60, 90, 120] if fps90 else [30, 60]))
    return [
        f'<div class="o"><span>FPS Limit{note("90 and 120 only on 120 Hz phones")}</span><div class="sg">{seg}</div></div>',
        f'<div class="o"><span>Chat Lines</span>{step(chat_lines)}</div>',
        f'<div class="o"><span>Chat Text Size</span>{step(size)}</div>',
        f'<div class="o"><span>Time In Chat</span>{sw(stamps)}</div>',
        f'<div class="o"><span>Idle Icon On Names</span>{sw(True)}</div>',
        f'<div class="o"><span>Song Titles</span>{sw(True)}</div>',
        f'<div class="o"><span>Head Follows Camera</span>{sw(True)}</div>',
    ]


X = '<div class="x"><svg viewBox="0 0 24 24"><path d="M6 6l12 12M18 6L6 18"/></svg></div>'
PANEL_A = ('<div id="set" style="left:152px;right:152px;top:52px;--rh:35px"><div class="hd">Settings' + X + "</div>"
           + "".join(rows(True, 9, 0, False, True)) + '<div style="height:8px"></div></div>')
PANEL_B = ('<div id="set" style="right:12px;width:292px;top:10px;bottom:10px;--rh:36px"><div class="hd">Settings' + X + "</div>"
           '<div class="o" style="height:46px"><span>Change Class<small>class list after your next death (F4 on PC)</small></span><div class="cc">CHANGE</div></div>'
           + "".join(rows(True, 12, "+2", True, False)) + "</div>")
KEY = '<div class="k13 {c}" data-k="{k}"><div class="pl"></div><div class="led"></div><div class="sc l"></div><div class="sc r"></div>{t}</div>'
F4 = KEY.format(c="", k="f4", t='<span class="t s">F4</span>')
SET = KEY.format(c="", k="set", t=GEAR)
TAB = {"id": "s", "name": "SA-MP", "opts": [
    {"n": "Server Address", "d": "Public server, IP:port. Empty = test server on this WiFi.", "t": "addr"},
    {"n": "SA-MP Client", "d": "OFF = original GTA without SA-MP.", "t": "sw", "k": "samp"},
    {"n": "FPS Limit", "d": "90 and 120 only on 120 Hz phones.", "t": "seg", "v": [30, 60, 90, 120], "k": "fps"}]}
MORE = [
    {"n": "Chat Lines", "t": "seg", "v": [6, 9, 12, 15, 20], "k": "lines"},
    {"n": "Chat Text Size", "t": "seg", "v": ["Small", "Normal", "Large", "Extra"], "k": "size"},
    {"n": "Time In Chat", "t": "sw", "k": "time"}, {"n": "Idle Icon On Names", "t": "sw", "k": "idle"},
    {"n": "Song Titles", "t": "sw", "k": "song"}, {"n": "Head Follows Camera", "t": "sw", "k": "head"}]
LAUNCHER = """(tab, scroll) => {
  IC.s='<path d="M4 6h16v5H4zM4 13h16v5H4zM8 8.5h.01M8 15.5h.01"/>';
  TABS.splice(0, TABS.length, tab, ...TABS.filter(t => t.opts.some(o => !['firstPerson','voice'].includes(o.k))));
  Object.assign(S.settings, {samp:true, fps:60, lines:9, size:'Normal', time:false, idle:true, song:true, head:true});
  openSettings(); renderTab('s');
  var row=document.querySelector('#setBody .opt'), box=document.createElement('div');
  box.style.cssText='display:flex;gap:8px;align-items:center';
  box.innerHTML='<div style="height:30px;width:190px;padding:0 11px;display:flex;align-items:center;background:rgba(0,0,0,.45);box-shadow:inset 0 0 0 1px rgba(255,46,77,.6);font:400 13px \\'Share Tech Mono\\',monospace">203.0.113.10:7777</div>';
  row.appendChild(box); document.getElementById('setBody').scrollTop=scroll;
}"""


def serve(folder):
    class Silent(http.server.SimpleHTTPRequestHandler):
        def log_message(self, *args):
            pass
    s = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Silent, directory=folder))
    threading.Thread(target=s.serve_forever, daemon=True).start()
    return f"http://127.0.0.1:{s.server_address[1]}/"


async def main(out):
    os.makedirs(out, exist_ok=True)
    tmp = tempfile.mkdtemp(prefix="mc_demo_settings_")
    shutil.copytree(ROOT / "mc/ui/mcui", os.path.join(tmp, "mcui"))
    shutil.copytree(ROOT / "platform/ios/launcher/assets/launcher", os.path.join(tmp, "launcher"))
    url = serve(tmp)
    tek = str(ROOT / "mc/ui/mcui/f/tektur900y.ttf")
    title, small = ImageFont.truetype(tek, 34), ImageFont.truetype(tek, 22)
    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await page.goto((ROOT / "tools/demo/demo_chat.html").as_uri() + "?v=A&chat=0")
        await page.evaluate("[].forEach.call(document.querySelectorAll('body *'), e => { if (!e.children.length || /^STYLE/i.test(e.textContent.trim()))"
                            " if (/original sa-mp|bold text with/i.test(e.textContent) && e.textContent.length < 200) e.style.visibility='hidden' })")
        await page.wait_for_timeout(200)
        await page.screenshot(path=os.path.join(tmp, "mcui/bg.png"))
        await page.close()

        async def game(keys="", panel="", script="", touch=None):
            page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
            page.on("pageerror", lambda e: print("page error:", e))
            await page.goto(url + "mcui/index.html")
            await page.add_style_tag(content="html{background:url(bg.png) 0 0/100% 100%!important}" + CSS)
            await page.evaluate("MC.recv('conn',1);MC.recv('kp',1)")
            for line in CHAT:
                await page.evaluate("d => MC.recv('cmsg', d)", line)
            await page.evaluate("document.querySelector('#kpOpen').dispatchEvent(new PointerEvent('pointerdown',{bubbles:true}))")
            await page.evaluate("([k,h]) => { document.querySelector('#kpRow').insertAdjacentHTML('beforeend', k);"
                                "document.body.insertAdjacentHTML('beforeend', h) }", [keys, panel])
            if script:
                await page.evaluate(script)
            if touch:
                await page.evaluate("s => { var r=document.querySelector(s).getBoundingClientRect(), t=document.createElement('div'); t.className='tch';"
                                    "t.style.left=(r.left+r.width/2)+'px'; t.style.top=(r.top+r.height/2+6)+'px'; document.body.appendChild(t) }", touch)
            await page.evaluate("document.fonts.ready")
            await page.wait_for_timeout(500)
            image = Image.open(io.BytesIO(await page.screenshot())).convert("RGB")
            await page.close()
            return image

        async def launcher(tab, scroll):
            context = await browser.new_context(viewport={"width": W, "height": H}, device_scale_factor=SCALE, is_mobile=True, has_touch=True)
            page = await context.new_page()
            page.on("pageerror", lambda e: print("page error:", e))
            await page.goto(url + "launcher/index.html#main")
            await page.add_style_tag(content=":root{--pad:47px!important;--padr:47px!important}")
            await page.wait_for_timeout(5000)
            await page.evaluate(f"({LAUNCHER})({json.dumps(tab)},{scroll})")
            await page.wait_for_timeout(2500)
            image = Image.open(io.BytesIO(await page.screenshot())).convert("RGB")
            await context.close()
            return image

        def sheet(name, head, shots):
            lh, sh = 76, 46
            image = Image.new("RGB", (W * SCALE, lh + (H * SCALE + sh) * len(shots)), (5, 7, 12))
            draw = ImageDraw.Draw(image)
            draw.text((24, lh // 2), head, font=title, anchor="lm", fill=(255, 46, 77))
            for i, (label, shot) in enumerate(shots):
                y = lh + i * (H * SCALE + sh)
                draw.text((24, y + sh // 2), label.upper(), font=small, anchor="lm", fill=(170, 170, 178))
                image.paste(shot, (0, y + sh))
            image.save(os.path.join(out, name))

        dim = "document.body.insertAdjacentHTML('beforeend','<div style=\"position:fixed;inset:0;z-index:39;background:rgba(5,2,3,.35)\"></div>')"
        sheet("settings_A.png", "STYLE A \u00b7 PANEL IN THE MIDDLE, F4 = A KEY", [
            ("1 \u00b7 New keys in the key panel: F4 and the gear", await game(F4 + SET, touch="#kpRow [data-k=set]")),
            ("2 \u00b7 The gear opens the settings", await game(F4 + SET, PANEL_A, dim))])
        live = ("MC.recv('chat_opts',{ts:1,fs:2});document.querySelector('#ch').style.cssText+=';width:calc(100% - 15.6% - 316px);height:158px';"
                "document.querySelector('#kp').style.top='214px'")
        sheet("settings_B.png", "STYLE B \u00b7 DRAWER ON THE RIGHT, THE CHAT CHANGES LIVE", [
            ("1 \u00b7 New key in the key panel: the gear", await game(SET, touch="#kpRow [data-k=set]")),
            ("2 \u00b7 Drawer open: you see the chat change while you set it", await game(SET, PANEL_B, live))])
        players = ("MC.recv('players'," + json.dumps(PLAYERS) + ");MC.recv('sb_show');"
                   "document.querySelector('#sbSearch').insertAdjacentHTML('beforebegin','<div class=\"cc w\" style=\"margin-left:auto\">CHANGE CLASS</div>');"
                   "document.querySelector('#sbSearch').style.marginLeft='8px'")
        full = dict(TAB, opts=TAB["opts"] + MORE)
        sheet("settings_C.png", "STYLE C \u00b7 SETTINGS IN THE LAUNCHER ONLY", [
            ("1 \u00b7 In the game: Change class = a button in the player list", await game("", "", players)),
            ("2 \u00b7 Launcher > Settings > SA-MP (before you press Play)", await launcher(full, 0))])
        sheet("settings_launcher.png", "LAUNCHER \u00b7 NEW TAB SA-MP (SAME FOR A AND B)", [
            ("Address of a public server for the last test", await launcher(TAB, 0))])
        await browser.close()


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: demo_settings.py <output folder>")
    asyncio.run(main(sys.argv[1]))
