#!/bin/bash
# Bash, tools/net_test/connect_test.sh, Linux (CI .github/workflows/samp_test.yml, lepas langkah bina + server open.mp).
# Fasa S1: sambung, ClientCheck, skor (RPC 155), WorldTime, pemain lain masuk / keluar, gmx + sambung semula.
# Fasa S2: pilih kelas (bot tekan butang), spawn ditolak, spawn, RPC skrip pemain sendiri (langkah 1-14 mc_test.pwn),
# SetSpawnInfo + SpawnPlayer, mati + spawn semula, ForceClassSelection + pilih kelas semula.
# App ditinggalkan di latar: proses client dibekukan (macam iOS), sekejap dan lama.
# Keluar 1 kalau ada yang gagal. Log: server.log, client_a.log, client_b.log, client_c.log, client_f.log.
set -u
DIR=$(cd "$(dirname "$0")" && pwd)
cd Server || exit 2
rm -f console && mkfifo console
exec 3<>console   # FIFO kekal terbuka: stdin server tak EOF, arahan konsol ditulis ke fd 3
./omp-server < console > ../server.log 2>&1 &
SERVER=$!
cd ..
for i in $(seq 60); do grep -q "Legacy Network started" server.log && break; sleep 0.5; done
grep -q "Legacy Network started" server.log || { cat server.log; exit 1; }

# S1. A: 60 s. B masuk pada ~8 s selama 10 s (A nampak join + quit). gmx pada ~25 s (A mula semula, sambung lagi).
# A dan B tak tekan SPAWN: kekal di skrin pilih kelas.
./build/samp_test 127.0.0.1 7777 Test_A 60 connected client_check score:77 time:21 join:Test_B quit:Test_B gmx \
  "log:money 500 -> 0, armour 0 (server restarting or connection closed)" \
  "notice:Connecting to server" "notice:Joining the game" "notice:Connected" "notice:Server restarting" \
  screen:2 class:0:106 > client_a.log 2>&1 &
A=$!
sleep 8
./build/samp_test 127.0.0.1 7777 Test_B 10 bot_spawn connected join:Test_A client_check \
  "log:class selection button ignored: the server has not allowed class 0" > client_b.log 2>&1 &
B=$!
sleep 17
echo "gmx" >&3
rb=0; wait $B || rb=$?
ra=0; wait $A || ra=$?
# S2. C dengan bot: > > SPAWN (kelas 3 ditolak) < SPAWN, lepas tu urutan langkah 1-14 skrip (setiap 5 s),
# mati 2 kali (spawn semula, kemudian ForceClassSelection -> pilih kelas semula -> SPAWN).
rc=0
./build/samp_test 127.0.0.1 7777 Test_C 120 bot connected screen:2 class:0:106 class:1:280 class:2:294 \
  spawn_denied spawn:4 death:2 "notice:Connected" \
  "fake:spawn skin 280 pos 2488.6 -1666.9 13.4 angle 180.0 weapons 24/0/0 ammo 50 first" \
  "fake:set_position 2480.0 -1680.0 13.5" "fake:angle 180.0" "fake:skin 102" "fake:health 50.0" \
  "fake:armour 100.0" "log:TogglePlayerControllable 0" "log:TogglePlayerControllable 1" \
  "fake:interior 1" "log:interior changed 0 -> 1: RPC 118 sent" "fake:find_z 2495.0 -1687.0 40.0" \
  "log:interior changed 1 -> 0: RPC 118 sent" "fake:camera_position 2495.0 -1700.0 20.0" \
  "fake:camera_look_at 2495.0 -1687.0 13.5 type 2" "fake:camera_behind" "log:SetSpawnInfo: skin 105" \
  "log:SpawnPlayer server" "fake:spawn skin 105 pos 2490.0 -1680.0 13.5 angle 90.0" \
  "log:respawn: spawn again" "log:ForceClassSelection" \
  "log:respawn: class selection (ForceClassSelection)" "fake:play_sound 1052" "fake:play_sound 1053" \
  > client_c.log 2>&1 || rc=$?
# F beku 6 s: server masih kenal dia, sambungan sama. Beku 25 s: server lepaskan selepas 10 s, dia sambung semula sendiri dan
# spawn lagi.
./build/samp_test 127.0.0.1 7777 Test_F 80 bot_spawn connected spawn:2 "log:network: still connected after 6." \
  "count:2:RakNet connected (slot" "notice:Reconnecting" > client_f.log 2>&1 &
F=$!
sleep 14; kill -STOP $F; sleep 6; kill -CONT $F
sleep 8; kill -STOP $F; sleep 25; kill -CONT $F
rf=0; wait $F || rf=$?
kill $SERVER 2>/dev/null
for f in server.log client_a.log client_b.log client_c.log client_f.log; do echo "::group::$f"; cat "$f"; echo "::endgroup::"; done
{
  grep -h "^CHECK\|checks failed" client_a.log client_b.log client_c.log client_f.log
  grep -h "^SUMMARY: " client_a.log client_b.log client_c.log client_f.log | sort | uniq -c
  "$DIR/check_server_log.sh" server.log "$DIR/phase/s2.server"
  "$DIR/check_server_log.sh" server.log "$DIR/phase/resume.server"
} | tee checks.txt
echo "$(grep -c "PASS$" checks.txt) checks passed, failed:"
grep "FAIL$\|SUMMARY" checks.txt || echo "none"
test $ra -eq 0 && test $rb -eq 0 && test $rc -eq 0 && test $rf -eq 0 && ! grep -q "FAIL$" checks.txt
