#!/bin/bash
# cc1.sh LANG FILE: uji compile satu unit untuk arm64, clang moden, char bertanda (ABI Apple).
# Guna: python3 units_nopatch.py > units.cmake (lihat skrip), kemudian untuk setiap baris "LANG FAIL":
#   while IFS= read -r l; do ./cc1.sh "${l%% *}" "${l#* }"; done < files.txt
R=${R:-$(cd "$(dirname "$0")/../../game/gtasa-android-matching" && pwd)}
NDK=${NDK:-/home/claude/android-sdk/ndk/26.2.11394342/toolchains/llvm/prebuilt/linux-x86_64/bin}
L=$1; F=$2
INC=(-I"$R/src" -I"$R/src/OSWrapper" -I"$R/src/OSWrapper/OS_AND/BUILD/jnilibs" -I"$R/thirdparty/nvidia-tegra"
     -I"$R/thirdparty" -I"$R/thirdparty/jpeg-6b" -I"$R/thirdparty/zlib-1.1.3" -I"$R/thirdparty/libpng-1.6.34"
     -I"$R/thirdparty/mpg123-1.13.3/Mobile" -iquote "$(dirname "$F")")
COMMON=(--target=aarch64-linux-android24 -fsigned-char -fno-strict-aliasing -fno-math-errno -w -DPNG_ARM_NEON_OPT=0 -c -o /dev/null)
if [ "$L" = CXX ]; then
  out=$("$NDK/clang++" -x c++ -std=gnu++14 "${COMMON[@]}" "${INC[@]}" "$F" 2>&1)
else
  out=$("$NDK/clang" -x c -std=gnu99 "${COMMON[@]}" "${INC[@]}" "$F" 2>&1)
fi
if [ $? -ne 0 ]; then echo "GAGAL $F"; echo "$out" | grep -E "error:" | head -5; fi
