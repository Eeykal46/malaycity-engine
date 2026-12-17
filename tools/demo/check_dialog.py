# Python 3, tools/demo/check_dialog.py, Linux/macOS (Playwright + Chrome, Pillow).
# Semak dialog SA-MP + senarai pemain mcui SEBENAR (mc/ui/mcui/index.html #dl + #sb, gaya B "bingkai launcher" yang
# user pilih 17 Dis 2026) lawan demo B (tools/demo/demo_dialog.py, dialog_B.png). Keadaan sama dengan demo (kata laluan,
# jadual kedai, kotak mesej, senarai pemain), dipacu MC.recv macam kod native S10. Garis mengalir dibekukan di tengah
# untuk kedua-dua supaya boleh banding piksel.
#
#   python3 -I tools/demo/check_dialog.py <folder hasil>
#
# Hasil: dialog_check.png (kiri demo B, kanan mcui sebenar, setiap keadaan) + purata beza piksel setiap keadaan.
import asyncio
import importlib.util
import os
import pathlib
import shutil
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageFont, ImageStat
from playwright.async_api import async_playwright

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True  # tiada tools/demo/__pycache__
_spec = importlib.util.spec_from_file_location("demo_dialog", REPO / "tools/demo/demo_dialog.py")
demo = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(demo)

FREEZE = ("<style>#dl .panel::before,#sb .panel::before{animation:none!important;background-position:50% 0!important}"
          "</style>\n</head>")
# 17 Dis 23:22 user: butang tetapan game / susun HUD / suara dibuang dari senarai pemain (X sahaja), carian lebih lebar;
# Demo B diubah sama supaya baki rupa tetap dibanding piksel.
# 23:23 user: pulau notifikasi tak tunjuk bilangan pemain (tersorok masa senarai pemain dibuka).
DEMO_FIX = ("<style>#sbGame,#sbHud,#sbVoice{display:none!important}"
            "#sb #sbSearch{width:clamp(140px,28vw,230px)!important}#isl{display:none!important}</style>\n</head>")


async def main(out):
    os.makedirs(out, exist_ok=True)
    work = pathlib.Path(tempfile.mkdtemp(prefix="check_dialog_"))
    shutil.copytree(REPO / "mc/ui/mcui", work / "mcui")
    shutil.copytree(REPO / "platform/ios/launcher/assets/launcher/media/fonts", work / "launcher/media/fonts")
    path = shutil.which("google-chrome") or shutil.which("chromium")
    base = (work / "mcui/index.html").read_text(encoding="utf-8")
    pages = {
        "demo": demo.concept_page(demo.base_html(), "B", demo.CSS_B).replace("</head>", DEMO_FIX, 1),  # demo B (lama)
        "real": demo.concept_page(base, "A", None),                    # index.html sebenar tanpa ubah
    }
    small = ImageFont.truetype(str(REPO / "mc/ui/mcui/f/tektur900y.ttf"), 22)
    W, H, SCALE = demo.W, demo.H, demo.SCALE
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        h = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)
        await h.goto((REPO / "tools/demo/demo_spawn.html").as_uri() + "?v=bg&w=0")
        await h.evaluate("document.fonts.ready")
        await h.wait_for_timeout(150)
        await h.screenshot(path=str(work / "mcui/bg.png"))
        await h.close()
        shots = {}
        for key, html in pages.items():
            page = work / f"mcui/check_{key}.html"
            page.write_text(html.replace("</head>", FREEZE, 1), encoding="utf-8")
            for i, (label, events, script) in enumerate(demo.STATES):
                t = work / f"{key}_{i}.png"
                await demo.shot(browser, page.as_uri(), events, script, t)
                shots[(key, i)] = t
        await browser.close()
    sh = 46
    image = Image.new("RGB", (W * SCALE * 2 + 20, (H * SCALE + sh) * len(demo.STATES)), (5, 7, 12))
    draw = ImageDraw.Draw(image)
    worst = 0.0
    for i, (label, _, _) in enumerate(demo.STATES):
        a = Image.open(shots[("demo", i)]).convert("RGB")
        b = Image.open(shots[("real", i)]).convert("RGB")
        diff = sum(ImageStat.Stat(ImageChops.difference(a, b)).mean) / 3.0
        worst = max(worst, diff)
        y = i * (H * SCALE + sh)
        draw.text((24, y + sh // 2), f"{label.upper()}  -  DEMO B | REAL MCUI  -  MEAN DIFF {diff:.3f}", font=small,
                  anchor="lm", fill=(170, 170, 178))
        image.paste(a, (0, y + sh))
        image.paste(b, (W * SCALE + 20, y + sh))
        print(f"state {i} ({label}): mean pixel difference {diff:.3f}")
    image.save(os.path.join(out, "dialog_check.png"))
    shutil.rmtree(work, ignore_errors=True)
    print("worst mean difference %.3f -> %s" % (worst, "PASS" if worst < 1.0 else "CHECK THE PICTURE"))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit("usage: check_dialog.py <output folder>")
    asyncio.run(main(sys.argv[1]))
