# Python 3, tools/demo/demo_web_exit.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo CEF C3: butang keluar di telefon untuk page server yang hanya tahu ESC papan kekunci. Page contoh (kedai) atas mcui sebenar, 844x390 @2x.
#   A  butang X kecil di penjuru atas kanan, sentiasa ada selagi page memegang skrin
#   B  tab kecil di tepi kanan, separuh lutsinar
#   C  tiada butang: leret dari tepi kiri, baru bar keluar di atas
#
#   python3 -I tools/demo/demo_web_exit.py <fail hasil .jpg>
import asyncio
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2

CROSS = '<svg viewBox="0 0 24 24"><path d="M6 6l12 12M18 6L6 18"/></svg>'
STYLE = """<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}
#pg{position:fixed;inset:0;z-index:70;background:rgba(6,4,8,.45);font:400 13px LInter,Inter,sans-serif;color:#EDEDF2}
#pg .box{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);width:610px;padding:18px 20px 20px;border-radius:18px;background:rgba(14,10,16,.92);border:1px solid rgba(255,255,255,.09)}
#pg h2{margin:0 0 3px;font-size:19px}
#pg p{margin:0 0 14px;color:#A9A9B6}
#pg .cars{display:flex;gap:12px}
#pg .car{flex:1;border-radius:13px;background:rgba(255,255,255,.055);padding:12px}
#pg .car i{display:block;height:74px;border-radius:9px;background:linear-gradient(160deg,var(--c),#15101a 78%);margin-bottom:10px}
#pg .car b{display:block;font-size:14px}
#pg .car span{color:#3EE6A8}
#pg .car u{display:block;margin-top:9px;text-align:center;text-decoration:none;font-weight:700;padding:8px 0;border-radius:9px;background:#FF2E4D}
#ex{position:fixed;z-index:80;display:flex;align-items:center;justify-content:center;font:700 11px LInter,Inter,sans-serif;letter-spacing:.1em;color:#fff}
#ex svg{width:18px;height:18px;stroke:#fff;stroke-width:2.6;stroke-linecap:round;fill:none}
#ex::before{content:"";position:absolute;inset:0;z-index:-1;background:rgba(8,6,10,.86);clip-path:var(--cut)}
#ex::after{content:"";position:absolute;inset:0;z-index:-2;background:rgba(255,46,77,.85);clip-path:var(--cut);transform:scale(1.06)}
.a{--cut:polygon(9px 0,100% 0,100% calc(100% - 9px),calc(100% - 9px) 100%,0 100%,0 9px);right:14px;top:12px;width:42px;height:42px}
.b{--cut:polygon(9px 0,100% 0,100% 100%,9px 100%,0 calc(100% - 9px),0 9px);right:0;top:50%;transform:translateY(-50%);width:30px;height:86px;opacity:.78}
.b span{writing-mode:vertical-rl;letter-spacing:.2em}
.c{--cut:polygon(9px 0,100% 0,100% calc(100% - 9px),calc(100% - 9px) 100%,0 100%,0 9px);left:50%;top:9px;transform:translateX(-50%);height:40px;padding:0 8px 0 16px;gap:14px;letter-spacing:.04em;font-weight:400;font-size:12.5px}
.c em{font:700 11px LInter,Inter,sans-serif;letter-spacing:.1em;background:#FF2E4D;padding:7px 16px;
  clip-path:polygon(7px 0,100% 0,100% calc(100% - 7px),calc(100% - 7px) 100%,0 100%,0 7px)}
#ex.c::after{transform:scale(1.008,1.06)}
#sw{position:fixed;z-index:80;left:0;top:50%;transform:translateY(-50%);width:120px;height:56px;background:linear-gradient(90deg,rgba(255,46,77,.55),rgba(255,46,77,0));border-radius:0 28px 28px 0}
#sw::after{content:"";position:absolute;right:6px;top:10px;width:36px;height:36px;border-radius:50%;background:rgba(255,255,255,.35);border:2px solid rgba(255,255,255,.85)}
</style>
</head>"""
CARS = (("Infernus", "$95,000", "#B3263C"), ("Sultan", "$12,000", "#2F6E9E"), ("NRG-500", "$10,000", "#2E8B6B"))
PAGE = ('<div id="pg"><div class="box"><h2>Vehicle shop</h2><p>A page of the server, made for the PC: it only knows the ESC key</p><div class="cars">%s</div></div></div>'
        % "".join('<div class="car" style="--c:%s"><i></i><b>%s</b><span>%s</span><u>BUY</u></div>' % (c, n, p) for n, p, c in CARS))
STATES = [("A   small X in the corner, always there", '<div id="ex" class="a">%s</div>' % CROSS),
          ("B   tab on the edge, half see-through", '<div id="ex" class="b"><span>EXIT</span></div>'),
          ("C   no button: swipe from the left edge first", '<div id="sw"></div><div id="ex" class="c">Close this page?<em>EXIT</em></div>')]


async def main(out):
    work = pathlib.Path(tempfile.mkdtemp(prefix="demo_web_exit_"))
    shutil.copytree(REPO / "source/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media/fonts", work / "launcher/media/fonts")
    html = (work / "mcui/index.html").read_text(encoding="utf-8").replace("</head>", STYLE, 1)
    (work / "mcui/exit.html").write_text(html, encoding="utf-8")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    font = ImageFont.truetype(str(REPO / "source/ui/mcui/f/tektur900y.ttf"), 25)
    bar = 58
    image = Image.new("RGB", (W * SCALE, (H * SCALE + bar) * len(STATES)), (5, 7, 12))
    draw = ImageDraw.Draw(image)
    async with async_playwright() as p:
        browser = await p.chromium.launch(executable_path=path, headless=True)
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await page.goto((REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await page.wait_for_timeout(200)
        await page.screenshot(path=str(work / "mcui/bg.png"))
        for i, (label, button) in enumerate(STATES):
            await page.goto((work / "mcui/exit.html").as_uri())
            await page.evaluate("document.fonts.ready")
            await page.evaluate("MC.recv('conn', 1)")
            await page.evaluate("html => { document.getElementById('isl').style.display = 'none'; document.body.insertAdjacentHTML('beforeend', html) }", PAGE + button)
            await page.wait_for_timeout(700)
            shot = work / ("%d.png" % i)
            await page.screenshot(path=str(shot))
            y = i * (H * SCALE + bar)
            draw.text((24, y + bar // 2), label.upper(), font=font, anchor="lm", fill=(255, 255, 255))
            image.paste(Image.open(shot).convert("RGB"), (0, y + bar))
        await browser.close()
    image.save(out, quality=90)
    shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: demo_web_exit.py <output .jpg>")
    asyncio.run(main(sys.argv[1]))
