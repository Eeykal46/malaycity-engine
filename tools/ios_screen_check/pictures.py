# Python 3 + Pillow, tools/ios_screen_check/pictures.py <folder>.
# Tangkapan skrin simulator (run.sh): gambar "game" dari screen_app.m (langit biru, tanah hijau) mesti nampak di bawah lapisan mcui.
# *_plain.png = cara papar app sekarang (wajib nampak). *_after.png = cara build 154 (dilapor sahaja). Setiap gambar biasa dicetak
# kecil dalam log sebagai base64, sebab artifact tak selalu boleh dimuat turun. *_loading.png = skrin muat: mesti menutup game.
import base64
import io
import pathlib
import sys

from PIL import Image

failed = 0
turns = {}  # peranti -> pusingan tangkapan skrin (dari gambar "game"), untuk skrin muat yang tiada warna game


def sideways(shot, turn):
    """Paparan app landskap: tangkapan skrin ikut badan peranti (potret); iPad potret papar app di tengah dengan bar hitam."""
    return shot.rotate(turn, expand=True) if turn else shot


def share(im, x0, y0, x1, y1, want):
    w, h = im.size
    box = im.crop((int(x0 * w), int(y0 * h), int(x1 * w), int(y1 * h))).resize((40, 20)).tobytes()
    return sum(all(abs(box[i + c] - want[c]) < 40 for c in range(3)) for i in range(0, len(box), 3)) / 800


def game(im):
    """Dua tempat tanpa UI: tanah di tengah bawah, langit di hujung kanan atas."""
    return min(share(im, .40, .70, .60, .90, (77, 133, 61)), share(im, .76, .03, .90, .12, (89, 153, 230)))


def show(name, im):
    im.thumbnail((720, 720))
    out = io.BytesIO()
    im.save(out, "JPEG", quality=52)
    print(f"PICTURE {name} {base64.b64encode(out.getvalue()).decode()}")


paths = sorted(pathlib.Path(sys.argv[1]).glob("*.png"), key=lambda p: (p.stem.endswith("_loading"), p.stem))
for path in paths:
    shot = Image.open(path).convert("RGB")
    device = path.stem.rsplit("_", 1)[0]
    if path.stem.endswith("_loading"):
        turn, box = turns.get(device, (90, None))
        im = sideways(shot, turn)
        im = im.crop(box) if box else im
        small = im.resize((360, 180)).tobytes()
        lit = sum(small[i] > 120 and small[i] > 1.6 * small[i + 1] for i in range(0, len(small), 3)) / (len(small) / 3)
        dark = sum(max(small[i:i + 3]) < 60 for i in range(0, len(small), 3)) / (len(small) / 3)
        ok = game(im) < .1 and lit > .004 and dark > .5
        failed += not ok
        print(f"{'PASS' if ok else 'FAIL'} {path.stem}: the loading screen {'covers the game' if ok else 'is NOT right'} "
              f"({lit:.1%} lit red, {dark:.0%} dark, {im.width}x{im.height})")
        show(path.stem, im)
        continue
    best, im = -1, shot
    for turn in (90, 270, 0, 180):
        view = sideways(shot, turn)
        box = view.convert("L").point(lambda v: 255 if v > 24 else 0).getbbox() or (0, 0, *view.size)
        view = view.crop(box)
        if view.width <= view.height:
            continue
        found = game(view)
        if found > best:
            best, im, turns[device] = found, view, (turn, box)
    w, h = im.size
    plain = path.stem.endswith("_plain")
    ok = best > .9
    failed += plain and not ok
    print(f"{'PASS' if ok else 'FAIL' if plain else 'NOTE'} {path.stem}: game picture {'visible' if ok else 'NOT visible'} under the interface "
          f"({best:.0%}), {w}x{h}")
    if plain:
        show(path.stem, im)
print(f"{failed} pictures failed")
sys.exit(1 if failed else 0)
