#!/usr/bin/env python3
"""Python 3, tools/ci/check_apk.py: semak APK Android siap sebelum diberi kepada pemain.

    python3 tools/ci/check_apk.py <MALAYCITY.apk> <folder build-tools SDK> [llvm-nm] [--no-gta]

Setiap ABI ada libmalaycity.so yang betul (JNI lengkap, nama fungsi untuk crash.txt, muka surat 16 KB), HTML + skrip launcher + UI
game ada, fail APK GTA lengkap ikut assetfile.txt tanpa folder yang tak dipakai (platform/shared/app_files_unused.txt), tandatangan sah, dan kebenaran telefon tak lebih dari yang patut.
"""
import pathlib
import re
import struct
import subprocess
import sys
import tempfile
import zipfile

ROOT = pathlib.Path(__file__).resolve().parents[2]
ABIS = {"arm64-v8a": 64, "armeabi-v7a": 32}
PERMISSIONS = {"android.permission.INTERNET", "android.permission.ACCESS_NETWORK_STATE", "android.permission.VIBRATE",
               "android.permission.RECORD_AUDIO",  # butang TALK voice chat
               "android.permission.MODIFY_AUDIO_SETTINGS"}  # mikrofon dalam halaman web server: WebView memintanya sekali
NEEDED = ["launcher/index.html", "launcher/media/logo.png", "mcui/index.html", "mcui/i/seat.png",
          "mcui/ca/cacert.pem", "mcui/f/LiberationSans-Bold.ttf", "shared/setting_rows.js", "shared/voice_settings.js", "shared/hide_settings.js",
          "shared/samp_settings.js"]
NEVER_THERE = {"Textures/fonts/JapaneseFont.png"}  # tersenarai, tapi memang tiada dalam APK GTA asal (iOS pun sama)
problems = []


def need(ok, text):
    if not ok:
        problems.append(text)


def page_alignment(data):
    """Jajaran terkecil segmen LOAD (ELF 32 atau 64 bit)."""
    wide = data[4] == 2
    offset, = struct.unpack_from("<Q" if wide else "<I", data, 32 if wide else 28)
    size, count = struct.unpack_from("<HH", data, 54 if wide else 42)
    out = []
    for i in range(count):
        at = offset + i * size
        if struct.unpack_from("<I", data, at)[0] == 1:
            out.append(struct.unpack_from("<Q" if wide else "<I", data, at + (48 if wide else 28))[0])
    return min(out)


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    apk, tools = args[0], pathlib.Path(args[1])
    nm = args[2] if len(args) > 2 else "nm"
    z = zipfile.ZipFile(apk)
    names = {i.filename: i for i in z.infolist()}
    need(z.testzip() is None, "the APK is damaged")

    java = (ROOT / "platform/android/app/src/main/java/com/eeykal46/malaycity/Engine.java").read_text(encoding="utf-8")
    natives = re.findall(r"static native \S+ (\w+)\(", java)
    libs = sorted(n for n in names if n.startswith("lib/"))
    need(libs == sorted(f"lib/{abi}/libmalaycity.so" for abi in ABIS), f"libraries: {libs}")
    for lib in libs:
        data = z.read(lib)
        abi = lib.split("/")[1]
        with tempfile.NamedTemporaryFile(suffix=".so") as f:
            f.write(data)
            f.flush()
            exported = {l.split()[-1] for l in subprocess.run([nm, "-D", "--defined-only", f.name], capture_output=True, text=True,
                                                              check=True).stdout.splitlines()}
            symbols = subprocess.run([nm, f.name], capture_output=True, text=True, check=True).stdout.splitlines()
        for n in natives:
            need(f"Java_com_eeykal46_malaycity_Engine_{n}" in exported, f"{abi}: Engine.{n} has no C++ function")
        need({"JNI_OnLoad", "SDL_main"} <= exported, f"{abi}: SDL entry points missing")
        extra = {e for e in exported if not e.startswith("Java_") and e not in ("JNI_OnLoad", "SDL_main")}
        need(not extra, f"{abi}: unexpected exports {sorted(extra)[:5]}")
        local = sum(1 for s in symbols if re.search(r" [tT] ", s))
        need(local > 10000, f"{abi}: only {local} function names left, crash.txt would have no names")
        align = page_alignment(data)
        need(ABIS[abi] == 32 or align >= 16384, f"{abi}: memory pages {align}, Android 15 phones need 16384")
        print(f"{abi}: {len(data) / 1048576:.1f} MB, {len(natives)} JNI functions, {local} function names, page alignment {align}")

    assets = {n[len("assets/"):]: i for n, i in names.items() if n.startswith("assets/")}
    for f in NEEDED:
        need(f in assets, f"assets/{f} missing")
    for folder in ("launcher", "mcui"):
        source = {str(p.relative_to(ROOT / "source/ui")) for p in (ROOT / "source/ui" / folder).rglob("*") if p.is_file()}
        lost = source - set(assets)
        need(not lost, f"files of source/ui/{folder} not in the APK: {sorted(lost)[:5]}")
    if "--no-gta" not in sys.argv:
        need("assetfile.txt" in assets, "GTA APK files missing (no assets/assetfile.txt)")
        listed = [l.strip() for l in z.read("assets/assetfile.txt").decode("latin-1").splitlines()] if "assetfile.txt" in assets else []
        listed = sorted({l for l in listed if l and not l.isdigit()})
        lost = [l for l in listed if l not in assets and l not in NEVER_THERE]
        need(len(listed) >= 25 and not lost, f"GTA APK files: {len(listed)} listed, missing {lost[:5]}")
        unused = [l.strip() for l in (ROOT / "platform/shared/app_files_unused.txt").read_text().splitlines() if l.strip() and not l.startswith("#")]
        kept = [n for n in [*assets, *listed] if n.startswith(tuple(unused))]
        need(not kept, f"files the game never opens are in the APK: {kept[:5]}")
        packed = [n for n in assets if n.lower().endswith((".img", ".scm")) and assets[n].compress_type != zipfile.ZIP_STORED]
        need(not packed, f"must not be compressed: {packed}")
        print(f"assets: {len(assets)} files, GTA APK files {sum(l in assets for l in listed)} of {len(listed)}")

    badging = subprocess.run([str(tools / "aapt2"), "dump", "badging", apk], capture_output=True, text=True, check=True).stdout
    first = badging.splitlines()[0]
    permissions = set(re.findall(r"uses-permission: name='([^']+)'", badging))
    need(permissions == PERMISSIONS, f"permissions: {sorted(permissions ^ PERMISSIONS)}")
    need("package: name='com.eeykal46.malaycity'" in first, first)
    need(re.search(r"(minSdkVersion|sdkVersion):'21'", badging), "minimum Android is not API 21")
    need("application-debuggable" not in badging, "the APK is debuggable")
    signed = subprocess.run([str(tools / "apksigner"), "verify", "--verbose", "--print-certs", apk], capture_output=True, text=True)
    need(signed.returncode == 0, "signature: " + signed.stderr[-300:])
    signer = re.search(r"certificate DN: (.*)", signed.stdout)
    print(re.sub(r" platformBuild.*", "", first), "| key:", signer.group(1) if signer else "?", f"| {pathlib.Path(apk).stat().st_size / 1048576:.1f} MB")

    for p in problems:
        print("::error::" + p)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
