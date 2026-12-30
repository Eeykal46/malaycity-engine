#!/usr/bin/env bash
# bash, tools/android_check/old_phone.sh: telefon paling lama yang disokong, tanpa telefon. Fail sistem Android 5.0 (API 21) ARM yang sebenar
# dijalankan dengan qemu-user:
#   1. libmalaycity.so app dimuat penuh: fungsi yang tiada dalam Android 5.0 = app tak boleh dibuka langsung di telefon tu
#   2. pengendali crash sebenar: enam cara crash (alamat rosak, lompat ke NULL, abort, tindanan penuh, thread lain, tindanan rosak), setiap
#      satu mesti tinggalkan crash.txt dengan nama fungsi yang betul
#   tools/android_check/old_phone.sh <arm64-v8a | armeabi-v7a> <libmalaycity.so, "" = langkah 2 sahaja> <folder kerja>
# Perlu: ANDROID_HOME (dengan NDK 27.3.13750724 + cmdline-tools), qemu-user, debugfs (e2fsprogs).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$here/../..
abi=$1 library=$2 out=$3
bin=${ANDROID_HOME:?}/ndk/27.3.13750724/toolchains/llvm/prebuilt/linux-x86_64/bin
if [ "$abi" = arm64-v8a ]; then lib=lib64 linker=linker64 target=aarch64-linux-android21 qemu=qemu-aarch64
else lib=lib linker=linker target=armv7a-linux-androideabi21 qemu=qemu-arm; fi
mkdir -p "$out/system" && out=$(cd "$out" && pwd)

if [ ! -e "$out/system/bin/$linker" ]; then
  yes | "$ANDROID_HOME/cmdline-tools/latest/bin/sdkmanager" --install "system-images;android-21;default;$abi" > /dev/null || true
  image=$ANDROID_HOME/system-images/android-21/default/$abi/system.img
  for folder in bin "$lib"; do debugfs -R "rdump /$folder $out/system" "$image" > /dev/null 2>&1; done
  test -e "$out/system/bin/$linker" || { echo "no Android 5.0 system files"; exit 1; }
fi
run() { "$qemu" -L "$out" -E LD_LIBRARY_PATH="$out/system/$lib" "$@"; }

"$bin/$target-clang" "$here/old_phone/main.c" -o "$out/main" -ldl
if [ -n "$library" ]; then
  text=$(run "$out/main" "$(realpath "$library")" 2>/dev/null) || { echo "FAIL $abi on Android 5.0: $text"; exit 1; }
  echo "PASS $abi on Android 5.0: $text"
fi

echo '{ global: run_case; local: *; };' > "$out/crash.map"
"$bin/$target-clang" -O2 -g -funwind-tables -fPIC -shared -std=gnu11 -Wall -I"$repo/platform/shared/include" -I"$repo/source/samp/include" \
  "$here/old_phone/crash_cases.c" "$repo/platform/shared/system/mc_log.c" "$repo/platform/shared/system/mc_crash_posix.c" \
  "$repo/platform/android/cpp/mc_android_crash.c" \
  -o "$out/libmalaycity.so" -Wl,--version-script="$out/crash.map" -Wl,-Bsymbolic -ldl -llog
"$bin/llvm-strip" --strip-debug "$out/libmalaycity.so"
failed=0
expect=("read_bad middle_step outer_step" "jumps_to_null" "gives_up" "never_ends" "read_bad middle_step outer_step other_thread" "breaks_the_stack")
name=("bad address" "jump to NULL" "abort" "stack overflow" "another thread" "broken stack")
for kind in 0 1 2 3 4 5; do
  rm -rf "$out/case" && mkdir "$out/case"
  (run "$out/main" "$out/libmalaycity.so" "$out/case" "$kind" > /dev/null 2>&1) 2>/dev/null || true
  ok=1
  grep -q "crash reports: function names exact" -a "$out/case/log.txt" || ok=0
  grep -q "end of crash" "$out/case/crash.txt" 2>/dev/null || ok=0
  at=0  # nama fungsi mesti ada, ikut susunan panggilan
  for f in ${expect[$kind]}; do
    line=$(grep -n -m1 " $f + " "$out/case/crash.txt" 2>/dev/null | cut -d: -f1)
    if [ -z "$line" ] || [ "$line" -le "$at" ]; then ok=0; else at=$line; fi
  done
  if [ $ok = 1 ]; then echo "PASS $abi crash report, ${name[$kind]}: ${expect[$kind]}"
  else echo "FAIL $abi crash report, ${name[$kind]}"; failed=1; cat -v "$out/case/log.txt" | tail -30; fi
done
exit $failed
