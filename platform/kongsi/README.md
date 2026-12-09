# platform/kongsi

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
| `../include/mc_bunyi.h` | Antara muka dengan platform: `mc_bunyi_sedia`, `mc_bunyi_status` (baris status log), dan yang platform sediakan: `mc_bunyi_log`, `mc_bunyi_peranti_dibuka`. |

Sama dengan Android: pencampur, kesan, HRTF ("Positional sound" dalam tetapan Audio game, `alcDeviceEnableHrtfMOB`),
tetapan War Drum (`alConfigMob.c`), jeda/sambung. Beza: keluaran sahaja (SDL ganti OpenSL ES).

| Platform | Keluaran | Keadaan |
|---|---|---|
| iOS | SDL CoreAudio + `platform/ios/platform/MCBunyiSesi.swift` (Playback + campur) | ditulis 9 Dis, uji Linux lulus, tunggu uji iPhone |
| PC | SDL (WASAPI/DirectSound) | F6 |
| Android 32 + 64 | backend OpenSL asal (`OpenALSoftInt.c` asal) | F5 |

Uji tanpa telefon (Linux, SDL dibina dengan pemacu `disk`): buka peranti dengan parameter game (`ALC_FREQUENCY` 22050),
main nada 440 Hz, fail keluaran SDL disemak: 44100 Hz stereo, nada 440 Hz keluar, jeda/sambung dan HRTF berfungsi.

Lesen: OpenAL Soft LGPL-2 (`game/.../thirdparty/openal-soft-1.15.1/COPYING`), kod kita GPL-3.
