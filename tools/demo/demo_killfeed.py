# Python 3, tools/demo/demo_killfeed.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo kill feed S9c: gaya A lama (mc/ui/mcui/index.html #kf, pilihan user 4 Dis 2026 untuk app lama) + 4 konsep baru
# B-E (user 17 Dis: "cuba buat yang baru pastu bagi demo sama yang lama sama", ikon "guna font gtaweap3.ttf").
# Setiap konsep = CSS (+ teks fungsi addKill diganti) dalam salinan index.html SEBENAR, dipacu MC.recv('kill', ...) macam kod
# native, jadi pulau notis + zon kill feed sama untuk semua. Demo sahaja: kod sebenar ditulis lepas user pilih.
# Keputusan user 17 Dis: gaya A, tanpa notifikasi pulau atas ("notification aku tak mahu kat atas"), kod S9c.
#   A  lama: baris serong gelap, garis merah serong kanan, mono
#   B  kapsul kaca: baris kapsul bulat lutsinar (gaya iOS), ikon dalam bulatan, baris kau cincin + cahaya merah
#   C  pulau hitam: semua baris dalam satu blok hitam bucu bulat (macam Dynamic Island), garis pemisah halus
#   D  minimal lajur: tiada latar, nama pembunuh rata kanan / ikon satu lajur / mangsa rata kiri (macam SA-MP PC)
#   E  kad terbaru: bunuhan terbaru kad bucu potong (ikon besar + nama senjata), lama di bawah kecil pudar
#
#   python3 -I tools/demo/demo_killfeed.py <folder hasil> <gtaweap3.ttf>
#
# gtaweap3.ttf (fon ikon senjata SA-MP) TAK masuk repo: beri laluan fail tempatan, dihantar macam native S9c
# (MC.recv('wfont', base64)). Hasil killfeed_A.png .. E.png.
import asyncio
import base64
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
PLAYERS = {"srv": "MALAYCITY TEST S9", "me": 0, "p": [
    [0, "Haikal", "FF2E4D", 77, 32, 0], [1, "Ali_Bakar", "3EE6FF", 15, 58, 0],
    [2, "Siti_Nur", "4ADE80", 42, 41, 0], [3, "Ah_Chong", "FFFFFF", 8, 96, 0]]}
CONNECTED = [["conn", 1], ["players", PLAYERS]]


def kill(k, kc, v, vc, r, me=0):
    return ["kill", {"k": k, "kc": kc, "v": v, "vc": vc, "r": r, "me": me}]


STATES = [
    ("M4, drowned, you killed (Deagle)", CONNECTED + [
        kill("Ali_Bakar", "3EE6FF", "Siti_Nur", "4ADE80", 31),
        kill("", "FFFFFF", "Ah_Chong", "FFFFFF", 53),
        kill("Haikal", "FF2E4D", "Ali_Bakar", "3EE6FF", 24, 1)]),
    ("joined (200), left (201), you died (MP5)", CONNECTED + [
        kill("", "FFFFFF", "Ah_Chong", "FFFFFF", 200),
        kill("", "FFFFFF", "Siti_Nur", "4ADE80", 201),
        kill("Ali_Bakar", "3EE6FF", "Haikal", "FF2E4D", 29, 2)]),
]

FONTS = """
@font-face{font-family:KfInter;src:url(../launcher/media/fonts/inter-latin-600-normal.woff2);font-weight:600}
@font-face{font-family:KfInter;src:url(../launcher/media/fonts/inter-latin-700-normal.woff2);font-weight:700}
@font-face{font-family:KfInter;src:url(../launcher/media/fonts/inter-latin-800-normal.woff2);font-weight:800}
"""

# nama senjata pendek (konsep E): sebab SA-MP 0-54 + 200 / 201
NAMES_JS = """
var KF_NAME={0:'FIST',1:'KNUCKLES',2:'GOLF CLUB',3:'NIGHTSTICK',4:'KNIFE',5:'BAT',6:'SHOVEL',7:'POOL CUE',8:'KATANA',
 9:'CHAINSAW',10:'DILDO',11:'DILDO',12:'VIBRATOR',13:'VIBRATOR',14:'FLOWERS',15:'CANE',16:'GRENADE',17:'TEAR GAS',
 18:'MOLOTOV',22:'COLT 45',23:'SILENCED',24:'DEAGLE',25:'SHOTGUN',26:'SAWN-OFF',27:'COMBAT SG',28:'UZI',29:'MP5',
 30:'AK-47',31:'M4',32:'TEC-9',33:'RIFLE',34:'SNIPER',35:'RPG',36:'HS ROCKET',37:'FLAMER',38:'MINIGUN',39:'SATCHEL',
 40:'DETONATOR',41:'SPRAY',42:'EXTINGUISHER',43:'CAMERA',46:'PARACHUTE',49:'VEHICLE',50:'HELI BLADES',51:'EXPLOSION',
 53:'DROWNED',54:'FALL',200:'JOINED',201:'LEFT'};
"""

CONCEPTS = {
    "A": ("OLD STYLE A (4 DEC, OLD APP)", "", ""),
    "B": ("NEW B · GLASS PILLS", FONTS + """
body #kf{gap:5px;max-height:24vh}
body #kf .kfp{height:25px;border-radius:999px;clip-path:none;padding:0 4px 0 12px;gap:7px;
  font:600 11.5px KfInter,Inter,-apple-system,system-ui,sans-serif;letter-spacing:.1px;
  background:linear-gradient(180deg,rgba(48,48,56,.66),rgba(18,18,22,.70));border:1px solid rgba(255,255,255,.13);
  box-shadow:inset 0 1px 0 rgba(255,255,255,.10),0 4px 14px rgba(0,0,0,.35);
  backdrop-filter:blur(14px) saturate(1.4);-webkit-backdrop-filter:blur(14px) saturate(1.4)}
body #kf .kfp::before{content:none}
body #kf .kfp .gw{width:21px;height:21px;border-radius:50%;background:rgba(255,255,255,.10);display:flex;
  align-items:center;justify-content:center;font-size:15px;padding:0;text-shadow:none;margin:0 1px}
body #kf .kfp.nok{padding-left:4px}
body #kf .kfp.me{border-color:rgba(255,46,77,.9);box-shadow:0 0 0 1px rgba(255,46,77,.25),0 0 16px rgba(255,46,77,.38)}
body #kf .kfp.me .gw{background:#FF2E4D;color:#fff}
body #kf .kfp > span:last-child{margin-right:8px}
""", ""),
    "C": ("NEW C · BLACK ISLAND", FONTS + """
body #kf{gap:0;max-height:none;background:#000;border-radius:16px;padding:3px 0;align-items:stretch;
  border:1px solid rgba(255,255,255,.08);box-shadow:0 8px 24px rgba(0,0,0,.5)}
body #kf:empty{display:none}
body #kf .kfp{position:relative;height:23px;clip-path:none;border-radius:0;background:none;box-shadow:none;border:0;
  padding:0 16px 0 18px;gap:8px;justify-content:flex-end;font:700 11px KfInter,Inter,sans-serif;
  border-top:1px solid rgba(255,255,255,.07)}
body #kf .kfp:first-child{border-top:0}
body #kf .kfp::before{content:none}
body #kf .kfp .gw{font-size:16px;text-shadow:none}
body #kf .kfp.me{background:linear-gradient(90deg,rgba(255,46,77,0) 10%,rgba(255,46,77,.20))}
body #kf .kfp.me::after{content:"";position:absolute;right:5px;top:6px;bottom:6px;width:3px;border-radius:2px;
  background:#FF2E4D;box-shadow:0 0 6px #FF2E4D}
""", ""),
    "D": ("NEW D · MINIMAL COLUMNS", FONTS + """
body #kf{gap:2px}
body #kf .kfp{position:relative;height:22px;clip-path:none;background:none;box-shadow:none;border:0;padding:0 2px;gap:0;
  font:800 12px KfInter,Inter,sans-serif;letter-spacing:.2px;
  text-shadow:0 0 2px #000,0 1px 2px #000,1px 0 1px #000,-1px 0 1px #000,0 -1px 1px #000}
body #kf .kfp::before{content:none}
body #kf .kfp.me{background:none}
body #kf .kfp .k{display:inline-block;width:12.5vw;text-align:right;overflow:hidden;text-overflow:ellipsis}
body #kf .kfp .gw{display:inline-block;width:36px;text-align:center;font-size:20px;padding:0}
body #kf .kfp .v{display:inline-block;width:12.5vw;text-align:left;overflow:hidden;text-overflow:ellipsis}
body #kf .kfp.me::after{content:"";position:absolute;left:0;right:0;bottom:0;height:2px;
  background:linear-gradient(90deg,rgba(255,46,77,0),#FF2E4D 25%,#FF2E4D 75%,rgba(255,46,77,0))}
""", """
function addKill(d){
  var kf=$('kf'),el=document.createElement('div');
  el.className='kfp'+(d.me?' me':'')+(d.k?'':' nok');
  el.innerHTML='<span class="k" style="color:#'+d.kc+'">'+(d.k?esc(d.k):'')+'</span>'+wGlyph(+d.r)+
    '<span class="v" style="color:#'+d.vc+'">'+esc(d.v)+'</span>';
  kf.appendChild(el);
  while(kf.children.length>3)kf.removeChild(kf.firstChild);
  setTimeout(function(){el.classList.add('out');setTimeout(function(){el.parentNode&&el.parentNode.removeChild(el)},520)},6000);
  if(d.me===1)flash('You killed '+d.v,false,false);
  else if(d.me===2)flash(d.k?'Killed by '+d.k:'You died',false,true);
}
"""),
    "E": ("NEW E · LATEST KILL CARD", FONTS + """
body #kf{gap:3px;max-height:24vh}
body #kf .kfp{position:relative;height:17px;clip-path:none;background:none;box-shadow:none;border:0;padding:0 8px;gap:6px;
  font:600 10px KfInter,Inter,sans-serif;opacity:.7;text-shadow:0 1px 2px #000,0 0 2px #000}
body #kf .kfp::before{content:none}
body #kf .kfp.me{background:none}
body #kf .kfp .gw{font-size:13px;display:flex;flex-direction:column;align-items:center;line-height:1}
body #kf .kfp .gw em{display:none}
body #kf .kfp:first-child{height:36px;opacity:1;padding:0 16px 0 16px;gap:11px;font:700 12.5px KfInter,Inter,sans-serif;
  text-shadow:none;background:linear-gradient(180deg,rgba(30,30,36,.94),rgba(8,8,10,.94));
  clip-path:polygon(10px 0,100% 0,100% calc(100% - 10px),calc(100% - 10px) 100%,0 100%,0 10px)}
body #kf .kfp:first-child .gw{font-size:22px}
body #kf .kfp:first-child .gw em{display:block;font:400 7.5px McMono,Menlo,monospace;font-style:normal;color:#9A9AA2;
  letter-spacing:1.2px;margin-top:2px;text-shadow:none}
body #kf .kfp.me:first-child{background:linear-gradient(90deg,rgba(40,10,16,.95),rgba(110,14,30,.95))}
body #kf .kfp.me:first-child::after{content:"";position:absolute;left:0;top:10px;bottom:0;width:3px;background:#FF2E4D;
  box-shadow:0 0 8px #FF2E4D}
body #kf .kfp.me:first-child .gw em{color:#FFB3BF}
""", NAMES_JS + """
function addKill(d){
  var kf=$('kf'),el=document.createElement('div'),r=+d.r,g=WG[r]!=null?WG[r]:'J';
  el.className='kfp'+(d.me?' me':'')+(d.k?'':' nok');
  el.innerHTML=(d.k?'<span style="color:#'+d.kc+'">'+esc(d.k)+'</span>':'')+
    '<span class="gw'+(r===200?' cn':r===201?' dc':'')+'">'+esc(g)+'<em>'+(KF_NAME[r]||'')+'</em></span>'+
    '<span style="color:#'+d.vc+'">'+esc(d.v)+'</span>';
  kf.insertBefore(el,kf.firstChild);
  while(kf.children.length>3)kf.removeChild(kf.lastChild);
  setTimeout(function(){el.classList.add('out');setTimeout(function(){el.parentNode&&el.parentNode.removeChild(el)},520)},6000);
  if(d.me===1)flash('You killed '+d.v,false,false);
  else if(d.me===2)flash(d.k?'Killed by '+d.k:'You died',false,true);
}
"""),
}


async def shot(browser, url, events, path, font_b64):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    await h.evaluate("(b) => MC.recv('wfont', b)", font_b64)
    await h.wait_for_function("document.fonts.check('20px McWeap')", timeout=5000)
    for e, d in events:
        await h.evaluate("([e, d]) => MC.recv(e, d)", [e, d])
        await h.wait_for_timeout(60)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(700)
    await h.screenshot(path=str(path))
    await h.close()


async def main(out, weapon_font):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="demo_killfeed_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    font_b64 = base64.b64encode(pathlib.Path(weapon_font).read_bytes()).decode("ascii")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    base = (work / "mcui/index.html").read_text(encoding="utf-8")
    title = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 34)
    small = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 24)
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await h.goto((REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.evaluate("document.fonts.ready")
        await h.wait_for_timeout(150)
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        for key, (name, css, js) in CONCEPTS.items():
            html = base.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                                "#isl,#isl *{animation-play-state:paused!important}" + css + "</style>\n</head>", 1)
            if js:
                # addKill dalam IIFE 'use strict': ganti teks fungsi dalam salinan (bukan tindih global)
                a = html.index("function addKill(d){")
                b = html.index("/* ================= 3. MENU SA-MP")
                html = html[:a] + js.strip() + "\n\n" + html[b:]
            page = work / f"mcui/kf_{key}.html"
            page.write_text(html, encoding="utf-8")
            shots = []
            for i, (label, events) in enumerate(STATES):
                t = work / f"{key}_{i}.png"
                await shot(browser, page.as_uri(), events, t, font_b64)
                shots.append((label, t))
            lh, sh = 76, 48
            image = Image.new("RGB", (W * SCALE, lh + (H * SCALE + sh) * len(shots)), (5, 7, 12))
            draw = ImageDraw.Draw(image)
            draw.text((24, lh // 2), name, font=title, anchor="lm",
                      fill=(255, 46, 77) if key != "A" else (255, 255, 255))
            y = lh
            for label, t in shots:
                draw.text((24, y + sh // 2), label.upper(), font=small, anchor="lm", fill=(170, 170, 178))
                image.paste(Image.open(t).convert("RGB"), (0, y + sh))
                y += sh + H * SCALE
            image.save(os.path.join(out, f"killfeed_{key}.png"))
        await browser.close()
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("usage: demo_killfeed.py <output folder> <gtaweap3.ttf>")
    asyncio.run(main(sys.argv[1], sys.argv[2]))
