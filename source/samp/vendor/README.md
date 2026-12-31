# source/samp/vendor: pustaka pihak ketiga client SA-MP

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
- Dipakai oleh `source/samp/core/font.cpp` (atlas glyph nametag S3). Pelaksanaan dicompile sekali dalam
  `source/samp/core/stb_truetype_impl.cpp` (amaran stb disenyapkan di situ sahaja).

## `dr_mp3/`: dr_mp3 0.7.5

- Asal: [mackron/dr_libs](https://github.com/mackron/dr_libs) `dr_mp3.h`, commit `dfbebc3` (master, 23 Dis 2026), tak diubah.
  David Reid, dari minimp3 (lieff). Domain awam atau MIT-0 (pilih; teks lesen di hujung fail).
- Dipakai oleh `source/samp/core/audio_decoder.cpp` (S17b PlayAudioStream: MP3). Hanya penyahkod frame peringkat rendah
  (`drmp3dec_*`), semua `static`.

## `xiph/`: libogg + libvorbis (nyahkod Ogg Vorbis)

- Asal: [xiph/ogg](https://github.com/xiph/ogg) commit `06a5e02` (selepas 1.3.6) dan [xiph/vorbis](https://github.com/xiph/vorbis)
  commit `1b75110` (selepas 1.3.7, master: baiki buku kod rosak yang minta memori tindanan besar). BSD 3 fasal, fail
  `COPYING` di setiap folder. Kod tak diubah; fail pengekod yang tak perlu untuk nyahkod tak disalin.
- Fail kita: `mc_vorbis.c` + `mc_vorbis.h` (bait masuk, sampel 16-bit keluar, lagu berantai radio Ogg) dan
  `include/ogg/config_types.h`. `mc_vorbis.c` masukkan semua fail Xiph sebagai **satu unit C**, jadi setiap sistem bina cuma
  tambah satu fail:

  ```
  cc -std=gnu11 -O2 -w -Isource/samp/vendor/xiph/include -c source/samp/vendor/xiph/mc_vorbis.c
  ```

  iOS: `platform/ios/CMakeLists.txt` sasaran `mc_vorbis`. Android / PC: tambah bila build SA-MP dibuat.

## `mbedtls/`: Mbed TLS (lagu `https://`, S19c)

- Asal: [Mbed-TLS/mbedtls](https://github.com/Mbed-TLS/mbedtls) tag **v4.1.2** (cawangan sokongan panjang 4.1, dibaiki sampai Mac
  2029) dengan submodule TF-PSA-Crypto; commit dalam `mbedtls/UPSTREAM.txt`. Apache-2.0 **atau** GPL-2.0-or-later (pilih; `LICENSE`).
- Disalin oleh skrip, bukan dengan tangan: `tools/vendor/update_mbedtls.sh v4.1.2 <folder kerja kosong>`. Skrip jana fail yang
  perlu dijana, ambil hanya fail yang ada isi dengan tetapan kita (di x86-64, arm64 atau armv7), dan ratakan folder jadi `include/` + `src/`.
  Kod tak diubah.
- Fail kita: `mc_tls.c` + `mc_tls.h` (client kecil: sambung, semak sijil, hantar, terima), `mc_tls_config.h` + `mc_crypto_config.h`
  (client TLS 1.2 + 1.3 sahaja; skrip letak salinannya di tempat `mbedtls/mbedtls_config.h` + `psa/crypto_config.h`).
- Bina (semua platform, tiada `-D`): `mc_tls.c` + `src/*.c`, C11 GNU, `-Isource/samp/vendor/mbedtls/include -Isource/samp/vendor/mbedtls/src`.
  iOS: sasaran `mc_tls`. Android / PC: tambah bila build SA-MP dibuat (Windows: juga `bcrypt.lib`).
- Akar sijil: `source/ui/mcui/ca/cacert.pem` (senarai Mozilla dari pakej PyPI `certifi`, MPL-2.0), dibuat oleh
  `tools/vendor/update_roots.py`.
- **Kemas kini** bila ada pembaikan keselamatan (tag 4.1.x baru) dan sebelum setiap keluaran app: dua skrip tu, kemudian CI "SA-MP test".

## `sampvoice/`, `opus/`, `rnnoise/`: voice chat (M4)

- Asal (commit penuh dalam `UPSTREAM.txt` setiap folder): [SampVoice Plus](https://github.com/Walter-Correa/SampVoice-Plus) 1.8.1 `43f35c8` (teras client
  `client/core` + SDK mudah alih `client/mobile` + `common`; MPL-2.0 tanpa "Incompatible With Secondary Licenses", jadi boleh dengan GPL-3),
  [opus](https://github.com/xiph/opus) 1.5.2 (BSD), [rnnoise](https://github.com/xiph/rnnoise) `6cbfd53` (BSD, commit yang SampVoice Plus guna).
- Disalin oleh skrip: `tools/vendor/update_voice.sh <folder kerja kosong>`. Kod **tak diubah**, kecuali satu kunci (mutex) yang tertinggal dalam SampVoice Plus:
  `tools/vendor/voice_key_log.patch` (1 Jan 2027, dijumpai ujian paket rawak "double free": server membuang kekunci bercakap tepat semasa pemain menekannya). Opus: kod C sahaja (tiada DNN, tiada assembler), pengekod
  + penyahkod satu aliran. Versi baru = tukar commit dalam skrip, jalankan, kemudian CI "SA-MP test" (kumpulan M4 voice) + build Android + iOS.
- Fail kita: `sampvoice/compat/bass.h` (jenis + nombor yang kod SampVoice sebut; bukan fail BASS), `sampvoice/compat/rnnoise_restart.c` (SampVoice Plus
  bocor 0.7 KB setiap kali pembuang bising dimulakan semula; dibaiki dari luar, dijumpai oleh `tools/voice_check/voice_packets.cpp`) dan `opus/config.h`. Fungsi bunyi ditulis dalam
  `source/samp/core/voice_sound.cpp` dan diberi lewat `get_bass_proc`, jadi tiada pustaka BASS langsung.
- Bina: sasaran `mc_voice` (C++20, dengan exception + RTTI), `mc_opus`, `mc_rnnoise` dalam `platform/shared/cmake/engine.cmake`. Kod kita panggil C API
  `svplus_mobile.h` sahaja (`source/samp/core/voice.cpp`). Nama `compute_rnn` ditukar dengan `-D` (nama sama ada dalam opus), macam CMake asal mereka.
