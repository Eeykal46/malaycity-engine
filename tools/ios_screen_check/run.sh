#!/bin/bash
# Bash, tools/ios_screen_check/run.sh, macOS (Xcode + simulator iPhone / iPad, python3 dengan Pillow).
# Layout ikut skrin masing-masing (arahan user 23 Dis 2026) pada WebKit iOS SEBENAR: mcui (lapisan sebenar app) dan launcher dibuka
# dalam simulator setiap saiz iPhone + iPad, setiap keadaan diukur dalam halaman, dinilai dengan peraturan tools/layout_check.
# Kemudian satu tangkapan skrin setiap peranti: gambar "game" mesti nampak di bawah UI. Gambar kecil dicetak dalam log (base64).
# Keputusan setiap peranti dicetak sebaik dia siap (Mac Intel ~10 minit setiap peranti, Mac arm64 ~2 minit).
#
#   tools/ios_screen_check/run.sh <folder hasil> ["nama peranti" ...]
set -e
cd "$(dirname "$0")/../.."
OUT=$1
shift || { echo "usage: run.sh <out> [device ...]"; exit 2; }
mkdir -p "$OUT"
OUT=$(cd "$OUT" && pwd)
APP=com.eeykal46.screencheck
PY=${PYTHON:-python3}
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
echo "simulator runtime: $RUNTIME, $(uname -m), $(sysctl -n hw.ncpu) cores"

# wait_file <file> <seconds>
wait_file() {
  for _ in $(seq 1 "$2"); do [ -s "$1" ] && return 0; sleep 1; done
  return 1
}
# one_device <name> <with the build 154 way of showing frames: 1 / 0>
one_device() {
  local name=$1 type id data key page mode status=0
  # nama tepat dulu, kemudian yang bermula dengan nama tu (contoh "iPad Pro 13-inch (M5)")
  type=$(xcrun simctl list devicetypes -j | python3 -c '
import json, sys
t = json.load(sys.stdin)["devicetypes"]; want = sys.argv[1]
m = [x for x in t if x["name"] == want] or [x for x in t if x["name"].startswith(want)]
print(m[-1]["identifier"] if m else "")' "$name")
  [ -n "$type" ] || { echo "no simulator type for $name"; return 0; }
  id=$(xcrun simctl create "$name" "$type" "$RUNTIME") || { echo "$name cannot run $RUNTIME"; return 0; }
  key=$(echo "$name" | tr -c 'A-Za-z0-9\n' '_')
  mkdir -p "$OUT/$key/measured" "$OUT/$key/pictures"
  xcrun simctl boot "$id"
  xcrun simctl bootstatus "$id" -b > /dev/null
  echo "booted after $SECONDS s"
  xcrun simctl install "$id" "$OUT/ScreenCheck.app"
  data=$(xcrun simctl get_app_container "$id" $APP data)/Documents
  for page in game launcher; do
    xcrun simctl launch "$id" $APP -job $page > /dev/null
    if wait_file "$data/$page.json" 300; then
      cp "$data/$page.json" "$OUT/$key/measured/${key}_$page.json"
    else
      echo "FAIL $name $page: no measurement after 300 seconds"; status=1
    fi
    xcrun simctl terminate "$id" $APP 2> /dev/null || true
  done
  for mode in plain after; do
    [ $mode = plain ] || [ "$2" = 1 ] || continue
    rm -f "$data/log.txt.$mode"
    xcrun simctl launch "$id" $APP -state play -present $mode > /dev/null
    for _ in $(seq 1 60); do grep -q "state play shown" "$data/log.txt" 2> /dev/null && break; sleep 1; done
    sleep 6
    xcrun simctl io "$id" screenshot --type=png "$OUT/$key/pictures/${key}_$mode.png" > /dev/null 2>&1
    xcrun simctl terminate "$id" $APP 2> /dev/null || true
    sed 's/state play shown/state play was shown/' "$data/log.txt" > "$data/log.txt.$mode" && mv "$data/log.txt.$mode" "$data/log.txt"
  done
  # skrin muat MALAYCITY (kanvas + clip-path) dalam WebView iPhone sebenar
  xcrun simctl launch "$id" $APP -state loading > /dev/null
  for _ in $(seq 1 60); do grep -q "state loading shown" "$data/log.txt" 2> /dev/null && break; sleep 1; done
  sleep 6
  xcrun simctl io "$id" screenshot --type=png "$OUT/$key/pictures/${key}_loading.png" > /dev/null 2>&1
  xcrun simctl terminate "$id" $APP 2> /dev/null || true
  grep -v "index.html loaded\|transparent WebView" "$data/log.txt" | sed 's/^/  /' || true
  xcrun simctl shutdown "$id"
  xcrun simctl delete "$id"
  python3 tools/layout_check/layout_check.py "$OUT/$key/measured" --judge || status=1
  "$PY" tools/ios_screen_check/pictures.py "$OUT/$key/pictures" || status=1
  echo "$name done after $SECONDS s"
  return $status
}

# dua simulator serentak: but pertama setiap simulator kebanyakannya menunggu
status=0 first=1
while [ $# -gt 0 ]; do
  pids=() logs=()
  for name in "$1" "$2"; do
    [ -n "$name" ] || continue
    log=$OUT/$(echo "$name" | tr -c 'A-Za-z0-9\n' '_').log
    ( set +e; one_device "$name" $first ) > "$log" 2>&1 &
    pids+=($!) logs+=("$log")
    first=0
  done
  shift; [ $# -eq 0 ] || shift
  for i in "${!pids[@]}"; do
    wait "${pids[$i]}" || status=1
    echo "== $(basename "${logs[$i]}" .log)"
    cat "${logs[$i]}"
  done
done
exit $status
