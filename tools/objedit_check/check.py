# Python 3, tools/objedit_check/check.py, Linux (Playwright + Chrome, Pillow, g++).
# S13: semakan matematik gizmo + lukisan gizmo gaya A dengan kod teras sebenar (objedit_check.cpp) atas latar demo yang
# user pilih (tools/demo/demo_objedit.html ?v=A, Chrome), disusun sebelah gambar demo.
#
#   python3 tools/objedit_check/check.py <folder hasil> [folder objek RakNet dah dibina, contoh build/]
#
# Hasil: gizmo_<n>.png (atas: demo, bawah: kod) untuk alih X, putar Z, topi + skala, dan gizmo_select.png (kurungan mod
# pilih). Keluar 1 kalau semakan matematik gagal atau pemegang kod lari > 30 px demo dari pemegang demo (alih X).
import asyncio
import os
import pathlib
import re
import shutil
import subprocess
import sys

from PIL import Image
from playwright.async_api import async_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
W, H, SCALE = 844, 390, 3
INCLUDES = ["-Isource/samp/include", "-Isource/samp/core", "-Isource/samp/vendor/raknet", "-Isource/samp/vendor/compat",
            "-Isource/samp/vendor/sampvoice/include", "-Isource/samp/vendor/sampvoice/compat"]

# keadaan demo: mod kod, paksi aktif, jejari model (kotak 1.2 m, topi 0.24 m)
STATES = [(0, 0, 1.04), (1, 2, 1.04), (2, 2, 0.24)]
PROJECT = """(step) => { const p = v => { const r = P(v); return [r.x, r.y]; };
  return [p(C), ...AX.map(a => p(add(C, mul(a, step))))]; }"""
HANDLES = "() => [0, 1, 2].map(a => { const p = at(a, Math.max(dir(a).l * .92, 64)); return [p.x, p.y]; })"


def build(out, objects):
    binary = os.path.join(out, "objedit_check")
    build_dir = os.path.join(out, "o")
    os.makedirs(build_dir, exist_ok=True)
    sources = [ROOT / "tools/objedit_check/objedit_check.cpp", ROOT / "tools/net_test/fake_game.cpp",
               ROOT / "tools/fuzz_check/voice_off.cpp"]
    sources += sorted((ROOT / "source/samp/core").glob("*.cpp"))
    links = []
    if objects:
        links = [str(p) for p in pathlib.Path(objects).glob("rk_*.o")]
    if not links:
        sources += sorted((ROOT / "source/samp/vendor/raknet").glob("*.cpp"))
        sources += sorted((ROOT / "source/samp/vendor/raknet/SAMP").glob("*.cpp"))
    jobs = []
    for s in sources:
        o = os.path.join(build_dir, s.stem + ".o")
        links.append(o)
        if not os.path.exists(o) or os.path.getmtime(o) < s.stat().st_mtime:
            jobs.append(["g++", "-std=gnu++17", "-O2", "-funsigned-char", "-w", *INCLUDES, "-c", str(s), "-o", o])
    running = []
    for job in jobs:
        if len(running) >= (os.cpu_count() or 2):
            if running.pop(0).wait():
                sys.exit("objedit_check: compile failed")
        running.append(subprocess.Popen(job, cwd=ROOT))
    if any(r.wait() for r in running):
        sys.exit("objedit_check: compile failed")
    subprocess.run(["g++", "-o", binary, *links, "-lpthread"], check=True, cwd=ROOT)
    return binary


def draw(binary, out, background, mode, active, radius, points, step, rect=None):
    raw_in, raw_out = os.path.join(out, "in.rgb"), os.path.join(out, "out.rgb")
    background.save(os.path.join(out, "background.png"))
    pathlib.Path(raw_in).write_bytes(background.tobytes())
    args = [binary, "draw", str(ROOT / "source/ui"), str(background.width), str(background.height), raw_in, raw_out,
            str(mode), str(active), str(radius), str(step)]
    args += [f"{v * SCALE:.4f}" for p in points for v in p]
    args += ["-"] if rect is None else [f"{v * SCALE:.4f}" for v in rect]
    text = subprocess.run(args, check=True, capture_output=True, text=True).stdout
    return Image.frombytes("RGB", background.size, pathlib.Path(raw_out).read_bytes()), text


async def main(out, objects):
    os.makedirs(out, exist_ok=True)
    binary = build(out, objects)
    failed = subprocess.run([binary, "test"], cwd=ROOT).returncode != 0
    path = shutil.which("google-chrome") or shutil.which("chromium")
    async with async_playwright() as p:
        browser = await (p.chromium.launch(executable_path=path, headless=True) if path else
                         p.chromium.launch(headless=True))
        page = await browser.new_page(viewport={"width": W, "height": H}, device_scale_factor=SCALE)

        async def shot(name):
            await page.screenshot(path=os.path.join(out, name))
            return Image.open(os.path.join(out, name)).convert("RGB")

        for i, (mode, active, radius) in enumerate(STATES):
            await page.goto((ROOT / "tools/demo/demo_objedit.html").as_uri() + f"?v=A&s={i + 1}")
            await page.evaluate("document.fonts.ready")
            await page.wait_for_timeout(150)
            demo = await shot(f"demo_{i + 1}.png")
            await page.evaluate("() => document.querySelectorAll('.tch').forEach(e => e.remove())")
            await page.evaluate("() => { document.getElementById('gz').style.display = 'none'; }")
            background = await shot("page.png")
            points = await page.evaluate(PROJECT, 0.1)
            want = await page.evaluate(HANDLES)
            image, text = draw(binary, out, background, mode, active, radius, points, 0.1)
            got = [tuple(float(v) for v in m) for m in re.findall(r"handle [XYZ] (\S+) (\S+)", text)]
            for axis, (g, w) in enumerate(zip(got, want)):
                off = ((g[0] - w[0]) ** 2 + (g[1] - w[1]) ** 2) ** 0.5
                print(f"state {i + 1} handle {'XYZ'[axis]}: code {g[0]:.1f},{g[1]:.1f} demo {w[0]:.1f},{w[1]:.1f} off {off:.1f}")
                failed |= i == 0 and off > 30
            both = Image.new("RGB", (demo.width, demo.height * 2 + 8), (255, 46, 77))
            both.paste(demo, (0, 0))
            both.paste(image, (0, demo.height + 8))
            both.save(os.path.join(out, f"gizmo_{i + 1}.png"))
            print(text.splitlines()[0])
        await page.goto((ROOT / "tools/demo/demo_objedit.html").as_uri() + "?v=S&s=1")
        await page.evaluate("document.fonts.ready")
        await page.wait_for_timeout(150)
        demo = await shot("demo_select.png")
        rect = await page.evaluate("() => { const r = document.querySelector('.sel').getBoundingClientRect(); "
                                   "return [r.left, r.top, r.right, r.bottom]; }")
        await page.evaluate("() => document.querySelectorAll('.sel,.tch').forEach(e => e.remove())")
        background = await shot("page.png")
        image, _ = draw(binary, out, background, -1, -1, 1.0, await page.evaluate(PROJECT, 0.1), 0.1, rect)
        both = Image.new("RGB", (demo.width, demo.height * 2 + 8), (255, 46, 77))
        both.paste(demo, (0, 0))
        both.paste(image, (0, demo.height + 8))
        both.save(os.path.join(out, "gizmo_select.png"))
        await browser.close()
    return 1 if failed else 0


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit("usage: check.py <output folder> [folder with RakNet objects rk_*.o]")
    sys.exit(asyncio.run(main(sys.argv[1], sys.argv[2] if len(sys.argv) == 3 else "")))
