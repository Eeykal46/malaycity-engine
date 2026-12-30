#!/usr/bin/env python3
"""Python, platform/pc/icons.py: ikon malaycity.exe daripada logo launcher (source/ui/launcher/media/logo.png), rupa sama dengan ikon
app Android (platform/android/icons.py).

    python3 platform/pc/icons.py        (perlu Pillow; jalankan semula hanya bila logo bertukar)
"""
import pathlib

from PIL import Image, ImageDraw

HERE = pathlib.Path(__file__).resolve().parent
BACKGROUND = (2, 10, 22, 255)  # sama dengan icon_background Android
SIZES = (256, 128, 64, 48, 32, 24, 16)

logo = Image.open(HERE.parents[1] / "source/ui/launcher/media/logo.png").convert("RGBA")
logo = logo.crop(logo.getbbox())


def icon(size):
    big = Image.new("RGBA", (size * 4, size * 4))
    ImageDraw.Draw(big).rounded_rectangle((0, 0, size * 4 - 1, size * 4 - 1), radius=size * 4 * 0.2, fill=BACKGROUND)
    out = big.resize((size, size), Image.LANCZOS)
    height = round(size * (0.64 if size >= 32 else 0.8))
    mark = logo.resize((max(1, round(logo.width * height / logo.height)), height), Image.LANCZOS)
    out.alpha_composite(mark, ((size - mark.width) // 2, (size - mark.height) // 2))
    return out


pictures = [icon(s) for s in SIZES]
pictures[0].save(HERE / "app/malaycity.ico", format="ICO", sizes=[(s, s) for s in SIZES], append_images=pictures[1:])
