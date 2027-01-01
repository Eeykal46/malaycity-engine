#!/bin/bash
# Bash, tools/net_test/build.sh, Linux x86-64 atau arm64 (g++, gcc).
# Bina client ujian tanpa GTA (teras SA-MP + game palsu + RakNet + pustaka vendor) ke build/samp_test. Dipakai CI
# (samp_test.yml) dan mesin pembangun; objek dalam build/ dipakai semula oleh offline_checks.sh.
#
#   [SANITIZE=thread|address] [CC=... CXX=...] tools/net_test/build.sh
set -eo pipefail
cd "$(dirname "$0")/../.."
mkdir -p build
export SAN= CC=${CC:-gcc} CXX=${CXX:-g++}
if [ -n "${SANITIZE:-}" ]; then SAN="-g -fsanitize=$SANITIZE"; fi
JOBS=$(nproc)
# RakNet -DNDEBUG macam build telefon
ls source/samp/vendor/raknet/*.cpp source/samp/vendor/raknet/SAMP/*.cpp | xargs -P"$JOBS" -I{} sh -c \
  '$CXX -std=gnu++17 -O1 $SAN -funsigned-char -Wno-psabi -w -DNDEBUG -Isource/samp/vendor/compat -Isource/samp/vendor/raknet \
     -c "{}" -o "build/rk_$(echo "{}" | tr / _).o"'
# teras: gnu++14, macam app (Android, iOS, PC); yang hanya ada dalam C++17 mesti gagal di sini juga
ls source/samp/core/*.cpp tools/net_test/*.cpp | xargs -P"$JOBS" -I{} sh -c \
  'case "{}" in source/*) std=gnu++14 ;; *) std=gnu++17 ;; esac; $CXX -std=$std -O1 $SAN -funsigned-char -Wno-psabi -Wall -Wno-format-truncation -Isource/samp/include -Isource/samp/core \
     -Isource/samp/vendor/raknet -Isource/samp/vendor/compat -Isource/samp/vendor/sampvoice/include -Isource/samp/vendor/sampvoice/compat \
     -c "{}" -o "build/mc_$(basename "{}" .cpp).o"'
# penyahkod Ogg Vorbis audio stream (S17b)
$CC -std=gnu11 -O1 $SAN -w -Isource/samp/vendor/xiph/include -c source/samp/vendor/xiph/mc_vorbis.c -o build/vorbis.o
# TLS lagu https:// (S19c)
ls source/samp/vendor/mbedtls/mc_tls.c source/samp/vendor/mbedtls/src/*.c | xargs -P"$JOBS" -I{} sh -c \
  '$CC -std=gnu11 -O1 $SAN -w -Isource/samp/vendor/mbedtls/include -Isource/samp/vendor/mbedtls/src \
     -c "{}" -o "build/tls_$(basename "{}" .c).o"'
# voice chat (M4): teras SampVoice Plus, opus, rnnoise (flag sama dengan platform/shared/cmake/engine.cmake)
ls source/samp/vendor/sampvoice/src/*.cpp | xargs -P"$JOBS" -I{} sh -c \
  '$CXX -std=c++20 -O1 $SAN -Wno-psabi -w -Drnnoise_init=mc_rnnoise_restart -Isource/samp/vendor/sampvoice/include -Isource/samp/vendor/sampvoice/compat -Isource/samp/vendor/sampvoice/src \
     -Isource/samp/vendor/opus/include -Isource/samp/vendor/rnnoise/include -c "{}" -o "build/sv_$(basename "{}" .cpp).o"'
find source/samp/vendor/opus -name '*.c' | xargs -P"$JOBS" -I{} sh -c \
  '$CC -std=gnu11 -O2 $SAN -w -DHAVE_CONFIG_H -Isource/samp/vendor/opus -Isource/samp/vendor/opus/include -Isource/samp/vendor/opus/celt \
     -Isource/samp/vendor/opus/silk -Isource/samp/vendor/opus/silk/float -c "{}" -o "build/opus_$(basename "{}" .c).o"'
ls source/samp/vendor/rnnoise/src/*.c source/samp/vendor/sampvoice/compat/rnnoise_restart.c | grep -v /denoise.c | xargs -P"$JOBS" -I{} sh -c \
  '$CC -std=gnu11 -O2 $SAN -w -Dcompute_rnn=svplus_rnnoise_compute_rnn -D_USE_MATH_DEFINES -Isource/samp/vendor/rnnoise/include \
     -Isource/samp/vendor/rnnoise/src -c "{}" -o "build/rnn_$(basename "{}" .c).o"'
$CXX $SAN -o build/samp_test build/*.o -lpthread -ldl
ls -l build/samp_test
