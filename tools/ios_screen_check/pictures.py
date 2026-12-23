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
    shot = Image.open(path).convert("RGB")

    def share(im, x0, y0, x1, y1, want):
        w, h = im.size
        box = im.crop((int(x0 * w), int(y0 * h), int(x1 * w), int(y1 * h))).resize((40, 20)).tobytes()
        return sum(all(abs(box[i + c] - want[c]) < 40 for c in range(3)) for i in range(0, len(box), 3)) / 800

    # dua tempat tanpa UI: tanah di tengah bawah, langit di hujung kanan atas. Tangkapan skrin ikut badan peranti (potret), jadi cuba setiap
    # pusingan; iPad yang dipegang potret papar app landskap di tengah dengan bar hitam (dipotong)
    best, im = -1, shot
    for turn in (90, 270, 0, 180):
        view = shot.rotate(turn, expand=True) if turn else shot
        view = view.crop(view.convert("L").point(lambda v: 255 if v > 24 else 0).getbbox() or (0, 0, *view.size))
        if view.width <= view.height:
            continue
        found = min(share(view, .40, .70, .60, .90, (77, 133, 61)), share(view, .76, .03, .90, .12, (89, 153, 230)))
        if found > best:
            best, im = found, view
    w, h = im.size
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
