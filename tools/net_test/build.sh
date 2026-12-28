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
ls mc/samp/vendor/raknet/*.cpp mc/samp/vendor/raknet/SAMP/*.cpp | xargs -P"$JOBS" -I{} sh -c \
  '$CXX -std=gnu++17 -O1 $SAN -funsigned-char -Wno-psabi -w -DNDEBUG -Imc/samp/vendor/compat -Imc/samp/vendor/raknet \
     -c "{}" -o "build/rk_$(echo "{}" | tr / _).o"'
ls mc/samp/core/*.cpp tools/net_test/*.cpp | xargs -P"$JOBS" -I{} sh -c \
  '$CXX -std=gnu++17 -O1 $SAN -funsigned-char -Wno-psabi -Wall -Wno-format-truncation -Imc/samp/include -Imc/samp/core \
     -Imc/samp/vendor/raknet -Imc/samp/vendor/compat -Imc/samp/vendor/sampvoice/include -Imc/samp/vendor/sampvoice/compat \
     -c "{}" -o "build/mc_$(basename "{}" .cpp).o"'
# penyahkod Ogg Vorbis audio stream (S17b)
$CC -std=gnu11 -O1 $SAN -w -Imc/samp/vendor/xiph/include -c mc/samp/vendor/xiph/mc_vorbis.c -o build/vorbis.o
# TLS lagu https:// (S19c)
ls mc/samp/vendor/mbedtls/mc_tls.c mc/samp/vendor/mbedtls/src/*.c | xargs -P"$JOBS" -I{} sh -c \
  '$CC -std=gnu11 -O1 $SAN -w -Imc/samp/vendor/mbedtls/include -Imc/samp/vendor/mbedtls/src \
     -c "{}" -o "build/tls_$(basename "{}" .c).o"'
# voice chat (M4): teras SampVoice Plus, opus, rnnoise (flag sama dengan platform/shared/cmake/engine.cmake)
ls mc/samp/vendor/sampvoice/src/*.cpp | xargs -P"$JOBS" -I{} sh -c \
  '$CXX -std=c++20 -O1 $SAN -Wno-psabi -w -Drnnoise_init=mc_rnnoise_restart -Imc/samp/vendor/sampvoice/include -Imc/samp/vendor/sampvoice/compat -Imc/samp/vendor/sampvoice/src \
     -Imc/samp/vendor/opus/include -Imc/samp/vendor/rnnoise/include -c "{}" -o "build/sv_$(basename "{}" .cpp).o"'
find mc/samp/vendor/opus -name '*.c' | xargs -P"$JOBS" -I{} sh -c \
  '$CC -std=gnu11 -O2 $SAN -w -DHAVE_CONFIG_H -Imc/samp/vendor/opus -Imc/samp/vendor/opus/include -Imc/samp/vendor/opus/celt \
     -Imc/samp/vendor/opus/silk -Imc/samp/vendor/opus/silk/float -c "{}" -o "build/opus_$(basename "{}" .c).o"'
ls mc/samp/vendor/rnnoise/src/*.c mc/samp/vendor/sampvoice/compat/rnnoise_restart.c | grep -v /denoise.c | xargs -P"$JOBS" -I{} sh -c \
  '$CC -std=gnu11 -O2 $SAN -w -Dcompute_rnn=svplus_rnnoise_compute_rnn -D_USE_MATH_DEFINES -Imc/samp/vendor/rnnoise/include \
     -Imc/samp/vendor/rnnoise/src -c "{}" -o "build/rnn_$(basename "{}" .c).o"'
$CXX $SAN -o build/samp_test build/*.o -lpthread -ldl
ls -l build/samp_test
