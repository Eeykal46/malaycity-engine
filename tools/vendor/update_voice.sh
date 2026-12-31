#!/bin/bash
# Bash, tools/vendor/update_voice.sh, Linux x86-64 (git, gcc, clang).
# Salin pustaka voice chat (M4) dari repo rasminya ke source/samp/vendor, dikunci pada satu commit setiap satu, tanpa ubah kod:
#   sampvoice/  SampVoice Plus: teras client + SDK mudah alih (MPL-2.0). compat/bass.h = fail kita, tak disentuh skrip ni. Satu pembetulan kita:
#               voice_key_log.patch (dua thread menulis log kekunci yang sama = crash "double free"; lapor / buang bila dibaiki di sana)
#   opus/       kodek suara (BSD), kod C sahaja: pengekod + penyahkod satu aliran, tanpa DNN, tanpa assembler
#   rnnoise/    buang bising mikrofon (BSD)
# Hanya fail .c / .cpp yang dibina dan header yang fail tu perlu di iOS, Android 32 / 64, Linux dan Windows.
#
#   tools/vendor/update_voice.sh <folder kerja kosong>
#
# Naik taraf: tukar commit di bawah, jalankan semula, kemudian tools/net_test/build.sh + CI "SA-MP test".
set -euo pipefail
[ $# -eq 1 ] || { sed -n 2,13p "$0"; exit 2; }
PLUS=43f35c8; PLUS_VERSION=1.8.1
OPUS=ddbe48383984d56acd9e1ab6a090c54ca6b735a6     # v1.5.2
RNNOISE=6cbfd53eb348a8d394e0757b4025c6ded34eb2b6  # commit yang SampVoice Plus guna
REPO=$(cd "$(dirname "$0")/../.." && pwd)
V=$REPO/source/samp/vendor
mkdir -p "$1"; cd "$1"; WORK=$PWD
[ -d plus ] || git clone -q https://github.com/Walter-Correa/SampVoice-Plus plus
git -C plus -c advice.detachedHead=false checkout -q "$PLUS"
fetch() { [ -d "$1" ] || { git init -q "$1"; git -C "$1" fetch -q --depth 1 "$2" "$3"; git -C "$1" -c advice.detachedHead=false checkout -q FETCH_HEAD; }; }
fetch opus https://github.com/xiph/opus "$OPUS"
fetch rnnoise https://github.com/xiph/rnnoise "$RNNOISE"

# --- SampVoice Plus: include/ + src/
rm -rf "$V/sampvoice/include" "$V/sampvoice/src"
mkdir -p "$V/sampvoice/include/svplus/common" "$V/sampvoice/src"
cp -r plus/client/core/include/svplus/client "$V/sampvoice/include/svplus/"
cp plus/client/mobile/include/svplus_mobile.h "$V/sampvoice/include/"
for h in Crc32c LockFreeQueue Logger Protocol UdpSocket; do cp "plus/common/include/svplus/common/$h.hpp" "$V/sampvoice/include/svplus/common/"; done
cp plus/common/src/*.cpp plus/client/core/src/*.cpp plus/client/mobile/src/*.[ch]pp "$V/sampvoice/src/"
cp plus/LICENSE "$V/sampvoice/LICENSE"
# Version.hpp dijana CMake mereka dari templat
IFS=. read -r a b c <<< "$PLUS_VERSION"
sed -e "s/@PROJECT_VERSION_MAJOR@/$a/g;s/@PROJECT_VERSION_MINOR@/$b/g;s/@PROJECT_VERSION_PATCH@/$c/g;s/@PROJECT_VERSION@/$PLUS_VERSION/g" \
  plus/common/include/svplus/common/Version.hpp.in > "$V/sampvoice/include/svplus/common/Version.hpp"
if grep -q '@' "$V/sampvoice/include/svplus/common/Version.hpp"; then echo "Version.hpp still has a template field"; exit 1; fi
echo "SampVoice Plus $PLUS_VERSION $(git -C plus rev-parse HEAD) https://github.com/Walter-Correa/SampVoice-Plus" > "$V/sampvoice/UPSTREAM.txt"
git -C "$REPO" apply tools/vendor/voice_key_log.patch

# header yang fail C perlu, di setiap platform (header sistem tiada = ralat diabaikan, senarai tetap keluar)
headers() {  # headers <senarai fail> <-I ...>
  local list=$1; shift
  while read -r f; do
    for t in x86_64-linux-gnu aarch64-linux-android21 armv7a-linux-androideabi21 arm64-apple-ios15.0 x86_64-pc-windows-msvc; do
      (clang --target=$t -nostdinc -std=gnu11 -DHAVE_CONFIG_H -MM -MG "$@" "$f" 2>/dev/null || true) | tr ' \\' '\n\n' | grep '\.h$' || true
    done
  done < "$list" | sort -u | while read -r h; do if [ -f "$h" ]; then echo "$h"; fi; done
}

# --- opus
cd "$WORK/opus"
mk() { sed -n "/^$2 *=/,/[^\\\\]\$/p" "$1" | tr ' \\=' '\n\n\n' | grep '\.c$'; }
{ mk celt_sources.mk CELT_SOURCES; mk silk_sources.mk SILK_SOURCES; mk silk_sources.mk SILK_SOURCES_FLOAT
  echo src/opus.c; echo src/opus_decoder.c; echo src/opus_encoder.c; echo src/extensions.c; echo src/repacketizer.c
  mk opus_sources.mk OPUS_SOURCES_FLOAT; } | sort -u > ../opus_c.txt
cp "$V/opus/config.h" . 2>/dev/null || true
headers ../opus_c.txt -I. -Iinclude -Icelt -Isilk -Isilk/float | sort -u > ../opus_h.txt
find "$V/opus" -mindepth 1 ! -name config.h -delete
cat ../opus_c.txt ../opus_h.txt | grep -v '^config.h$' | while read -r f; do mkdir -p "$V/opus/$(dirname "$f")"; cp "$f" "$V/opus/$f"; done
cp COPYING "$V/opus/COPYING"
echo "opus v1.5.2 $(git rev-parse HEAD) https://github.com/xiph/opus" > "$V/opus/UPSTREAM.txt"

# --- rnnoise
cd "$WORK/rnnoise"
printf 'src/%s.c\n' celt_lpc denoise kiss_fft pitch rnn rnn_data rnn_reader > ../rnnoise_c.txt
headers ../rnnoise_c.txt -Iinclude -Isrc | sort -u > ../rnnoise_h.txt
rm -rf "$V/rnnoise"
cat ../rnnoise_c.txt ../rnnoise_h.txt | while read -r f; do mkdir -p "$V/rnnoise/$(dirname "$f")"; cp "$f" "$V/rnnoise/$f"; done
cp COPYING "$V/rnnoise/COPYING"
echo "rnnoise $(git rev-parse HEAD) https://github.com/xiph/rnnoise" > "$V/rnnoise/UPSTREAM.txt"
for d in sampvoice opus rnnoise; do echo "$d: $(find "$V/$d" -type f | wc -l) files, $(du -sk "$V/$d" | cut -f1) KB"; done
