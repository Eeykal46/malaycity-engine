#!/usr/bin/env python3
"""Python, platform/android/icons.py: ikon app Android daripada logo launcher (source/ui/launcher/media/logo.png).

    python3 platform/android/icons.py        (perlu Pillow; jalankan semula hanya bila logo bertukar)

Android 8+ (ikon adaptif): logo atas latar telus 108 dp, telefon potong ikut bentuknya; seluruh logo dalam bulatan selamat 66 dp.
Android 5-7: kotak bucu bulat siap dengan latar.
"""
import pathlib

from PIL import Image, ImageDraw

HERE = pathlib.Path(__file__).resolve().parent
RES = HERE / "app/src/main/res"
BACKGROUND = (2, 10, 22, 255)  # icon_background dalam values/styles.xml
SCALE = {"mdpi": 1, "hdpi": 1.5, "xhdpi": 2, "xxhdpi": 3, "xxxhdpi": 4}

logo = Image.open(HERE.parents[1] / "source/ui/launcher/media/logo.png").convert("RGBA")
logo = logo.crop(logo.getbbox())


def placed(canvas, height):
    """Logo setinggi height, di tengah kanvas petak telus."""
    mark = logo.resize((round(logo.width * height / logo.height), height), Image.LANCZOS)
    out = Image.new("RGBA", (canvas, canvas))
    out.alpha_composite(mark, ((canvas - mark.width) // 2, (canvas - mark.height) // 2))
    return out


for name, scale in SCALE.items():
    folder = RES / f"mipmap-{name}"
    folder.mkdir(parents=True, exist_ok=True)
    placed(round(108 * scale), round(48 * scale)).save(folder / "ic_launcher_foreground.webp", lossless=True)
    size = round(48 * scale)
    big = Image.new("RGBA", (size * 4, size * 4))
    ImageDraw.Draw(big).rounded_rectangle((0, 0, size * 4 - 1, size * 4 - 1), radius=size * 4 * 0.2, fill=BACKGROUND)
    icon = big.resize((size, size), Image.LANCZOS)
    icon.alpha_composite(placed(size, round(size * 0.64)))
    icon.save(folder / "ic_launcher.webp", lossless=True)
