#!/usr/bin/env python3
"""Python 3 + Pillow, tools/pc/setup_look.py: gambar setup_proof.exe (rupa pemasang yang sebenar) lawan reka bentuk yang dia pilih.

    python -I tools/pc/setup_look.py <folder gambar setup_proof> <folder kerja baru> [--print]        (--print: gambar ke log, untuk CI)

1. Setiap skala Windows (80% sampai 300%) sama dengan yang 300% bila dikecilkan: tiada apa-apa terkeluar, terpotong atau beralih. 2. Pada 100%
dan 200%: sama dengan tools/demo/demo_setup.html dalam Chrome. Di Wine bahagian 2 longgar: DirectWrite Wine tak merapatkan pasangan huruf (kerning),
jadi tajuk besar lebih lebar 1%.
"""
import base64
import io
import os
import pathlib
import subprocess
import sys

from PIL import Image, ImageChops, ImageFilter

PROOF = pathlib.Path(sys.argv[1])
STATES, OTHERS, SCALES = ("start", "installing", "ready"), ("other", "pressed", "empty", "full"), (80, 100, 125, 150, 175, 200, 250)
failed = 0


def picture(file):
    return Image.open(file).convert("RGB")


def difference(a, b):
    """Purata beza setiap piksel (0-255), dan petak 30 x 30 yang paling berbeza: huruf yang beralih tak boleh bersembunyi dalam purata."""
    d = ImageChops.difference(a, b).convert("L")
    small = d.resize((max(1, d.width // 30), max(1, d.height // 30)), Image.BOX)
    return sum(i * n for i, n in enumerate(d.histogram())) / (d.width * d.height), small.getextrema()[1]


def check(name, a, b, mean, worst):
    global failed
    m, w = difference(a.filter(ImageFilter.GaussianBlur(1)), b.filter(ImageFilter.GaussianBlur(1)))
    good = m <= mean and w <= worst
    failed += not good
    print(f"{'PASS' if good else 'FAIL'} {name}: {m:.2f} on average (at most {mean}), {w} in the worst place (at most {worst})")


def design(state, scale, work):
    """Halaman demo dalam Chrome tanpa tetingkap."""
    chrome = next(p for p in ("/usr/bin/google-chrome", r"C:\Program Files\Google\Chrome\Application\chrome.exe", r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe")
                  if pathlib.Path(p).is_file())
    page, out = pathlib.Path(__file__).resolve().parents[1] / "demo/demo_setup.html", work / f"design_{state}_{scale}00.png"
    root = ["--no-sandbox"] if os.name != "nt" else []
    subprocess.run([chrome, "--headless=new", *root, f"--user-data-dir={work / 'browser'}", "--hide-scrollbars", "--allow-file-access-from-files", "--disable-background-networking",
                    f"--force-device-scale-factor={scale}", "--window-size=1000,800", "--virtual-time-budget=4000", f"--screenshot={out}", f"{page.as_uri()}?n={state}"],
                   check=True, timeout=120, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    return picture(out).crop((0, 0, 900 * scale, 506 * scale))


def main():
    for state in (*STATES, *OTHERS):
        big = picture(PROOF / f"{state}_300.png")
        for scale in SCALES:
            now = picture(PROOF / f"{state}_{scale}.png")
            check(f"{state} at {scale}%", now, big.resize(now.size, Image.LANCZOS), 2.5, 34)
    work = pathlib.Path(sys.argv[2]).resolve()  # Chrome di Windows menukar folder kerjanya sendiri
    work.mkdir()
    for state in STATES:
        for scale in (1, 2):
            check(f"{state} at {scale}00% against the chosen design", picture(PROOF / f"{state}_{scale}00.png"), design(state, scale, work), 3, 40 if os.name == "nt" else 110)
    if "--print" in sys.argv:
        for name in ("start_100", "start_150", "installing_125", "ready_100", "other_200", "pressed_150"):
            out = io.BytesIO()
            picture(PROOF / f"{name}.png").save(out, "JPEG", quality=80)
            print(f"PICTURE look_{name} {base64.b64encode(out.getvalue()).decode()}")
    print(f"{failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
