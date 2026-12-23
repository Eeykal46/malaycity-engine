# mc/samp/vendor: pustaka pihak ketiga client SA-MP

## `raknet/`: RakNet 2.x edisi RakSAMP

- Asal: client Android MALAYCITY lama (`MALAYCITY_FULL`, `mobile/app/src/main/cpp/samp/vendor/raknet`, baca sahaja),
  disalin 9 Dis 2026. RakNet oleh Jenkins Software (Kevin Jenkins), header beri pilihan GPL v2 "or later" (jadi boleh
  dalam GPL-3). Folder `SAMP/` (jabat tangan, `gen_auth_key`, penyulitan paket, nombor RPC) dari RakSAMP (P3ti).
- Dicompile semua `*.cpp` + `SAMP/*.cpp` (macam client lama), C++17, `-funsigned-char` (sama Android ARM), `-w`,
  `-DNDEBUG` (semua platform, macam build release client lama: ~216 `assert()` RakNet mati; tanpa NDEBUG assert gagal
  = app abort). iOS: `platform/ios/CMakeLists.txt` sasaran `mc_raknet`. Android/PC: tambah bila build SA-MP dibuat.
- Perubahan dari salinan client lama (semua bertanda `MALAYCITY Engine`):
  1. `SAMP/samp_auth.cpp`, `SAMP/samp_netencr.cpp`: `#include "..//..//..//main.h"` jadi `#include "main.h"`.
  2. `SAMP/samp_auth.cpp`: `arch_ulong` terus `uint32_t` (SHA-1 32-bit). Client lama takrif `VER_x32=true` atau
     `=false`, dua-dua buat `#ifdef VER_x32` benar, jadi ia memang sentiasa `uint32_t`. Diuji: 5 pasangan cabaran/jawapan
     jadual server SA-MP sama tepat (`gen_auth_key`).
  3. Fail `*.cpp__` (tak dicompile oleh client lama) dibuang.

## `compat/`

- `main.h`: ganti `main.h` client lama untuk RakNet sahaja (`RAKSAMP_CLIENT`, `NETCODE_CONNCOOKIELULZ 0x6969`, header
  standard). `main.h` lama tarik JNI, BASS dan kod game.
- `malloc.h`: Darwin (iOS) tiada `<malloc.h>`; ganti dengan `<alloca.h>`. Platform lain terus ke `<malloc.h>` sistem.

## `stb/`: stb_truetype v1.19

- Asal: `stb_truetype.h` dari vendor ImGui client Android MALAYCITY lama (`MALAYCITY_FULL`, md5 sama dengan salinan
  kuzia15), disalin 13 Dis 2026 tanpa ubah. Sean Barrett, MIT atau domain awam (pilih; teks lesen di hujung fail).
- Dipakai oleh `mc/samp/core/font.cpp` (atlas glyph nametag S3). Pelaksanaan dicompile sekali dalam
  `mc/samp/core/stb_truetype_impl.cpp` (amaran stb disenyapkan di situ sahaja).

## `dr_mp3/`: dr_mp3 0.7.5

- Asal: [mackron/dr_libs](https://github.com/mackron/dr_libs) `dr_mp3.h`, commit `dfbebc3` (master, 23 Dis 2026), tak diubah.
  David Reid, dari minimp3 (lieff). Domain awam atau MIT-0 (pilih; teks lesen di hujung fail).
- Dipakai oleh `mc/samp/core/audio_decoder.cpp` (S17b PlayAudioStream: MP3). Hanya penyahkod frame peringkat rendah
  (`drmp3dec_*`), semua `static`.

## `xiph/`: libogg + libvorbis (nyahkod Ogg Vorbis)

- Asal: [xiph/ogg](https://github.com/xiph/ogg) commit `06a5e02` (selepas 1.3.6) dan [xiph/vorbis](https://github.com/xiph/vorbis)
  commit `1b75110` (selepas 1.3.7, master: baiki buku kod rosak yang minta memori tindanan besar). BSD 3 fasal, fail
  `COPYING` di setiap folder. Kod tak diubah; fail pengekod yang tak perlu untuk nyahkod tak disalin.
- Fail kita: `mc_vorbis.c` + `mc_vorbis.h` (bait masuk, sampel 16-bit keluar, lagu berantai radio Ogg) dan
  `include/ogg/config_types.h`. `mc_vorbis.c` masukkan semua fail Xiph sebagai **satu unit C**, jadi setiap sistem bina cuma
  tambah satu fail:

  ```
  cc -std=gnu11 -O2 -w -Imc/samp/vendor/xiph/include -c mc/samp/vendor/xiph/mc_vorbis.c
  ```

  iOS: `platform/ios/CMakeLists.txt` sasaran `mc_vorbis`. Android / PC: tambah bila build SA-MP dibuat.
