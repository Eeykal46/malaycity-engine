#!/usr/bin/env python3
"""Semak nilai token dalam shim GLES2/EGL iOS sama dengan header Khronos asal.

    python3 tools/ci/check_gl_tokens.py <platform/ios/include> <akar Android NDK>

Shim (GLES2/gl2ext.h, EGL/egl.h) takrif token yang Apple tiada. Setiap #define bernilai integer dan setiap typedef
PFN* dalam shim mesti wujud dengan nilai sama dalam header Khronos (salinan dalam Android NDK runner GitHub).
Keluar 1 kalau ada beza atau token tiada. Kalau NDK tiada, beri amaran dan keluar 0: nilai kekal "belum disemak".
"""
import glob
import os
import re
import sys

SHIMS = ["GLES2/gl2ext.h", "EGL/egl.h"]
DEFINE = re.compile(r"^\s*#\s*define\s+([A-Za-z_][A-Za-z0-9_]*)\s+\(?\s*(0[xX][0-9A-Fa-f]+|\d+)[uUlL]*\s*\)?\s*(?://.*|/\*.*)?$")
TYPEDEF = re.compile(r"typedef[^;]*\b(PFN[A-Z0-9_]+PROC)\b[^;]*;")


def defines(path):
    out = {}
    with open(path, errors="replace") as f:
        for line in f:
            m = DEFINE.match(line)
            if m:
                out[m.group(1)] = int(m.group(2), 0)
    return out


def typedefs(path):
    with open(path, errors="replace") as f:
        text = f.read()
    return {m.group(1): re.sub(r"\s+", "", m.group(0)) for m in TYPEDEF.finditer(text)}


def main():
    include, ndk = sys.argv[1], (sys.argv[2] if len(sys.argv) > 2 else "")
    roots = sorted(glob.glob(os.path.join(ndk, "toolchains/llvm/prebuilt/*/sysroot/usr/include"))) if ndk else []
    roots = [r for r in roots if os.path.exists(os.path.join(r, "GLES2/gl2ext.h"))]
    if not roots:
        print(f"::warning::Khronos headers missing (NDK '{ndk}'): GLES2/EGL shim tokens NOT CHECKED")
        return 0
    khr_def, khr_td = {}, {}
    for sub in ("GLES2", "EGL", "KHR"):
        for h in glob.glob(os.path.join(roots[0], sub, "*.h")):
            khr_def.update(defines(h))
            khr_td.update(typedefs(h))
    print(f"Khronos reference: {roots[0]}")

    bad = checked = 0
    for shim in SHIMS:
        path = os.path.join(include, shim)
        for name, value in defines(path).items():
            checked += 1
            if name not in khr_def:
                print(f"::error file={path}::{name} missing from the Khronos headers")
                bad += 1
            elif khr_def[name] != value:
                print(f"::error file={path}::{name} = {value:#x}, Khronos = {khr_def[name]:#x}")
                bad += 1
        for name, text in typedefs(path).items():
            checked += 1
            if khr_td.get(name) != text:
                print(f"::error file={path}::typedef {name} differs from Khronos ({khr_td.get(name)})")
                bad += 1
    print(f"Tokens checked: {checked}, different/missing: {bad}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
