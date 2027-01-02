#!/usr/bin/env bash
# bash, tools/test_server/make_zip.sh, Linux: bina MALAYCITY_test_server.zip untuk Windows (START.bat satu klik): open.mp + SampVoice Plus rasmi
# (sha256 disemak) + plugin malaycity kita + mc_test + mc_voice + mc_keys + mc_server (/menu, bot MC_Walker) + cef_test (/cef, /cef2).
#   tools/test_server/make_zip.sh <folder kerja baru> <malaycity.dll>     -> <folder>/MALAYCITY_test_server.zip
# dan <folder>/phase_scripts/ (mc_test + mc_keys untuk ujian S1-S20 dalam game sebenar, tools/pc/final.py: radio di mesin yang sama, bukan internet)
set -euo pipefail
repo=$(cd "$(dirname "$0")/../.." && pwd)
plugin=$(realpath "$2")
mkdir "$1" && cd "$1"
get() { curl -fsSL -o "$2" "$1" && echo "$3  $2" | sha256sum -c -; }
get https://github.com/openmultiplayer/open.mp/releases/download/v1.6.7.3218/open.mp-win-x86.zip omp.zip \
  db44b6cedc78e79fa4c7470ec81186ad9e880ad34529ae78fddfea70ec603223
get https://github.com/Walter-Correa/SampVoice-Plus/releases/download/v1.8.1/SampVoice-Plus-Server-Windows.zip voice.zip \
  576b2481649e07d5fdea6de88d7679263ad52dda9ff2f43d8b43cacd95c47b8d
mkdir omp voice pawn
unzip -q omp.zip -d omp && unzip -q voice.zip -d voice
curl -fsSL https://github.com/pawn-lang/compiler/releases/download/v3.10.10/pawnc-3.10.10-linux.tar.gz | tar xz -C pawn
git clone -q --depth 1 https://github.com/pawn-lang/samp-stdlib.git
git clone -q --depth 1 https://github.com/pawn-lang/pawn-stdlib.git
git clone -q --depth 1 --branch v3.1 https://github.com/CyberMor/sampvoice.git sampvoice31

top=MALAYCITY_test_server; S=$top/Server
mkdir -p $S/{components,gamemodes,filterscripts,scriptfiles,models,npcmodes/recordings} $top/licenses
cp omp/Server/omp-server.exe omp/Server/bans.json $S/
cp omp/Server/components/*.dll voice/components/sampvoice.dll "$plugin" $S/components/
cp voice/LICENSE $top/licenses/SampVoice-Plus-LICENSE.txt
cp voice/THIRD-PARTY-NOTICES.txt $top/licenses/SampVoice-Plus-THIRD-PARTY-NOTICES.txt

pawncc=$(find "$PWD/pawn" -type f -name pawncc)
compile() {  # <skrip> <folder> [takrif ...]
  local src=$repo/source/samp/test/$1.pwn out=$S/$2/$1.amx; shift 2
  [ -f "$src" ] || src=$repo/server/test/$(basename "$src")
  LD_LIBRARY_PATH=$(dirname "$(find "$PWD/pawn" -name libpawnc.so)") "$pawncc" "$src" -i"$repo/server/include" -isampvoice31/server -isamp-stdlib -ipawn-stdlib \
    "-o$out" '-;+' '-(+' "$@"
  test -f "$out" && cp "$src" "$(dirname "$out")/"
}
compile mc_test gamemodes -d3 MC_OPENMP=1 MC_PUBLIC_RADIO=1
compile mc_voice filterscripts MC_SIDE_SCRIPT=1
compile mc_server filterscripts
compile mc_keys filterscripts
compile cef_test filterscripts MC_SIDE_SCRIPT=1
printf 'https://malaycity.com/ceftest/' > $S/scriptfiles/cef_site.txt
mkdir -p "$top/upload_to_hosting" && cp -r "$repo/server/web" "$top/upload_to_hosting/ceftest"
mkdir phase_scripts
compile mc_test ../../phase_scripts -d3 MC_OPENMP=1
cp $S/filterscripts/mc_keys.amx phase_scripts/
for r in walk show aim drive surf arms para low; do
  python3 "$repo/source/samp/test/npc/make_rec.py" "$S/npcmodes/recordings/mc_$r.rec" $r
done

python3 - omp/Server/config.json $S/config.json <<'P'
import json, sys
c = json.load(open(sys.argv[1]))
c.update(name="MALAYCITY TEST", announce=False, max_players=20, max_bots=5, website="malaycity.com")
c["artwork"]["enable"] = False
c["game"].update(lag_compensation_mode=1, use_zone_names=True)
c["pawn"].update(main_scripts=["mc_test 1"], side_scripts=["filterscripts/mc_server", "filterscripts/mc_voice", "filterscripts/mc_keys", "filterscripts/cef_test"])
c["rcon"].update(enable=True, password="mcrcon4")
c["sampvoice"] = {"port": 7778}  # UDP, tetap (lalai: nombor lain setiap kali)
json.dump(c, open(sys.argv[2], "w"), indent=4)
P
for f in START.bat BACA_DULU.txt; do sed 's/\r*$/\r/' "$repo/tools/test_server/$f" > "$top/$f"; done
zip -qr9 $top.zip $top
ls -la $top.zip
