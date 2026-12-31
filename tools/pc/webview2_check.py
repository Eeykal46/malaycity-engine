#!/usr/bin/env python3
"""Python 3, tools/pc/webview2_check.py, Windows (CI: pc_ui.yml): fail WebView2 yang get_deps.py ambil = fail Microsoft yang asal.

    python -I tools/pc/webview2_check.py <folder webview2>

Banding dengan pakej NuGet Microsoft.Web.WebView2 versi yang sama, dan semak tandatangan Microsoft pada WebView2Loader.dll.
"""
import hashlib
import io
import pathlib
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
signature = subprocess.run(["powershell", "-NoProfile", "-Command",
                            f"$s = Get-AuthenticodeSignature '{FOLDER / 'WebView2Loader.dll'}'; \"$($s.Status) $($s.SignerCertificate.Subject)\""],
                           capture_output=True, text=True).stdout.strip()
check(signature.startswith("Valid") and "Microsoft Corporation" in signature, f"signed by Microsoft: {signature}")
# header: antara muka COM tak pernah berubah selepas dikeluarkan, jadi hanya semak semua yang kita guna ada dengan IID yang sama
text = package.read("build/native/include/WebView2.h").decode("utf-8", "replace")
ours = (FOLDER / "WebView2.h").read_text(encoding="utf-8", errors="replace")
ids = [line.strip() for line in ours.splitlines() if "const IID IID_ICoreWebView2" in line]
official = {line.strip() for line in text.splitlines() if "const IID IID_ICoreWebView2" in line}
strange = [i for i in ids if i not in official]
print(f"interfaces: {len(ids)} here, {len(official)} in the package, {len(strange)} only here {strange[:3]}")
check(len(ids) > 200 and len(strange) < 20, "WebView2.h has the interfaces of the package")
licence = [n for n in package.namelist() if n.upper() == "LICENSE.TXT"]
print("licence:", hashlib.sha256(package.read(licence[0])).hexdigest(), "\n" + package.read(licence[0]).decode("utf-8", "replace"))
sys.exit(1 if bad else 0)
