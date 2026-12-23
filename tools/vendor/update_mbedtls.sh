#!/bin/bash
# Bash, tools/vendor/update_mbedtls.sh, Linux (git, python3 + jinja2 + jsonschema, gcc, clang).
# Salin Mbed TLS (https audio stream, S19c) dari repo rasminya ke mc/samp/vendor/mbedtls: tag LTS 4.1.x dengan submodule,
# fail jana sendiri, kemudian hanya fail .c yang ada isi dengan tetapan kita (mc_tls_config.h + mc_crypto_config.h) dan
# header yang fail tu perlu di iOS, Android 32 / 64, Linux dan Windows. Folder diratakan: include/ (semua header awam) +
# src/ (kod + header dalaman), jadi setiap sistem bina cuma perlu dua -I. Kod Mbed TLS tak diubah.
#
#   tools/vendor/update_mbedtls.sh v4.1.2 <folder kerja kosong>
#
# Kemas kini keselamatan: tag 4.1.x terbaru, jalankan semula, kemudian tools/stream_check + CI "SA-MP test".
set -euo pipefail
[ $# -eq 2 ] || { sed -n 2,11p "$0"; exit 2; }
TAG=$1; WORK=$2
REPO=$(cd "$(dirname "$0")/../.." && pwd)
OUT=$REPO/mc/samp/vendor/mbedtls
mkdir -p "$WORK"; cd "$WORK"
git -c advice.detachedHead=false clone -q --depth 1 --branch "$TAG" https://github.com/Mbed-TLS/mbedtls mbedtls
cd mbedtls
git submodule --quiet update --init --depth 1 --recursive
python3 framework/scripts/make_generated_files.py
(cd tf-psa-crypto && python3 framework/scripts/make_generated_files.py)

rm -rf ../flat; mkdir -p ../flat/include ../flat/src
for d in include tf-psa-crypto/include tf-psa-crypto/drivers/builtin/include; do cp -r $d/. ../flat/include/; done
find ../flat/include -type f ! -name '*.h' -delete
C=tf-psa-crypto
for d in library $C/core $C/dispatch $C/drivers/builtin/src $C/extras $C/platform $C/utilities; do
  for f in $d/*.[ch]; do
    test ! -e "../flat/src/$(basename "$f")"  # dua fail sama nama = susunan rata tak boleh
    cp "$f" ../flat/src/
  done
done
cd ../flat
cp "$OUT/mc_tls_config.h" include/mbedtls/mbedtls_config.h
cp "$OUT/mc_crypto_config.h" include/psa/crypto_config.h

# fail .c yang ada isi: objek x86-64 bukan kosong (aesce.c = AES ARMv8, kosong di x86-64)
mkdir -p ../o; : > ../keep.txt
for f in src/*.c; do
  gcc -std=gnu11 -O2 -w -Iinclude -Isrc -c "$f" -o ../o/a.o
  if [ "$(size ../o/a.o | tail -1 | awk '{print $1 + $2 + $3}')" -gt 40 ] || [ "$f" = src/aesce.c ]; then echo "$f" >> ../keep.txt; fi
done
# header yang dipakai di mana-mana platform (tanpa header sistem platform tu: ralat #error diabaikan, senarai tetap keluar)
: > ../headers.txt
while read -r f; do
  for t in x86_64-linux-gnu aarch64-linux-android21 armv7a-linux-androideabi21 arm64-apple-ios15.0 x86_64-pc-windows-msvc; do
    (clang --target=$t -nostdinc -std=gnu11 -MM -MG -Iinclude -Isrc "$f" 2>/dev/null || true) |
      tr ' \\' '\n\n' | grep '\.h$' >> ../headers.txt
  done
done < ../keep.txt
sort -u ../headers.txt | while read -r h; do if [ -f "$h" ]; then echo "$h"; fi; done > ../headers_here.txt

rm -rf "$OUT/include" "$OUT/src"
cat ../keep.txt ../headers_here.txt | while read -r f; do mkdir -p "$OUT/$(dirname "$f")"; cp "$f" "$OUT/$f"; done
cp ../mbedtls/LICENSE "$OUT/LICENSE"
{
  echo "Mbed TLS $TAG $(git -C ../mbedtls rev-parse HEAD)"
  echo "TF-PSA-Crypto $(git -C ../mbedtls/tf-psa-crypto rev-parse HEAD)"
  echo "mbedtls-framework $(git -C ../mbedtls/framework rev-parse HEAD)"
} > "$OUT/UPSTREAM.txt"
echo "$(wc -l < ../keep.txt) source files, $(wc -l < ../headers_here.txt) headers, $(du -sk "$OUT" | cut -f1) KB -> $OUT"
