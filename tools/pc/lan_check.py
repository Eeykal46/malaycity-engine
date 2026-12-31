#!/usr/bin/env python3
"""Python 3, tools/pc/lan_check.py (pustaka standard sahaja): malaycity.exe jumpa server ujian di PC yang sama dan dalam rangkaiannya.

    python3 -I tools/pc/lan_check.py build <folder llvm-mingw> <x86 | x64> <lan_check.exe keluar>     (Linux)
    python3 -I tools/pc/lan_check.py run <lan_check.exe> [wine]                           (Windows, atau Wine di Linux)
"""
import pathlib
import socket
import struct
import subprocess
import sys
import threading

REPO = pathlib.Path(__file__).resolve().parents[2]


def build(mingw, bits, out):
    core = REPO / "source/samp/core"
    triple = {"x86": "i686", "x64": "x86_64"}[bits] + "-w64-mingw32"
    subprocess.run([f"{mingw}/bin/{triple}-clang++", "-std=c++17", "-O2", "-Wall", "-D_WIN32_WINNT=0x0A00", "-DWIN32_LEAN_AND_MEAN", "-DNOMINMAX",
                    f"-I{core}", f"-I{REPO / 'source/samp/include'}", str(REPO / "tools/pc/lan_check.cpp"), str(core / "lan_search.cpp"), "-o", out,
                    "-static", "-lws2_32", "-liphlpapi"], check=True)


def serve(server, answered):
    """Jawapan 'i' SA-MP: kepala yang sama, kata laluan, pemain, maks, nama, gamemode, bahasa."""
    while True:
        asked, who = server.recvfrom(100)
        answered.append((who[0], socket.inet_ntoa(asked[4:8]), struct.unpack("<H", asked[8:10])[0], asked[:4], asked[10:]))
        text = b"".join(struct.pack("<I", len(t)) + t for t in (b"Test & \xa9 server", b"mc_test", b"Malay"))
        server.sendto(asked + struct.pack("<BHH", 1, 3, 50) + text, who)


def run(exe, prefix):
    server = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    server.bind(("0.0.0.0", 0))
    port, answered = server.getsockname()[1], []
    threading.Thread(target=serve, args=(server, answered), daemon=True).start()
    out = subprocess.run([*prefix, exe, str(port)], capture_output=True, timeout=60)
    text = out.stdout.decode("cp1252")
    print(text)
    print("asked:", answered[:5])
    good = out.returncode == 0 and f':{port} "Test & \xa9 server" "mc_test" 3/50 password 1' in text and "this PC" in text \
        and answered and answered[0][2:] == (port, b"SAMP", b"i") and answered[0][1] == "127.0.0.1"
    print("PASS" if good else "FAIL", "a server on the same PC is found")
    # tiada server: imbasan terus, status menyebut rangkaian
    closed = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    closed.bind(("127.0.0.1", 0))
    nothing = subprocess.run([*prefix, exe, str(closed.getsockname()[1])], capture_output=True, timeout=60)
    text = nothing.stdout.decode("cp1252")
    print(text)
    quiet = nothing.returncode == 1 and "attempt 2" in text and "nothing found" in text
    print("PASS" if quiet else "FAIL", "without a server the search goes on")
    return 0 if good and quiet else 1


if __name__ == "__main__":
    if sys.argv[1] == "build":
        build(*sys.argv[2:5])
    else:
        sys.exit(run(str(pathlib.Path(sys.argv[2]).resolve()), sys.argv[3:]))
