#!/usr/bin/env python3
"""Python 3, tools/ci/pc_symbolize.py: crash.txt / log.txt PC -> nama fungsi C++ yang boleh dibaca + fail dan nombor baris.

    python3 tools/ci/pc_symbolize.py <crash.txt> [<malaycity.exe penuh> <llvm-symbolizer>]

crash.txt dah ada nama fungsi (C++ bercampur); tanpa exe penuh skrip ni cuma kemaskan nama tu (c++filt). Dengan artifact MALAYCITY-pc-symbols
run yang sama (nombor build dalam baris "*** CRASH") setiap alamat dapat fail:baris juga. Padanan android_symbolize.py.
"""
import pathlib
import re
import struct
import subprocess
import sys

FRAME = re.compile(r"^(#\d+) malaycity\.exe \+ (0x[0-9a-f]+)(?:  (\S+)(?: \+ (\d+))?)?")


def image_base(exe):
    with open(exe, "rb") as f:
        head = f.read(4096)
    pe = struct.unpack_from("<I", head, 60)[0]
    return struct.unpack_from("<I", head, pe + 24 + 28)[0]


def main():
    text = pathlib.Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace").splitlines()
    exe, tool = (sys.argv[2], sys.argv[3]) if len(sys.argv) > 3 else (None, None)
    base = image_base(exe) if exe else 0
    for line in text:
        frame = FRAME.match(line)
        if not frame:
            print(line)
            continue
        number, address, name, _ = frame.groups()
        if name:
            name = subprocess.run(["c++filt", name], capture_output=True, text=True).stdout.strip() or name
        where = ""
        if exe:
            at = base + int(address, 16) - (0 if number == "#00" else 1)  # alamat pulang: arahan sebelum tu yang memanggil
            out = subprocess.run([tool, f"--obj={exe}", hex(at)], capture_output=True, text=True).stdout
            where = " <- ".join(l.strip() for l in out.splitlines()[1::2] if l.strip())
        print(f"{number} {name or address}  {where}".rstrip())
    return 0


if __name__ == "__main__":
    sys.exit(main())
