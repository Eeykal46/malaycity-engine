#!/bin/bash
# Bash, tools/net_test/phase_test.sh, Linux (CI .github/workflows/samp_test.yml, lepas langkah bina + server open.mp).
# Uji satu fasa SA-MP atau beberapa fasa dalam satu sesi: server open.mp + bot Test_D spawn, taip /<fasa> satu per satu, /q.
# Fasa S1 + S2 (gmx, pilih kelas) ada skrip sendiri: connect_test.sh. Dari CI: Actions > SA-MP test > Run workflow > phase =
# "s13", atau beberapa: "s9g s9h".
#
#   tools/net_test/phase_test.sh <fasa> [<fasa> ...]
#
# Fail setiap fasa dalam tools/net_test/phase/:
#   <fasa>.client  argumen samp_test untuk Test_D (pencetus on:, semakan, cfg:), satu setiap baris; '#' = komen. say: / cmd: /
#                  wait: ditaip selepas /<fasa>. "%wait <saat>" = saat dari situ sampai fasa seterusnya atau /q. "%auto" = urutan
#                  mula sendiri, tiada arahan (S3). "%radio" = server lagu + radio (radio_server.py, port 8017), "%tls" = pintu https
#                  di depannya (tls_server.py): port 8018 sijil betul, 8019 luput
#   <fasa>.walker  (kalau ada) bot kedua MC_Walker, berjalan dalam bulatan, masuk dulu; argumen + semakan dia
#   <fasa>.server  semakan log server (check_server_log.sh); <fasa>.radio = semakan permintaan radio_server.py
# Keluar 1 kalau ada yang gagal. Log: server.log, client_d.log, client_w.log, radio.log, tls.log.
set -u
DIR=$(cd "$(dirname "$0")" && pwd)
test $# -gt 0 || { echo "usage: phase_test.sh <phase> [<phase> ...]"; exit 2; }
file_args() { grep -v '^[#%]' "$1" | grep -v '^$'; }
PLAN=() ARGS=() WALKER_ARGS=() LENGTH=0 WALK=0 RADIO_ON=0 TLS_ON=0
for p in "$@"; do
  f=$DIR/phase/$p.client
  [[ $p =~ ^s[0-9]+[a-z]*$ && -f $f ]] || { echo "no such phase: $p"; exit 2; }
  mapfile -t STEPS < <(file_args "$f" | grep '^\(say\|cmd\|wait\):')
  grep -q '^%auto$' "$f" || STEPS=("cmd:/$p" ${STEPS[@]+"${STEPS[@]}"})
  WAIT=$(sed -n 's/^%wait \([0-9]*\)$/\1/p' "$f")
  PLAN+=(${STEPS[@]+"${STEPS[@]}"} "wait:$WAIT")
  LENGTH=$((LENGTH + 2 * ${#STEPS[@]} + WAIT))
  mapfile -t MORE < <(file_args "$f" | grep -v '^\(say\|cmd\|wait\):')
  ARGS+=("${MORE[@]}")
  grep -q '^%radio$' "$f" && RADIO_ON=1
  grep -q '^%tls$' "$f" && TLS_ON=1
  if [ -f "$DIR/phase/$p.walker" ]; then
    WALK=1
    mapfile -t MORE < <(file_args "$DIR/phase/$p.walker")
    WALKER_ARGS+=(${MORE[@]+"${MORE[@]}"})
  fi
done
# setiap sesi: /q betul-betul keluar, dan laporan crash palsu (samp_test) tulis fasa, RPC terakhir dan baris log terakhir
ARGS+=("log:/quit: leaving the server" "log:QUIT app" "line:crash report: --- SA-MP at the crash (phase"
  "line:crash report:|RPC 139 InitGame" "line:crash report: running:" "line:crash report: last SA-MP log lines:")

cd Server || exit 2
rm -f console && mkfifo console
exec 3<>console   # FIFO kekal terbuka: stdin server tak EOF
./omp-server < console > ../server.log 2>&1 &
SERVER=$!
cd ..
for i in $(seq 60); do grep -q "Legacy Network started" server.log && break; sleep 0.5; done
grep -q "Legacy Network started" server.log || { cat server.log; exit 1; }

# S9c: fail fon ikon senjata palsu Test_D (2053 bait, kepala TrueType); MC_Walker tiada
mkdir -p /tmp/mc_samp_test/Test_D/SAMP/fonts material_images
python3 -c "import sys; sys.stdout.buffer.write(b'\x00\x01\x00\x00' + bytes(range(256)) * 8 + b'\x7f')" \
  > /tmp/mc_samp_test/Test_D/SAMP/fonts/gtaweap3.ttf
export MC_MATERIAL_IMAGES=$PWD/material_images  # S12e: gambar teks bahan (TGA)

BEFORE=3  # saat dari spawn sampai fasa pertama
LOGS="server.log client_d.log"
if [ $RADIO_ON = 1 ]; then
  python3 "$DIR/radio_server.py" 8017 > radio.log 2>&1 &
  RADIO=$!
  LOGS="$LOGS radio.log"
fi
if [ $TLS_ON = 1 ]; then
  exec 4> >(exec python3 -I "$DIR/../stream_check/tls_server.py" "$PWD/tls" 8017 tls13=8018 expired=8019 > tls.log 2>&1)
  for i in $(seq 60); do grep -q "^ready" tls.log && break; sleep 0.5; done
  export MC_TEST_ROOTS=$PWD/tls/ca.pem
  LOGS="$LOGS tls.log"
fi
rw=0
if [ $WALK = 1 ]; then
  # ada MC_Walker = urutan S3 mc_test.pwn jalan sendiri 60 s lepas Test_D spawn (dunia maya 1, warna, skin): tunggu habis
  BEFORE=66
  ./build/samp_test 127.0.0.1 7777 MC_Walker $((BEFORE + LENGTH + 20)) bot_spawn walk connected ${WALKER_ARGS[@]+"${WALKER_ARGS[@]}"} \
    > client_w.log 2>&1 &
  WALKER=$!
  LOGS="$LOGS client_w.log"
  sleep 3
fi
rd=0
./build/samp_test 127.0.0.1 7777 Test_D $((BEFORE + LENGTH + 45)) bot_spawn connected wait:$BEFORE "${PLAN[@]}" cmd:/q \
  "${ARGS[@]}" > client_d.log 2>&1 || rd=$?
if [ -n "${WALKER:-}" ]; then wait $WALKER || rw=$?; fi
kill $SERVER ${RADIO:-} 2>/dev/null
exec 4>&-  # tls_server.py tamat bila stdin ditutup
for f in $LOGS; do echo "::group::$f"; cat "$f"; echo "::endgroup::"; done
{
  grep -h "^CHECK\|checks failed" $LOGS
  # client dibina dengan sanitizer (input "sanitize" workflow): ringkasan masalah thread / memori
  grep -h "^SUMMARY: " $LOGS | sort | uniq -c
  for p in "$@"; do
    "$DIR/check_server_log.sh" server.log "$DIR/phase/$p.server"
    if [ -f "$DIR/phase/$p.radio" ]; then "$DIR/check_server_log.sh" radio.log "$DIR/phase/$p.radio"; fi
  done
} | tee checks.txt
echo "$(grep -c "PASS$" checks.txt) checks passed, failed:"
grep "FAIL$\|SUMMARY" checks.txt || echo "none"
test $rd -eq 0 && test $rw -eq 0 && ! grep -q "FAIL$" checks.txt
