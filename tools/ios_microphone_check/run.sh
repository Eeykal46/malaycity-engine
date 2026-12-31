#!/bin/bash
# Bash, tools/ios_microphone_check/run.sh, macOS (Xcode + simulator iPhone). Bina app.m + fail mikrofon SEBENAR app, benarkan mikrofon,
# jalankan dalam satu simulator dan cetak lognya. Workflow "iOS microphone". Keluar 1 kalau gagal.
#
#   tools/ios_microphone_check/run.sh <folder hasil> [nama peranti]
set -e
cd "$(dirname "$0")/../.."
OUT=$1 NAME=${2:-iPhone 16e} ID=com.eeykal46.microphonecheck
mkdir -p "$OUT/MicrophoneCheck.app"
APP=$OUT/MicrophoneCheck.app
SDK=$(xcrun --sdk iphonesimulator --show-sdk-path)
TARGET=$(uname -m)-apple-ios15.0-simulator
xcrun --sdk iphonesimulator swiftc -sdk "$SDK" -target "$TARGET" -swift-version 5 -O -whole-module-optimization -parse-as-library \
  -module-name MalayCityLauncher -import-objc-header platform/ios/launcher/mc_launcher_swift.h -emit-object -o "$OUT/swift.o" \
  platform/ios/platform/MCMicrophone.swift platform/ios/platform/MCAudioSession.swift tools/ios_microphone_check/log.swift
for part in mc_microphone mc_microphone_test; do
  xcrun --sdk iphonesimulator clang++ -target "$TARGET" -isysroot "$SDK" -std=c++17 -O1 -Wall -Iplatform/shared/include \
    -c "platform/shared/microphone/$part.cpp" -o "$OUT/$part.o"
done
xcrun --sdk iphonesimulator clang -target "$TARGET" -isysroot "$SDK" -fobjc-arc -O1 -Wall -Iplatform/shared/include \
  -c tools/ios_microphone_check/app.m -o "$OUT/app.o"
xcrun --sdk iphonesimulator swiftc -sdk "$SDK" -target "$TARGET" "$OUT/swift.o" "$OUT/mc_microphone.o" "$OUT/mc_microphone_test.o" "$OUT/app.o" -o "$APP/MicrophoneCheck" \
  -framework UIKit -framework AVFoundation -framework AudioToolbox -framework QuartzCore -lc++
sed -e "s/@MC_BUNDLE_ID@/$ID/" -e 's/@MC_VERSION@/1.0/' -e 's/@MC_BUILD@/1/' -e "s/@MC_SDK_VERSION@/$(xcrun --sdk iphonesimulator --show-sdk-version)/g" \
  -e 's/@CMAKE_OSX_DEPLOYMENT_TARGET@/15.0/' -e 's/iPhoneOS/iPhoneSimulator/' -e 's/iphoneos/iphonesimulator/g' \
  -e 's#<string>MalayCity</string>#<string>MicrophoneCheck</string>#' platform/ios/app/Info.plist.in > "$APP/Info.plist"
plutil -lint "$APP/Info.plist"
codesign --force --sign - "$APP"

RUNTIME=$(xcrun simctl list runtimes -j | python3 -c '
import json, sys
r = [x for x in json.load(sys.stdin)["runtimes"] if x.get("isAvailable") and x["identifier"].split(".")[-1].startswith("iOS")]
print(sorted(r, key=lambda x: [int(n) for n in x["version"].split(".")])[-1]["identifier"])')
SIM=$(xcrun simctl create "Microphone check" "$NAME" "$RUNTIME")
trap 'xcrun simctl shutdown "$SIM" 2> /dev/null; xcrun simctl delete "$SIM"' EXIT
xcrun simctl boot "$SIM"
xcrun simctl bootstatus "$SIM" -b > /dev/null
echo "$NAME, $RUNTIME, $(uname -m), booted after $SECONDS s; sound devices of the Mac:"
system_profiler SPAudioDataType | sed -n 's/^        \([^ ].*\):$/  \1/p'
xcrun simctl install "$SIM" "$APP"
xcrun simctl privacy "$SIM" grant microphone $ID
LOG=$(xcrun simctl get_app_container "$SIM" $ID data)/Documents/log.txt
xcrun simctl launch "$SIM" $ID
for _ in $(seq 1 90); do grep -q RESULT "$LOG" 2> /dev/null && break; sleep 1; done
cat "$LOG" || true
if ! grep -q RESULT "$LOG"; then
  echo "no result after 90 seconds"
  find ~/Library/Logs/DiagnosticReports -name "MicrophoneCheck*" -newer "$APP/Info.plist" -exec head -c 6000 {} \; 2> /dev/null || true
fi
grep -q "RESULT ok" "$LOG"
