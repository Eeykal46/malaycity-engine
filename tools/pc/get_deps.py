#!/usr/bin/env python3
"""Python 3, tools/pc/get_deps.py (pustaka standard sahaja): alat untuk membina malaycity.exe, versi dikunci dengan SHA-256.

    python3 tools/pc/get_deps.py <folder> [llvm-mingw] [angle] [webview2]        (tanpa nama = semua)

  <folder>/llvm-mingw   pengkompil Windows 32-bit dan 64-bit: LLVM 18.1.8 (sama dengan clang 18 dalam NDK Android), mingw-w64, UCRT, libc++
                        https://github.com/mstorsjo/llvm-mingw (Apache-2.0 WITH LLVM-exception)
  <folder>/angle/x86, x64    libEGL.dll + libGLESv2.dll: OpenGL ES atas Direct3D 11 / 9 (Google ANGLE, BSD-3-Clause), diambil dari Electron
                        42.11.18 (siri terakhir dengan Windows 32-bit). Hanya fail tu dibaca dari zip 129 MB: ~8 MB dimuat turun setiap satu
  <folder>/webview2     WebView2.h, x86/ dan x64/WebView2Loader.dll (SDK Microsoft WebView2 1.0.3800.47, BSD-3-Clause): UI game. Diambil dari dua
                        repo GitHub yang menyimpan fail asal, sebab nuget.org tak selalu boleh dicapai; tools/pc/webview2_check.py banding dengan
                        pakej NuGet Microsoft dan tandatangannya (CI: pc_ui.yml)
"""
import hashlib
import io
import pathlib
import platform
import re
import shutil
import sys
import tarfile
import urllib.request
import zipfile

MINGW = "https://github.com/mstorsjo/llvm-mingw/releases/download/20240619/llvm-mingw-20240619-ucrt-"
HOSTS = {
    "Linux": ("ubuntu-20.04-x86_64.tar.xz", "27d33157cc252c29ad6f777a96a0d94176fea1b534ff09b5071485def143b90e"),
}
ELECTRON = "https://github.com/electron/electron/releases/download/v42.11.18/electron-v42.11.18-win32-"
ANGLE = {
    "x86": ("ia32", {"libEGL.dll": "88707b44ea188d46f059fdc3dbd6972a3b94f145994a38a04253dbe11abb7b4d",
                     "libGLESv2.dll": "95aaeb10b3b621dae1b20b3b8e6a0dd8b0ae5275258bf1e6c774630e25e47b77"}),
    "x64": ("x64", {"libEGL.dll": "fa8cf715db0e2a7a0f20a2b583221e439c484390b400ec70ff5956ea70d55aae",
                    "libGLESv2.dll": "b6548524109b605155fcccccac8836c3d29dde3f1f6337f67a2bfb7931b9e0a0"}),
}
RAW = "https://raw.githubusercontent.com/"
LOADER = RAW + "wravery/webview2-rs/edc2caf886175ccaebe86078c9cfe1ae2a187328/crates/bindings/"
WEBVIEW2 = {
    "WebView2.h": (RAW + "webui-dev/webui/8a55352c2d7b6c0be9a149af417373714a390cb8/src/webview/WebView2.h",
                   "f9d3a5554501906f160cd44dc055ab72cd32546d41bd8de9cc1bd49ce2e8517c"),
    "x86/WebView2Loader.dll": (LOADER + "x86/WebView2Loader.dll", "161dc6673084a31f64670ace8e61cb0e1b55af815b6c7c8217a0cdd8503454e2"),
    "x64/WebView2Loader.dll": (LOADER + "x64/WebView2Loader.dll", "86545b66cdb0603bc26b626fb9ad610cb6e71f28d468f5ea66df23b03dda96d5"),
}
LICENSES = ("LICENSES.chromium.html", "5d545ce8065079f38a82472ab93bd62fcdf73cd319f0771ef51c45c7e243f1d4")


def ask(url, headers=None):
    request = urllib.request.Request(url, headers={"User-Agent": "malaycity-build", **(headers or {})})
    return urllib.request.urlopen(request, timeout=120)


def check(name, data, expected):
    actual = hashlib.sha256(data).hexdigest()
    if actual != expected:
        sys.exit(f"{name}: SHA-256 {actual}, expected {expected}")
    print(f"{name}: {len(data)} bytes, SHA-256 good", flush=True)


class RemoteFile(io.RawIOBase):
    """Fail di web yang dibaca sebahagian-sebahagian (HTTP Range), untuk zipfile."""

    def __init__(self, url):
        self.url, self.at = url, 0
        with ask(url, {"Range": "bytes=0-0"}) as answer:
            self.size = int(answer.headers["Content-Range"].split("/")[1])

    def seekable(self):
        return True

    def readable(self):
        return True

    def seek(self, offset, whence=0):
        self.at = offset + (0 if whence == 0 else self.at if whence == 1 else self.size)
        return self.at

    def tell(self):
        return self.at

    def readinto(self, buffer):
        count = min(len(buffer), self.size - self.at)
        if count <= 0:
            return 0
        with ask(self.url, {"Range": f"bytes={self.at}-{self.at + count - 1}"}) as answer:
            data = answer.read()
        buffer[:len(data)] = data
        self.at += len(data)
        return len(data)


def llvm_mingw(folder):
    out = folder / "llvm-mingw"
    if (out / "bin").is_dir():
        print("llvm-mingw: already here")
        return
    if platform.system() not in HOSTS:
        sys.exit("llvm-mingw: only the Linux build is pinned here; on Windows unpack llvm-mingw-20240619-ucrt-x86_64.zip yourself")
    name, expected = HOSTS[platform.system()]
    with ask(MINGW + name) as answer:
        data = answer.read()
    check(name, data, expected)
    part = folder / "llvm-mingw.part"
    shutil.rmtree(part, ignore_errors=True)
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:xz") as tar:
        tar.extractall(part, filter="data") if sys.version_info >= (3, 12) else tar.extractall(part)
    next(part.iterdir()).rename(out)
    part.rmdir()


def angle(folder, kind):
    out = folder / "angle" / kind
    electron_name, files = ANGLE[kind]
    if all((out / name).is_file() and hashlib.sha256((out / name).read_bytes()).hexdigest() == sha for name, sha in files.items()) \
            and (out / "ANGLE_LICENSE.txt").is_file():
        print(f"ANGLE {kind}: already here")
        return
    out.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(io.BufferedReader(RemoteFile(f"{ELECTRON}{electron_name}.zip"), 1 << 20)) as electron:
        for name, expected in files.items():
            data = electron.read(name)
            check(name, data, expected)
            (out / name).write_bytes(data)
        page = electron.read(LICENSES[0])
    check(LICENSES[0], page, LICENSES[1])
    text = page.decode("utf-8")
    start = text.index("// Copyright 2018 The ANGLE Project Authors.")
    text = re.sub(r"<[^>]+>", "", text[start:text.index("</pre>", start)]).replace("&quot;", '"').replace("&amp;", "&")
    text = re.sub(r"^// ?", "", text, flags=re.M).strip()
    (out / "ANGLE_LICENSE.txt").write_text(
        "libEGL.dll and libGLESv2.dll are ANGLE (https://angleproject.org), from Electron 42.11.18 for Windows.\n\n" + text + "\n",
        encoding="utf-8")


def webview2(folder):
    out = folder / "webview2"
    out.mkdir(parents=True, exist_ok=True)
    for name, (url, expected) in WEBVIEW2.items():
        if (out / name).is_file() and hashlib.sha256((out / name).read_bytes()).hexdigest() == expected:
            print(f"{name}: already here")
            continue
        with ask(url) as answer:
            data = answer.read()
        check(name, data, expected)
        (out / name).parent.mkdir(exist_ok=True)
        (out / name).write_bytes(data)
    # nama yang WebView2.h minta; mingw-w64 menulisnya dengan huruf kecil
    (out / "EventToken.h").write_text("#include <eventtoken.h>\n", encoding="ascii")


def main():
    folder = pathlib.Path(sys.argv[1]).resolve()
    folder.mkdir(parents=True, exist_ok=True)
    wanted = sys.argv[2:] or ["llvm-mingw", "angle", "webview2"]
    if "llvm-mingw" in wanted:
        llvm_mingw(folder)
    if "angle" in wanted:
        for kind in ANGLE:
            angle(folder, kind)
    if "webview2" in wanted:
        webview2(folder)


if __name__ == "__main__":
    main()
