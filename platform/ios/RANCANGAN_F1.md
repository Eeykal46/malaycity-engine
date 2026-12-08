# F1: GTA SA biasa di iOS (rancangan)

Sasaran: `MalayCity.app` (arm64, iOS 15+) yang boleh main single player dari data 2.10. Belum ada SA-MP.

## Apa yang dah disahkan (8 Dis 2026)
- **Semua 709 unit source** (679 C++, 30 C: game + RenderWare + OS wrapper + pustaka) **compile untuk arm64 dengan clang moden (17)** dan `char` bertanda, iaitu sifat ABI Apple. Kosong ralat.
  - Uji guna header Android NDK. Header iOS SDK diuji nanti di CI macOS.
- **CI iOS (8 Dis 2026, Xcode 26.6, iOS SDK 26.5): 709/709 unit + OS wrapper compile, 0 ralat** (`.github/workflows/ios.yml`).
  - Baiki yang perlu: zlib/libpng baca `TARGET_OS_MAC` sebagai Mac Klasik (`include/mc_ios_tanpa_macklasik.h`); ANDThread guna gettid/affinity/setname Linux (dialih dalam `platform/OSWrapperIOS.cpp`).
  - SDK 26.5 masih ada `OpenGLES.framework` dan `OpenAL.framework` (SDK sahaja; masa jalan belum diuji).
  - Dua fail ada ruang dalam nama (`WidgetButtonVCShoot .cpp`, `MSVC PC files/XboxHelper.cpp`). Skrip build mesti quote path.
- Source arm64 Almamu dah **byte-identical** dengan `libGTASA.so` arm64 asal. Laluan 64-bit (`__aarch64__`, pool 64-bit) memang betul dan teruji.
- Port Linux Almamu cuma ~765 baris kod platform. Lapisan iOS bermula dari situ.
- `hud.cpp.patch` port Linux tak padan dengan upstream sekarang. iOS tak perlukannya pun, sebab iOS guna kawalan sentuh (patch tu sorok butang sentuh untuk keyboard).

## Susunan fail
```
platform/ios/
  CMakeLists.txt        senarai unit dijana dari game/.../config (macam port/linux/units.py)
  platform/SDL_ios.cpp  dari port/linux/platform/SDL.cpp + sentuhan + kitar hayat iOS
  platform/OSWrapperIOS.cpp   dari OSWrapperLinux.cpp
  platform/Stubs.cpp    dari port Linux (Social Club, billing, cloud, video, haptik)
  include/              header jenis Android palsu (jni.h, android/log.h, asset_manager.h)
  Info.plist            landskap sahaja, UIFileSharingEnabled + LSSupportsOpeningDocumentsInPlace (folder app nampak dalam Files)
  LaunchScreen.storyboard, ikon
```

## Kerja ikut bahagian
1. **Build**
   - CMake `-DCMAKE_SYSTEM_NAME=iOS`, arm64. Semakan compile guna Ninja (`ninja -k 0` senarai semua ralat); generator untuk `.app` diputuskan di langkah .ipa.
   - `-funsigned-char`: sama dengan Android arm64, supaya logik game sama tepat.
   - Flag lain: `-fno-strict-aliasing -fno-math-errno -std=gnu++14`.
   - SDL2 di-compile static dari source.
2. **Grafik**
   - SDL2 (backend UIKit) buka konteks OpenGL ES 2 (EAGL), sama macam `SDL_GL_SetAttribute` dalam port Linux.
   - Renderer GLES2 asal game tak diubah.
   - Pelan B kalau GLES rosak/tiada di iOS 26: ANGLE (GLES2 → Metal), dengan API sama.
3. **Sentuhan**
   - `SDL_FINGERDOWN/MOTION/UP` → acara `NV_EVENT_MULTITOUCH`, dengan tindakan + 2 jari (x1,y1,x2,y2).
   - Format ni sama macam Java Android asal hantar, jadi `ANDMain.cpp` → `AND_TouchEvent` dan butang skrin asal berjalan macam di Android.
   - Had 2 jari serentak, sama macam game Android asal.
4. **Fail**
   - Data game: `Documents/gamedata/`. Isi: APK `assets/` + `main.obb` + `patch.obb`, ikut `port/linux/setup-data.sh`. Disalin guna app Files atau, nanti (F4), dimuat turun launcher.
   - Simpanan permainan: `Documents/save/`.
5. **Bunyi**
   - OpenAL Soft dengan backend CoreAudio.
   - Pilihan B: OpenAL.framework Apple (deprecated; ada dalam iOS SDK 26.5, masa jalan di iOS 26 **belum disahkan**).
6. **Kitar hayat**
   - App ke latar belakang (`SDL_APP_WILLENTERBACKGROUND`) → `NV_EVENT_PAUSE`, berhenti panggil GL.
   - Kembali ke depan → `NV_EVENT_RESUME`.
   - iOS bunuh app yang guna GL di latar belakang.
7. **Lain-lain**
   - Skrin penuh, sorok home indicator, kawasan notch (safe area).
   - Pad Bluetooth (MFi/Xbox/PS) lewat SDL GameController, sama macam port Linux.
8. **CI**
   - GitHub Actions `macos-latest`, build `.app` tanpa tandatangan, zip jadi `MalayCity.ipa` (`Payload/`).
   - Muat turun sebagai artifact.
9. **Pasang**
   - User ada PC Windows: **Sideloadly** (Windows) + Apple ID percuma. Atau SideStore/AltStore.
   - Apple ID percuma: tandatangan tamat dalam 7 hari (pasang semula), had 3 app.
   - iPhone perlu **Developer Mode** dihidupkan.
   - Sokongan iOS 26 untuk setiap alat: **belum disahkan**, semak sebelum uji.

## Ujian F1 (panduan penuh ditulis bila build pertama siap)
- [ ] App buka, logo + menu utama keluar.
- [ ] Mula game baru, cutscene intro + mission pertama.
- [ ] Joystick, butang, kamera (2 jari).
- [ ] Bunyi + radio.
- [ ] Save/load.
- [ ] Tekan Home, buka semula: game sambung, tak crash.
- [ ] 15 minit main tanpa crash. FPS stabil.

## Belum diketahui / risiko
- Fungsi Android yang dipanggil game tapi tiada stub (hanya nampak masa link di Xcode). Tambah stub ikut senarai link error.
- Video intro: stub (macam port Linux), dibaiki kemudian.
- Prestasi GLES di atas Metal (dalaman Apple) pada iPhone baru: dijangka OK, belum diuji.
