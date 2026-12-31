# platform/shared

Kod platform yang **dikongsi** iOS, Android dan PC, supaya semua platform dapat fungsi yang sama (peraturan user 9 Dis 2026:
`docs/PELAN_FASA.md` bahagian "Peraturan semua platform"). Folder khusus platform (`platform/ios`, `platform/android`, `platform/pc`)
cuma sediakan bahagian kecil yang memang lain. Peta penuh: `platform/README.md`.

| Folder | Isi |
|---|---|
| `cmake/` | `engine.cmake`: unit GTA (pintu `source/doors` ditampal oleh `units.py`), SDL2, bunyi, SA-MP, RakNet, Vorbis, TLS dengan flag yang sama. `platform/<nama>/CMakeLists.txt` include fail ni |
| `oswrapper/` | lapisan OS game atas SDL2: tetingkap + gambar (`os_video`), sentuhan + gamepad + papan kekunci (`os_input`, `os_events`), fail (`os_files`), thread (`os_thread`), mula enjin (`os_run`). Setiap platform tulis beberapa fungsi kecil sahaja (`McScreenHz`, `McPresent`, ...: senarai di kepala `os_wrapper.inl`) |
| `files/` | `mc_files.cpp`: indeks fail data (huruf besar / kecil tak dikira), fail dalam APK |
| `system/` | `mc_log.c`: `log.txt`, 5 log lama, `crash.txt`. `mc_crash_posix.c`: menangkap crash di iOS + Android (PC: `platform/pc/cpp/mc_pc_crash.c`). Platform sediakan `mc_sys_*` (`include/mc_system.h`) |
| `ndk/` | header NDK Android yang unit GTA minta (`jni.h`, `android/log.h`, `android/asset_manager.h`) untuk platform yang tiada: iOS dan PC |
| `launcher/` | `mc_launcher.c`: hasil PLAY dalam memori; `hide_settings.js`, `samp_settings.js`, `setting_rows.js`, `voice_settings.js`: skrip atas HTML launcher |
| `cache/` | cache muat GTA ikut suis SA-MP |
| `loading/` | `mc_loading.cpp`: muatan GTA → skrin muat "cip M" (`source/ui/mcui/loading.js`), SA-MP ON dan OFF. Telefon ingat masa setiap tanda GTA (`mc_cache/loading_samp.txt`, `loading_gta.txt`), jadi cahaya ikut masa sebenar, bukan bilangan tanda |
| `openal/` | bunyi game |
| `microphone/` | mikrofon voice chat (48000 Hz mono), semua platform: `mc_microphone.cpp` = thread buka / tutup + simpanan sampel; `mc_microphone_test.cpp` = ujian mikrofon tab Voice launcher (dengar 4 saat, mainkan balik). Peranti: Android `Microphone.java`, iPhone `platform/ios/platform/MCMicrophone.swift`, PC `platform/pc/cpp/mc_pc_microphone.cpp` |
| `include/` | header C semua di atas |
| `app_files_unused.txt` | folder fail APK GTA yang tak dibungkus dalam app (Social Club, gambar intro Rockstar, fon app asal): kod game tak pernah membukanya |

## `openal/`: bunyi game
OpenAL Soft 1.15.1 **game** (`game/gtasa-android-matching/thirdparty/openal-soft-1.15.1`, salinan yang sama dalam
libGTASA Android, dibaca terus, tak diubah) + backend keluaran SDL2 kita.

| Fail | Isi |
|---|---|
| `openal_sdl.c` | Unity build macam `Code/Android/OpenALSoftInt.c` asal: sumber dan susunan sama, tanpa backend Android (OpenSL, AudioTrack). |
| `alc_sdl.c` | Backend SDL (dimasukkan dalam `openal_sdl.c`). Format sama dengan OpenSL Android: 44100 Hz, stereo, 16-bit, 2 x 2048 sampel. `PauseOpenSLES` (game jeda bila app ke latar belakang) jeda peranti SDL. |
| `config.h` | `config.h` OpenAL Soft untuk platform SDL (asal: config Android): backend SDL dalam slot `core`, saiz `long` ikut sasaran. |
| `../include/mc_audio.h` | Antara muka dengan platform: `mc_audio_setup`, `mc_audio_status` (baris status log), dan yang platform sediakan: `mc_audio_log`, `mc_audio_device_opened`. `mc_audio_set_mixer`: bunyi tambahan atas campuran game (suara voice chat, `source/samp/core/voice_sound.cpp`). |

Sama dengan Android: pencampur, kesan, HRTF ("Positional sound" dalam tetapan Audio game, `alcDeviceEnableHrtfMOB`),
tetapan War Drum (`alConfigMob.c`), jeda/sambung. Beza: keluaran sahaja (SDL ganti OpenSL ES).

| Platform | Keluaran | Keadaan |
|---|---|---|
| iOS | SDL CoreAudio + `platform/ios/platform/MCAudioSession.swift` (Playback + campur) | ditulis 9 Dis, uji Linux lulus, tunggu uji iPhone |
| PC | SDL (WASAPI, DirectSound; PC tanpa peranti bunyi: senyap, game terus) | F6 P1 |
| Android 32 + 64 | SDL (OpenSL ES, macam GTA asal), backend yang sama dengan iOS | F5, jalan dalam emulator 27 Dis |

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
| iOS, Android 32 + 64 | `oswrapper/os_run.inl` (`PrepareData`) + `os_files.inl` (`OS_FileOpen`) |
| PC | sama (`oswrapper` yang sama) |

## `launcher/`: skrip atas HTML launcher

`source/ui/launcher/index.html` sama untuk semua platform. Native pasang empat skrip ni selepas halaman dimuat, ikut susunan (ujian guna susunan
yang sama: `tools/layout_check/launcher_scripts.py`):

1. `setting_rows.js`: bingkai panel kekal di tempatnya bila barisnya ditatal, dan jenis baris tambahan: slider (jari: tekan atau tarik di
   mana-mana atas bar) dan baris yang mengisi dirinya sendiri.
2. `voice_settings.js`: tab **Voice**, sama di PC, Android dan iPhone (user 31 Dis 2026 20:48): Voice Chat, senarai mikrofon, Microphone Volume,
   Microphone Test, Voices Volume. Telefon: `mcPhoneVoiceTab()` selepas langkah 3; PC: dalam `mcPcTabs()`. Apa yang native perlu ada: kepala fail tu.
3. `hide_settings.js`: `mcHideSettings(["firstPerson"], noMusic)` sorok tetapan dan butang yang belum berfungsi.
4. `samp_settings.js`: tab **SA-MP** di depan tetapan: Server Address, SA-MP Client, FPS Limit. Keluar hanya bila native kata enjin ada
   SA-MP. Native perlu:

| `getSettings()` | Maksud | `setSetting(kunci, nilai)` |
|---|---|---|
| `sampAllowed` | `true` = enjin ada SA-MP | |
| `samp` | suis SA-MP | simpan (lalai hidup) |
| `sampAddress` | `host:port`, `""` = cari server ujian dalam WiFi | simpan; masa PLAY hantar ke `mc_samp_server_address` |
| `sampFps` | `mc_samp_config_get(<data>/SAMP/sa-mp.cfg, "fpslimit", 60)` | `mc_samp_config_set` |
| `screenHz` | kadar skrin tertinggi (90 / 120 = butang FPS tambahan) | |
| `voice`, `voicesVolume`, `micVolume` | `sa-mp.cfg`: `voicechat` (1), `voicevolume` (100), `micvolume` (100) | `mc_samp_config_set` |
| `microphone` | nama mikrofon yang dipilih, `""` = yang lalai dalam telefon / Windows | tetapan launcher |

`query` (kiraan pemain) guna `sampAddress` kalau ada. iOS: `platform/ios/launcher/Bridge/MCBridge.swift`. Android:
`LauncherActivity.java`. PC: `platform/pc/launcher/launcher.cpp`. Semakan rupa +
tingkah laku: `tools/demo/check_launcher.py` (telefon), `tools/demo/check_pc.py` (PC).

**Mikrofon Bluetooth** tak ada dalam senarai telefon: bila ia dibuka, telefon tukar semua bunyi game ke kualiti panggilan. Fon telinga Bluetooth
tetap berbunyi penuh, dan suara diambil dari mikrofon telefon. PC: Windows menyenaraikannya, jadi ia ada.
