#!/usr/bin/env python3
"""Tulis senarai unit GTA untuk CMake (iOS, Android armeabi-v7a + arm64-v8a, PC), dari config/units-arm64.csv + config/thirdparty.csv upstream.

    python3 units.py <akar game> <folder src> <folder build> <folder pintu> > units.cmake

Folder src = <akar game>/src. Windows 64-bit: salinannya dalam folder build (dibuat di sini), sebab source asal memilih susun atur 64-bit dengan
__aarch64__ sahaja; dalam salinan, _WIN64 memilih yang sama.

Asal: game/gtasa-android-matching/port/linux/units.py (Almamu, GPL-3), diubah:
- guna units-arm64.csv untuk semua platform, 32-bit pun (set source sama dengan units.csv; susunan pemula statik jadi sama di mana-mana)
- dua senarai: GAME_SOURCES (game + RenderWare, dapat -ffinite-math-only macam cc.sh asal) dan
  THIRDPARTY_SOURCES (zlib, libjpeg, libpng, mpg123, dengan flag per-pustaka dari thirdparty.csv)
- patch dari source/doors/<source>.patch ditampal ke SALINAN dalam folder build. game/ tak disentuh.
  Patch yang gagal tampal hentikan configure (tak senyap). Salinan bertampal dapat -include source/doors/mc_doors.h
  (fungsi yang pintu panggil), jadi setiap pintu kekal satu baris tanpa #include. source/doors juga masuk -iquote
  untuk pintu data (satu baris #include, contoh mc_model_limits.h dalam ModelInfo.cpp).
"""
import csv
import os
import shutil
import subprocess
import sys

root, src, build, doors = (os.path.abspath(p) for p in sys.argv[1:5])
doors_h = os.path.join(doors, "mc_doors.h").replace("\\", "/")
WINDOWS_64BIT = src != os.path.join(root, "src")
# diganti lapisan SDL kita: platform/shared/oswrapper, dan platform/shared/openal (OpenAL Soft 1.15.1 game + backend SDL)
SKIP = {"Code/Android/OSWrapperInt.cpp", "Code/Android/OpenALSoftInt.c"}


def windows_text(path, data):
    if path.lower().endswith((".c", ".cpp", ".h", ".hpp", ".inl")):
        data = data.replace(b"defined(__aarch64__)", b"(defined(__aarch64__) || defined(_WIN64))")
    return data


def windows_64bit():
    """Salin src; fail yang tak berubah dibiarkan, supaya ninja tak membina semula semuanya."""
    original, wanted = os.path.join(root, "src"), set()
    for folder, _, names in os.walk(original):
        for name in names:
            path = os.path.join(folder, name)
            wanted.add(os.path.relpath(path, original))
            copy = os.path.join(src, os.path.relpath(path, original))
            with open(path, "rb") as f:
                data = windows_text(name, f.read())
            if os.path.exists(copy):
                with open(copy, "rb") as f:
                    if f.read() == data:
                        continue
            os.makedirs(os.path.dirname(copy), exist_ok=True)
            with open(copy, "wb") as f:
                f.write(data)
    for folder, _, names in os.walk(src):
        for name in names:
            if os.path.relpath(os.path.join(folder, name), src) not in wanted:
                os.remove(os.path.join(folder, name))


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
    direct = os.path.join(src, source)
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
    patch = os.path.join(doors, source + ".patch")
    if not os.path.exists(patch):
        return path, None
    copy = os.path.join(build, "patched", source)
    os.makedirs(os.path.dirname(copy), exist_ok=True)
    original = os.path.join(root, "src", source)
    shutil.copyfile(original if os.path.exists(original) else path, copy)
    if subprocess.run(["patch", "-s", "-p1", copy, patch]).returncode:
        sys.exit(f"units.py: {patch} failed to apply")
    if WINDOWS_64BIT:
        with open(copy, "rb+") as f:
            data = windows_text(source, f.read())
            f.seek(0)
            f.write(data)
    return copy, os.path.dirname(path)


def q(path):
    return '"' + path.replace("\\", "/") + '"'


if WINDOWS_64BIT:
    windows_64bit()
with open(os.path.join(root, "config/thirdparty.csv")) as f:
    thirdparty = list(csv.DictReader(f))
with open(os.path.join(root, "config/units-arm64.csv")) as f:
    units = [row for row in csv.DictReader(f) if row["source"] and row["source"] not in SKIP]

game, libs, cxx, props = [], [], [], []
for unit in units:
    path, row = locate(unit["source"], thirdparty)
    if path is None:
        if int(unit["text_bytes"] or 0):
            sys.exit(f"units.py: no source for {unit['source']}")
        continue
    path, folder = apply_patch(unit["source"], path)
    if folder:
        # folder asal dulu (include GTA sama), kemudian source/doors (pintu data, contoh mc_model_limits.h)
        opts = f"-iquote {q(folder)} -iquote {q(doors)}"
        if os.path.exists(doors_h):
            # sifat SOURCE tak faham "SHELL:" (run CI 48241091404): dua item biasa
            opts += f" -include {q(doors_h)}"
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

print("# Generated by platform/shared/cmake/units.py, do not edit.")
print("set(GAME_SOURCES")
print("".join(f"  {q(p)}\n" for p in game) + ")")
print("set(THIRDPARTY_SOURCES")
print("".join(f"  {q(p)}\n" for p in libs) + ")")
if cxx:
    print("set_source_files_properties(")
    print("".join(f"  {q(p)}\n" for p in cxx) + "  PROPERTIES LANGUAGE CXX)")
print("\n".join(props))
print(f'message(STATUS "Unit GTA: {len(game)} game/RenderWare + {len(libs)} thirdparty = {len(game) + len(libs)}")')
