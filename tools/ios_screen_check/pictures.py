# Python 3 + Pillow, tools/ios_screen_check/pictures.py <folder>.
# Tangkapan skrin simulator (run.sh): gambar "game" dari screen_app.m (langit biru, tanah hijau) mesti nampak di bawah lapisan mcui.
# *_plain.png = cara papar app sekarang (wajib nampak). *_after.png = cara build 154 (dilapor sahaja). Setiap gambar biasa dicetak
# kecil dalam log sebagai base64, sebab artifact tak selalu boleh dimuat turun.
import base64
import io
import pathlib
import sys

from PIL import Image

failed = 0
for path in sorted(pathlib.Path(sys.argv[1]).glob("*.png")):
    im = Image.open(path).convert("RGB")
    if im.height > im.width:  # tangkapan skrin ikut badan telefon (potret)
        im = im.rotate(90, expand=True)
    w, h = im.size

    def share(x0, y0, x1, y1, want):
        box = im.crop((int(x0 * w), int(y0 * h), int(x1 * w), int(y1 * h))).resize((40, 20)).getdata()
        return sum(all(abs(a - b) < 40 for a, b in zip(p, want)) for p in box) / 800

    # dua tempat tanpa UI: tanah di tengah bawah, langit di hujung kanan atas (terbalik kalau simulator berpusing ke sisi satu lagi)
    best = 0
    for turned in (im, im.rotate(180)):
        im = turned
        best = max(best, min(share(.40, .70, .60, .90, (77, 133, 61)), share(.76, .03, .90, .12, (89, 153, 230))))
        if best > .9:
            break
    plain = path.stem.endswith("_plain")
    ok = best > .9
    failed += plain and not ok
    print(f"{'PASS' if ok else 'FAIL' if plain else 'NOTE'} {path.stem}: game picture {'visible' if ok else 'NOT visible'} under the interface "
          f"({best:.0%}), {w}x{h}")
    if plain:
        im.thumbnail((720, 720))
        out = io.BytesIO()
        im.save(out, "JPEG", quality=52)
        print(f"PICTURE {path.stem} {base64.b64encode(out.getvalue()).decode()}")
print(f"{failed} pictures failed")
sys.exit(1 if failed else 0)
