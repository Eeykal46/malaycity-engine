#!/bin/bash
# Bash, tools/ios_screen_check/build.sh, macOS (Xcode). Bina ScreenCheck.app untuk simulator iPhone: screen_app.m + fail Swift
# SEBENAR app (lapisan mcui, launcher, mikrofon) + halaman sebenar. Tiada enjin GTA, tiada data game. Dipanggil oleh run.sh.
#
#   tools/ios_screen_check/build.sh <folder hasil> <job.json>
set -e
cd "$(dirname "$0")/../.."
OUT=$1
JOB=$2
APP=$OUT/ScreenCheck.app
SDK=$(xcrun --sdk iphonesimulator --show-sdk-path)
VERSION=$(xcrun --sdk iphonesimulator --show-sdk-version)
TARGET=$(uname -m)-apple-ios15.0-simulator  # simulator jalan pada CPU Mac sendiri (arm64 atau Intel x86_64)
rm -rf "$APP" && mkdir -p "$APP/assets"
xcrun --sdk iphonesimulator swiftc -sdk "$SDK" -target $TARGET -swift-version 5 -O -whole-module-optimization -parse-as-library \
  -module-name MalayCityLauncher -import-objc-header platform/ios/launcher/mc_launcher_swift.h -emit-object -o "$OUT/ui.o" \
  platform/ios/launcher/*.swift platform/ios/launcher/Bridge/*.swift platform/ios/platform/*.swift
for f in platform/shared/microphone/*.cpp; do  # tab Voice launcher
  xcrun --sdk iphonesimulator clang++ -std=c++17 -target $TARGET -isysroot "$SDK" -O1 -Iplatform/shared/include -c "$f" -o "$OUT/$(basename "$f" .cpp).o"
done
xcrun --sdk iphonesimulator clang -target $TARGET -isysroot "$SDK" -fobjc-arc -O1 -Wno-deprecated-declarations \
  -DGLES_SILENCE_DEPRECATION -c tools/ios_screen_check/screen_app.m -o "$OUT/screen_app.o"
xcrun --sdk iphonesimulator swiftc -sdk "$SDK" -target $TARGET "$OUT"/*.o -o "$APP/ScreenCheck" -lc++ \
  -framework UIKit -framework WebKit -framework OpenGLES -framework QuartzCore
cp -R source/ui/launcher "$APP/assets/launcher"
cp -R source/ui/mcui "$APP/assets/mcui"
mkdir -p "$APP/assets/shared" && cp platform/shared/launcher/*.js "$APP/assets/shared/"
cp "$JOB" "$APP/job.json"
# Info.plist sama dengan app sebenar (orientasi, skrin penuh, keluarga peranti), nama dan platform simulator
sed -e 's/@MC_BUNDLE_ID@/com.eeykal46.screencheck/' -e 's/@MC_VERSION@/1.0/' -e 's/@MC_BUILD@/1/' -e "s/@MC_SDK_VERSION@/$VERSION/g" \
  -e 's/@CMAKE_OSX_DEPLOYMENT_TARGET@/15.0/' -e 's/iPhoneOS/iPhoneSimulator/' -e 's/iphoneos/iphonesimulator/g' \
  -e 's#<string>MalayCity</string>#<string>ScreenCheck</string>#' platform/ios/app/Info.plist.in > "$APP/Info.plist"
plutil -lint "$APP/Info.plist"
codesign --force --sign - "$APP"
echo "built $APP"
