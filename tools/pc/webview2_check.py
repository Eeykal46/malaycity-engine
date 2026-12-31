#!/usr/bin/env python3
"""Python 3, tools/pc/webview2_check.py, Windows (CI: pc_ui.yml): fail WebView2 yang get_deps.py ambil = fail Microsoft yang asal.

    python -I tools/pc/webview2_check.py <folder webview2>

Banding dengan pakej NuGet Microsoft.Web.WebView2 versi yang sama, dan semak tandatangan Microsoft pada WebView2Loader.dll.
"""
import hashlib
import io
import pathlib
import re
import subprocess
import sys
import urllib.request
import zipfile

FOLDER, VERSION = pathlib.Path(sys.argv[1]).resolve(), "1.0.3800.47"
bad = 0


def check(good, text):
    global bad
    print(("PASS " if good else "FAIL ") + text, flush=True)
    bad += not good


with urllib.request.urlopen(f"https://www.nuget.org/api/v2/package/Microsoft.Web.WebView2/{VERSION}", timeout=120) as answer:
    package = zipfile.ZipFile(io.BytesIO(answer.read()))
loader = (FOLDER / "WebView2Loader.dll").read_bytes()
names = [n for n in package.namelist() if n.endswith("x86/WebView2Loader.dll") and "native" in n]
check(names and package.read(names[0]) == loader, f"WebView2Loader.dll is the one in the NuGet package {VERSION}")
command = f"$s = Get-AuthenticodeSignature '{FOLDER / 'WebView2Loader.dll'}'; $s.Status.ToString() + ' ' + $s.SignerCertificate.Subject"
answer = subprocess.run(["pwsh", "-NoProfile", "-Command", command], capture_output=True, text=True)
signature = (answer.stdout + answer.stderr).strip()
check(signature.startswith("Valid") and "Microsoft Corporation" in signature, f"signed by Microsoft: {signature[:300]}")
# header kita dari SDK yang lebih baru. Antara muka COM tak berubah selepas dikeluarkan: setiap satu yang web_layer.cpp guna mesti sama, dengan
# IID dan susunan fungsi yang sama dalam pakej
def interface(text, name):
    ids = re.search(rf"const IID IID_{name} = (.*);", text)
    body = re.search(rf"^    {name} : public (\w+)(.*?)^    \}};", text, re.S | re.M)
    return (ids.group(1), body.group(1), re.findall(r"STDMETHODCALLTYPE (\w+)\((.*?)\) = 0", re.sub(r"/\*.*?\*/|\s+", " ", body.group(2)))) if ids and body else None


official = package.read("build/native/include/WebView2.h").decode("utf-8", "replace")
ours = (FOLDER / "WebView2.h").read_text(encoding="utf-8", errors="replace")
layer = pathlib.Path(__file__).resolve().parents[2] / "platform/pc/webview/web_layer.cpp"
used = sorted(set(re.findall(r"IID_(ICoreWebView2\w+)", layer.read_text(encoding="utf-8"))) | {"ICoreWebView2", "ICoreWebView2Environment", "ICoreWebView2Settings"})
other = [n for n in used if interface(ours, n) is None or interface(ours, n) != interface(official, n)]
check(len(used) > 20 and not other, f"the {len(used)} interfaces we use are the same in the package {other}")
licence = [n for n in package.namelist() if n.upper() == "LICENSE.TXT"]
print("licence:", hashlib.sha256(package.read(licence[0])).hexdigest(), "\n" + package.read(licence[0]).decode("utf-8", "replace"))
sys.exit(1 if bad else 0)
