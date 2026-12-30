# Python 3, tools/demo/demo_loading.py, Linux (Playwright + Chrome, Pillow, numpy, OpenCV; gambar 2 dan 3 juga perlu bpy).
# Demo loading screen (27 Dis 2026): 1 motor 135LC, 2 highway + papan LED, 3 peta GPS, 4 cip M. Hasil: loading_<n>_<nama>.jpg.
#   python3 -I tools/demo/demo_loading.py <folder output> [road.png map.png]     tanpa dua fail tu, scene.py melukisnya dulu (~4 minit)
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
from urllib.parse import quote

from PIL import Image, ImageDraw, ImageFont
from playwright.sync_api import sync_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
HERE = ROOT / "tools/demo/loading"
NAMES = ("motor", "highway", "peta", "cip")
# titik laluan dalam gambar peta (scene.py mencetaknya): dipakai bila map.png diberi dari luar
ROUTE = {"p0": [.1346, .7166], "p2": [.3809, .6419], "p4": [.4871, .3703], "p5": [.7078, .1535], "p6": [.801, .3284], "now": [.5528, .3058]}


def scene(kind, out):
    text = subprocess.run([sys.executable, str(HERE / "scene.py"), kind, str(out), "1900", "40"], check=True, capture_output=True, text=True).stdout
    return {m[0]: [float(m[1]), float(m[2])] for m in re.findall(r"^AT (\w+) ([-\d.]+) ([-\d.]+)", text, re.M)}


def label(picture, number, name):
    font = ImageFont.truetype(str(ROOT / "source/ui/mcui/f/tektur900y.ttf"), 62)
    sheet = Image.new("RGB", (picture.width, picture.height + 110), (16, 12, 15))
    sheet.paste(picture, (0, 110))
    d = ImageDraw.Draw(sheet)
    d.rectangle((0, 0, 118, 110), fill=(255, 46, 77))
    d.text((59, 55), str(number), font=font, fill=(10, 4, 6), anchor="mm")
    d.text((150, 55), name.upper(), font=font, fill=(255, 255, 255), anchor="lm")
    return sheet


def main():
    out = pathlib.Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    tmp = pathlib.Path(tempfile.mkdtemp(prefix="mc_demo_loading_"))
    shutil.copytree(ROOT / "source/ui/launcher", tmp / "launcher")
    for name in ("demo.html", "bike.jpg"):
        shutil.copy(HERE / name, tmp / name)
    route = ROUTE
    if len(sys.argv) > 3:
        shutil.copy(sys.argv[2], tmp / "road.png")
        shutil.copy(sys.argv[3], tmp / "map.png")
    else:
        scene("road", tmp / "road.png")
        route = scene("map", tmp / "map.png")
    (tmp / "a").mkdir()
    subprocess.run([sys.executable, str(HERE / "parts.py")], check=True, cwd=tmp)
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=shutil.which("google-chrome"), args=["--allow-file-access-from-files"])
        page = browser.new_page(viewport={"width": 844, "height": 390}, device_scale_factor=3)
        page.add_init_script("window.BOARD=" + json.dumps((tmp / "a/board.svg").read_text()))
        for number, name in enumerate(NAMES, 1):
            page.goto(f"{(tmp / 'demo.html').as_uri()}?v={number}&p={quote(json.dumps(route))}")
            page.evaluate("document.fonts.ready")
            page.wait_for_timeout(500)
            shot = tmp / f"{number}.png"
            page.screenshot(path=str(shot))
            label(Image.open(shot).convert("RGB"), number, name).save(out / f"loading_{number}_{name}.jpg", quality=90)
            print(out / f"loading_{number}_{name}.jpg")
        browser.close()
    shutil.rmtree(tmp)


main()
