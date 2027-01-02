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
"$adb" shell pm grant com.eeykal46.pagecheck android.permission.RECORD_AUDIO
"$adb" reverse tcp:8377 tcp:8377 > /dev/null  # 127.0.0.1 dan localhost dalam telefon = mesin ni: laman selamat, boleh meminta mikrofon
status=0
for again in "" "-e again 1"; do  # kali kedua: yang disimpan halaman masih ada
  log=$out/log${again:+2}.txt
  "$adb" logcat -c
  # -w: tanpanya ujian tak boleh membaca kotak dan senarai Android (UiAutomation)
  # shellcheck disable=SC2086
  "$adb" shell am instrument -w -e site http://10.0.2.2:8377/ -e safe http://127.0.0.1:8377/ $again com.eeykal46.pagecheck/com.eeykal46.malaycity.game.PageTest < /dev/null &
  for i in $(seq 260); do
    "$adb" logcat -d -v raw -s PAGECHECK > "$log"
    grep -q "checks failed$" "$log" && break
    if [ "$i" = 12 ]; then "$adb" exec-out screencap -p > "$out/page.png"; fi
    sleep 1
  done
  cat "$log"
  grep -q "^0 checks failed$" "$log" || status=1
  "$adb" shell am force-stop com.eeykal46.pagecheck
done
"$adb" logcat -d -b crash -v brief | tail -40
exit $status
