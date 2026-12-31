#!/bin/bash
# Bash, tools/png_check/run.sh <folder build> [fail.png ...], Linux: bina + jalankan png_check (lihat .cpp). Perlu submodule GTA.
set -e
cd "$(dirname "$0")/../.."
OUT=$1
shift || { echo "usage: run.sh <build folder> [picture.png ...]"; exit 2; }
G=$PWD/game/gtasa-android-matching
PNG=RWMBR/SDK/tool/png/rtpng.cpp
mkdir -p "$OUT/lib"
OUT=$(cd "$OUT" && pwd)
FLAGS="-std=gnu++14 -O1 -g -funsigned-char -fno-strict-aliasing -w -include tools/gta_harness/native.h -Iplatform/ios/include -Iplatform/shared/ndk
  -I$G/src -I$G/src/OSWrapper -I$G/src/OSWrapper/OS_AND/BUILD/jnilibs -I$G/thirdparty/nvidia-tegra -I$G/thirdparty -Iplatform/shared/include"
cp "$G/src/$PNG" "$OUT/rtpng.cpp"
patch -s -p1 "$OUT/rtpng.cpp" "source/doors/$PNG.patch"
clang++ -x c++ $FLAGS -iquote "$G/src/$(dirname $PNG)" -c "$OUT/rtpng.cpp" -o "$OUT/rtpng.o"
clang++ $FLAGS -c tools/png_check/png_check.cpp -o "$OUT/png_check.o"
for f in "$G"/thirdparty/libpng-1.6.34/*.c "$G"/thirdparty/zlib-1.1.3/*.c; do
  case $f in */example.c|*/minigzip.c|*/maketree.c|*/gz*.c) continue;; esac
  clang -O1 -w -DPNG_ARM_NEON_OPT=0 -I"$G/thirdparty/zlib-1.1.3" -I"$G/thirdparty/libpng-1.6.34" -c "$f" -o "$OUT/lib/$(basename "$f" .c).o"
done
clang++ -o "$OUT/png_check" "$OUT/png_check.o" "$OUT/rtpng.o" "$OUT"/lib/*.o -lm
cd "$OUT" && ./png_check "$@"
