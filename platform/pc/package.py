#!/usr/bin/env python3
"""Python 3, platform/pc/package.py (pustaka standard sahaja): susun folder MALAYCITY yang boleh terus dibuka di Windows.

    python3 platform/pc/package.py <folder build> <folder get_deps.py> <folder assets APK GTA, "" = tiada> <folder keluar>

32-bit atau 64-bit: ikut malaycity.exe dalam folder build.

    MALAYCITY/
      malaycity.exe, libEGL.dll, libGLESv2.dll (ANGLE), WebView2Loader.dll, lesen, KREDIT.md, download.bat
      assets/     launcher + mcui (source/ui), shared (platform/shared/launcher + page.js PC), cef (source/malaycity), fail APK GTA: susunan sama dengan APK Android dan iOS
      data/       dicipta masa pertama dibuka: data game, simpanan, log.txt, crash.txt

Fail APK GTA (hak cipta Rockstar) tak pernah masuk repo; yang disalin HANYA fail dalam assetfile.txt, tanpa folder yang game tak pernah
buka (platform/shared/app_files_unused.txt), sama dengan Android (build.gradle) dan iOS (CMakeLists.txt).
"""
import pathlib
import shutil
import struct
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
HERE = pathlib.Path(__file__).resolve().parent


def bits(exe):
    data = exe.read_bytes()[:4096]
    machine, = struct.unpack_from("<H", data, struct.unpack_from("<I", data, 60)[0] + 4)
    return {0x14C: "x86", 0x8664: "x64"}[machine]


def copy(source, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, target)


def tree(source, target, pattern="*"):
    count = 0
    for f in sorted(source.rglob(pattern)):
        if f.is_file():
            copy(f, target / f.relative_to(source))
            count += 1
    return count


def gta_files(assets, target):
    unused = [line.strip() for line in (REPO / "platform/shared/app_files_unused.txt").read_text(encoding="utf-8").splitlines()]
    unused = tuple(line for line in unused if line and not line.startswith("#"))
    listed = ["assetfile.txt"] + [line.strip() for line in (assets / "assetfile.txt").read_text(encoding="utf-8").splitlines()]
    present, missing, left_out = 0, [], 0
    for name in dict.fromkeys(listed):
        if not name or name.isdigit() or ".." in name:
            continue
        if name.startswith(unused):
            left_out += 1
            continue
        if not (assets / name).is_file():
            missing.append(name)
            continue
        copy(assets / name, target / name)
        present += 1
    print(f"GTA APK files: {present} copied, {left_out} never used and left out, {len(missing)} missing {missing}")


def main():
    build, deps, assets, out = (pathlib.Path(p) if p else None for p in sys.argv[1:5])
    kind = bits(build / "malaycity.exe")
    if out.exists() and any(p.name != "data" for p in out.iterdir()):
        for p in out.iterdir():  # susun semula, tapi jangan sentuh data game yang dah dimuat turun
            if p.name in ("data", "malaycity.ini"):
                continue
            shutil.rmtree(p) if p.is_dir() else p.unlink()
    copy(build / "malaycity.exe", out / "malaycity.exe")
    for name in ("libEGL.dll", "libGLESv2.dll", "ANGLE_LICENSE.txt"):
        copy(deps / "angle" / kind / name, out / name)
    copy(deps / "webview2" / kind / "WebView2Loader.dll", out / "WebView2Loader.dll")
    for name in ("KREDIT.md", "LICENSE"):
        copy(REPO / name, out / name)
    for name in ("download.bat", "WEBVIEW2_LICENSE.txt"):
        copy(HERE / "app" / name, out / name)
    count = tree(REPO / "source/ui/launcher", out / "assets/launcher") + tree(REPO / "source/ui/mcui", out / "assets/mcui")
    count += tree(REPO / "platform/shared/launcher", out / "assets/shared", "*.js") + tree(HERE / "launcher", out / "assets/shared", "*.js")
    count += tree(REPO / "source/malaycity/cef/page", out / "assets/cef")
    print(f"launcher + game UI: {count} files")
    if assets:
        gta_files(assets, out / "assets")
    total = sum(f.stat().st_size for f in out.rglob("*") if f.is_file() and "data" not in f.relative_to(out).parts[:1])
    print(f"{out}: {kind}, {total / 1048576:.1f} MB")


if __name__ == "__main__":
    main()
