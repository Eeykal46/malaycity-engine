#!/usr/bin/env python3
"""Tulis senarai unit GTA untuk CMake (iOS arm64), dari config/units-arm64.csv + config/thirdparty.csv upstream.

    python3 units.py <akar game> <folder build> <folder pintu> > units.cmake

Asal: game/gtasa-android-matching/port/linux/units.py (Almamu, GPL-3), diubah:
- guna units-arm64.csv (sasaran arm64; set source sama dengan units.csv)
- dua senarai: GAME_SOURCES (game + RenderWare, dapat -ffinite-math-only macam cc.sh asal) dan
  THIRDPARTY_SOURCES (zlib, libjpeg, libpng, mpg123, dengan flag per-pustaka dari thirdparty.csv)
- patch dari mc/pintu/<source>.patch ditampal ke SALINAN dalam folder build. game/ tak disentuh.
  Patch yang gagal tampal hentikan configure (tak senyap). Salinan bertampal dapat -include mc/pintu/mc_pintu.h
  (fungsi yang pintu panggil), jadi setiap pintu kekal satu baris tanpa #include. mc/pintu juga masuk -iquote
  untuk pintu data (satu baris #include, contoh mc_had_model.h dalam ModelInfo.cpp).
"""
import csv
import os
import shutil
import subprocess
import sys

root, build, pintu = (os.path.abspath(p) for p in sys.argv[1:4])
pintu_h = os.path.join(pintu, "mc_pintu.h").replace("\\", "/")
# diganti lapisan iOS: platform/OSWrapperIOS.cpp, dan OpenAL lain (bukan OpenAL Soft 1.15.1 versi Android)
SKIP = {"Code/Android/OSWrapperInt.cpp", "Code/Android/OpenALSoftInt.c"}


def resolve(path):
    """units.csv guna ejaan Windows asal: cari ikut huruf besar/kecil."""
    if os.path.exists(path):
        return path
    folder, name = os.path.split(path)
    if os.path.isdir(folder):
        for entry in os.listdir(folder):
            if entry.lower() == name.lower():
                return os.path.join(folder, entry)
    return None


def locate(source, thirdparty):
    """(path, baris thirdparty.csv atau None)"""
    direct = os.path.join(root, "src", source)
    if os.path.exists(direct):
        return direct, None
    for row in thirdparty:
        mapped = row["source"]
        if source == mapped:
            return resolve(os.path.join(root, "thirdparty", row["path"])), row
        if mapped.endswith("/") and source.startswith(mapped):
            return resolve(os.path.join(root, "thirdparty", row["path"], source[len(mapped):])), row
    return None, None


def lib_flags(row):
    """flag thirdparty.csv, -I relatif kepada akar upstream dijadikan mutlak"""
    out = []
    for flag in (row["flags"] if row else "").split():
        if flag.startswith("-I") and not os.path.isabs(flag[2:]):
            flag = "-I" + os.path.join(root, flag[2:])
        out.append(flag)
    return out


def apply_patch(source, path):
    """Laluan salinan bertampal; include salinan masih cari dari folder asal (-iquote)."""
    patch = os.path.join(pintu, source + ".patch")
    if not os.path.exists(patch):
        return path, None
    copy = os.path.join(build, "patched", source)
    os.makedirs(os.path.dirname(copy), exist_ok=True)
    shutil.copyfile(path, copy)
    if subprocess.run(["patch", "-s", "-p1", copy, patch]).returncode:
        sys.exit(f"units.py: {patch} gagal ditampal")
    return copy, os.path.dirname(path)


def q(path):
    return '"' + path.replace("\\", "/") + '"'


with open(os.path.join(root, "config/thirdparty.csv")) as f:
    thirdparty = list(csv.DictReader(f))
with open(os.path.join(root, "config/units-arm64.csv")) as f:
    units = [row for row in csv.DictReader(f) if row["source"] and row["source"] not in SKIP]

game, libs, cxx, props = [], [], [], []
for unit in units:
    path, row = locate(unit["source"], thirdparty)
    if path is None:
        if int(unit["text_bytes"] or 0):
            sys.exit(f"units.py: tiada source untuk {unit['source']}")
        continue
    path, folder = apply_patch(unit["source"], path)
    if folder:
        # folder asal dulu (include GTA sama), kemudian mc/pintu (pintu data, contoh mc_had_model.h)
        opts = f"-iquote {q(folder)} -iquote {q(pintu)}"
        if os.path.exists(pintu_h):
            # sifat SOURCE tak faham "SHELL:" (run CI 48241091404): dua item biasa, macam -include rtpng_compat.h
            opts += f" -include {q(pintu_h)}"
        props.append(f"set_property(SOURCE {q(path)} APPEND PROPERTY COMPILE_OPTIONS {opts})")
    if unit["area"] == "thirdparty":
        libs.append(path)
        flags = lib_flags(row)
        if flags:
            props.append(f"set_property(SOURCE {q(path)} APPEND PROPERTY COMPILE_OPTIONS {' '.join(flags)})")
    else:
        game.append(path)
    if unit["language"] == "c++" and path.endswith((".c", ".C")):
        cxx.append(path)

print("# Dijana oleh platform/ios/units.py, jangan edit.")
print("set(GAME_SOURCES")
print("".join(f"  {q(p)}\n" for p in game) + ")")
print("set(THIRDPARTY_SOURCES")
print("".join(f"  {q(p)}\n" for p in libs) + ")")
if cxx:
    print("set_source_files_properties(")
    print("".join(f"  {q(p)}\n" for p in cxx) + "  PROPERTIES LANGUAGE CXX)")
print("\n".join(props))
print(f'message(STATUS "Unit GTA: {len(game)} game/RenderWare + {len(libs)} thirdparty = {len(game) + len(libs)}")')
