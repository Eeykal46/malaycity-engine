# Python 3, tools/demo/demo_tdselect.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo S11c mod pilih TextDraw (SelectTextDraw server, RPC 83): PC tunjuk kursor tetikus, ESC = batal. Telefon perlu
# tanda mod + butang batal (ESC). Peraturan CLAUDE.md: tunjuk demo gambar dulu, user pilih, baru tulis kod.
# Setiap konsep = markup + CSS dalam salinan index.html SEBENAR (mcui), atas contoh skrin log masuk textdraw server
# (textdraw dilukis GTA, di sini ditiru dengan HTML: kotak gelap, tajuk, butang LOGIN / REGISTER / QUIT).
#   A  lama: bar pilih objek (pil "Tap a button" + Cancel di bawah tengah; salinan gaya #se yang dibuang dari mcui S13)
#   B  pulau mod: pulau atas jadi pil SELECT + butang bulat ESC dalam pulau, bawah skrin bersih
#   C  panel kekunci: kekunci ESC (gaya k13, LED denyut) dalam panel kiri (dirancang sejak demo_keys) + tip kecil
#   D  bingkai launcher: 4 sudut merah skrin + tag sudut potong garis mengalir (gaya B dialog S10) + butang ESC
#   E  ibu jari: butang bulat kaca besar kanan bawah (X, ESC), tepi skrin bercahaya merah, notis pulau
#   C2 revisi C (user 18 Dis 13:39: "notification tak payah naik", "click button tu baru muncul esc"): tiada tip, pulau
#      tak berubah; ESC = kekunci dalam panel kekunci SEBENAR (#kp), nampak bila panel dibuka dengan butang buka (ikon
#      cip), selepas TAB macam app lama (buttonpanel.cpp: << TAB ESC ALT H F Y N G 2). 5 keadaan.
# Semua: lapisan sentuh telus seluruh skrin (kawalan GTA tak bergerak), jari atas butang = warna hover server (contoh
# biru muda 3EE6FF), angkat jari = klik.
#
#   python3 -I tools/demo/demo_tdselect.py <folder hasil> [KONSEP ...]
#
# Tanpa KONSEP: tdselect_A.png .. tdselect_E.png (2 keadaan: mod mula, jari atas LOGIN) + tdselect_all.png (semua,
# keadaan 2). Contoh "C2": tdselect_C2.png sahaja.
import asyncio
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2

# contoh skrin log masuk textdraw server (fon GTA ditiru: McTek tajuk, McSans = Arial tebal fon 1, garis hitam)
TDMOCK = """
<div id="tdm">
  <div class="bg"></div>
  <div class="ttl">MALAY<span>CITY</span></div>
  <div class="sub">ROLEPLAY SERVER</div>
  <div class="bt" id="tdLogin">LOGIN</div>
  <div class="bt" id="tdReg">REGISTER</div>
  <div class="bt q" id="tdQuit">QUIT</div>
</div>
<div id="tch" class="hide"><i></i><i class="b"></i></div>
"""

TDMOCK_CSS = """
#tdm{position:fixed;inset:0;z-index:1;pointer-events:none}
#tdm .bg{position:absolute;inset:0;background:rgba(0,0,0,.52)}
#tdm .ttl{position:absolute;left:0;right:0;top:64px;text-align:center;font:900 44px McTek,Impact,sans-serif;color:#fff;
  letter-spacing:.02em;text-shadow:-2px -2px 0 #000,2px -2px 0 #000,-2px 2px 0 #000,2px 2px 0 #000}
#tdm .ttl span{color:#FF2E4D}
#tdm .sub{position:absolute;left:0;right:0;top:118px;text-align:center;font:700 13px McSans,Arial,sans-serif;color:#d8d8de;
  letter-spacing:.3em;text-shadow:1px 1px 0 #000}
#tdm .bt{position:absolute;left:50%;transform:translateX(-50%);width:176px;height:30px;display:flex;align-items:center;
  justify-content:center;background:rgba(0,0,0,.66);font:700 16px McSans,Arial,sans-serif;color:#fff;letter-spacing:.04em;
  text-shadow:-1px -1px 0 #000,1px -1px 0 #000,-1px 1px 0 #000,1px 1px 0 #000}
#tdLogin{top:166px}#tdReg{top:204px}#tdQuit{top:242px}
#tdm .bt.hv{color:#3EE6FF}
#tdm .ver{position:absolute;left:14px;bottom:8px;font:700 10px McSans,Arial,sans-serif;color:rgba(255,255,255,.55);
  text-shadow:1px 1px 0 #000}
#tch{position:fixed;left:487px;top:188px;z-index:80;pointer-events:none}
#tch.hide{display:none}
#tch i{position:absolute;left:-12px;top:-12px;width:24px;height:24px;border-radius:50%;background:rgba(255,255,255,.22);
  box-shadow:0 0 0 1.5px rgba(255,255,255,.85)}
#tch i.b{left:-20px;top:-20px;width:40px;height:40px;background:none;box-shadow:0 0 0 1.2px rgba(62,230,255,.6)}
"""

CUT = "polygon(var(--k) 0,100% 0,100% calc(100% - var(--k)),calc(100% - var(--k)) 100%,0 100%,0 var(--k))"
RING = ("polygon(evenodd,var(--k) 0,100% 0,100% calc(100% - var(--k)),calc(100% - var(--k)) 100%,0 100%,0 var(--k),"
        "var(--k) 0,calc(var(--k) + .41px) 1px,1px calc(var(--k) + .41px),1px calc(100% - 1px),"
        "calc(100% - var(--k) - .41px) calc(100% - 1px),calc(100% - 1px) calc(100% - var(--k) - .41px),"
        "calc(100% - 1px) 1px,calc(var(--k) + .41px) 1px,var(--k) 0)")

# ---- A: bar bawah app lama (dulu #se dalam index.html)
MARK_A = """
<div id="tdA"><div class="hint">Tap a button on the screen</div><div class="gabtn">Cancel</div></div>
"""
CSS_A = """
#tdA{position:fixed;left:0;right:0;bottom:16px;z-index:40;display:flex;justify-content:center;align-items:center;gap:8px}
#tdA .hint{height:32px;padding:0 18px;display:flex;align-items:center;background:linear-gradient(180deg,#0d0709,#030203);
  position:relative;clip-path:polygon(10px 0,calc(100% - 10px) 0,100% 50%,calc(100% - 10px) 100%,10px 100%,0 50%);
  font:400 12.5px McMono,monospace;letter-spacing:.5px;white-space:nowrap}
#tdA .hint:after{content:"";position:absolute;left:12px;right:12px;bottom:0;height:2px;
  background:linear-gradient(90deg,transparent,#FF2E4D,transparent)}
#tdA .gabtn{background:rgba(10,4,8,.92);height:32px}
"""

# ---- B: pulau mod (salinan gaya pulau launcher semasa #isl, pilihan user 10 Dis) + segmen ESC merah
MARK_B = """
<div id="tdB"><div class="isl"><span class="dot"></span><span>SELECT &middot; TAP A BUTTON ON SCREEN</span></div>
  <div class="esc">ESC</div></div>
"""
CSS_B = ("""
#isl{display:none!important}
#tdB{position:fixed;top:9px;left:50%;transform:translateX(-50%);z-index:60;height:32px;display:flex;gap:5px}
#tdB .isl{--k:9px;position:relative;display:flex;align-items:center;gap:9px;padding:0 16px 0 13px;isolation:isolate;
  font:400 11.5px McMono,monospace;letter-spacing:.12em;color:#F5F5F7;white-space:nowrap;clip-path:CUT}
#tdB .isl::before{content:"";position:absolute;inset:0;z-index:4;background:rgba(255,46,77,.75);clip-path:RING}
#tdB .isl::after{content:"";position:absolute;inset:0;z-index:-2;background:#000}
#tdB .dot{position:relative;width:8px;height:8px;border-radius:50%;background:#FF2E4D;box-shadow:0 0 10px #FF2E4D;flex:none}
#tdB .dot::after{content:"";position:absolute;inset:-4px;border-radius:50%;border:1.5px solid #FF2E4D;opacity:.6}
#tdB .esc{--k:9px;width:62px;display:flex;align-items:center;justify-content:center;background:#FF2E4D;color:#fff;
  font:700 12px LInter,Inter,sans-serif;letter-spacing:.14em;clip-path:CUT}
""").replace("CUT", CUT).replace("RING", RING)

# ---- C: panel kekunci + ESC
MARK_C = """
<div id="tdC">
  <div class="k13 hl esc"><div class="pl"></div><div class="led"></div><div class="sc l"></div><div class="sc r"></div><span class="t s">ESC</span></div>
  <div class="tip"><span class="dot"></span>TAP A BUTTON ON SCREEN &nbsp;&middot;&nbsp; ESC = CLOSE</div>
</div>
"""
CSS_C = """
#tdC{position:fixed;left:7px;top:147px;z-index:22;display:flex;align-items:center;gap:8px}
#tdC .k13.esc .pl{box-shadow:0 2.5px 0 rgba(0,0,0,.55),inset 0 1px 0 rgba(255,255,255,.2),inset 0 -1.5px 0 rgba(0,0,0,.6),
  0 0 0 1.5px rgba(255,46,77,.85),0 0 14px rgba(255,46,77,.55)}
#tdC .k13.esc .t{color:#fff}
#tdC .tip{padding:5px 9px;background:rgba(0,0,0,.82);font:400 9px McMono,monospace;letter-spacing:.13em;color:#F5F5F7;
  display:flex;align-items:center;gap:6px;white-space:nowrap;
  clip-path:polygon(5px 0,100% 0,100% calc(100% - 5px),calc(100% - 5px) 100%,0 100%,0 5px);box-shadow:inset 0 0 0 1px rgba(255,46,77,.55)}
#tdC .tip .dot{width:5px;height:5px;border-radius:50%;background:#FF2E4D;box-shadow:0 0 6px #FF2E4D}
"""

# ---- D: bingkai launcher
MARK_D = """
<div id="tdD"><i class="c tl"></i><i class="c tr"></i><i class="c bl"></i><i class="c br"></i>
  <div class="row"><div class="tag"><b>// SELECT MODE</b><span>Tap a server button</span></div><div class="escb">ESC</div></div>
</div>
"""
CSS_D = ("""
#tdD{position:fixed;inset:0;z-index:40;pointer-events:none}
#tdD .c{position:absolute;width:30px;height:30px;border-color:#FF2E4D;border-style:solid;border-width:0;
  filter:drop-shadow(0 0 5px rgba(255,46,77,.8))}
#tdD .tl{left:10px;top:10px;border-left-width:2px;border-top-width:2px}
#tdD .tr{right:10px;top:10px;border-right-width:2px;border-top-width:2px}
#tdD .bl{left:10px;bottom:10px;border-left-width:2px;border-bottom-width:2px}
#tdD .br{right:10px;bottom:10px;border-right-width:2px;border-bottom-width:2px}
#tdD .row{position:absolute;left:24px;bottom:22px;display:flex;gap:8px}
#tdD .tag{--k:11px;position:relative;height:42px;padding:0 18px;display:flex;flex-direction:column;
  justify-content:center;gap:2px;isolation:isolate;clip-path:CUT}
#tdD .tag::before{content:"";position:absolute;inset:0;z-index:2;background:linear-gradient(110deg,rgba(255,46,77,.55) 0 38%,
  #ff6a80 47%,#fff 50%,#ff6a80 53%,rgba(255,46,77,.55) 62% 100%) 0 0/320% 100%;background-position:40% 0;clip-path:RING}
#tdD .tag::after{content:"";position:absolute;inset:0;z-index:-1;background:rgba(8,6,10,.86)}
#tdD .tag b{font:900 12px McTek,Impact,sans-serif;letter-spacing:.06em;color:#FF2E4D}
#tdD .tag span{font:600 11.5px LInter,Inter,sans-serif;color:#E4E4EA}
#tdD .escb{--k:9px;height:42px;width:74px;display:flex;align-items:center;
  justify-content:center;background:#FF2E4D;color:#fff;font:800 13px LInter,Inter,sans-serif;letter-spacing:.12em;clip-path:CUT}
""").replace("CUT", CUT).replace("RING", RING)

# ---- E: ibu jari + tepi bercahaya
MARK_E = """
<div id="tdE"><div class="edge"></div>
  <div class="tb"><svg viewBox="0 0 24 24"><path d="M6 6 L18 18 M18 6 L6 18"/></svg></div><div class="cap">ESC</div>
</div>
"""
CSS_E = """
#tdE{position:fixed;inset:0;z-index:40;pointer-events:none}
#tdE .edge{position:absolute;inset:0;box-shadow:inset 0 0 0 2px rgba(255,46,77,.9),inset 0 0 22px rgba(255,46,77,.45)}
#tdE .tb{position:absolute;right:28px;bottom:42px;width:66px;height:66px;border-radius:50%;display:flex;align-items:center;
  justify-content:center;background:rgba(20,14,18,.55);-webkit-backdrop-filter:blur(14px);backdrop-filter:blur(14px);
  box-shadow:inset 0 0 0 1px rgba(255,255,255,.22),inset 0 0 0 3px rgba(255,46,77,.35),0 8px 22px rgba(0,0,0,.5)}
#tdE .tb svg{width:26px;height:26px;stroke:#fff;stroke-width:2.6;stroke-linecap:round;fill:none}
#tdE .cap{position:absolute;right:28px;bottom:22px;width:66px;text-align:center;font:800 10px Inter,sans-serif;
  letter-spacing:.2em;color:#FF2E4D;text-shadow:0 1px 2px #000}
"""
SCRIPT_E_ISL = ("() => { const i = document.getElementById('isl'); i.classList.remove('hide'); i.classList.add('big');"
                " document.getElementById('islTxt').textContent = 'Select mode \u00b7 tap a button';"
                " const d = document.getElementById('islDot'); d.className = 'dot r'; d.style.background = '#FF2E4D'; }")

JS_ISL_HIDE = "() => document.getElementById('isl').classList.add('hide')"
JS_HOVER = ("() => { document.getElementById('tdLogin').classList.add('hv');"
            " document.getElementById('tch').classList.remove('hide'); }")

# ---- C2: panel kekunci sebenar (#kp, kpRender / kpPress index.html) + kekunci ESC disuntik selepas TAB.
# Cincin merah + LED laju (hl) sama C supaya ESC senang dijumpa; tekan (dn) kekal cincin.
CSS_C2 = """
#kp .k13.esc .pl{box-shadow:0 2.5px 0 rgba(0,0,0,.55),inset 0 1px 0 rgba(255,255,255,.2),inset 0 -1.5px 0 rgba(0,0,0,.6),
  0 0 0 1.5px rgba(255,46,77,.85),0 0 14px rgba(255,46,77,.55)}
#kp .k13.esc.dn .pl{box-shadow:inset 0 0 0 1px rgba(255,46,77,.35),inset 0 1px 0 rgba(255,255,255,.06),
  0 0 0 1.5px rgba(255,46,77,.85)}
"""
JS_KP_ON = "() => MC.recv('kp', 1)"
JS_KP_OPEN = ("() => document.getElementById('kpOpen').dispatchEvent("
              "new PointerEvent('pointerdown', {bubbles: true, cancelable: true}))")
# index.html selepas S11c sudah ada kekunci ESC (tersorok di luar mod pilih): dibuka sahaja; sebelum S11c: disuntik
JS_ESC_ADD = ("() => { const row = document.getElementById('kpRow'); const old = row.querySelector('[data-k=\"esc\"]');"
              " if (old) { old.classList.remove('hide'); return; }"
              " const e = document.createElement('div'); e.className = 'k13 esc hl'; e.setAttribute('data-k', 'esc');"
              " e.innerHTML = '<div class=\"pl\"></div><div class=\"led\"></div><div class=\"sc l\"></div>"
              "<div class=\"sc r\"></div><span class=\"t s\">ESC</span>';"
              " row.querySelector('[data-k=\"tab\"]').after(e); }")


def js_press(sel):
    # kekunci nampak ditekan (dn) + jari di tengahnya
    return ("() => { const b = document.querySelector('" + sel + "'); b.classList.add('dn');"
            " const r = b.getBoundingClientRect(); const t = document.getElementById('tch');"
            " t.style.left = (r.left + r.width / 2) + 'px'; t.style.top = (r.top + r.height / 2) + 'px';"
            " t.classList.remove('hide'); }")


STATES_C2 = [
    ("1 \u00b7 Select mode starts: no notification, key panel closed (only its button)", [JS_KP_ON]),
    ("2 \u00b7 Tap the key panel button", [JS_KP_ON, js_press("#kpOpen")]),
    ("3 \u00b7 Panel opens: ESC is there, after TAB (like the old app)", [JS_KP_ON, JS_KP_OPEN, JS_ESC_ADD]),
    ("4 \u00b7 Finger on LOGIN: server hover colour (here light blue), lift = click",
     [JS_KP_ON, JS_KP_OPEN, JS_ESC_ADD, JS_HOVER]),
    ("5 \u00b7 Tap ESC: select mode closes (cancel sent to the server), ESC leaves the panel",
     [JS_KP_ON, JS_KP_OPEN, JS_ESC_ADD, js_press('#kpRow [data-k="esc"]')]),
]

# keadaan bersama A-E: (label, hover LOGIN + sentuhan?)
STATES = [("Select mode starts (server SelectTextDraw)", False),
          ("Finger on LOGIN: server hover colour (here light blue), lift = click", True)]

CONCEPTS = {
    "A": ("OLD STYLE A \u00b7 OBJECT SELECT BAR (OLD APP)", MARK_A, CSS_A, ""),
    "B": ("NEW B \u00b7 ISLAND MODE", MARK_B, CSS_B, ""),
    "C": ("NEW C \u00b7 ESC KEY IN THE KEY PANEL", MARK_C, CSS_C, ""),
    "D": ("NEW D \u00b7 LAUNCHER FRAME (LIKE DIALOG B)", MARK_D, CSS_D, ""),
    "E": ("NEW E \u00b7 THUMB BUTTON + EDGE GLOW", MARK_E, CSS_E, SCRIPT_E_ISL),
    "C2": ("NEW C2 \u00b7 ESC IN THE KEY PANEL, NO NOTIFICATION", None, CSS_C2, ""),
}
DEFAULT_KEYS = ["A", "B", "C", "D", "E"]


def concept_states(key, extra):
    # senarai (label, [skrip JS ikut urutan]) untuk satu konsep
    if key == "C2":
        return STATES_C2
    pre = ([JS_ISL_HIDE] if key in ("B", "D", "E") else []) + ([extra] if extra else [])
    return [(label, pre + ([JS_HOVER] if hover else [])) for label, hover in STATES]


def concept_page(base, key, mark, css):
    html = base.replace("</head>", "<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}"
                        "#isl,#isl *{animation-play-state:paused!important}*{animation-play-state:paused!important}"
                        + TDMOCK_CSS + (css or "") + "</style>\n</head>", 1)
    i = html.index("<body")
    j = html.index(">", i) + 1
    html = html[:j] + TDMOCK + (mark or "") + html[j:]
    return html


async def shot(browser, url, steps, path):
    h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
    await h.goto(url)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(150)
    await h.evaluate("() => MC.recv('conn', 1)")
    await h.wait_for_timeout(80)
    for js in steps:
        await h.evaluate(js)
    await h.evaluate("document.fonts.ready")
    await h.wait_for_timeout(500)
    await h.screenshot(path=str(path))
    await h.close()


async def main(out, keys):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="demo_tdselect_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    base = (REPO / "mc/ui/mcui/index.html").read_text(encoding="utf-8")
    title = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 34)
    small = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 22)
    finals = []
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await h.goto((REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.evaluate("document.fonts.ready")
        await h.wait_for_timeout(150)
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        for key in keys:
            name, mark, css, extra = CONCEPTS[key]
            page = work / f"mcui/tdselect_{key}.html"
            page.write_text(concept_page(base, key, mark, css), encoding="utf-8")
            shots = []
            for i, (label, steps) in enumerate(concept_states(key, extra)):
                t = work / f"{key}_{i}.png"
                await shot(browser, page.as_uri(), steps, t)
                shots.append((label, t))
            finals.append((key, name, shots[-1][1]))
            lh, sh = 76, 46
            image = Image.new("RGB", (W * SCALE, lh + (H * SCALE + sh) * len(shots)), (5, 7, 12))
            draw = ImageDraw.Draw(image)
            draw.text((24, lh // 2), name, font=title, anchor="lm",
                      fill=(255, 46, 77) if key != "A" else (255, 255, 255))
            y = lh
            for label, t in shots:
                draw.text((24, y + sh // 2), label.upper(), font=small, anchor="lm", fill=(170, 170, 178))
                image.paste(Image.open(t).convert("RGB"), (0, y + sh))
                y += sh + H * SCALE
            image.save(os.path.join(out, f"tdselect_{key}.png"))
        await browser.close()
    if keys != DEFAULT_KEYS:
        shutil.rmtree(work, ignore_errors=True)
        return
    # helaian semua konsep (keadaan 2), separuh saiz: banding cepat di telefon
    tw, th, lh = W, H, 56
    sheet = Image.new("RGB", (tw, (th + lh) * len(finals)), (5, 7, 12))
    draw = ImageDraw.Draw(sheet)
    y = 0
    for key, name, t in finals:
        draw.text((14, y + lh // 2), name, font=small, anchor="lm", fill=(255, 46, 77) if key != "A" else (255, 255, 255))
        sheet.paste(Image.open(t).convert("RGB").resize((tw, th), Image.LANCZOS), (0, y + lh))
        y += th + lh
    sheet.save(os.path.join(out, "tdselect_all.png"))
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) < 2 or any(k not in CONCEPTS for k in sys.argv[2:]):
        sys.exit("usage: demo_tdselect.py <output folder> [" + " | ".join(CONCEPTS) + " ...]")
    asyncio.run(main(sys.argv[1], sys.argv[2:] or DEFAULT_KEYS))
