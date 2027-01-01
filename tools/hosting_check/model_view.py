#!/usr/bin/env python3
"""Python 3 (pustaka standard), tools/hosting_check/model_view.py: isi model DFF di hosting, tanpa memuat turun arkib penuh (permintaan Range).

Apa yang menentukan cara GTA melukis satu objek: bendera geometri (warna siap dalam verteks, cahaya, normal), paip bangunan, warna malam, bahan.
    python3 -I tools/hosting_check/model_view.py 19353 18762 1337 ...      nombor model (samp/SAMP.ide dan data/maps/*.ide dalam hosting)
Workflow "Hosting check", input "models". Alamat server dan kata laluan tak pernah dibaca.
"""
import collections
import pathlib
import re
import struct
import sys
import urllib.parse
import urllib.request

ROOT = "https://malaycity.com/mobile/files/"
ARCHIVES = ("texdb/samp.img", "texdb/gta3.img", "texdb/gta_int.img")
FLAGS = {1: "strip", 2: "positions", 4: "textured", 8: "prelit", 16: "normals", 32: "light", 64: "modulate", 128: "textured2", 0x1000000: "native"}
PLUGINS = {0x253F2F3: "pipeline", 0x253F2F9: "night colours", 0x50E: "bin mesh", 0x120: "MatFX", 0x253F2FC: "reflection", 0x253F2F6: "specular", 0x253F2F8: "2dfx",
           0x253F2FD: "breakable", 0x1F: "right to render", 0x116: "skin", 0x135: "UV animation", 0x510: "native data"}


def get(path, start=None, length=None):
    request = urllib.request.Request(ROOT + "/".join(map(urllib.parse.quote, path.split("/"))), headers={"User-Agent": "MALAYCITY hosting check"})
    if start is not None:
        request.add_header("Range", f"bytes={start}-{start + length - 1}")
    with urllib.request.urlopen(request, timeout=60) as answer:
        return answer.read()


def chunks(data, at, end):
    while at + 12 <= end:
        kind, size, _ = struct.unpack_from("<III", data, at)
        yield kind, at + 12, at + 12 + size
        at += 12 + size


def child(data, at, end, kind):
    return next(((a, b) for k, a, b in chunks(data, at, end) if k == kind), (0, 0))


def text(data, at, end):
    return data[at:end].split(b"\0")[0].decode("latin-1")


def geometry(data, at, end):
    a, _ = child(data, at, end, 1)
    flags, triangles, vertices, _ = struct.unpack_from("<IIII", data, a)
    names = [n for bit, n in FLAGS.items() if flags & bit]
    colours = collections.Counter()
    if flags & 8 and not flags & 0x1000000:
        for i in range(vertices):
            colours[data[a + 16 + i * 4:a + 20 + i * 4]] += 1
    out = [f"geometry flags 0x{flags:X} ({', '.join(names)}), {vertices} vertices, {triangles} triangles" +
           (f", vertex colours {', '.join('%d %d %d %d x%d' % (*c, n) for c, n in colours.most_common(3))}" if colours else "")]
    a, b = child(data, at, end, 8)
    for kind, c, d in chunks(data, a, b):
        if kind != 7:
            continue
        s, _ = child(data, c, d, 1)
        _, r, g, bl, al, _, textured, ambient, specular, diffuse = struct.unpack_from("<I4BIIfff", data, s)
        t = child(data, c, d, 6)
        name = text(data, *child(data, *t, 2)) if t[1] else "no texture"
        extra = [PLUGINS.get(k, hex(k)) for k, _, _ in chunks(data, *child(data, c, d, 3))]
        out.append(f"   material {len(out) - 1}: {name}, colour {r} {g} {bl} {al}, ambient {ambient:.2f} diffuse {diffuse:.2f} {' '.join(extra)}")
    extra = [PLUGINS.get(k, hex(k)) + (f" {struct.unpack_from('<I', data, x)[0]}" if k == 0x253F2F9 and y - x >= 4 else "") for k, x, y in chunks(data, *child(data, at, end, 3))]
    return out + ["   extensions: " + ", ".join(extra)]


def model(data):
    out, a, b = [], *child(data, 0, len(data), 0x10)
    for kind, c, d in chunks(data, a, b):
        if kind == 0x1A:
            for k, x, y in chunks(data, c, d):
                if k == 0xF:
                    out += geometry(data, x, y)
        elif kind == 0x14:
            found = [(PLUGINS.get(k, hex(k)), data[x:min(y, x + 4)][::-1].hex()) for k, x, y in chunks(data, *child(data, c, d, 3))]
            out.append("atomic: " + (", ".join(f"{n} {v}" for n, v in found) or "no extension"))
    return out


def main():
    wanted, names = [int(n) for n in re.findall(r"\d+", " ".join(sys.argv[1:]))], {}
    lists = [l for l in (pathlib.Path(__file__).resolve().parent / "needed.txt").read_text(encoding="utf-8").splitlines() if l.lower().endswith(".ide")]
    lists.sort(key=lambda l: not l.lower().startswith("samp/samp"))  # model SA-MP dulu
    for path in lists:
        try:
            content = get(path).decode("latin-1")
        except OSError as e:
            print(f"{path}: {e}")
            continue
        for line in content.splitlines():
            part = [p.strip() for p in line.split(",")]
            if len(part) >= 4 and part[0].isdigit() and int(part[0]) in wanted:
                names[int(part[0])] = (part[1], part[2], part[-1])
        if all(n in names for n in wanted):
            break
    places = {}
    for archive in ARCHIVES:
        try:
            head = get(archive, 0, 8)
        except OSError as e:
            print(f"{archive}: {e}")
            continue
        if head[:4] != b"VER2":
            print(f"{archive}: not VER2")
            continue
        count = struct.unpack_from("<I", head, 4)[0]
        table = get(archive, 8, count * 32)
        for i in range(count):
            offset, size, _ = struct.unpack_from("<IHH", table, i * 32)
            places.setdefault(text(table, i * 32 + 8, i * 32 + 32).lower(), (archive, offset * 2048, size * 2048))
    for n in wanted:
        name, txd, flags = names.get(n, ("", "", ""))
        where = places.get(name.lower() + ".dff")
        print(f"== {n} {name} (txd {txd}, flags {flags}): {where[0] if where else 'model not found'}")
        if where:
            print("\n".join("   " + line for line in model(get(*where))), flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
