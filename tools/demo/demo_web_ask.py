# Python 3, tools/demo/demo_web_ask.py, Linux/macOS (Playwright + Chrome, Pillow).
# Demo CEF C2: soalan "page ni nak guna mikrofon" atas mcui sebenar (source/ui/mcui/index.html), 844x390 @2x.
#   A  kotak dialog SA-MP yang sudah ada (#dl)
#   B  pulau atas dengan dua butang
#
#   python3 -I tools/demo/demo_web_ask.py <fail hasil .jpg>
import asyncio
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageDraw, ImageFont
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 2
SITE = "malaycity.com"

MICROPHONE = ('<svg class="wm" viewBox="0 0 24 24"><rect x="9" y="3" width="6" height="11" rx="3"/>'
              '<path d="M5.5 11.5a6.5 6.5 0 0 0 13 0M12 18v3"/></svg>')
STYLE = """<style>html{background:#05070c url(bg.png) 0 0/100% 100% no-repeat!important}
.wm{width:18px;height:18px;stroke:var(--red);fill:none;stroke-width:2;stroke-linecap:round;flex:none}
#dl .panel{width:min(430px,78vw)}
#dlTag{display:none}
#wa{--c:9px;position:fixed;left:50%;top:9px;transform:translateX(-50%);z-index:61;height:46px;max-width:82vw;padding:0 7px 0 14px;display:flex;align-items:center;gap:12px;
  background:#000;font:400 12px McMono,monospace;letter-spacing:.06em;color:#F5F5F7;white-space:nowrap;
  clip-path:polygon(var(--c) 0,100% 0,100% calc(100% - var(--c)),calc(100% - var(--c)) 100%,0 100%,0 var(--c))}
#wa::before{content:"";position:absolute;inset:0;pointer-events:none;background:rgba(255,46,77,.75);
  clip-path:polygon(evenodd,var(--c) 0,100% 0,100% calc(100% - var(--c)),calc(100% - var(--c)) 100%,0 100%,0 var(--c),var(--c) 0,calc(var(--c) + .41px) 1px,1px calc(var(--c) + .41px),
  1px calc(100% - 1px),calc(100% - var(--c) - .41px) calc(100% - 1px),calc(100% - 1px) calc(100% - var(--c) - .41px),calc(100% - 1px) 1px,calc(var(--c) + .41px) 1px,var(--c) 0)}
#wa b{color:#fff;font-weight:400}
#wa .n{color:#F5F5F7}
#wa i{--k:7px;font:700 11px LInter,Inter,sans-serif;letter-spacing:.1em;height:32px;min-width:78px;display:flex;align-items:center;justify-content:center;background:rgba(255,255,255,.13);color:#fff;
  clip-path:polygon(var(--k) 0,100% 0,100% calc(100% - var(--k)),calc(100% - var(--k)) 100%,0 100%,0 var(--k))}
#wa i.p{background:var(--red)}
#wa i+i{margin-left:-5px}
</style>
</head>"""

DIALOG = {"id": 1, "st": 0, "t": "Microphone", "b1": "Allow", "b2": "Block",
          "m": "{FFFFFF}%s {C8C8D0}wants to use your microphone.\nYour answer is kept until you close the game." % SITE}
BAR = '<div id="wa">%s<span class="n"><b>%s</b> wants to use your microphone</span><i>BLOCK</i><i class="p">ALLOW</i></div>' % (MICROPHONE, SITE)
STATES = [("A   box in the middle, like the server dialogs", [["dlg", DIALOG]], ""),
          ("B   bar at the top, the game stays visible", [],
           "html => { document.getElementById('isl').style.display = 'none'; document.body.insertAdjacentHTML('beforeend', html) }")]


async def main(out):
    work = pathlib.Path(tempfile.mkdtemp(prefix="demo_web_ask_"))
    shutil.copytree(REPO / "source/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "source/ui/launcher/media/fonts", work / "launcher/media/fonts")
    html = (work / "mcui/index.html").read_text(encoding="utf-8").replace("</head>", STYLE, 1)
    (work / "mcui/ask.html").write_text(html, encoding="utf-8")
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
        for i, (label, events, script) in enumerate(STATES):
            await page.goto((work / "mcui/ask.html").as_uri())
            await page.evaluate("document.fonts.ready")
            for name, value in [["conn", 1]] + events:
                await page.evaluate("([name, value]) => MC.recv(name, value)", [name, value])
            if script:
                await page.evaluate(script, BAR)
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
        sys.exit("usage: demo_web_ask.py <output .jpg>")
    asyncio.run(main(sys.argv[1]))
