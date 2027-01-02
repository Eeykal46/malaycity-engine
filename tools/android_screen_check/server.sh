#!/usr/bin/env bash
# bash, tools/android_screen_check/server.sh: server open.mp sebenar + gamemode ujian mc_test, untuk emulator Android di mesin yang sama
# (dari dalam emulator alamatnya 10.0.2.2:7777). Voice chat (M4): plugin SampVoice Plus + mc_voice.pwn sebagai skrip sampingan.
#   tools/android_screen_check/server.sh <folder kerja baru> [folder plugin]      (Ubuntu, perlu sudo untuk pustaka 32-bit)
# [folder plugin] = artifact MALAYCITY_server_plugin: gamemode server/test/cef_test.pwn ganti mc_test, halamannya di http://127.0.0.1:8080/ telefon
# (adb reverse, drive.py): laman selamat, boleh meminta mikrofon
# Selepas ni: <folder>/Server/omp-server jalan di latar, log <folder>/server.log.
set -euo pipefail
repo=$(cd "$(dirname "$0")/../.." && pwd)
plugin=${2:+$(cd "$2" && pwd)}
mkdir -p "$1" && cd "$1"
sudo dpkg --add-architecture i386
sudo apt-get update -qq
sudo apt-get install -y -qq libc6:i386 libstdc++6:i386 libgcc-s1:i386 libatomic1:i386 > /dev/null
curl -fsSL -o pawnc.tar.gz https://github.com/pawn-lang/compiler/releases/download/v3.10.10/pawnc-3.10.10-linux.tar.gz
tar xzf pawnc.tar.gz
git clone -q --depth 1 https://github.com/pawn-lang/samp-stdlib.git
git clone -q --depth 1 https://github.com/pawn-lang/pawn-stdlib.git
curl -fsSL -o omp.tar.gz https://github.com/openmultiplayer/open.mp/releases/download/v1.6.7.3218/open.mp-linux-x86.tar.gz
tar xzf omp.tar.gz
curl -fsSL -o voice.zip https://github.com/Walter-Correa/SampVoice-Plus/releases/download/v1.8.1/SampVoice-Plus-Server-Linux.zip
echo "e79df7d032c3ceafe2308043ebc45ba3595d3c54f860fbe62853fc7c64afe576  voice.zip" | sha256sum -c -
mkdir voice && unzip -q voice.zip -d voice && cp voice/components/sampvoice.so Server/components/
git clone -q --depth 1 --branch v3.1 https://github.com/CyberMor/sampvoice.git sampvoice31
export LD_LIBRARY_PATH=$(dirname "$(find "$PWD" -type f -name libpawnc.so | head -1)")
pawncc=$(find "$PWD" -type f -name pawncc | head -1)
"$pawncc" "$repo/source/samp/test/mc_test.pwn" -isamp-stdlib -ipawn-stdlib -oServer/gamemodes/mc_test.amx -d3 '-;+' '-(+' MC_OPENMP=1 | tail -2
mkdir -p Server/filterscripts
"$pawncc" "$repo/source/samp/test/mc_voice.pwn" -isampvoice31/server -isamp-stdlib -ipawn-stdlib -oServer/filterscripts/mc_voice.amx \
  '-;+' '-(+' MC_SIDE_SCRIPT=1 | tail -2
"$pawncc" "$repo/source/samp/test/mc_keys.pwn" -isamp-stdlib -ipawn-stdlib -oServer/filterscripts/mc_keys.amx '-;+' '-(+' | tail -2
mode=mc_test
if [ -n "$plugin" ]; then
  mode=cef_test
  cp "$plugin/components/malaycity.so" Server/components/
  "$pawncc" "$repo/server/test/cef_test.pwn" -i"$plugin/include" -isamp-stdlib -ipawn-stdlib -oServer/gamemodes/cef_test.amx '-;+' '-(+' | tail -2
  mkdir -p Server/scriptfiles
  echo http://127.0.0.1:8080/ > Server/scriptfiles/cef_site.txt
  nohup python3 -m http.server 8080 --directory "$repo/server/web" > site.log 2>&1 &
fi
unset LD_LIBRARY_PATH
MODE=$mode python3 - <<'P'
import json, os
p = "Server/config.json"
c = json.load(open(p)) if os.path.exists(p) else {}
c.setdefault("pawn", {}).update({"main_scripts": [os.environ["MODE"] + " 1"], "side_scripts": ["filterscripts/mc_voice", "filterscripts/mc_keys"]})
c.setdefault("rcon", {}).update({"password": "mcrcon4", "enable": True})
c.setdefault("game", {}).update({"lag_compensation_mode": 1, "use_zone_names": True})
c["announce"] = False
json.dump(c, open(p, "w"), indent=4)
P
cd Server
mkfifo console
(exec 3<>console; nohup ./omp-server < console > ../server.log 2>&1 &)
cd ..
for _ in $(seq 60); do grep -q "Legacy Network started" server.log && break; sleep 0.5; done
grep "Legacy Network started" server.log || { cat server.log; exit 1; }
grep "\[VOICE\] ready" server.log || { cat server.log; exit 1; }
[ -z "$plugin" ] || grep "\[malaycity\] cef: on" server.log || { cat server.log; exit 1; }
