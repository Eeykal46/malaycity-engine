# Python 3 (Pillow, numpy, OpenCV, Playwright + Chrome), tools/demo/demo_pause.py, Linux.
# Gambar demo menu jeda + peta: halaman Map dan Settings yang sudah ada dalam source/ui/mcui (reka bentuk "B2" client lama), di atas peta GTA.
# Peta = tangkapan skrin emulator (12b_map dari tools/android_screen_check), TIDAK disimpan dalam repo (data game).
#   python3 tools/demo/demo_pause.py <12b_map.jpg> <folder output>    -> 1_map.png (warna asal GTA), 2_map.png (gelap), settings.png
# Warna gelap = apa yang satu shader kecil boleh buat atas petak peta GTA: jalan cerah, bangunan gelap, laut biru gelap, taman hijau gelap.
import json
import pathlib
import shutil
import sys
import tempfile

import cv2
import numpy as np
from PIL import Image, ImageFilter
from playwright.sync_api import sync_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
CROP = (200, 14, 780, 360)  # bahagian 12b_map tanpa bayang dan petunjuk GTA, nisbah telefon 844x390
STAR = [(551, 258), (557, 293), (577, 301), (558, 307), (551, 324), (544, 307), (526, 301), (545, 294)]  # penanda pemain GTA kekal putih
ROUTE = [(551, 297), (612, 297), (612, 263), (651, 263), (651, 87), (557, 87), (557, 126)]  # ikut jalan pada peta tu
NATIVE = "window.mcNative={send(){},setModal(){},setHot(){},setHots(){},showIme(){}};"
OVER = """r=>{const W=innerWidth,H=innerHeight,s=document.createElementNS('http://www.w3.org/2000/svg','svg');s.id='gps';
s.setAttribute('viewBox','0 0 '+W+' '+H);s.style.cssText='position:fixed;inset:0;width:100%;height:100%;z-index:1;pointer-events:none';
const p=r.map(q=>[q[0]*W,q[1]*H]),d='M'+p.map(q=>q.join(' ')).join('L'),b=p[p.length-1],l='fill="none" stroke-linejoin="round" stroke-linecap="round"';
s.innerHTML='<path d="'+d+'" stroke="#000" stroke-opacity=".55" stroke-width="9" '+l+'/><path d="'+d+'" stroke="#FF2E4D" stroke-width="5" '+l+'/>'+
'<g transform="translate('+b[0]+' '+b[1]+')"><path d="M0 0C-9 -11 -12 -15 -12 -21a12 12 0 0 1 24 0C12 -15 9 -11 0 0Z" fill="#FF2E4D" stroke="#fff" stroke-width="1.6"/><circle cy="-21" r="4.4" fill="#fff"/></g>';
document.body.appendChild(s)}"""


def night(day):
    clean = cv2.bilateralFilter(cv2.medianBlur(cv2.cvtColor(day, cv2.COLOR_RGB2BGR), 9), 9, 28, 5)  # tangkapan skrin ialah JPEG
    m = cv2.cvtColor(clean, cv2.COLOR_BGR2RGB).astype(np.float32) / 255
    r, g, b = m[..., 0], m[..., 1], m[..., 2]
    light, sat = .3 * r + .59 * g + .11 * b, m.max(2) - m.min(2)

    def mix(a, color, t):
        return a * (1 - t[..., None]) + np.array(color, np.float32) * t[..., None]

    t = np.clip((light - .13) / .30, 0, 1)  # 0 = jalan (hitam dalam GTA)
    out = mix(np.broadcast_to(np.array([.40, .33, .36], np.float32), m.shape), [.115, .095, .108], t)
    out = mix(out, [.085, .067, .078], np.clip((light - .72) / .28, 0, 1) * (sat < .12))
    green = np.clip((g - np.maximum(r, b)) / .12, 0, 1) * t
    out = mix(out, [.085, .115, .088], green)
    out = mix(out, [.035, .050, .075], np.clip((b - r) / .16, 0, 1) * t)
    out = mix(out, [.20, .165, .13], np.clip((r - b) / .35, 0, 1) * (1 - green) * np.clip((light - .45) / .2, 0, 1))
    out = mix(out, [.30, .08, .12], np.clip((r - np.maximum(g, b)) / .2, 0, 1) * (light < .35))
    out = (out.clip(0, 1) * 255).astype(np.uint8)
    x, y, w, _ = CROP
    star = np.zeros(out.shape[:2], np.uint8)
    cv2.fillPoly(star, [np.array([[(a - x) * day.shape[1] / w, (c - y) * day.shape[1] / w] for a, c in STAR], np.int32)], 1)
    out[star > 0] = day[star > 0]
    return out


def main():
    picture, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    x, y, w, h = CROP
    crop = Image.open(picture).convert("RGB").crop((x, y, x + w, y + h)).resize((1688, 780), Image.LANCZOS)
    day = np.asarray(crop.filter(ImageFilter.UnsharpMask(2, 60, 2)))
    route = [[(a - x) / w, (b - y) / h] for a, b in ROUTE]
    tmp = pathlib.Path(tempfile.mkdtemp(prefix="mc_demo_pause_"))
    for part in ("mcui", "launcher"):
        shutil.copytree(ROOT / "source/ui" / part, tmp / part)
    with sync_playwright() as p:
        path = next((c for c in map(shutil.which, ("google-chrome", "chromium", "chromium-browser")) if c), None)
        browser = p.chromium.launch(**({"executable_path": path} if path else {}))
        for name, image in (("1", day), ("2", night(day))):
            Image.fromarray(image).save(tmp / "map.png")
            page = browser.new_page(viewport={"width": 844, "height": 390}, device_scale_factor=2)
            page.add_init_script(NATIVE)
            page.goto((tmp / "mcui/index.html").as_uri())
            page.add_style_tag(content="html{background:#000 url(../map.png) center/cover no-repeat!important}")
            page.evaluate("MC.recv('conn',1);MC.recv('map');MC.recv('map_st',{rh:3000,me:[2229.4,-1721.8],z:'Willowfield',wp:[2243,-1386],wz:'Jefferson',d:1240})")
            page.wait_for_timeout(900)
            page.evaluate(OVER, route)
            page.screenshot(path=str(out / f"{name}_map.png"))
            page.evaluate("document.getElementById('gps').remove();document.getElementById('pmSet').click()")
            page.evaluate("MC.recv('gs',{sp:{fps:60,hz:120,hg:1,gyro:1,gyros:100,sw:2532,sh:1170,mrw:2532,lines:6},v:%s})" % json.dumps([0, 100, 1, 1, 60, 70, 80] + [0] * 53))
            page.wait_for_timeout(700)
            page.screenshot(path=str(out / "settings.png"))
            page.close()
        browser.close()
    shutil.rmtree(tmp)


main()
