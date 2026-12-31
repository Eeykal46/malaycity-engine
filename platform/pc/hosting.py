#!/usr/bin/env python3
"""Python 3, platform/pc/hosting.py (pustaka standard sahaja): folder pc_app untuk hosting, daripada folder MALAYCITY x64 dan x86.

    python3 platform/pc/hosting.py <nombor build> <folder MALAYCITY x64> <folder MALAYCITY x86> <pc_app baru> [build paling rendah yang masih boleh main]

    pc_app/
      <build>/x64/...  <build>/x86/...   fail app
      version.json                       dibaca oleh launcher PC (platform/pc/launcher/app_update.cpp)

Di hosting, pc_app duduk sebelah folder mobile. Muat naik folder <build> dahulu dan version.json yang AKHIR: launcher pemain hanya nampak versi
baru selepas version.json bertukar. Folder build yang lama boleh dibuang selepas tu.
"""
import hashlib
import json
import pathlib
import shutil
import sys

NOT_THE_APP = ("data", "update.tmp", "browser", "malaycity.ini", "app_files.txt", "uninstall.exe")


def main():
    if len(sys.argv) not in (5, 6):
        sys.exit(__doc__)
    build, out = int(sys.argv[1]), pathlib.Path(sys.argv[4])
    if out.exists() and any(out.iterdir()):
        sys.exit(f"{out} is not empty")
    version = {"build": build, "minimum": int(sys.argv[5]) if len(sys.argv) == 6 else 0, "folder": str(build)}
    for cpu, folder in (("x64", sys.argv[2]), ("x86", sys.argv[3])):
        folder = pathlib.Path(folder)
        files = [f for f in sorted(folder.rglob("*")) if f.is_file() and f.relative_to(folder).parts[0] not in NOT_THE_APP]
        if not any(f.name == "malaycity.exe" for f in files):
            sys.exit(f"no malaycity.exe in {folder}")
        version[cpu] = []
        for f in files:
            path = f.relative_to(folder).as_posix()
            target = out / str(build) / cpu / path
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(f, target)
            version[cpu].append({"path": path, "size": f.stat().st_size, "sha256": hashlib.sha256(f.read_bytes()).hexdigest()})
        print(f"{cpu}: {len(files)} files, {sum(f['size'] for f in version[cpu]) / 1048576:.1f} MB")
    lines = json.dumps(version).replace('{"path"', '\n{"path"')
    (out / "version.json").write_text(lines + "\n", encoding="utf-8")
    print(f"{out}: build {build}")


if __name__ == "__main__":
    main()
