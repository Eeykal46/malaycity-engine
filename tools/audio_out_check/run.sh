#!/bin/bash
# Bash, tools/audio_out_check/run.sh <folder build>, Linux: bina + jalankan audio_out_check (lihat .cpp). Perlu submodule GTA.
set -e
cd "$(dirname "$0")/../.."
OUT=$1
[ -n "$OUT" ] || { echo "usage: run.sh <build folder>"; exit 2; }
mkdir -p "$OUT"
G=game/gtasa-android-matching
O=$G/thirdparty/openal-soft-1.15.1
cc -std=gnu11 -O1 -g -w -ffinite-math-only -Iplatform/shared/openal -Iplatform/shared/include -I$O -I$O/OpenAL32/Include \
  -I$O/include -I$G/src/OSWrapper -I$G/src/OSWrapper/OAL/Soft/Include -c tools/audio_out_check/openal_memory.c \
  -o "$OUT/openal_memory.o"
c++ -std=gnu++14 -O1 -g -Wall -funsigned-char -fno-rtti -fno-exceptions -Isource/samp/include -I$G/src -c source/samp/game_mobile/audio_out.cpp \
  -o "$OUT/audio_out.o"
c++ -std=gnu++17 -O1 -g -Wall -c tools/audio_out_check/audio_out_check.cpp -o "$OUT/audio_out_check.o"
c++ -o "$OUT/audio_out_check" "$OUT"/*.o -lpthread -lm -ldl
"$OUT/audio_out_check"
