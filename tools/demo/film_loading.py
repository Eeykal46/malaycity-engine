# Python 3, tools/demo/film_loading.py, Linux (Playwright + Chrome, ffmpeg).
# Rakam demo loading screen yang bergerak (loading/chip.html): jam halaman dilangkah satu bingkai demi satu, jadi video sama setiap kali.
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


def main():
    out = pathlib.Path(sys.argv[1]).resolve()
    out.mkdir(parents=True, exist_ok=True)
    tmp = pathlib.Path(tempfile.mkdtemp(prefix="mc_film_loading_"))
    shutil.copytree(ROOT / "mc/ui/launcher", tmp / "launcher")
    shutil.copy(ROOT / "tools/demo/loading/chip.html", tmp / "chip.html")
    video = tmp / "film.mp4"
    encoder = subprocess.Popen(["ffmpeg", "-y", "-loglevel", "error", "-f", "image2pipe", "-c:v", "mjpeg", "-framerate", str(FPS), "-i", "-", "-c:v", "libx264",
                                "-crf", "16", "-preset", "medium", "-pix_fmt", "yuv420p", "-movflags", "+faststart", str(video)], stdin=subprocess.PIPE)
    with sync_playwright() as p:
        browser = p.chromium.launch(executable_path=shutil.which("google-chrome"), args=["--allow-file-access-from-files"])
        page = browser.new_page(viewport={"width": 844, "height": 390}, device_scale_factor=2)
        page.goto((tmp / "chip.html").as_uri() + "?film=1")
        page.wait_for_timeout(300)
        page.evaluate("filmReset()")
        frame, hold = 0, 0
        while hold < FPS * .4:
            hold += bool(page.evaluate(f"film({frame / FPS})"))
            encoder.stdin.write(page.screenshot(type="jpeg", quality=95))
            frame += 1
        big = browser.new_page(viewport={"width": 844, "height": 390}, device_scale_factor=3)
        big.goto((tmp / "chip.html").as_uri() + "?film=1")
        big.wait_for_timeout(300)
        big.evaluate("filmReset()")
        for n in range(round(STILL * FPS) + 1):
            big.evaluate(f"film({n / FPS})")
        big.screenshot(path=str(out / "DEMO_loading_cip.jpg"), type="jpeg", quality=92)
        print(json.dumps({"frames": frame, "seconds": round(frame / FPS, 2), "still": big.evaluate("filmState()")}))
        browser.close()
    encoder.stdin.close()
    if encoder.wait():
        raise SystemExit("ffmpeg failed")
    shutil.move(video, out / "DEMO_loading_cip.mp4")
    shutil.rmtree(tmp)


main()
