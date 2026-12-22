#!/bin/bash
# Bina ujian fuzz teras SA-MP (tools/fuzz_check/fuzz_check.cpp) dengan AddressSanitizer + UndefinedBehaviorSanitizer.
#
#   tools/fuzz_check/build.sh <build folder>          libFuzzer (clang + compiler-rt): <build folder>/fuzz_check (teras)
#                                                     dan <build folder>/raknet_fuzz (RakNet vendor)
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
FLAGS="-std=gnu++17 -O1 -g -fno-omit-frame-pointer -funsigned-char -DNDEBUG -Imc/samp/include -Imc/samp/core
  -isystem mc/samp/vendor/raknet -isystem mc/samp/vendor/compat"
UB="-fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all -fno-sanitize=vptr"
if [ "$MODE" = replay ]; then
  CXX=g++
  ASAN="-fsanitize=address"
  LINK="-fsanitize=address,undefined"
  FLAGS="$FLAGS -DMC_FUZZ_REPLAY"
else
  CXX=clang++
  ASAN="-fsanitize=address,fuzzer-no-link"
  LINK="-fsanitize=address,undefined,fuzzer"
fi
export CXX FLAGS UB ASAN OUT
# RakNet: BitStream + pembahagian memori dengan AddressSanitizer sahaja (kod luar, UB lama dia bukan urusan kita)
ls mc/samp/vendor/raknet/*.cpp mc/samp/vendor/raknet/SAMP/*.cpp | grep -v "/RakNetworkFactory.cpp" |
  xargs -P "$(nproc)" -I{} sh -c '$CXX $FLAGS $ASAN -w -c "{}" -o "$OUT/obj/rk_$(basename "{}" .cpp).o"'
ls mc/samp/core/*.cpp tools/net_test/fake_game.cpp tools/fuzz_check/fuzz_check.cpp |
  xargs -P "$(nproc)" -I{} sh -c '$CXX $FLAGS $ASAN $UB -w -c "{}" -o "$OUT/obj/mc_$(basename "{}" .cpp).o"'
$CXX $LINK -o "$OUT/fuzz_check" "$OUT"/obj/*.o -lpthread
if [ "$MODE" != replay ]; then
  mkdir -p "$OUT/raknet"
  $CXX $FLAGS $ASAN -w -c tools/fuzz_check/raknet_fuzz.cpp -o "$OUT/raknet/raknet_fuzz.o"
  $CXX -fsanitize=address,fuzzer -o "$OUT/raknet_fuzz" "$OUT/raknet/raknet_fuzz.o" "$OUT"/obj/rk_*.o -lpthread
fi
ls -l "$OUT"/*fuzz*
