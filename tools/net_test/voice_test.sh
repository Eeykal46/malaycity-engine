#!/bin/bash
# Bash, tools/net_test/voice_test.sh, Linux (CI .github/workflows/samp_test.yml, lepas langkah bina + server open.mp).
# Ujian voice chat M4 dengan plugin SampVoice SEBENAR (tak diubah) atas open.mp + source/samp/test/mc_voice.pwn: dua client ujian = kod
# voice app yang sama (source/samp/core/voice.cpp + voice_sound.cpp + teras SampVoice Plus). Voice_T bercakap ke mikrofon palsu (nada
# 440 Hz), Voice_L mendengar lewat peranti bunyi palsu yang mengukur nada, arah, kuat dan putus-putus. 12 langkah /voicetest: tengah,
# kiri, kanan, jauh, 100 m, saluran semua orang, kereta, objek, tempat yang bergerak, dibisukan, 40%, dunia lain.
# Butang TALK (M4b): tekan pertama = telefon tanya kebenaran mikrofon, langkah 1 = ditahan, langkah 2 = dikunci dengan ketik dua kali;
# langkah lain tekan kekunci terus. Pulau "Talking" (mic st 1) = 11 langkah: semua kecuali 10, dibisukan server.
# Voice_O masuk selepas ujian bermula, Voice Chat OFF dalam launcher (voicechat=0): langkah 6 (saluran semua orang) pun dia tak dengar, tiada
# butang TALK, dan mikrofonnya tak dibuka walaupun ditekan.
#
#   tools/net_test/voice_test.sh <nama> <plugin sampvoice.so komponen open.mp> <mc_voice.amx> <folder Server> [3]
#
# 3 = plugin keluarga 3.x (server lama): SvStreamParameterSet tak pernah dihantar ke app, jadi langkah 11 kekal kuat.
# Keluar 1 kalau ada yang gagal. Log: voice_<nama>_{server,talk,listen,off}.log
set -u
NAME=$1 PLUGIN=$2 AMX=$3 SERVER=$4
QUIET="level 10% left 10% right" KIND="SampVoice Plus server"
if [ "${5:-}" = 3 ]; then QUIET="level 2" KIND="SampVoice 3.1 server"; fi
cd "$(dirname "$0")/../.."
S=$PWD/voice_server_$NAME
rm -rf "$S" && cp -r "$SERVER" "$S" && cp "$PLUGIN" "$S/components/sampvoice.so" && cp "$AMX" "$S/gamemodes/mc_voice.amx"
python3 -I - "$S/config.json" <<'P'
import json, sys
c = json.load(open(sys.argv[1]))
c.setdefault("pawn", {}).update({"main_scripts": ["mc_voice 1"], "side_scripts": []})
c["announce"] = False
c.setdefault("rcon", {})["password"] = "voicetest"
c.setdefault("network", {})["port"] = 7777
json.dump(c, open(sys.argv[1], "w"), indent=1)
P
LOG=voice_${NAME}
(cd "$S" && exec ./omp-server < /dev/null) > "${LOG}_server.log" 2>&1 &
SERVER_PID=$!
for i in $(seq 60); do grep -q "Legacy Network started" "${LOG}_server.log" && break; sleep 0.5; done
grep -q "\[VOICE\] ready, stream for everyone made" "${LOG}_server.log" || { cat "${LOG}_server.log"; echo "the voice plugin did not start"; exit 1; }

TALK=("on:voice:_ready,=button:0.4@0.3" "on:[VOICE]_step_1:=button:5@1" "on:[VOICE]_step_2:=button:lock:5@1" "on:[VOICE]_step_6:=talk:90:5@1")
for step in 3 4 5 7 8 9 10 11 12; do TALK+=("on:[VOICE]_step_$step:=talk:66:5@1"); done
./build/samp_test 127.0.0.1 7777 Voice_T 124 bot_spawn connected mic:440 micask:yes "${TALK[@]}" \
  "line:voice: SampVoice mark added to ClientJoin (protocol 11, microphone yes)" "line:voice: ready," "exact:11:Microphone transmission started" \
  "exact:1:FAKE phone asks for the microphone" 'exact:1:UI note_srv|Microphone ready' 'line:UI tk {"v":1,"x":0,"k":66}' 'line:UI tk {"v":1,"x":1,"k":66}' \
  'exact:11:UI mic {"st":1' 'exact:1:UI mic {"st":2' 'order:UI mic {"st":1|UI mic {"st":2' \
  "none:voice ERROR" "none:FAKE voice heard" > "${LOG}_talk.log" 2>&1 &
TALKER=$!
(sleep 14; exec ./build/samp_test 127.0.0.1 7777 Voice_O 70 bot_spawn connected cfg:voicechat=0 mic:440 micask:yes "on:voice:_ready,=button:5@3" \
  "line:turned OFF in the settings" "line:voice: SampVoice mark added to ClientJoin" "line:voice: ready," "none:FAKE voice heard" "none:FAKE voice starts" \
  'none:UI tk {"v":1' "none:UI spk [[" "none:FAKE phone asks for the microphone" "none:Microphone transmission started" "none:voice ERROR") \
  > "${LOG}_off.log" 2>&1 &
OFF=$!
sleep 1.5
# arah + kuat: satu baris "heard" selepas setiap langkah yang patut kedengaran, tiada langsung untuk langkah 5, 10 (dibisukan server:
# mikrofon tak hantar, jadi 11 penghantaran), 12
rl=0
./build/samp_test 127.0.0.1 7777 Voice_L 121 bot_spawn connected wait:4 cmd:/voicetest \
  "line:voice: SampVoice mark added to ClientJoin (protocol 11, microphone no)" "line:voice: ready, $KIND, sound device running" \
  "exact:9:FAKE voice heard" "exact:9:FAKE voice starts" "none:NO TEST TONE" "count:7:, 0 gaps" \
  "between:step 1:|440 Hz|step 2:" "between:step 1:|in the middle, level 2|step 2:" "between:step 2:|FAKE voice heard|step 3:" \
  "between:step 2:|from the left, level|step 3:" "between:step 3:|from the right, level|step 4:" "between:step 4:|in the middle, level 4% left|step 5:" \
  "between:step 6:|in the middle, level 2|step 7:" "between:step 7:|from the left, level|step 8:" "between:step 8:|from the right, level|step 9:" \
  "between:step 9:|moving from left to right|step 10:" "between:step 11:|in the middle, $QUIET|step 12:" \
  'line:UI spk [[|"Voice_T","Near","FF0000"]]' 'line:UI spk [[|"Voice_T","Everyone",' 'line:UI spk [[|"Voice_T","Car radio",' \
  "line:UI spk []" 'none:UI tk {"v":1' "none:voice ERROR" "none:Speaker started|Voice_L" > "${LOG}_listen.log" 2>&1 || rl=$?
rt=0; wait $TALKER || rt=$?
ro=0; wait $OFF || ro=$?
alive=0; kill -0 $SERVER_PID 2>/dev/null && alive=1
kill $SERVER_PID 2>/dev/null
for f in "${LOG}_server.log" "${LOG}_talk.log" "${LOG}_listen.log" "${LOG}_off.log"; do echo "::group::$f"; cat "$f"; echo "::endgroup::"; done
python3 -I - "${LOG}_talk.log" "${LOG}_listen.log" <<'P'
import re, sys
talk = [float(x) for x in re.findall(r"BOT talks at ([\d.]+)", open(sys.argv[1]).read())]
hear = [float(x) for x in re.findall(r"FAKE voice starts at ([\d.]+)", open(sys.argv[2]).read())]
late = [round(1000 * (h - max(t for t in talk if t <= h))) for h in hear if any(t <= h for t in talk)]
print("delay from the key press to the first sound: %s ms" % late)
good = bool(late) and sorted(late)[len(late) // 2] < 500
print("CHECK the voice arrives within half a second   %s" % ("PASS" if good else "FAIL"))
sys.exit(not good)
P
rd=$?
{ grep -h "^CHECK\|checks failed" "${LOG}_talk.log" "${LOG}_listen.log" "${LOG}_off.log"; } | sed "s/^/[$NAME] /"
grep -h "\[SAMP\] FAKE voice heard" "${LOG}_listen.log" | sed 's/.*FAKE/FAKE/'
echo "server alive at the end: $alive"
test $rl -eq 0 && test $rt -eq 0 && test $ro -eq 0 && test $rd -eq 0 && test $alive -eq 1
