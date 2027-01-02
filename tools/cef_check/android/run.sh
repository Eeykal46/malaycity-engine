#!/usr/bin/env bash
# bash, tools/cef_check/android/run.sh: halaman CEF pada WebView Android sebenar, dalam emulator yang sudah hidup (tools/android_screen_check/emulator.sh).
#   tools/cef_check/android/run.sh <folder hasil> [pagecheck.apk yang sudah dibina]
# Tanpa APK: bina sahaja dahulu (Gradle platform/android).
set -euo pipefail
cd "$(dirname "$0")/../../.."
mkdir -p "$1"
out=$(cd "$1" && pwd) apk=${2:-}
if [ -z "$apk" ]; then
  platform/android/gradlew --no-daemon -q -p tools/cef_check/android assembleDebug
  cp tools/cef_check/android/build/outputs/apk/debug/*.apk "$out/pagecheck.apk"
  exit 0
fi
adb=${ANDROID_HOME:?}/platform-tools/adb
python3 tools/cef_check/site.py 8377 http://10.0.2.2:8378/ &
trap 'kill %1' EXIT
"$adb" install -r "$apk" > /dev/null
"$adb" logcat -c
"$adb" shell am start -W -n com.eeykal46.pagecheck/com.eeykal46.malaycity.game.GameActivity --es site http://10.0.2.2:8377/ > /dev/null
for i in $(seq 200); do
  "$adb" logcat -d -v raw -s PAGECHECK > "$out/log.txt"
  grep -q "checks failed$" "$out/log.txt" && break
  if [ "$i" = 12 ]; then "$adb" exec-out screencap -p > "$out/page.png"; fi
  sleep 1
done
cat "$out/log.txt"
"$adb" logcat -d -b crash -v brief | tail -40
grep -q "^0 checks failed$" "$out/log.txt"
