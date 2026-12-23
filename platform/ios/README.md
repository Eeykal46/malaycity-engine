# platform/ios

Lapisan iOS (F1) + launcher (F2). Rancangan: `docs/PELAN_FASA.md`, `RANCANGAN_F1.md`, `launcher/README.md`.

## Isi sekarang
- `CMakeLists.txt`: unit GTA (`gtasa_game`, `gtasa_thirdparty`), SDL2 (`deps/SDL2`), lapisan iOS (`oswrapper_ios`, `system_ios`) sebagai pustaka OBJECT, launcher Swift (`swiftc` → `MCLauncher.o`), dipaut jadi `MalayCity.app`. Pilihan `-DMC_APK_ASSETS=<folder>`: bundle fail APK GTA (ikut `assetfile.txt`).
- `app/Info.plist.in`: Info.plist app.
- `units.py`: senarai unit dari `game/.../config/units-arm64.csv`, patch `mc/doors/*.patch` ditampal ke salinan.
- `include/`: header jenis Android palsu (dari port Linux Almamu) + shim `GLES2/` (ke OpenGLES.framework Apple) + `EGL/egl.h` minimum.
- `launcher/`: launcher (WKWebView + `index.html` + jambatan `MCNative`) dari `MALAYCITY_FULL/ios`. Dibuka dulu; MAIN mula enjin.
- `platform/OSWrapperIOS.cpp`: unity build OS wrapper POSIX GTA + `ANDPointing.cpp` asal + `SDL_ios.cpp`.
- `platform/SDL_ios.cpp`: `main` (launcher dulu, kemudian enjin), tetingkap GLES2, sentuhan, gamepad, kitar hayat, fail.
- `platform/mc_ios_file.cpp`: indeks fail (APK dalam app + data launcher), tanpa kira huruf besar/kecil.
- `platform/mc_ios_launcher.c`: hasil MAIN (folder data, nama, server) dalam memori.
- `platform/Stubs.cpp`: servis Android yang tiada di iOS. `platform/mc_ios_system.c`: folder rumah/app, log + crash. `platform/mc_ios_symbols.cpp`: label asm CStats untuk Mach-O.
- Bunyi: `openal_sdl` = OpenAL Soft 1.15.1 game + backend SDL (`platform/shared/openal`, sama dengan Android; bukan OpenAL.framework). `platform/MCAudioSession.swift`: sesi audio iOS (Playback + campur, macam saluran media Android) + log laluan bunyi. Baris `status:` dalam log ada `bunyi: main, N campur, puncak X%`.

## Fail di iPhone
- `MalayCity.app/assets/launcher/`: launcher HTML. `MalayCity.app/assets/`: fail APK GTA (CI ambil dari repo awam `kuzia15/samp-mobile` GTA-2.10, ikut `assetfile.txt`).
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
