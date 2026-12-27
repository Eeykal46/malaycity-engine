#!/usr/bin/env python3
# Python 3, tools/hosting_check/hosting_check.py (pustaka standard sahaja). Workflow "Hosting check", tangan sahaja.
# Semak data game di hosting lawan apa yang GTA SA mobile + SA-MP benar-benar buka, tanpa memuat turun fail besar:
#   - senarai (manifest.php) lawan fail sebenar di hosting (HEAD: ada, saiz sama), dan manifest.json lama lawan manifest.php
#   - texdb: fail setiap jenis GPU lengkap, .toc sepadan dengan .dat, dan contoh tekstur betul-betul jenis yang namanya kata
#   - .img (VER2) dan .osw + .idx: setiap entri di dalam failnya
#   - fail yang game buka (needed.txt) ada dalam senarai
#   - --shapes: muat turun setiap .pvr.dat (~190 MB) dan baca SEMUA kepala tekstur: jenis, saiz, petak atau tidak (GPU Apple hanya terima
#     PVRTC petak; yang lain kena dibuka oleh app)
# Manifest ada alamat dan kata laluan server: bahagian tu dibuang sebaik sahaja dibaca, tak pernah dicetak.
#   python3 -I tools/hosting_check/hosting_check.py [--list] [--shapes]
import concurrent.futures
import json
import pathlib
import random
import re
import struct
import sys
import time
import urllib.error
import urllib.parse
import urllib.request

ROOT = "https://malaycity.com/mobile/"
HERE = pathlib.Path(__file__).resolve().parent
# Init_overlay.cpp (CGame::InitialiseRenderWare) + doors.cpp (samp): DF_Default = ikut GPU, DF_PVR = PVR di semua telefon
BY_GPU = ("mobile", "txd", "gta3", "gta_int", "cutscene", "samp")
PVR_ONLY = ("player", "menu")
KINDS = ("dxt", "etc", "pvr")
# format GL dalam kepala setiap tekstur (TextureListing.format, 16 bit)
PLAIN = {0x1401, 0x1907, 0x1908, 0x8363, 0x8033, 0x8034, 0x1909, 0x190A, 0x1906}
PVRTC = {0x8C00: "PVR 4bpp RGB", 0x8C01: "PVR 2bpp RGB", 0x8C02: "PVR 4bpp RGBA", 0x8C03: "PVR 2bpp RGBA"}
DXT = {0x83F0: "DXT1", 0x83F1: "DXT1A", 0x83F2: "DXT3", 0x83F3: "DXT5"}
NAMES = {**PVRTC, **DXT, 0x8D64: "ETC1", 0x1401: "RGBA8888", 0x8363: "RGB565", 0x8033: "RGBA4444", 0x8034: "RGBA5551", 0x1909: "L8", 0x190A: "LA88"}
FORMATS = {"dxt": set(DXT) | PLAIN, "etc": {0x8D64} | PLAIN, "pvr": set(PVRTC) | PLAIN}
# Pakaian CJ: fail asal bernama .pvr. tapi isinya DXT. CClothesBuilder campur tekstur di CPU, dan RQES2Texture.cpp tukar DXT kepada
# format yang GPU ada, jadi fail yang sama jalan di semua telefon.
CLOTHES = ("player", "playerhi")  # playerhi = pakaian HD: UseHiDetailPlayer() sentiasa false, tak pernah dibuka; user padam dari hosting 27 Dis

problems, notes = [], []


def problem(text):
    problems.append(text)
    print("PROBLEM " + text, flush=True)


def get(url, start=None, length=None, method="GET", tries=4):
    for attempt in range(tries):
        request = urllib.request.Request(url, method=method, headers={"User-Agent": "MALAYCITY hosting check"})
        if start is not None:
            request.add_header("Range", f"bytes={start}-{start + length - 1}")
        try:
            with urllib.request.urlopen(request, timeout=60) as answer:
                return answer.status, dict((k.lower(), v) for k, v in answer.headers.items()), answer.read() if method == "GET" else b""
        except urllib.error.HTTPError as e:
            if e.code in (404, 403, 416):
                return e.code, {}, b""
            body = e.read()[:400] if e.code == 503 else b""
            if e.code == 503 and url.endswith(".php"):
                try:
                    print("the server answers: " + str(json.loads(body).get("error"))[:200], flush=True)
                except ValueError:
                    pass
                time.sleep(40)
            else:
                time.sleep(3 * (attempt + 1))
        except (urllib.error.URLError, OSError, TimeoutError) as e:
            print(f"retry after {type(e).__name__}", flush=True)
            time.sleep(5 * (attempt + 1))
    return 0, {}, b""


def url_of(path):
    return ROOT + "files/" + "/".join(urllib.parse.quote(part) for part in path.split("/"))


def read_list(name):
    status, _, body = get(ROOT + name, tries=6)
    if status != 200:
        return None
    data = json.loads(body)
    entries = [{k: f.get(k) for k in ("path", "size", "md5", "mtime", "gpu", "keep")} for f in data.get("files", [])]
    data.clear()  # server, kata laluan
    return entries


def megabytes(entries):
    return sum(f["size"] for f in entries) / 1048576


def kind_of(path):
    return next((k for k in KINDS if f".{k}." in path.lower()), None)


def check_texture_set(files, name, kind, textures):
    """Satu set <name>.<kind>.dat/.tmb/.toc."""
    base = f"texdb/{name}/{name}.{kind}"
    parts = {ext: files.get(f"{base}.{ext}") for ext in ("dat", "tmb", "toc")}
    missing = [f"{base}.{ext}" for ext, f in parts.items() if not f]
    if missing:
        return problem("missing: " + ", ".join(missing))
    toc = get(url_of(parts["toc"]["path"]))[2]
    if len(toc) < 8:
        return problem(f"{base}.toc cannot be read")
    size = struct.unpack_from("<I", toc)[0]
    offsets = struct.unpack_from(f"<{len(toc) // 4 - 1}I", toc, 4)
    if size != parts["dat"]["size"]:
        return problem(f"{base}.toc was made for a .dat of {size} bytes, the .dat has {parts['dat']['size']}")
    real = [o for o in offsets if o != 0xFFFFFFFF]
    if any(o + 8 > size for o in real):
        return problem(f"{base}.toc points outside its .dat")
    seen = {}
    for offset in random.Random(1).sample(real, min(12, len(real))):
        _, _, head = get(url_of(parts["dat"]["path"]), offset, 8)
        fmt = struct.unpack("<4H", head[:8])[1] if len(head) >= 8 else 0
        seen[fmt] = seen.get(fmt, 0) + 1
    allowed = FORMATS["dxt"] if name in CLOTHES else FORMATS[kind]
    wrong = {NAMES.get(f, hex(f)): n for f, n in seen.items() if f not in allowed}
    if wrong:
        problem(f"{base}.dat holds textures of another type: {wrong}")
    if "--shapes" in sys.argv and kind == "pvr":
        check_shapes(base, parts["dat"], offsets, textures)
    return len(offsets), len(real), parts, "+".join(sorted(NAMES.get(f, hex(f)) for f in seen))


def check_shapes(base, dat, offsets, textures):
    """Semua kepala tekstur satu .pvr.dat: jenis, saiz, dan yang PVRTC tapi tak petak."""
    data = get(url_of(dat["path"]))[2]
    if len(data) != dat["size"]:
        return problem(f"{base}.dat: {len(data)} of {dat['size']} bytes came")
    kinds, shapes, odd = {}, {}, []
    for i, offset in enumerate(offsets):
        if offset == 0xFFFFFFFF:
            continue
        _, fmt, width, height = struct.unpack_from("<4H", data, offset)
        mips, height = height >> 15, height & 0x7FFF
        label = NAMES.get(fmt, hex(fmt))
        row = kinds.setdefault(label, [0, 0, 0])
        row[0] += 1
        row[1] += width != height
        row[2] += bool(width & (width - 1) or height & (height - 1))
        if fmt in PVRTC and width != height:
            shapes[(width, height)] = shapes.get((width, height), 0) + 1
            name = textures[i].split('"')[1] if i < len(textures) and '"' in textures[i] else str(i)
            odd.append(f"{name} {width}x{height}{' mips' if mips else ''}")
    print(f"  {base}: " + ", ".join(f"{k} {n} ({q} not square, {z} not a power of two)" for k, (n, q, z) in sorted(kinds.items(), key=lambda x: -x[1][0])))
    if odd:
        print(f"    PVRTC but not square: {len(odd)}: " + ", ".join(f"{w}x{h} {n}" for (w, h), n in sorted(shapes.items(), key=lambda x: -x[1])))
        print("    for example " + ", ".join(random.Random(2).sample(odd, min(24, len(odd)))), flush=True)


def check_textures(files):
    print("\n== texdb: which phone reads what", flush=True)
    names = sorted({p.split("/")[1] for p in files if p.startswith("texdb/") and p.count("/") == 2})
    print("folders in the hosting: " + ", ".join(names))
    for name in BY_GPU + PVR_ONLY + tuple(n for n in names if n not in BY_GPU + PVR_ONLY):
        kinds = ("pvr",) if name in PVR_ONLY + CLOTHES else KINDS
        text = files.get(f"texdb/{name}/{name}.txt")
        if name not in names:
            problem(f"texdb/{name}: the folder is not there")
            continue
        if not text:
            problem(f"missing: texdb/{name}/{name}.txt")
        lines = [l for l in get(url_of(text["path"]))[2].decode("latin-1").splitlines() if len(l) >= 2] if text else []
        entries = [l for l in lines if not l.lstrip().startswith("cat=")]
        row = []
        for kind in kinds:
            found = check_texture_set(files, name, kind, entries)
            if found:
                count, real, parts, types = found
                row.append(f"{kind} {megabytes(parts.values()):.1f} MB ({real} textures, {count} index entries, {types})")
        extra = [p for p in files if p.startswith(f"texdb/{name}/") and p != f"texdb/{name}/{name}.txt"
                 and not any(p == f"texdb/{name}/{name}.{k}.{e}" for k in kinds for e in ("dat", "tmb", "toc"))]
        use = "one set, every phone" if name in PVR_ONLY else "by GPU" if name in BY_GPU else "NOT OPENED BY THE GAME"
        print(f"{name:10} {use:22} list {len(entries)} names | " + " | ".join(row) + (f" | extra files: {', '.join(extra)}" if extra else ""), flush=True)


def check_images(files):
    print("\n== .img archives", flush=True)
    for path, f in sorted(files.items()):
        if not path.endswith(".img"):
            continue
        head = get(url_of(f["path"]), 0, 8)[2]
        if head[:4] != b"VER2":
            print(f"{f['path']}: {f['size'] / 1048576:.1f} MB, not a VER2 archive ({head[:4]!r})")
            continue
        count = struct.unpack("<I", head[4:8])[0]
        table = get(url_of(f["path"]), 8, 32 * count)[2]
        if len(table) != 32 * count:
            problem(f"{f['path']}: the directory cannot be read")
            continue
        end, kinds = 0, {}
        for i in range(count):
            start, stream, size, name = struct.unpack_from("<IHH24s", table, i * 32)
            end = max(end, (start + (stream or size)) * 2048)
            ext = name.split(b"\0")[0].decode("latin-1").lower().rsplit(".", 1)[-1]
            kinds[ext] = kinds.get(ext, 0) + 1
        print(f"{f['path']}: {f['size'] / 1048576:.1f} MB, {count} entries " + ", ".join(f"{k} {v}" for k, v in sorted(kinds.items(), key=lambda x: -x[1])[:6]), flush=True)
        if end > f["size"]:
            problem(f"{f['path']} is cut short: its directory needs {end} bytes, the file has {f['size']}")


def check_sounds(files):
    print("\n== sound archives", flush=True)
    for path, f in sorted(files.items()):
        if not path.endswith(".osw"):
            continue
        index = files.get(path + ".idx")
        if not index:
            problem(f"missing: {f['path']}.idx")
            continue
        data = get(url_of(index["path"]))[2]
        count, at, end, total = struct.unpack_from("<I", data)[0], 4, 0, 0
        for _ in range(count):
            offset, length, name = struct.unpack_from("<IIH", data, at)
            at += 10 + name
            end, total = max(end, offset + length), total + length
        silent = " (silent copy)" if f["size"] < 20000 and count > 10 else ""
        print(f"{f['path']}: {f['size'] / 1048576:.2f} MB, {count} sounds{silent}", flush=True)
        if end > f["size"]:
            problem(f"{f['path']}: the .idx needs {end} bytes, the .osw has {f['size']}")
        if at != len(data):
            problem(f"{f['path']}.idx has {len(data)} bytes, its list ends at {at}")


def check_needed(files):
    print("\n== files the game opens", flush=True)
    needed = [l.strip() for l in (HERE / "needed.txt").read_text(encoding="utf-8").splitlines() if l.strip() and not l.startswith("#")]
    absent = [n for n in needed if n.lower() not in files]
    print(f"{len(needed) - len(absent)} of {len(needed)} are in the hosting")
    for name in absent:
        problem(f"the game opens it, the hosting does not have it: {name}")


def check_present(entries):
    print("\n== every listed file is really there", flush=True)

    def look(f):
        status, headers, _ = get(url_of(f["path"]), method="HEAD")
        return f, status, int(headers.get("content-length", -1))

    bad = 0
    with concurrent.futures.ThreadPoolExecutor(6) as pool:
        for f, status, size in pool.map(look, entries):
            if status != 200 or (size >= 0 and size != f["size"]):
                bad += 1
                if bad <= 20:
                    problem(f"{f['path']}: listed with {f['size']} bytes, the hosting answers {status} with {size}")
    print(f"{len(entries) - bad} of {len(entries)} files answer with the listed size")


def main():
    entries = read_list("manifest.php")
    if entries is None:
        problem("manifest.php cannot be read")
        return 1
    files = {f["path"].lower(): f for f in entries}
    if len(files) != len(entries):
        seen = {}
        for f in entries:
            seen.setdefault(f["path"].lower(), []).append(f["path"])
        problem("the same file twice, different letter case: " + "; ".join(" + ".join(v) for v in seen.values() if len(v) > 1))
    print(f"manifest.php: {len(entries)} files, {megabytes(entries):.0f} MB")
    newest = max(f["mtime"] or 0 for f in entries)
    print("newest file: " + time.strftime("%d %b %Y %H:%M", time.gmtime(newest + 8 * 3600)) + " (Malaysia)")
    days = {}
    for f in entries:
        day = time.strftime("%Y-%m-%d", time.gmtime((f["mtime"] or 0) + 8 * 3600))
        days.setdefault(day, []).append(f)
    for day, group in sorted(days.items()):
        print(f"  changed {day}: {len(group)} files, {megabytes(group):.0f} MB")
    wrong_tag = [f["path"] for f in entries if (f["gpu"] or None) != kind_of(f["path"])]
    print("gpu tags follow the file names" if not wrong_tag else f"gpu tag does not match the name: {wrong_tag[:10]}")
    everyone = [f for f in entries if not kind_of(f["path"]) or re.match(rf"texdb/({'|'.join(PVR_ONLY)})/", f["path"].lower())]
    print(f"every phone: {megabytes(everyone):.0f} MB; plus by GPU: " + ", ".join(
        f"{k} {megabytes([f for f in entries if kind_of(f['path']) == k and f not in everyone]):.0f} MB" for k in KINDS))
    folders = {}
    for f in entries:
        top = "/".join(f["path"].split("/")[:2]) if f["path"].count("/") > 1 else f["path"].split("/")[0] if "/" in f["path"] else "(root)"
        folders.setdefault(top.lower(), []).append(f)
    print("folders: " + ", ".join(f"{k} {len(v)} files {megabytes(v):.1f} MB" for k, v in sorted(folders.items(), key=lambda x: -megabytes(x[1]))))

    old = read_list("manifest.json")
    if old is None:
        print("manifest.json (old, used only when manifest.php fails): not there")
    else:
        before = {f["path"].lower(): f for f in old}
        same = sum(1 for p, f in before.items() if p in files and files[p]["md5"] == f["md5"])
        print(f"manifest.json (old, used only when manifest.php fails): {len(old)} files, {same} the same as now, "
              f"{sum(1 for p in before if p not in files)} no longer there, {sum(1 for p in files if p not in before)} new files not in it")

    check_present(entries)
    check_textures(files)
    check_images(files)
    check_sounds(files)
    check_needed(files)
    if "--list" in sys.argv:
        print("\n== list: bytes, md5, changed (UTC), path", flush=True)
        for f in sorted(entries, key=lambda f: f["path"].lower()):
            print(f"LIST\t{f['size']}\t{f['md5'][:12]}\t{time.strftime('%m-%d %H:%M', time.gmtime(f['mtime'] or 0))}\t{f['path']}")
    print(f"\n{len(problems)} problems" + "".join("\n  - " + p for p in problems))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
