#!/bin/bash
# Bash, tools/compile_check/check_a64.sh, Linux x86_64 (clang 14+).
# Semak sintaks satu fail C++ untuk aarch64 (LP64, macam iOS arm64) tanpa SDK iOS atau NDK: clang --target=aarch64
# dengan header hos x86_64 (glibc + libstdc++), __WORDSIZE dipaksa 64. Flag ABI sama dengan build iOS (char tak
# bertanda, tanpa RTTI/exception, mc_ios_compat.h). Untuk semak kod mc/samp/game_mobile dan salinan GTA bertampal
# (mc/doors) sebelum push; build sebenar tetap CI (iOS SDK).
#
#   tools/compile_check/check_a64.sh <fail.cpp> [flag lain, contoh -iquote <folder asal> -include mc/doors/mc_doors.h]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
R=$REPO/game/gtasa-android-matching
FAKE=${TMPDIR:-/tmp}/check_a64_inc
mkdir -p "$FAKE/gnu" "$FAKE/bits"
: > "$FAKE/gnu/stubs-32.h"
printf '#define __WORDSIZE 64\n#define __WORDSIZE_TIME64_COMPAT32 1\n#define __SYSCALL_WORDSIZE 64\n' > "$FAKE/bits/wordsize.h"
# pthread: susun atur 64-bit x86_64 (saiz sama LP64), tanpa atribut regparm i386
printf '#define __x86_64__ 1\n#include_next <bits/pthreadtypes-arch.h>\n#undef __x86_64__\n' > "$FAKE/bits/pthreadtypes-arch.h"
CXXV=$(ls /usr/include/c++ | sort -V | tail -1)
exec clang++ --target=aarch64-linux-gnu -nostdinc++ \
  -isystem "$FAKE" -isystem "/usr/include/x86_64-linux-gnu/c++/$CXXV" -isystem "/usr/include/c++/$CXXV" \
  -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include \
  -std=gnu++14 -fsyntax-only -funsigned-char -fno-strict-aliasing -fno-rtti -fno-exceptions -w \
  -include "$REPO/platform/ios/include/mc_ios_compat.h" -DPNG_ARM_NEON_OPT=0 -DGLES_SILENCE_DEPRECATION \
  -I"$REPO/platform/ios/include" -I"$R/src" -I"$R/src/OSWrapper" -I"$R/src/OSWrapper/OS_AND/BUILD/jnilibs" \
  -I"$R/thirdparty/nvidia-tegra" -I"$R/thirdparty" -I"$R/thirdparty/jpeg-6b" -I"$R/thirdparty/zlib-1.1.3" \
  -I"$R/thirdparty/libpng-1.6.34" -I"$R/thirdparty/mpg123-1.13.3/Mobile" \
  -I"$REPO/mc/samp/include" -I"$REPO/mc/doors" -I"$REPO/platform/shared/include" "$@"
