#!/usr/bin/env python3
"""Python 3, tools/ci/android_symbolize.py: crash.txt / log.txt Android -> nama fungsi C++ yang boleh dibaca + fail dan nombor baris.

    python3 tools/ci/android_symbolize.py <crash.txt> [<folder simbol> <llvm-symbolizer>]

crash.txt dah ada nama fungsi (C++ bercampur); tanpa folder simbol skrip ni cuma kemaskan nama tu (c++filt). Dengan artifact
MALAYCITY-android-symbols run yang sama (nombor build dalam baris "*** CRASH") setiap alamat dapat fail:baris juga.
"""
import pathlib
import re
import subprocess
import sys

FRAME = re.compile(r"^(#\d+) libmalaycity\.so \+ (0x[0-9a-f]+)(?:  (\S+)(?: \+ (\d+))?)?")


def main():
    text = pathlib.Path(sys.argv[1]).read_text(encoding="utf-8", errors="replace").splitlines()
    symbols, tool = (pathlib.Path(sys.argv[2]), sys.argv[3]) if len(sys.argv) > 3 else (None, None)
    abi = "arm64-v8a"
    for line in text:
        found = re.search(r"\b(arm64-v8a|armeabi-v7a|x86_64)\b", line)
        if found:
            abi = found.group(1)
        frame = FRAME.match(line)
        if not frame:
            print(line)
            continue
        number, address, name, _ = frame.groups()
        if name:
            name = subprocess.run(["c++filt", name], capture_output=True, text=True).stdout.strip() or name
        where = ""
        if symbols:
            at = int(address, 16) - (0 if number == "#00" else 1)  # alamat pulang: arahan sebelum tu yang memanggil
            out = subprocess.run([tool, f"--obj={symbols / abi / 'libmalaycity.so'}", hex(at)], capture_output=True, text=True).stdout
            where = " <- ".join(l.strip() for l in out.splitlines()[1::2] if l.strip())
        print(f"{number} {name or address}  {where}".rstrip())
    return 0


if __name__ == "__main__":
    sys.exit(main())
