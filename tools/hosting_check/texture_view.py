#!/usr/bin/env python3
# Python 3, tools/hosting_check/texture_view.py (pustaka standard sahaja). Workflow "Hosting check" dengan input "textures".
# Tunjuk rupa beberapa tekstur kecil dalam texdb di hosting tanpa memuat turun fail besar: cari nama dalam <db>.txt, baca tekstur tu
# sahaja (Range), buka pemampatan (RLE texdb, DXT1/3/5, RGBA8888/4444/5551/565, L8, LA88) dan cetak PNG sebagai base64 dalam log.
#   python3 -I tools/hosting_check/texture_view.py samp 'voice|mic'        senarai semua nama yang padan, gambar untuk 12 yang pertama
#   python3 -I tools/hosting_check/texture_view.py --save <folder> < log   (di mesin sendiri) gambar dalam log CI -> fail .png
import base64
import pathlib
import re
import struct
import sys
import urllib.request
import zlib

ROOT = "https://malaycity.com/mobile/files/texdb/"
MOST, LARGEST = 12, 512
SEGMENT = {0x83F0: 8, 0x83F1: 8, 0x83F2: 16, 0x83F3: 16}


def get(path, start=None, length=None):
    request = urllib.request.Request(ROOT + path, headers={"User-Agent": "MALAYCITY hosting check"})
    if start is not None:
        request.add_header("Range", f"bytes={start}-{start + length - 1}")
    with urllib.request.urlopen(request, timeout=60) as answer:
        return answer.read()


def unpack(data, size, segment, token):
    """batexdb.cpp RLEDecompress"""
    out, at = bytearray(), 0
    while len(out) < size and at < len(data):
        if data[at] == token:
            out += data[at + 2:at + 2 + segment] * data[at + 1]
            at += segment + 2
        else:
            out += data[at:at + segment]
            at += segment
    return bytes(out[:size])


def rgb565(v):
    r, g, b = v >> 11, v >> 5 & 63, v & 31
    return r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2


def dxt(data, width, height, fmt):
    out = bytearray(width * height * 4)
    step = SEGMENT[fmt]
    for n in range((max(width, 4) // 4) * (max(height, 4) // 4)):
        block = data[n * step:n * step + step]
        alpha = None
        if fmt == 0x83F3:
            a0, a1 = block[0], block[1]
            table = [a0, a1] + ([((7 - i) * a0 + i * a1) // 7 for i in range(1, 7)] if a0 > a1 else [((5 - i) * a0 + i * a1) // 5 for i in range(1, 5)] + [0, 255])
            bits = int.from_bytes(block[2:8], "little")
            alpha = [table[bits >> 3 * i & 7] for i in range(16)]
        elif fmt == 0x83F2:
            bits = int.from_bytes(block[:8], "little")
            alpha = [(bits >> 4 * i & 15) * 17 for i in range(16)]
        c0, c1, index = struct.unpack("<HHI", block[-8:])
        a, b = rgb565(c0), rgb565(c1)
        four = c0 > c1 or alpha is not None
        colours = [a + (255,), b + (255,)] + ([tuple((2 * p + q) // 3 for p, q in zip(a, b)) + (255,), tuple((p + 2 * q) // 3 for p, q in zip(a, b)) + (255,)]
                                               if four else [tuple((p + q) // 2 for p, q in zip(a, b)) + (255,), (0, 0, 0, 0 if fmt == 0x83F1 else 255)])
        left, top = n % (max(width, 4) // 4) * 4, n // (max(width, 4) // 4) * 4
        for i in range(16):
            x, y = left + i % 4, top + i // 4
            if x < width and y < height:
                r, g, bl, al = colours[index >> 2 * i & 3]
                out[(y * width + x) * 4:(y * width + x) * 4 + 4] = bytes((r, g, bl, alpha[i] if alpha else al))
    return bytes(out)


def rgba(data, width, height, fmt):
    count = width * height
    if fmt in SEGMENT:
        return dxt(data, width, height, fmt)
    if fmt == 0x1401:
        return data[:count * 4]
    if fmt == 0x1909:
        return b"".join(bytes((v, v, v, 255)) for v in data[:count])
    if fmt == 0x190A:
        return b"".join(bytes((data[i * 2],) * 3 + (data[i * 2 + 1],)) for i in range(count))
    words = struct.unpack(f"<{count}H", data[:count * 2])
    if fmt == 0x8033:
        return b"".join(bytes((v >> 12) * 17 if k == 0 else (v >> 12 - 4 * k & 15) * 17 for k in range(4)) for v in words)
    if fmt == 0x8034:
        return b"".join(bytes(((v >> 11) * 255 // 31, (v >> 6 & 31) * 255 // 31, (v >> 1 & 31) * 255 // 31, (v & 1) * 255)) for v in words)
    if fmt == 0x8363:
        return b"".join(bytes(rgb565(v) + (255,)) for v in words)
    return None


def png(pixels, width, height):
    def part(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))
    rows = b"".join(b"\0" + pixels[y * width * 4:(y + 1) * width * 4] for y in range(height))
    return b"\x89PNG\r\n\x1a\n" + part(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) + part(b"IDAT", zlib.compress(rows, 9)) + part(b"IEND", b"")


def bytes_of(fmt, width, height):
    if fmt in SEGMENT:
        return max(width, 4) * max(height, 4) * SEGMENT[fmt] // 16
    return width * height * {0x1401: 4, 0x1909: 1}.get(fmt, 2)


def show(db, pattern):
    if not re.fullmatch(r"[A-Za-z0-9_]+", db):
        sys.exit("a texture database name has letters, digits and _ only")
    lines = [l for l in get(f"{db}/{db}.txt").decode("latin-1").splitlines() if len(l) >= 2 and not l.lstrip().startswith("cat=")]
    wanted = [(i, l) for i, l in enumerate(lines) if '"' in l and re.search(pattern, l.split('"')[1], re.I)]
    print(f"{db}: {len(lines)} names, {len(wanted)} match")
    for i, l in wanted:
        print(f"  {i} {l.strip()}")
    sets = []
    for kind in ("unc", "dxt", "etc"):  # set yang tak lengkap (nama baru di hujung senarai) diganti set seterusnya
        try:
            toc = get(f"{db}/{db}.{kind}.toc")
            sets.append((kind, struct.unpack_from(f"<{len(toc) // 4 - 1}I", toc, 4)))
        except OSError:
            continue
    if not sets:
        sys.exit("no index file that can be read")
    drawn = 0
    for i, l in wanted:
        name = l.split('"')[1]
        kind, offsets = next(((k, o) for k, o in sets if i < len(o) and o[i] != 0xFFFFFFFF), (None, None))
        if drawn >= MOST or not kind:
            continue
        _, fmt, width, height, size, token = struct.unpack("<4HII", get(f"{db}/{db}.{kind}.dat", offsets[i], 16))
        height &= 0x7FFF
        if not 0 < width <= LARGEST or not 0 < height <= LARGEST or not 4 <= size <= LARGEST * LARGEST * 8:
            print(f"{name}: {width}x{height}, too large to print")
            continue
        data = get(f"{db}/{db}.{kind}.dat", offsets[i] + 16, size - 4)
        need = bytes_of(fmt, width, height)
        if token:
            data = unpack(data, need, SEGMENT.get(fmt, 4), token & 255)
        pixels = rgba(data, width, height, fmt) if len(data) >= need else None
        if pixels is None:
            print(f"{name}: {width}x{height}, format {fmt:#x} cannot be shown")
            continue
        drawn += 1
        text = base64.b64encode(png(pixels, width, height)).decode()
        print(f"{name}: {width}x{height}, format {fmt:#x}")
        for at in range(0, len(text), 4000):
            print(f"PICTURE {name} {text[at:at + 4000]}")
        print(f"PICTURE {name} END", flush=True)


def save(folder):
    folder = pathlib.Path(folder)
    folder.mkdir(parents=True, exist_ok=True)
    parts = {}
    for line in sys.stdin:
        m = re.search(r"PICTURE ([\w.-]+) (\S+)\s*$", line)
        if not m:
            continue
        name, text = m.groups()
        if text != "END":
            parts.setdefault(name, []).append(text)
        elif name in parts:
            (folder / f"{name}.png").write_bytes(base64.b64decode("".join(parts.pop(name))))
            print(folder / f"{name}.png")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--save":
        save(sys.argv[2])
    elif len(sys.argv) == 3:
        show(sys.argv[1], sys.argv[2])
    else:
        sys.exit(__doc__ or "usage: texture_view.py <texture database> <name pattern>")
