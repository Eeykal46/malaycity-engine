#!/bin/bash
# Bash, tools/cef_check/ios/run.sh, macOS (Xcode + simulator). Halaman CEF pada WebKit iOS sebenar: bina page_app.mm + fail Swift sebenar app, jalankan
# dalam setiap simulator, cetak log dan satu gambar.
#
#   tools/cef_check/ios/run.sh <folder hasil> "iPhone SE (3rd generation)" "iPad mini (A17 Pro)" ...
set -e
cd "$(dirname "$0")/../../.."
OUT=$1
shift
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
APP=$OUT/PageCheck.app PORT=8377
SDK=$(xcrun --sdk iphonesimulator --show-sdk-path)
VERSION=$(xcrun --sdk iphonesimulator --show-sdk-version)
TARGET=$(uname -m)-apple-ios15.0-simulator
rm -rf "$APP" && mkdir -p "$APP/assets/cef"
xcrun --sdk iphonesimulator swiftc -sdk "$SDK" -target $TARGET -swift-version 5 -O -whole-module-optimization -parse-as-library \
  -module-name MalayCityLauncher -import-objc-header platform/ios/launcher/mc_launcher_swift.h -emit-object -o "$OUT/ui.o" \
  platform/ios/launcher/*.swift platform/ios/launcher/Bridge/*.swift platform/ios/platform/*.swift platform/ios/web/MCWebPages.swift
n=0 objects=()
for f in tools/cef_check/ios/page_app.mm source/malaycity/*/*.cpp platform/shared/microphone/*.cpp; do
  n=$((n + 1)) objects+=("$OUT/part$n.o")
  xcrun --sdk iphonesimulator clang++ -std=c++17 -target $TARGET -isysroot "$SDK" -fobjc-arc -O1 -Wall -Wextra -Isource/malaycity/include -Isource/samp/include \
    -Isource/samp/core -Iplatform/shared/include -c "$f" -o "$OUT/part$n.o"
done
xcrun --sdk iphonesimulator swiftc -sdk "$SDK" -target $TARGET "$OUT/ui.o" "${objects[@]}" -o "$APP/PageCheck" -lc++ -framework UIKit -framework WebKit
cp -R source/ui/launcher "$APP/assets/launcher"
cp -R source/ui/mcui "$APP/assets/mcui"
cp source/malaycity/cef/page/cef.js "$APP/assets/cef/"
sed -e 's/@MC_BUNDLE_ID@/com.eeykal46.pagecheck/' -e 's/@MC_VERSION@/1.0/' -e 's/@MC_BUILD@/1/' -e "s/@MC_SDK_VERSION@/$VERSION/g" \
  -e 's/@CMAKE_OSX_DEPLOYMENT_TARGET@/15.0/' -e 's/iPhoneOS/iPhoneSimulator/' -e 's/iphoneos/iphonesimulator/g' \
  -e 's#<string>MalayCity</string>#<string>PageCheck</string>#' platform/ios/app/Info.plist.in > "$APP/Info.plist"
plutil -lint "$APP/Info.plist"
codesign --force --sign - "$APP"

python3 tools/cef_check/site.py $PORT "http://localhost:$((PORT + 1))/" &
SITE=$!
trap 'kill $SITE 2>/dev/null' EXIT
RUNTIME=$(xcrun simctl list runtimes -j | python3 -c '
import json, sys
r = [x for x in json.load(sys.stdin)["runtimes"] if x.get("isAvailable") and x["identifier"].split(".")[-1].startswith("iOS")]
print(sorted(r, key=lambda x: [int(n) for n in x["version"].split(".")])[-1]["identifier"])')
status=0
for name in "$@"; do
  echo "== $name"
  type=$(xcrun simctl list devicetypes -j | python3 -c '
import json, sys
t = json.load(sys.stdin)["devicetypes"]; want = sys.argv[1]
m = [x for x in t if x["name"] == want] or [x for x in t if x["name"].startswith(want)]
print(m[-1]["identifier"] if m else "")' "$name")
  id=$(xcrun simctl create "$name" "$type" "$RUNTIME")
  xcrun simctl boot "$id"
  xcrun simctl bootstatus "$id" > /dev/null
  xcrun simctl install "$id" "$APP"
  xcrun simctl privacy "$id" grant microphone com.eeykal46.pagecheck || true
  log=$(xcrun simctl get_app_container "$id" com.eeykal46.pagecheck data)/Documents/log.txt
  for again in 0 1; do  # kali kedua: yang disimpan halaman masih ada
    rm -f "$log"
    xcrun simctl launch "$id" com.eeykal46.pagecheck -site "http://127.0.0.1:$PORT/" -again $again > /dev/null
    for i in $(seq 700); do
      if [ $((i % 20)) = 0 ] && ! grep -q "a dialog of the server opens" "$log" 2>/dev/null; then xcrun simctl io "$id" screenshot "$OUT/page.png" > /dev/null 2>&1 || true; fi
      grep -q "checks failed$" "$log" 2>/dev/null && break
      sleep 1
    done
    cat "$log" || true
    grep -q "^0 checks failed$" "$log" || status=1
    xcrun simctl terminate "$id" com.eeykal46.pagecheck || true
  done
  xcrun simctl shutdown "$id"
  xcrun simctl delete "$id"
done
exit $status
