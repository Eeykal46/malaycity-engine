#!/bin/bash
# Bash, tools/audio_out_check/run.sh <folder build>, Linux: bina + jalankan audio_out_check dan sound_device_check (lihat .cpp setiap satu).
# Perlu submodule GTA dan deps/SDL2 (header sahaja).
set -e
cd "$(dirname "$0")/../.."
OUT=$1
[ -n "$OUT" ] || { echo "usage: run.sh <build folder>"; exit 2; }
G=game/gtasa-android-matching
O=$G/thirdparty/openal-soft-1.15.1
OPENAL="-std=gnu11 -O1 -g -w -ffinite-math-only -Iplatform/shared/openal -Iplatform/shared/include -Ideps/SDL2/include -I$O
  -I$O/OpenAL32/Include -I$O/include -I$G/src/OSWrapper -I$G/src/OSWrapper/OAL/Soft/Include"

mkdir -p "$OUT/stream"
gcc $OPENAL -c tools/audio_out_check/openal_memory.c -o "$OUT/stream/openal_memory.o"
g++ -std=gnu++14 -O1 -g -Wall -funsigned-char -fno-rtti -fno-exceptions -Isource/samp/include -I$G/src -c source/samp/game_mobile/audio_out.cpp \
  -o "$OUT/stream/audio_out.o"
g++ -std=gnu++17 -O1 -g -Wall -c tools/audio_out_check/audio_out_check.cpp -o "$OUT/stream/audio_out_check.o"
g++ -o "$OUT/audio_out_check" "$OUT"/stream/*.o -lpthread -lm -ldl
"$OUT/audio_out_check"

# OpenAL Soft membaca konteks dan sumber tanpa kunci (reka bentuknya sendiri): yang itu sahaja didiamkan, bukan alc_sdl.c
printf 'race:aluMixData\nrace:GetSourceiv\nrace:CompExchangePtr\nrace:ExchangeInt\n' > "$OUT/openal_own.txt"
for kind in plain thread; do
  mkdir -p "$OUT/$kind"
  FLAGS=
  [ $kind = plain ] || FLAGS=-fsanitize=thread
  gcc $OPENAL $FLAGS -c platform/shared/openal/openal_sdl.c -o "$OUT/$kind/openal_sdl.o"
  g++ -std=gnu++17 -O1 -g -Wall $FLAGS -Iplatform/shared/include -Ideps/SDL2/include -c tools/audio_out_check/sound_device_check.cpp \
    -o "$OUT/$kind/sound_device_check.o"
  g++ $FLAGS -o "$OUT/$kind/sound_device_check" "$OUT/$kind"/*.o -lpthread -lm -ldl
  echo "=== sound_device_check ($kind)"
  TSAN_OPTIONS="suppressions=$OUT/openal_own.txt" setarch -R "$OUT/$kind/sound_device_check"
done
