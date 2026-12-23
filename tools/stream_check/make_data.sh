#!/bin/bash
# Bash, tools/stream_check/make_data.sh. Bina semula nada ujian dalam data/ (dijana sendiri, tiada lagu sebenar).
# Perlu ffmpeg dengan libmp3lame + libvorbis. Fail yang sudah ada dalam repo dibuat dengan ffmpeg arahan di bawah.
set -e
cd "$(dirname "$0")/data"
tone() { echo "sine=frequency=$1:sample_rate=$2:duration=$3,volume=4"; }
IN="-hide_banner -loglevel error -y"
OUT="-map_metadata -1 -fflags +bitexact -flags:a +bitexact"
ffmpeg $IN -f lavfi -i "$(tone 440 44100 4)" $OUT -ac 2 -c:a libmp3lame -b:a 64k -write_id3v1 0 -id3v2_version 0 tone440.mp3
ffmpeg $IN -f lavfi -i "$(tone 660 22050 4)" $OUT -ac 1 -c:a libmp3lame -b:a 32k -write_id3v1 0 -id3v2_version 0 tone660.mp3
ffmpeg $IN -f lavfi -i "$(tone 880 44100 4)" $OUT -ac 2 -c:a libvorbis -q:a 0 -metadata ARTIST="Tone Maker" \
  -metadata TITLE="Eight Eighty" tone880.ogg
ffmpeg $IN -f lavfi -i "$(tone 550 32000 4)" $OUT -ac 1 -c:a libvorbis -q:a 0 -metadata ARTIST="Tone Maker" \
  -metadata TITLE="Five Fifty" tone550.ogg
ls -l
