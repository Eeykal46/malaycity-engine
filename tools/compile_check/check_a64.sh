#!/bin/bash
# Bash, tools/compile_check/check_a64.sh, Linux x86_64 (clang 14+).
# Semak sintaks satu fail C++ untuk aarch64 (LP64, macam iOS arm64) tanpa SDK iOS atau NDK: clang --target=aarch64
# dengan header hos x86_64 (glibc + libstdc++), __WORDSIZE dipaksa 64. Flag ABI sama dengan build iOS (char tak
# bertanda, tanpa RTTI/exception, mc_game_compat.h). Untuk semak kod source/samp/game_mobile dan salinan GTA bertampal
# (source/doors) sebelum push; build sebenar tetap CI (iOS SDK).
#
#   tools/compile_check/check_a64.sh <fail.cpp> [flag lain, contoh -iquote <folder asal> -include source/doors/mc_doors.h]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
R=$REPO/game/gtasa-android-matching
FAKE=${TMPDIR:-/tmp}/check_a64_inc
mkdir -p "$FAKE/gnu" "$FAKE/bits"
# ditulis sekali sahaja, lewat mv: dua semakan serentak tak boleh nampak fail separuh siap
put() { [ -f "$1" ] && [ "$(cat "$1")" = "$2" ] || { printf '%s\n' "$2" > "$1.$$" && mv -f "$1.$$" "$1"; }; }
put "$FAKE/gnu/stubs-32.h" ""
put "$FAKE/bits/wordsize.h" "#define __WORDSIZE 64
#define __WORDSIZE_TIME64_COMPAT32 1
#define __SYSCALL_WORDSIZE 64"
# pthread: susun atur 64-bit x86_64 (saiz sama LP64), tanpa atribut regparm i386
put "$FAKE/bits/pthreadtypes-arch.h" "#define __x86_64__ 1
#include_next <bits/pthreadtypes-arch.h>
#undef __x86_64__"
CXXV=$(ls /usr/include/c++ | sort -V | tail -1)
exec clang++ --target=aarch64-linux-gnu -nostdinc++ \
  -isystem "$FAKE" -isystem "/usr/include/x86_64-linux-gnu/c++/$CXXV" -isystem "/usr/include/c++/$CXXV" \
  -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include \
  -std=gnu++14 -fsyntax-only -funsigned-char -fno-strict-aliasing -fno-rtti -fno-exceptions -w \
  -include "$REPO/platform/shared/include/mc_game_compat.h" -DPNG_ARM_NEON_OPT=0 -DGLES_SILENCE_DEPRECATION \
  -I"$REPO/platform/ios/include" -I"$REPO/platform/shared/ndk" -I"$R/src" -I"$R/src/OSWrapper" -I"$R/src/OSWrapper/OS_AND/BUILD/jnilibs" \
  -I"$R/thirdparty/nvidia-tegra" -I"$R/thirdparty" -I"$R/thirdparty/jpeg-6b" -I"$R/thirdparty/zlib-1.1.3" \
  -I"$R/thirdparty/libpng-1.6.34" -I"$R/thirdparty/mpg123-1.13.3/Mobile" \
  -I"$REPO/source/samp/include" -I"$REPO/source/doors" -I"$REPO/platform/shared/include" "$@"
