#!/bin/bash
# Bash, tools/ios_screen_check/run.sh, macOS (Xcode + simulator iPhone / iPad, python3 dengan Pillow).
# Layout ikut skrin masing-masing (arahan user 23 Dis 2026) pada WebKit iOS SEBENAR: mcui (lapisan sebenar app) dan launcher dibuka
# dalam simulator setiap saiz iPhone + iPad, setiap keadaan diukur dalam halaman, dinilai dengan peraturan tools/layout_check.
# Kemudian satu tangkapan skrin setiap peranti: gambar "game" mesti nampak di bawah UI. Gambar kecil dicetak dalam log (base64).
#
#   tools/ios_screen_check/run.sh <folder hasil> ["nama peranti" ...]
set -e
cd "$(dirname "$0")/../.."
OUT=$1
shift || { echo "usage: run.sh <out> [device ...]"; exit 2; }
mkdir -p "$OUT/measured" "$OUT/pictures"
OUT=$(cd "$OUT" && pwd)
APP=com.eeykal46.screencheck
if [ $# -eq 0 ]; then
  set -- "iPhone SE (3rd generation)" "iPhone 13 mini" "iPhone 16e" "iPhone 17 Pro" "iPhone Air" "iPhone 17 Pro Max" "iPad mini (A17 Pro)" \
    "iPad Pro 13-inch"
fi
python3 tools/layout_check/layout_check.py "$OUT/job.json" --export
tools/ios_screen_check/build.sh "$OUT" "$OUT/job.json"

RUNTIME=$(xcrun simctl list runtimes -j | python3 -c '
import json, sys
r = [x for x in json.load(sys.stdin)["runtimes"] if x.get("isAvailable") and x["identifier"].split(".")[-1].startswith("iOS")]
print(sorted(r, key=lambda x: [int(n) for n in x["version"].split(".")])[-1]["identifier"])')
echo "simulator runtime: $RUNTIME"

# wait_file <file> <seconds>
wait_file() {
  for _ in $(seq 1 "$2"); do [ -s "$1" ] && return 0; sleep 1; done
  return 1
}
status=0
for NAME in "$@"; do
  # nama tepat dulu, kemudian yang bermula dengan nama tu (contoh "iPad Pro 13-inch (M5)")
  TYPE=$(xcrun simctl list devicetypes -j | python3 -c '
import json, sys
t = json.load(sys.stdin)["devicetypes"]; want = sys.argv[1]
m = [x for x in t if x["name"] == want] or [x for x in t if x["name"].startswith(want)]
print(m[-1]["identifier"] if m else "")' "$NAME")
  [ -n "$TYPE" ] || { echo "no simulator type for $NAME"; continue; }
  ID=$(xcrun simctl create "$NAME" "$TYPE" "$RUNTIME") || { echo "$NAME cannot run $RUNTIME"; continue; }
  echo "== $NAME"
  xcrun simctl boot "$ID"
  xcrun simctl bootstatus "$ID" -b > /dev/null
  xcrun simctl install "$ID" "$OUT/ScreenCheck.app"
  DATA=$(xcrun simctl get_app_container "$ID" $APP data)/Documents
  KEY=$(echo "$NAME" | tr -c 'A-Za-z0-9\n' '_')
  for PAGE in game launcher; do
    xcrun simctl launch "$ID" $APP -job $PAGE > /dev/null
    if wait_file "$DATA/$PAGE.json" 120; then
      cp "$DATA/$PAGE.json" "$OUT/measured/${KEY}_$PAGE.json"
    else
      echo "FAIL $NAME $PAGE: no measurement after 120 seconds"; status=1
    fi
    xcrun simctl terminate "$ID" $APP 2> /dev/null || true
  done
  for MODE in plain after; do
    xcrun simctl launch "$ID" $APP -state play -present $MODE > /dev/null
    sleep 7
    xcrun simctl io "$ID" screenshot --type=png "$OUT/pictures/${KEY}_$MODE.png" > /dev/null 2>&1
    xcrun simctl terminate "$ID" $APP 2> /dev/null || true
  done
  sed 's/^/  /' "$DATA/log.txt" || true
  xcrun simctl shutdown "$ID"
  xcrun simctl delete "$ID"
done
echo "== measurements"
python3 tools/layout_check/layout_check.py "$OUT/measured" --judge || status=1
echo "== pictures"
"${PYTHON:-python3}" tools/ios_screen_check/pictures.py "$OUT/pictures" || status=1
exit $status
