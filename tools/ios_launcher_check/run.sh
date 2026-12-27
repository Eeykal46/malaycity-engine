#!/usr/bin/env bash
# bash, tools/ios_launcher_check/run.sh, macOS (CI iOS): bina dan jalankan main.swift dengan fail launcher iOS sebenar.
#   tools/ios_launcher_check/run.sh <folder kerja baru>
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
bridge=$here/../../platform/ios/launcher/Bridge
out=${1:?folder}
mkdir -p "$out"
xcrun --sdk macosx swiftc -swift-version 5 -suppress-warnings -o "$out/launcher_check" \
  "$here/main.swift" "$bridge/MCConfig.swift" "$bridge/MCManifest.swift" "$bridge/MCDownloader.swift" "$bridge/MCMd5.swift"
"$out/launcher_check"
