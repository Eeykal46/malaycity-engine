#!/usr/bin/env python3
"""Python 3, tools/pc/crash_check.py (pustaka standard sahaja): setiap cara crash di Windows mesti tinggalkan crash.txt dengan nama fungsi.

    python3 -I tools/pc/crash_check.py build <folder llvm-mingw> <x86 | x64> <malaycity.exe keluar>       (Linux: bina program ujian)
    python3 -I tools/pc/crash_check.py run <malaycity.exe ujian> <folder kerja baru> [wine]   (Windows, atau Wine di Linux)
"""
import pathlib
import re
import struct
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
CASES = [
    ("bad address", ["read_bad", "middle_step", "outer_step", "main"], "access violation"),
    ("jump to NULL", ["jumps_to_null", "main"], "running"),
    ("abort", ["gives_up", "main"], "SIGABRT"),
    ("stack overflow", ["never_ends"], "stack overflow"),
    ("another thread", ["read_bad", "middle_step", "outer_step", "other_thread"], "access violation"),
    ("lost frame pointer", ["loses_the_frame", "before_the_loss", "main"], "access violation"),
    ("inside a system DLL", ["copies_from_nothing", "main"], "access violation"),
    ("assert", ["fails_an_assert", "main"], "SIGABRT"),
    ("stack overflow in a thread", ["never_ends"], "stack overflow"),
    # bukan crash: dicatat, dan program terus
    ("refused by the C library", None, ["a call was refused", "refused_by_the_c_library", "still running"]),
    ("integer division by zero", None, ["results: 0 70 | 0 70 | 0 70 | 0 | 0 70", "results: 0 72 | 0 72 | 0 72 | 0 | 0 72",
                                        "integer division by zero", "divides_by_zero", "still running"]),
    ("a frozen game", None, ["*** FROZEN: no new picture for 1", "thread main (", "stuck_here", "thread Waiting (", "waits_for_a_signal",
                             "*** end of the frozen report", "*** not frozen any more", "still running"]),
]
# Wine tak bezakan "nombor paling kecil / -1" daripada bahagi dengan sifar
WINDOWS_ONLY = {"integer division by zero": ["smallest number: -2147483648 0"]}


def is_64bit(exe):
    data = exe.read_bytes()[:4096]
    return struct.unpack_from("<H", data, struct.unpack_from("<I", data, 60)[0] + 4)[0] == 0x8664


def build(mingw, bits, out):
    triple = {"x86": "i686", "x64": "x86_64"}[bits] + "-w64-mingw32"
    include = [f"-I{REPO / p}" for p in ("platform/shared/include", "source/samp/include", "platform/pc/cpp", "platform/pc/include")]
    posix = ["-include", str(REPO / "platform/pc/include/mc_pc_posix.h")]
    define = ["-D_WIN32_WINNT=0x0A00", "-DWINVER=0x0A00", "-DWIN32_LEAN_AND_MEAN", "-D_POSIX_THREAD_SAFE_FUNCTIONS=200112L"]
    sources = [REPO / p for p in ("tools/pc/crash_cases.c", "platform/shared/system/mc_log.c", "platform/pc/cpp/mc_pc_crash.c",
                                  "platform/pc/cpp/mc_pc_system.c")]
    subprocess.run([f"{mingw}/bin/{triple}-clang", "-std=gnu11", "-O2", "-g", "-fno-omit-frame-pointer", "-Wall", *include, *posix,
                    *define, *map(str, sources), "-o", out, "-static", "-lwinpthread", "-lpsapi", "-lwinmm", "-ladvapi32", "-luser32", "-lws2_32"], check=True)
    subprocess.run([f"{mingw}/bin/llvm-objcopy", "--strip-debug", out], check=True)


def run(exe, work, prefix):
    failed = 0
    for kind, (name, functions, word) in enumerate(CASES):
        if prefix and "stack overflow" in name and is_64bit(exe):  # Wine 9 tak menyimpan tindanan untuk pengendali (SetThreadStackGuarantee)
            print(f"SKIP crash report, {name}: only on Windows")
            continue
        folder = work / str(kind)
        folder.mkdir(parents=True)
        where = "Z:" + str(folder) if prefix else str(folder)
        code = subprocess.run([*prefix, str(exe), where, str(kind)], timeout=60, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL).returncode
        log = (folder / "log.txt").read_text(encoding="utf-8", errors="replace")
        crash = folder / "crash.txt"
        report = crash.read_text(encoding="utf-8", errors="replace") if crash.exists() else ""
        problems = []
        if "crash reports: function names exact" not in log:
            problems.append("function names are not exact")
        if functions is None:
            if report or code != 0:
                problems.append("this is not a crash: the program must go on")
            problems += [f"not in the log: {w}" for w in word + ([] if prefix else WINDOWS_ONLY.get(name, [])) if w not in log]
        else:
            if code == 0:
                problems.append("the program ended with code 0")
            if "*** CRASH" not in report or "end of crash" not in report or word not in report or "SA-MP part of the report" not in report:
                problems.append("no complete report in crash.txt")
            if report and report.strip() not in log:
                problems.append("log.txt has another report")
            at = -1
            for f in functions:  # nama fungsi mesti ada, ikut susunan panggilan
                found = re.search(rf"^#\d+ malaycity\.exe \+ 0x[0-9a-f]+  {f} \+ \d+$", report[at + 1:], re.M)
                if not found:
                    problems.append(f"{f} is not in its place")
                    break
                at += 1 + found.start()
        print(("FAIL " if problems else "PASS ") + f"crash report, {name}" + (": " + "; ".join(problems) if problems else ""), flush=True)
        if problems:
            failed += 1
            print(log[-3000:])
    print(f"{failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    if sys.argv[1] == "build":
        build(*sys.argv[2:5])
    else:
        sys.exit(run(pathlib.Path(sys.argv[2]).resolve(), pathlib.Path(sys.argv[3]).resolve(), sys.argv[4:]))
