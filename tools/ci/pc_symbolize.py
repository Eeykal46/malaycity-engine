#!/usr/bin/env python3
"""Python 3, tools/ci/pc_symbolize.py: crash.txt / log.txt PC -> nama fungsi C++ yang boleh dibaca + fail dan nombor baris.

    python3 tools/ci/pc_symbolize.py <crash.txt atau log.txt> [<malaycity.exe penuh> <llvm-symbolizer>] [--frames]

Laporan dah ada nama fungsi (C++ bercampur); tanpa exe penuh skrip ni cuma kemaskan nama tu (c++filt). Dengan artifact
MALAYCITY-pc-<x64|x86>-symbols (laporan menyebut "64-bit app" atau "32-bit app") run yang sama (nombor build dalam baris "*** CRASH") setiap alamat dapat fail:baris juga. Faham laporan crash, game beku (*** FROZEN) dan
baris lain dalam log. --frames = cetak baris yang ada alamat sahaja, dengan tajuk laporannya. Padanan android_symbolize.py.
"""
import pathlib
import re
import struct
import subprocess
import sys

FRAME = re.compile(r"^(.*?)(#\d+) malaycity\.exe \+ (0x[0-9a-f]+)(?:  (\S+)(?: \+ (\d+))?)?")
TITLE = re.compile(r"\*\*\*|thread .*:$|, at:$|, from:$")


def image_base(exe):
    with open(exe, "rb") as f:
        head = f.read(4096)
    header = struct.unpack_from("<I", head, 60)[0] + 24
    if struct.unpack_from("<H", head, header)[0] == 0x20B:  # 64-bit
        return struct.unpack_from("<Q", head, header + 24)[0]
    return struct.unpack_from("<I", head, header + 28)[0]


def places(exe, tool, frames):
    """(nombor, ofset) -> "fungsi  fail:baris <- fungsi  fail:baris" (fungsi inline dulu), satu panggilan llvm-symbolizer untuk semua."""
    base = image_base(exe)
    asked = sorted(set(frames))
    # alamat pulang: arahan sebelum tu yang memanggil
    text = "".join(f"{hex(base + int(at, 16) - (0 if number == '#00' else 1))}\n" for number, at in asked)
    out = subprocess.run([tool, f"--obj={exe}", "--demangle"], input=text, capture_output=True, text=True, check=True).stdout
    found = {}
    for one, block in zip(asked, out.replace("\r", "").strip().split("\n\n")):
        lines = block.splitlines()
        found[one] = " <- ".join(f"{f}  {re.sub(r'^.*/(?=(Code|RWMBR|source|platform|thirdparty|OSWrapper)/)', '', w.replace(chr(92), '/'))}"
                                 for f, w in zip(lines[::2], lines[1::2]))
    return found


def main():
    args = [a for a in sys.argv[1:] if a != "--frames"]
    text = pathlib.Path(args[0]).read_text(encoding="utf-8", errors="replace").splitlines()
    found = [FRAME.match(line) for line in text]
    where = places(args[1], args[2], [(m.group(2), m.group(3)) for m in found if m]) if len(args) > 2 and any(found) else {}
    for line, frame in zip(text, found):
        if not frame:
            if "--frames" not in sys.argv or TITLE.search(line):
                print(line)
            continue
        before, number, address, name, _ = frame.groups()
        known = where.get((number, address))
        if not known and name:
            known = subprocess.run(["c++filt", name], capture_output=True, text=True).stdout.strip() or name
        print(f"{before}{number} {known or address}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
