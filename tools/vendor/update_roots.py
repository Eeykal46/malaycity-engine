# Python 3, tools/vendor/update_roots.py, Linux.
# Senarai akar sijil Mozilla untuk lagu https:// (S19c): buang komen cap jari dari cacert.pem pakej PyPI "certifi" dan
# simpan dalam source/ui/mcui/ca/cacert.pem (nama akar + sijil sahaja). Kemas kini setiap beberapa bulan:
#
#   pip download --no-deps certifi -d <folder kosong>
#   python3 -I tools/vendor/update_roots.py <folder kosong>/certifi-*.whl
import pathlib
import re
import sys
import zipfile

if len(sys.argv) != 2:
    sys.exit("usage: update_roots.py <certifi wheel>")
wheel = pathlib.Path(sys.argv[1])
version = wheel.name.split("-")[1]
with zipfile.ZipFile(wheel) as z:
    text = z.read("certifi/cacert.pem").decode("utf-8")
roots = re.findall(r'^# Label: "(.*)"\n(?:#.*\n)*(-----BEGIN CERTIFICATE-----\n[A-Za-z0-9+/=\n]+-----END CERTIFICATE-----)', text, re.M)
if len(roots) != text.count("-----BEGIN CERTIFICATE-----") or len(roots) < 50:
    sys.exit(f"only {len(roots)} of {text.count('-----BEGIN CERTIFICATE-----')} certificates understood")
out = pathlib.Path(__file__).resolve().parents[2] / "source" / "ui" / "mcui" / "ca" / "cacert.pem"
out.parent.mkdir(exist_ok=True)
with open(out, "w", encoding="utf-8", newline="\n") as f:
    f.write(f"Root certificates trusted by Mozilla (certdata.txt), from the Python package certifi {version}.\n"
            "This Source Code Form is subject to the terms of the Mozilla Public License, v. 2.0. If a copy of the MPL\n"
            "was not distributed with this file, You can obtain one at http://mozilla.org/MPL/2.0/.\n")
    for name, pem in roots:
        f.write(f"\n{name}\n{pem}\n")
print(f"{len(roots)} root certificates, {out.stat().st_size} bytes -> {out}")
