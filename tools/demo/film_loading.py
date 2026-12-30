# Python 3, tools/demo/film_loading.py, Linux (Playwright + Chrome, ffmpeg).
# Rakam skrin muat "cip M" yang SEBENAR (source/ui/mcui/loading.js dalam index.html): jam halaman dilangkah satu bingkai demi satu, jadi video
# sama setiap kali. Peratus ikut PLAN (muatan yang tak sekata, macam sebenar).
#   python3 -I tools/demo/film_loading.py <folder output>     -> DEMO_loading_cip.mp4 (1688x780, 30 fps) + DEMO_loading_cip.jpg
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile

from playwright.sync_api import sync_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
FPS, STILL = 30, 4.4
PLAN = [(0, 0), (.55, 0), (1.1, .10), (1.75, .17), (2.2, .31), (3.1, .42), (3.45, .55), (4.5, .68), (5.0, .80), (5.9, .90), (6.5, 1), (99, 1)]
SIZE = {"width": 844, "height": 390}


def percent(t):
    for (t0, p0), (t1, p1) in zip(PLAN, PLAN[1:]):
        if t <= t1:
            f = (t - t0) / (t1 - t0)
            return p0 + (p1 - p0) * f * f * (3 - 2 * f)
    return 1


def open_page(browser, folder, scale):
    page = browser.new_page(viewport=SIZE, device_scale_factor=scale)
    page.goto((folder / "mcui/index.html").as_uri())
    page.wait_for_timeout(400)
    page.evaluate("document.documentElement.style.background='#000';McLoading.film(0);MC.recv('ld',{p:0})")
    page.add_style_tag(content="#ld .ldAll{animation:none!important}")
    return page


def step(page, t):
    """satu bingkai; pulang keadaan skrin muat"""
    order = json.dumps({"off": 1} if percent(t) >= 1 else {"p": round(percent(t), 4)})
    fade = min(1, t / .4)
    return page.evaluate(f"McLoading.film({t:.5f});MC.recv('ld',{order});var a=document.querySelector('#ld .ldAll');if(a)a.style.opacity={fade:.3f};McLoading.look()")


def main():
    out = pathlib.Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    tmp = pathlib.Path(tempfile.mkdtemp(prefix="mc_film_loading_"))
    for part in ("mcui", "launcher"):
        shutil.copytree(ROOT / "source/ui" / part, tmp / part)
    video = tmp / "film.mp4"
    encoder = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "image2pipe", "-c:v", "mjpeg", "-framerate", str(FPS), "-i", "-", "-c:v", "libx264",
                                "-crf", "16", "-preset", "medium", "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(video)], stdin=subprocess.PIPE)
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=shutil.which("google-chrome"))
        page, frame, black = open_page(browser, tmp, 2), 0, 0
        while black < FPS * .4:
            black += step(page, frame / FPS)["state"] == "off"
            encoder.stdin.write(page.screenshot(type="jpeg", quality=95))
            frame += 1
        big = open_page(browser, tmp, 3)
        for n in range(round(STILL * FPS) + 1):
            look = step(big, n / FPS)
        big.screenshot(path=str(out / "DEMO_loading_cip.jpg"), type="jpeg", quality=92)
        print(json.dumps({"frames": frame, "seconds": round(frame / FPS, 2), "still": look}))
        browser.close()
    encoder.stdin.close()
    if encoder.wait():
        raise SystemExit("ffmpeg failed")
    shutil.move(video, out / "DEMO_loading_cip.mp4")
    shutil.rmtree(tmp)


main()
