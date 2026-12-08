# platform/ios

Lapisan iOS (F1). Rancangan: `RANCANGAN_F1.md`.

## Isi sekarang (langkah 3: MalayCity.app + .ipa di CI, belum diuji di iPhone)
- `CMakeLists.txt`: unit GTA (`gtasa_game`, `gtasa_thirdparty`), SDL2 (`deps/SDL2`), lapisan iOS (`oswrapper_ios`, `sistem_ios`) sebagai pustaka OBJECT, dipaut jadi `MalayCity.app`.
- `app/Info.plist.in`: Info.plist app.
- `units.py`: senarai unit dari `game/.../config/units-arm64.csv`, patch `mc/pintu/*.patch` ditampal ke salinan.
- `include/`: header jenis Android palsu (dari port Linux Almamu) + shim `GLES2/` (ke OpenGLES.framework Apple) + `EGL/egl.h` minimum.
- `platform/OSWrapperIOS.cpp`: unity build OS wrapper POSIX GTA + `ANDPointing.cpp` asal + `SDL_ios.cpp`.
- `platform/SDL_ios.cpp`: tetingkap GLES2, sentuhan, gamepad, kitar hayat, fail, `main`.
- `platform/Stubs.cpp`: servis Android yang tiada di iOS. `platform/mc_ios_sistem.c`: folder rumah, log + crash. `platform/mc_ios_simbol.cpp`: label asm CStats untuk Mach-O.

## Fail di iPhone (bila app dah ada)
- `Documents/gamedata/`: `assets/` (dari APK), `main.obb`, `patch.obb`.
- `Documents/save/`: simpanan permainan dan tetapan.
- `Documents/log.txt`: log setiap kali app dibuka (untuk kongsi bila crash).

## Build
Di GitHub Actions: `.github/workflows/ios.yml` (macOS). Ringkasan (ralat, simbol link, saiz) keluar di halaman run; artifact `MalayCity-ipa`, `MalayCity-dSYM`, `ios-compile-log`.

Di Mac sendiri:
```sh
git submodule update --init   # GTA + SDL2
cmake -S platform/ios -B build/ios -G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
ninja -C build/ios -k 0     # hasil: build/ios/MalayCity.app
```
