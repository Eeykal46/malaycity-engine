#!/bin/bash
# Bash, tools/net_test/offline_checks.sh, Linux (selepas build.sh; python3 + openssl untuk server https ujian).
# Ujian tanpa server SA-MP, kes tepi yang urutan /sNN tak sentuh: matematik paksi + RPC / sentuhan editor objek S13, pickup /
# checkpoint / ikon peta S14 (lebih 620 pickup, radar penuh, paket salah), peraturan PC dari audit S0-S14, sync kenderaan masa
# server memindah / memusingnya + nombor gila (vehicle_sync_check), zon geng
# (pemotongan radar), label 3D (lekatan, LOS, susun atur teks) + peraturan sempadan S15, setiap turutan RPC kamera / spectate
# S16 dan aktor + menu server S18 serta apa yang dibalas (atas game + sambungan palsu ujian fuzz), ikon AFK + arahan client +
# chatlog S19, app ditinggalkan di latar + alamat ditolak server (resume_check), peraturan kecil samp.dll R5 (pc_rules_check), kekunci F +
# anak panah + menu + voice PC (hotkeys_check), bila sync dihantar dan bagaimana sync orang lain ditafsir di 30 / 60 / 120 FPS
# (sync_rate_check), audio stream S17 + S19c (radio + server
# rosak dalam ujian tu sendiri, server TLS OpenSSL dengan sijil betul dan salah, ~90 s masa sebenar), dan carian fail data
# (files_check: huruf besar / kecil folder di hosting, fail kembar), peratus skrin muat (loading_check) dan pencampur suara voice chat
# M4 (voice_check: nada, kuat, kiri / kanan, tiada bunyi "tik", thread, butang TALK) dan mikrofon (microphone_check: peranti lambat, gagal,
# senyap). Keluar 1 kalau ada yang gagal.
#
#   tools/net_test/offline_checks.sh
#
# ARM tanpa mesin ARM (apt: g++-aarch64-linux-gnu qemu-user; 32-bit: arm-linux-gnueabihf + qemu-arm):
#   export CC=aarch64-linux-gnu-gcc CXX=aarch64-linux-gnu-g++ RUN="qemu-aarch64 -L /usr/aarch64-linux-gnu"
#   rm -rf build && tools/net_test/build.sh && tools/net_test/offline_checks.sh
set -eo pipefail
CXX=${CXX:-g++}
cd "$(dirname "$0")/../.."
mkdir -p offline
INC="-Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet -Isource/samp/vendor/compat"
CORE=$(ls build/*.o | grep -v mc_samp_test.o)
for c in objedit_check/objedit_check objedit_check/rpc_check marker_check/marker_check audit_check/audit_check audit_check/vehicle_sync_check \
    label_check/label_check stream_check/stream_check; do
  $CXX -std=gnu++17 -O1 -funsigned-char -Wno-psabi -w $INC -o "offline/$(basename "$c")" "tools/$c.cpp" $CORE -lpthread
done
# sambungan RakNet diganti yang palsu (fuzz_check.cpp): tanpa kilang RakNet sebenar. Fungsi game yang ujian takrif sendiri
# (sync_rate_check) menang atas game palsu
for c in spectate_check actor_check client_check resume_check pc_rules_check hotkeys_check sync_rate_check; do
  $CXX -std=gnu++17 -O1 -funsigned-char -Wno-psabi -w $INC -o offline/$c tools/$c/$c.cpp $(echo "$CORE" | grep -v RakNetworkFactory) -lpthread \
    -Wl,--allow-multiple-definition
done
$CXX -std=gnu++17 -O1 -Wall -Wno-format-truncation -Isource/samp/include -Iplatform/shared/include -o offline/files_check \
  tools/files_check/files_check.cpp platform/shared/files/mc_files.cpp -lpthread
$CXX -std=gnu++17 -O1 -Wall -DMC_LOADING_CLOCK=test_clock -Isource/samp/include -Iplatform/shared/include -o offline/loading_check \
  tools/loading_check/loading_check.cpp platform/shared/loading/mc_loading.cpp -lpthread
$CXX -std=gnu++17 -O1 -Wall $INC -Isource/samp/vendor/sampvoice/include -Isource/samp/vendor/sampvoice/compat -o offline/voice_check \
  tools/voice_check/voice_check.cpp build/mc_voice_sound.o -lpthread
$CXX -std=gnu++17 -O1 -Wall -Iplatform/shared/include -o offline/microphone_check \
  tools/voice_check/microphone_check.cpp platform/shared/microphone/mc_microphone.cpp platform/shared/microphone/mc_microphone_test.cpp -lpthread
$RUN ./offline/objedit_check test
failed=0
for c in files_check loading_check voice_check microphone_check rpc_check marker_check audit_check vehicle_sync_check label_check spectate_check actor_check client_check resume_check sync_rate_check pc_rules_check hotkeys_check "stream_check tools/stream_check/data"; do
  if $RUN ./offline/$c > offline/log.txt 2>&1; then
    grep "^PASS\|checks failed" offline/log.txt
  else
    failed=1
    tail -n 400 offline/log.txt  # semua baris, supaya sebabnya nampak dalam log CI
  fi
done
exit $failed
