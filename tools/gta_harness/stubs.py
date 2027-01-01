#!/usr/bin/env python3
"""tools/gta_harness/stubs.py: tulis dua fail pemasang (assembly) untuk run.sh.

    stubs.py <folder build> <skip.txt> <objek ...>

- skip.s: fungsi GTA dalam skip.txt, "return 0" (dipautkan dulu, jadi menang atas yang sebenar).
- missing.s: semua simbol yang tiada sesiapa beri (teras SA-MP, OpenGL, lapisan telefon, zlib / png / mp3): lemah, "return 0".
"""
import glob
import os
import subprocess
import sys

build, skip, objects = sys.argv[1], sys.argv[2], sys.argv[3:]
ZERO = ".text\nreturn_zero:\n xor %eax,%eax\n xorps %xmm0,%xmm0\n ret\n"
END = '.section .note.GNU-stack,"",@progbits\n'


def nm(*args):
    return subprocess.run(["nm", *args], capture_output=True, text=True).stdout.splitlines()


defined, wanted, functions = set(), set(), set()
for i in range(0, len(objects), 100):
    for line in nm("-g", *objects[i:i + 100]):
        part = line.split()
        if len(part) == 2 and part[0] == "U":
            wanted.add(part[1])
        elif len(part) == 3:
            defined.add(part[2])
            if part[1] in "TW":
                functions.add(part[2])

library = set()
linked = tuple(f"lib{l[2:]}.so" for l in os.environ.get("LIBS", "").split())  # -lGLESv2 -lEGL (draw_check)
for name in ("libc.so.6", "libm.so.6", "libstdc++.so.6", "libgcc_s.so.1") + linked:
    for path in glob.glob("/lib/x86_64-linux-gnu/" + name) or glob.glob("/usr/lib/x86_64-linux-gnu/" + name):
        library.update(line.split()[-1].split("@")[0] for line in nm("-D", "--defined-only", path))

names = sorted(functions)
readable = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True).stdout.splitlines()
with open(skip) as f:
    prefixes = tuple(line.strip() for line in f if line.strip() and not line.startswith("#"))
skipped = [n for n, r in zip(names, readable) if r.startswith(prefixes)]
for prefix in prefixes:
    if not any(r.startswith(prefix) for r in readable):
        sys.exit("skip.txt: no such function: " + prefix)
with open(build + "/skip.s", "w") as f:
    f.write(ZERO + "".join(f".globl {n}\n.set {n}, return_zero\n" for n in skipped) + END)

missing = sorted(n for n in wanted - defined - library if not n.startswith("__"))
with open(build + "/missing.s", "w") as f:
    f.write(ZERO + "".join(f".weak {n}\n.set {n}, return_zero\n" for n in missing) + END)
print(f"stubs: {len(skipped)} functions skipped, {len(missing)} missing symbols return 0")
