#!/bin/bash
# Bash, tools/net_test/phase_test.sh, Linux (CI .github/workflows/samp_test.yml, lepas langkah bina + server open.mp).
# Uji SATU fasa sahaja (3-5 minit; ujian penuh ~40 minit): server open.mp + bot Test_D spawn, taip /<fasa>, /q. Kalau
# fail <fasa>.walker ada, bot kedua MC_Walker (berjalan dalam bulatan) masuk dulu dengan semakannya sendiri.
# Jalankan dari CI: Actions > SA-MP test > Run workflow > phase = s13.
#
#   tools/net_test/phase_test.sh <fasa>
#
# Semakan: tools/net_test/phase/<fasa>.client (argumen samp_test) + <fasa>.server (tools/net_test/check_server_log.sh).
# Baris "%radio" dalam <fasa>.client = server lagu + radio kecil (radio_server.py, port 8017) hidup semasa ujian, dan
# permintaannya disemak dengan <fasa>.radio. "%tls" = pintu https di depannya (tls_server.py): port 8018 sijil betul, 8019 luput.
# Fail yang sama dipakai ujian penuh. Keluar 1 kalau ada yang gagal. Log: server.log, client_d.log, client_w.log, radio.log.
set -u
PHASE=$1
DIR=$(cd "$(dirname "$0")" && pwd)
CLIENT=$DIR/phase/$PHASE.client
test -f "$CLIENT" || { echo "no such phase: $CLIENT"; exit 2; }
WAIT=$(sed -n 's/^%wait \([0-9]*\)$/\1/p' "$CLIENT")
mapfile -t ARGS < <(grep -v '^[#%]' "$CLIENT" | grep -v '^$')

cd Server || exit 2
rm -f console && mkfifo console
exec 3<>console   # FIFO kekal terbuka: stdin server tak EOF
./omp-server < console > ../server.log 2>&1 &
SERVER=$!
cd ..
for i in $(seq 60); do grep -q "Legacy Network started" server.log && break; sleep 0.5; done
grep -q "Legacy Network started" server.log || { cat server.log; exit 1; }

rw=0
BEFORE=3  # saat dari spawn sampai /<fasa>
LOGS="server.log client_d.log"
if grep -q '^%radio$' "$CLIENT"; then
  python3 "$DIR/radio_server.py" 8017 > radio.log 2>&1 &
  RADIO=$!
  LOGS="$LOGS radio.log"
fi
if grep -q '^%tls$' "$CLIENT"; then
  exec 4> >(exec python3 -I "$DIR/../stream_check/tls_server.py" "$PWD/tls" 8017 tls13=8018 expired=8019 > tls.log 2>&1)
  for i in $(seq 60); do grep -q "^ready" tls.log && break; sleep 0.5; done
  export MC_TEST_ROOTS=$PWD/tls/ca.pem
  LOGS="$LOGS tls.log"
fi
if [ -f "$DIR/phase/$PHASE.walker" ]; then
  # ada MC_Walker = urutan S3 mc_test.pwn jalan sendiri 60 s lepas Test_D spawn (dunia maya 1, warna, skin): tunggu habis
  BEFORE=66
  mapfile -t WALKER_ARGS < <(grep -v '^[#%]' "$DIR/phase/$PHASE.walker" | grep -v '^$')
  ./build/samp_test 127.0.0.1 7777 MC_Walker $((BEFORE + WAIT + 17)) bot_spawn walk connected "${WALKER_ARGS[@]}" > client_w.log 2>&1 &
  WALKER=$!
  LOGS="$LOGS client_w.log"
  sleep 3
fi
rd=0
./build/samp_test 127.0.0.1 7777 Test_D $((BEFORE + WAIT + 42)) bot_spawn connected wait:$BEFORE "cmd:/$PHASE" "wait:$WAIT" cmd:/q \
  "${ARGS[@]}" > client_d.log 2>&1 || rd=$?
if [ -n "${WALKER:-}" ]; then wait $WALKER || rw=$?; fi
kill $SERVER ${RADIO:-} 2>/dev/null
exec 4>&-  # tls_server.py tamat bila stdin ditutup
for f in $LOGS; do echo "::group::$f"; cat "$f"; echo "::endgroup::"; done
grep -h "^CHECK\|checks failed" $LOGS
# client dibina dengan sanitizer (input "sanitize" workflow): ringkasan masalah thread / memori
grep -h "^SUMMARY: " $LOGS | sort | uniq -c
rs=0
"$DIR/check_server_log.sh" server.log "$DIR/phase/$PHASE.server" || rs=1
if [ -n "${RADIO:-}" ]; then "$DIR/check_server_log.sh" radio.log "$DIR/phase/$PHASE.radio" || rs=1; fi
test $rd -eq 0 && test $rw -eq 0 && test $rs -eq 0
