# Python 3, tools/material_text_check/sheet.py, Linux (Pillow).
# S12e: hasil material_text_check (<nama>.rgba) jadi PNG atas papan dam kelabu (piksel telus nampak), plus satu
# lembaran sheet.png semua teks (nama di atas setiap gambar) untuk disemak dengan mata.
#
#   python3 -I tools/material_text_check/sheet.py <folder hasil> [skala]
import pathlib
import struct
import sys

from PIL import Image, ImageDraw

folder = pathlib.Path(sys.argv[1])
scale = int(sys.argv[2]) if len(sys.argv) > 2 else 1
tiles = []
for path in sorted(folder.glob("*.rgba")):
    data = path.read_bytes()
    w, h = struct.unpack("<II", data[:8])
    img = Image.frombytes("RGBA", (w, h), data[8:8 + w * h * 4])
    board = Image.new("RGBA", (w, h), (90, 90, 90, 255))
    draw = ImageDraw.Draw(board)
    for y in range(0, h, 8):
        for x in range(0, w, 8):
            if (x // 8 + y // 8) % 2:
                draw.rectangle([x, y, x + 7, y + 7], fill=(140, 140, 140, 255))
    out = Image.alpha_composite(board, img).convert("RGB")
    if scale > 1:
        out = out.resize((w * scale, h * scale), Image.NEAREST)
    out.save(folder / (path.stem + ".png"))
    tiles.append((path.stem, out))
if tiles:
    width = max(t.width for _, t in tiles) + 20
    height = sum(t.height + 30 for _, t in tiles) + 10
    sheet = Image.new("RGB", (width, height), (30, 30, 30))
    draw = ImageDraw.Draw(sheet)
    y = 10
    for name, t in tiles:
        draw.text((10, y), name, fill=(255, 255, 255))
        sheet.paste(t, (10, y + 16))
        y += t.height + 30
    sheet.save(folder / "sheet.png")
    print("sheet", folder / "sheet.png", sheet.size)
