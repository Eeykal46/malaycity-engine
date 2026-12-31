#!/usr/bin/env python3
"""Python 3, platform/pc/setup/fonts.py: fon launcher (source/ui/launcher/media/fonts, woff2) jadi TTF kecil untuk pemasang.

    python3 platform/pc/setup/fonts.py        (perlu fonttools + brotli; jalankan semula hanya bila fon launcher bertukar)

Pemasang melukis sendiri dengan DirectWrite (WebView2 mungkin belum ada di PC tu). Hanya huruf Latin disimpan, dan setiap fail dapat nama
keluarga sendiri: lesen OFL tak benarkan fon yang diubah memakai nama asal yang disimpan ("Share"). Lesen: OFL_*.txt dalam folder asal.
"""
import pathlib

from fontTools import subset
from fontTools.ttLib import TTFont

HERE = pathlib.Path(__file__).resolve().parent
FONTS = HERE.parents[2] / "source/ui/launcher/media/fonts"
LETTERS = [*range(0x20, 0x7F), *range(0xA0, 0x100), 0x2026]
FILES = {"title": "tektur-latin-900-normal", "text": "inter-latin-400-normal", "strong": "inter-latin-600-normal", "button": "inter-latin-700-normal",
         "path": "share-tech-mono-latin-400-normal"}

for name, source in FILES.items():
    font = TTFont(FONTS / f"{source}.woff2")
    options = subset.Options(layout_features=["kern"], hinting=False, name_IDs=[0, 13, 14], notdef_outline=True)
    small = subset.Subsetter(options)
    small.populate(unicodes=LETTERS)
    small.subset(font)
    family = f"MALAYCITY {name}"
    for number, text in ((1, family), (2, "Regular"), (3, family), (4, family), (6, family.replace(" ", "-"))):
        font["name"].setName(text, number, 3, 1, 0x409)
    font["OS/2"].usWeightClass = 400
    font["OS/2"].fsSelection = 0x40
    font["head"].macStyle = 0
    font.flavor = None
    font.recalcTimestamp = False
    font.save(HERE / f"media/{name}.ttf")
    print(f"{name}.ttf {(HERE / f'media/{name}.ttf').stat().st_size} bytes")
