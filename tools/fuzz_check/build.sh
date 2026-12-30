#!/bin/bash
# Bina ujian fuzz teras SA-MP (tools/fuzz_check/fuzz_check.cpp) dengan AddressSanitizer + UndefinedBehaviorSanitizer.
#
#   tools/fuzz_check/build.sh <build folder>          libFuzzer (clang + compiler-rt): <build folder>/fuzz_check (teras),
#                                                     <build folder>/raknet_fuzz (RakNet vendor) dan
#                                                     <build folder>/stream_fuzz (audio stream S17: HTTP + penyahkod)
#   tools/fuzz_check/build.sh <build folder> replay   g++: ulang input yang disimpan sahaja (CI)
#
# Cari kes baru:  <build folder>/fuzz_check -max_len=4096 -timeout=10 -max_total_time=600 <corpus folder>
# Lihat satu kes: MC_FUZZ_LOG=1 <build folder>/fuzz_check <file>
set -e
cd "$(dirname "$0")/../.."
OUT=$1
MODE=${2:-fuzz}
[ -n "$OUT" ] || { echo "usage: build.sh <build folder> [replay]"; exit 2; }
mkdir -p "$OUT/obj"
FLAGS="-std=gnu++17 -O1 -g -fno-omit-frame-pointer -funsigned-char -DNDEBUG -Isource/samp/include -Isource/samp/core
  -isystem source/samp/vendor/raknet -isystem source/samp/vendor/compat -isystem source/samp/vendor/sampvoice/include
  -isystem source/samp/vendor/sampvoice/compat"
UB="-fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all -fno-sanitize=vptr"
if [ "$MODE" = replay ]; then
  CC=gcc
  CXX=g++
  ASAN="-fsanitize=address"
  LINK="-fsanitize=address,undefined"
  FLAGS="$FLAGS -DMC_FUZZ_REPLAY"
else
  CC=clang
  CXX=clang++
  ASAN="-fsanitize=address,fuzzer-no-link"
  LINK="-fsanitize=address,undefined,fuzzer"
fi
export CXX FLAGS UB ASAN OUT
# RakNet: BitStream + pembahagian memori dengan AddressSanitizer sahaja (kod luar, UB lama dia bukan urusan kita)
ls source/samp/vendor/raknet/*.cpp source/samp/vendor/raknet/SAMP/*.cpp | grep -v "/RakNetworkFactory.cpp" |
  xargs -P "$(nproc)" -I{} sh -c '$CXX $FLAGS $ASAN -w -c "{}" -o "$OUT/obj/rk_$(basename "{}" .cpp).o"'
ls source/samp/core/*.cpp tools/net_test/fake_*.cpp tools/fuzz_check/fuzz_check.cpp tools/fuzz_check/voice_off.cpp |
  xargs -P "$(nproc)" -I{} sh -c '$CXX $FLAGS $ASAN $UB -w -c "{}" -o "$OUT/obj/mc_$(basename "{}" .cpp).o"'
# Ogg Vorbis: tanpa semakan CRC halaman, supaya data rosak sampai ke penyahkod. shift-base tak disemak: floor1.c (kod Xiph,
# tak diubah) geser nombor negatif ke kiri bila data rosak. C kata tak tertakrif, tapi clang + gcc buat x 2 biasa, dan
# hasilnya dipotong ke 15 bit + dihadkan 0..255 lepas tu. Semakan UB lain kekal.
$CC -std=gnu11 -O1 -g -fno-omit-frame-pointer -funsigned-char -DDISABLE_CRC -Isource/samp/vendor/xiph/include $ASAN $UB \
  -fno-sanitize=shift-base -w \
  -c source/samp/vendor/xiph/mc_vorbis.c -o "$OUT/obj/vorbis.o"
# TLS (https, S19c): dipaut sahaja, sambungan sebenar diganti yang palsu. Mbed TLS ada ujian fuzz sendiri (OSS-Fuzz).
mkdir -p "$OUT/tls"
export CC
ls source/samp/vendor/mbedtls/mc_tls.c source/samp/vendor/mbedtls/src/*.c | xargs -P "$(nproc)" -I{} sh -c \
  '$CC -std=gnu11 -O1 -w -Isource/samp/vendor/mbedtls/include -Isource/samp/vendor/mbedtls/src -c "{}" -o "$OUT/tls/$(basename "{}" .c).o"'
$CXX $LINK -o "$OUT/fuzz_check" "$OUT"/obj/*.o "$OUT"/tls/*.o -lpthread
mkdir -p "$OUT/stream"
$CXX $FLAGS $ASAN $UB -w -c tools/fuzz_check/stream_fuzz.cpp -o "$OUT/stream/stream_fuzz.o"
$CXX $LINK -o "$OUT/stream_fuzz" "$OUT/stream/stream_fuzz.o" "$OUT"/obj/mc_{audio_decoder,http_stream,text}.o \
  "$OUT/obj/vorbis.o" "$OUT"/tls/*.o -lpthread
if [ "$MODE" != replay ]; then
  mkdir -p "$OUT/raknet"
  $CXX $FLAGS $ASAN -w -c tools/fuzz_check/raknet_fuzz.cpp -o "$OUT/raknet/raknet_fuzz.o"
  $CXX -fsanitize=address,fuzzer -o "$OUT/raknet_fuzz" "$OUT/raknet/raknet_fuzz.o" "$OUT"/obj/rk_*.o -lpthread
fi
ls -l "$OUT"/*fuzz*
