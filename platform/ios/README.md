# platform/ios

Lapisan iOS (F1) + launcher (F2). Rancangan: `docs/PELAN_FASA.md`, `RANCANGAN_F1.md`, `launcher/README.md`.

## Isi sekarang
Hanya yang khusus iPhone / iPad. Enjin, fail, bunyi, sentuhan, log dan UI HTML dikongsi: `platform/shared`, `source/` (peta: `platform/README.md`).
- `CMakeLists.txt`: `platform/shared/cmake/engine.cmake` + lapisan iOS (`oswrapper_ios`, `system_ios`) + launcher Swift (`swiftc` → `MCLauncher.o`), dipaut jadi `MalayCity.app`. Pilihan `-DMC_APK_ASSETS=<folder>`: bundle fail APK GTA (ikut `assetfile.txt`).
- `app/Info.plist.in`: Info.plist app.
- `include/`: header jenis Android palsu (dari port Linux Almamu) + shim `GLES2/` (ke OpenGLES.framework Apple) + `EGL/egl.h` minimum.
- `launcher/`: launcher Swift (WKWebView + jambatan `MCNative`) atas HTML `source/ui/launcher`. Dibuka dulu; PLAY mula enjin.
- `platform/OSWrapperIOS.cpp`: unity build `platform/shared/oswrapper` + `SDL_ios.cpp`.
- `platform/SDL_ios.cpp`: `main` (launcher dulu, kemudian enjin), dan fungsi kecil iOS yang `oswrapper` minta (kadar skrin, konteks GL, latar belakang).
- `platform/MCUiOverlay.swift`: UI dalam game (mcui) atas paparan GL. `platform/MCAudioSession.swift`: sesi audio iOS (Playback + campur, macam saluran media Android) + log laluan bunyi.
- `platform/MCMicrophone.swift`: mikrofon voice chat (AudioQueue 48000 Hz; sesi jadi Play and Record selama ia terbuka) + kebenaran telefon; senarai, pilihan dan rakaman ujian tab Voice launcher.
- `platform/mc_ios_system.c`: folder rumah/app, maklumat telefon, jejak crash. `platform/mc_ios_symbols.cpp`: label asm CStats untuk Mach-O.

## Fail di iPhone
- `MalayCity.app/assets/launcher/`: launcher HTML. `MalayCity.app/assets/`: fail APK GTA (CI ambil dari repo awam `kuzia15/samp-mobile` GTA-2.10, ikut `assetfile.txt`, tanpa folder dalam `platform/shared/app_files_unused.txt`).
- `Documents/` (Files > On My iPhone > MALAYCITY): data yang launcher muat turun (`texdb/`, `models/`, `anim/`, `audio/`, `data/`, `fonts/`, `Text/`, `SAMP/`, `stream.ini` ...), tekstur PVR sahaja. `.mc_index.json`: indeks fail yang dah disahkan.
- `Documents/SAMP/settings.ini`: tetapan launcher + nama pemain (bukan host/port/kata laluan).
- Fail user GTA dalam folder yang sama (`Documents/`), macam folder `files/` Android: simpanan `GTASAsf*.b`, `gta_sa.set`, `Adjustable.cfg` (salinan awal dari server, `keep`).
- `Documents/log.txt` (run ni), `log_previous.txt` ... `log_previous_5.txt` (lima run lepas), `crash.txt` (semua crash), `files.txt` (semua fail data yang enjin jumpa).
- `Documents/gamedata/`, `Documents/save/`: cara lama, diabaikan.

## Build
Di GitHub Actions: `.github/workflows/ios.yml` (macOS). Ringkasan (ralat, simbol link, saiz, isi bundle) keluar di halaman run; artifact `MalayCity-ipa`, `MalayCity-dSYM`, `ios-compile-log`.

Di Mac sendiri:
```sh
git submodule update --init   # GTA + SDL2
cmake -S platform/ios -B build/ios -G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
ninja -C build/ios -k 0     # hasil: build/ios/MalayCity.app
```
