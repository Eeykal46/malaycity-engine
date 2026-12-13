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
