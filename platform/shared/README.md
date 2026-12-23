# platform/shared

Kod platform yang **dikongsi** iOS, PC dan Android, supaya semua platform dapat fungsi yang sama (peraturan user 9 Dis
2026: `docs/PELAN_FASA.md` bahagian "Peraturan semua platform"). Lapisan khusus platform (`platform/ios`, nanti
`platform/windows`, `platform/android`) cuma sediakan bahagian kecil yang memang lain (log, sesi audio iOS).

## `openal/`: bunyi game
OpenAL Soft 1.15.1 **game** (`game/gtasa-android-matching/thirdparty/openal-soft-1.15.1`, salinan yang sama dalam
libGTASA Android, dibaca terus, tak diubah) + backend keluaran SDL2 kita.

| Fail | Isi |
|---|---|
| `openal_sdl.c` | Unity build macam `Code/Android/OpenALSoftInt.c` asal: sumber dan susunan sama, tanpa backend Android (OpenSL, AudioTrack). |
| `alc_sdl.c` | Backend SDL (dimasukkan dalam `openal_sdl.c`). Format sama dengan OpenSL Android: 44100 Hz, stereo, 16-bit, 2 x 2048 sampel. `PauseOpenSLES` (game jeda bila app ke latar belakang) jeda peranti SDL. |
| `config.h` | `config.h` OpenAL Soft untuk platform SDL (asal: config Android): backend SDL dalam slot `core`, saiz `long` ikut sasaran. |
| `../include/mc_audio.h` | Antara muka dengan platform: `mc_audio_setup`, `mc_audio_status` (baris status log), dan yang platform sediakan: `mc_audio_log`, `mc_audio_device_opened`. |

Sama dengan Android: pencampur, kesan, HRTF ("Positional sound" dalam tetapan Audio game, `alcDeviceEnableHrtfMOB`),
tetapan War Drum (`alConfigMob.c`), jeda/sambung. Beza: keluaran sahaja (SDL ganti OpenSL ES).

| Platform | Keluaran | Keadaan |
|---|---|---|
| iOS | SDL CoreAudio + `platform/ios/platform/MCAudioSession.swift` (Playback + campur) | ditulis 9 Dis, uji Linux lulus, tunggu uji iPhone |
| PC | SDL (WASAPI/DirectSound) | F6 |
| Android 32 + 64 | backend OpenSL asal (`OpenALSoftInt.c` asal) | F5 |

Uji tanpa telefon (Linux, SDL dibina dengan pemacu `disk`): buka peranti dengan parameter game (`ALC_FREQUENCY` 22050),
main nada 440 Hz, fail keluaran SDL disemak: 44100 Hz stereo, nada 440 Hz keluar, jeda/sambung dan HRTF berfungsi.

Lesen: OpenAL Soft LGPL-2 (`game/.../thirdparty/openal-soft-1.15.1/COPYING`), kod kita GPL-3.

## `cache/`: cache muat GTA ikut suis SA-MP

`mc_cache.cpp` (C++17, `../include/mc_cache.h`). GTA bina `MODELS\MINFO.BIN` (ID model setiap DFF dalam IMG) dan
`CINFO.BIN` (kotak col, ColDef, IPL) sekali, lepas tu percaya selamanya. SA-MP ON tambah `SAMP.IMG`, `SAMPCOL.IMG` dan
IDE SA-MP, jadi cache mod OFF salah untuk ON (uji iPhone 9 Dis 16:11: ~1550 DFF `samp.img` tak didaftar).

| Fungsi | Dipanggil | Kerja |
|---|---|---|
| `mc_cache_check(akar, samp, laporan)` | platform, sekali selepas launcher, sebelum indeks data | cop data (nama, saiz, masa ubah fail `.ide .ipl .img .col .dat .txd .dff`) setiap mod dalam `mc_cache/cop_samp.txt` / `cop_gta.txt`; berubah = cache mod tu dibuang, GTA bina semula |
| `mc_cache_redirect(nama, keluar)` | `OS_FileOpen` platform, setiap fail (baca + tulis) | SA-MP ON: `MINFO.BIN` → `mc_cache/samp_minfo.bin`, `CINFO.BIN` → `mc_cache/samp_cinfo.bin`. OFF: tempat asal GTA |

| Platform | Keadaan |
|---|---|
| iOS | `SDL_ios.cpp` main() + `OSWrapperIOS.cpp` OS_FileOpen; uji Linux lulus (9 Dis), tunggu uji iPhone |
| PC, Android 32 + 64 | F5/F6: panggil dua fungsi yang sama dari lapisan fail platform |

## `launcher/`: tab SA-MP launcher

`samp_settings.js` dipasang selepas `index.html` launcher dimuat (HTML tak diubah). Tab **SA-MP** di depan tetapan: Server Address, SA-MP Client,
FPS Limit. Keluar hanya bila native kata enjin ada SA-MP. Native perlu:

| `getSettings()` | Maksud | `setSetting(kunci, nilai)` |
|---|---|---|
| `sampAllowed` | `true` = enjin ada SA-MP | |
| `samp` | suis SA-MP | simpan (lalai hidup) |
| `sampAddress` | `host:port`, `""` = cari server ujian dalam WiFi | simpan; masa PLAY hantar ke `mc_samp_server_address` |
| `sampFps` | `mc_samp_config_get(<data>/SAMP/sa-mp.cfg, "fpslimit", 60)` | `mc_samp_config_set` |
| `screenHz` | kadar skrin tertinggi (90 / 120 = butang FPS tambahan) | |

`query` (kiraan pemain) guna `sampAddress` kalau ada. iOS: `platform/ios/launcher/Bridge/MCBridge.swift`. Android F5, PC F6: skrip yang sama. Semakan rupa +
tingkah laku: `tools/demo/check_launcher.py`.
