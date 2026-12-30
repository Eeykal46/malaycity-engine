#!/bin/bash
# Bash, tools/voice_check/packets.sh, Linux (CI kerja "fuzz"). Bina voice_packets.cpp + teras voice sebenar dengan AddressSanitizer +
# UndefinedBehaviorSanitizer, kemudian hantar paket rosak selama <saat>.
#
#   [SANITIZE=thread] [CC=clang CXX=clang++] tools/voice_check/packets.sh <folder build> <saat> [benih]
set -eo pipefail
cd "$(dirname "$0")/../.."
OUT=$1 SECONDS_RUN=$2 SEED=${3:-}
[ -n "$OUT" ] && [ -n "$SECONDS_RUN" ] || { sed -n 2,6p "$0"; exit 2; }
mkdir -p "$OUT"
# "alignment" tak disemak: VoiceClient.cpp (tak diubah) beri medan struktur padat sebagai rujukan (PlusKeyBindingEntry::stream); semua CPU
# kita baca satu nombor 32-bit yang tak sejajar tanpa masalah
export OUT CC=${CC:-gcc} CXX=${CXX:-g++} V=source/samp/vendor KIND="-g -O1 -fsanitize=${SANITIZE:-address}"
export SAN="$KIND -fno-omit-frame-pointer"
[ -n "${SANITIZE:-}" ] || SAN="$SAN -fsanitize=undefined -fno-sanitize=alignment -fno-sanitize-recover=undefined"
# opus + rnnoise: AddressSanitizer sahaja (aritmetik DSP mereka sengaja melimpah di beberapa tempat, OSS-Fuzz uji sendiri)
find $V/opus -name '*.c' | xargs -P"$(nproc)" -I{} sh -c '$CC -std=gnu11 $KIND -w -DHAVE_CONFIG_H -I$V/opus -I$V/opus/include \
  -I$V/opus/celt -I$V/opus/silk -I$V/opus/silk/float -c "{}" -o "$OUT/opus_$(basename "{}" .c).o"'
ls $V/rnnoise/src/*.c $V/sampvoice/compat/rnnoise_restart.c | grep -v /denoise.c | xargs -P"$(nproc)" -I{} sh -c '$CC -std=gnu11 $KIND -w -Dcompute_rnn=svplus_rnnoise_compute_rnn \
  -D_USE_MATH_DEFINES -I$V/rnnoise/include -I$V/rnnoise/src -c "{}" -o "$OUT/rnn_$(basename "{}" .c).o"'
ls $V/sampvoice/src/*.cpp source/samp/core/voice_sound.cpp tools/voice_check/voice_packets.cpp | xargs -P"$(nproc)" -I{} sh -c \
  '$CXX -std=c++20 $SAN -w -Drnnoise_init=mc_rnnoise_restart -Isource/samp/core -Isource/samp/include -I$V/sampvoice/include -I$V/sampvoice/compat -I$V/sampvoice/src -I$V/opus/include \
     -I$V/rnnoise/include -c "{}" -o "$OUT/v_$(basename "{}" .cpp).o"'
$CXX $SAN -o "$OUT/voice_packets" "$OUT"/*.o -lpthread -ldl
"$OUT/voice_packets" "$SECONDS_RUN" $SEED
