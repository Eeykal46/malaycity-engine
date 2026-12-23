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
     -Imc/samp/vendor/raknet -Imc/samp/vendor/compat -c "{}" -o "build/mc_$(basename "{}" .cpp).o"'
# penyahkod Ogg Vorbis audio stream (S17b)
$CC -std=gnu11 -O1 $SAN -w -Imc/samp/vendor/xiph/include -c mc/samp/vendor/xiph/mc_vorbis.c -o build/vorbis.o
# TLS lagu https:// (S19c)
ls mc/samp/vendor/mbedtls/mc_tls.c mc/samp/vendor/mbedtls/src/*.c | xargs -P"$JOBS" -I{} sh -c \
  '$CC -std=gnu11 -O1 $SAN -w -Imc/samp/vendor/mbedtls/include -Imc/samp/vendor/mbedtls/src \
     -c "{}" -o "build/tls_$(basename "{}" .c).o"'
$CXX $SAN -o build/samp_test build/*.o -lpthread
ls -l build/samp_test
