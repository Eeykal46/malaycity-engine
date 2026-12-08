# platform/ios

Lapisan iOS (F1). Rancangan: `RANCANGAN_F1.md`.

## Isi sekarang (langkah 1: compile sahaja)
- `CMakeLists.txt`: compile semua unit GTA untuk iOS arm64 jadi pustaka statik (`gtasa_game`, `gtasa_thirdparty`, `oswrapper_ios`). Belum link app.
- `units.py`: senarai unit dari `game/.../config/units-arm64.csv`, patch `mc/pintu/*.patch` ditampal ke salinan.
- `include/`: header jenis Android palsu (dari port Linux Almamu) + shim `GLES2/` (ke OpenGLES.framework Apple) + `EGL/egl.h` minimum.
- `platform/OSWrapperIOS.cpp`: unit OS wrapper POSIX GTA (belum ada SDL).

## Build
Di GitHub Actions: `.github/workflows/ios.yml` (macOS). Ringkasan ralat keluar di halaman run, log penuh dalam artifact `ios-compile-log`.

Di Mac sendiri:
```sh
git submodule update --init
cmake -S platform/ios -B build/ios -G Ninja -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0
ninja -C build/ios -k 0
```
