# F1: GTA SA biasa di iOS (rancangan)

Sasaran: `MalayCity.app` (arm64, iOS 15+) yang boleh main single player dari data 2.10. Belum ada SA-MP.

> **Kemas kini 8 Dis 2026 (malam), arahan baru user:** data tak lagi disalin sendiri. Launcher (`launcher/`, dari
> `MALAYCITY_FULL/ios`) dibuka dulu dan muat turun data ke `Documents/` macam Android; fail APK GTA dibundle dalam
> `MalayCity.app/assets/`; tiada OBB. Bahagian "Fail" di bawah yang sebut `gamedata/`, OBB atau salinan manual dah
> lapuk. Urutan baru: `docs/PELAN_FASA.md` F2 (launcher) → F3 (data + boot) → F4 (SA-MP asas).

## Apa yang dah disahkan (8 Dis 2026)
- **Semua 709 unit source** (679 C++, 30 C: game + RenderWare + OS wrapper + pustaka) **compile untuk arm64 dengan clang moden (17)** dan `char` bertanda, iaitu sifat ABI Apple. Kosong ralat.
  - Uji guna header Android NDK. Header iOS SDK diuji nanti di CI macOS.
- **CI iOS (8 Dis 2026, Xcode 26.6, iOS SDK 26.5): 709/709 unit + OS wrapper compile, 0 ralat** (`.github/workflows/ios.yml`).
  - Baiki yang perlu: zlib/libpng baca `TARGET_OS_MAC` sebagai Mac Klasik (`include/mc_ios_no_classic_mac.h`); ANDThread guna gettid/affinity/setname Linux (dialih dalam `platform/OSWrapperIOS.cpp`).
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
  platform/OSWrapperIOS.cpp   dari OSWrapperLinux.cpp (+ ANDPointing.cpp asal, semafor Darwin)
  platform/Stubs.cpp    dari port Linux (Social Club, billing, cloud, video, haptik)
  platform/mc_ios_system.c    folder rumah, log + crash ke Documents/log.txt
  include/              header jenis Android palsu (jni.h, android/log.h, asset_manager.h), shim GLES2/EGL
deps/SDL2               submodule SDL 2.32.10 (5d249570)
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
4. **Fail** (keputusan user 8 Dis 2026: **tiada OBB, tiada muat turun**)
   - Data game: fail lepas dalam `Documents/gamedata/`, disalin sendiri guna app Files. Panduan: `docs/PANDUAN_DATA_IOS.md`.
     - `assets/`: fail GTA dari APK, diambil dari `mobile/app/src/main/assets` repo private `Eeykal46/MALAYCITY_FULL` (baca sahaja; fail dalam `assetfile.txt` sahaja, buang `cef`, `launcher`, `mcui`, `settings.ini`). Tak masuk repo ni.
     - `main/`, `patch/`: isi dua OBB yang dah diextract, dalam folder berasingan.
   - App tak buka OBB langsung (`AND_FileGetArchiveName` pulang laluan yang tak wujud, `CFileMgr::Initialise` langkau). Semua fail lewat `NvAPKOpen` (`SDL_ios.cpp`) + indeks `mc_ios_file.cpp`.
   - Susunan cari = Android: APK (`assets/`, nama tanpa folder lewat `assetfile.txt`) → isi OBB (`main/` → `patch/` → akar `gamedata`) → folder simpanan (NvFOpen sendiri). Tanpa kira huruf besar/kecil.
   - **Main menang atas patch** untuk fail yang ada dalam kedua-dua: `ZIPFile::FindFromStorage` cari arkib ikut susunan daftar, dan `CFileMgr::Initialise` daftar main dulu. Sebab tu folder diasingkan, bukan patch ditindih atas main. (Sama ada main dan patch berkongsi nama fail: belum diketahui.)
   - Fail lepas dibuka sebagai fail "APK" (`NvFIsApkFile`): baca terus, bukan async berperingkat `AND_FileUpdate` macam OBB di Android. Fungsinya sama; masa muat mungkin berbeza.
   - Video intro dicari dalam arkib (`ANDMovie.cpp`, `ZIPFile::FindFromStorage`): tanpa OBB tak jumpa, tapi `AND_PlayMovie` memang stub.
   - Simpanan permainan: `Documents/save/`.
5. **Bunyi** (dikemas kini 9 Dis 2026)
   - ~~Cuba dulu: OpenAL.framework Apple~~ (8 Dis): uji iPhone 9 Dis, game sampai menu tapi **tiada bunyi**.
   - **Sekarang: OpenAL Soft 1.15.1 GAME** (salinan dalam `game/.../thirdparty/openal-soft-1.15.1`, sama dengan
     libGTASA Android: pencampur, HRTF "Positional sound", tetapan War Drum `alConfigMob.c`) + backend SDL kita
     (`platform/shared/openal`). Format keluaran sama dengan backend OpenSL Android (44100 Hz stereo 16-bit, 2 x 2048).
     `AudioSetHRTF`/`PauseOpenSLES` sekarang yang asal (ALc.c), bukan stub: game jeda bunyi bila app ke latar belakang,
     macam Android. Sebab: arahan user "semua platform sama fungsi"; OpenAL.framework lain perangai (tiada HRTF game,
     tiada jeda) dan deprecated.
   - Sesi audio iOS (`platform/MCAudioSession.swift`): Playback + mixWithOthers, macam saluran media Android (berbunyi
     walaupun suis senyap, bercampur dengan muzik app lain tanpa merendahkannya).
6. **Kitar hayat**
   - App ke latar belakang (`SDL_APP_WILLENTERBACKGROUND`) → `NV_EVENT_PAUSE`, berhenti panggil GL.
   - Kembali ke depan → `NV_EVENT_RESUME`.
   - iOS bunuh app yang guna GL di latar belakang.
7. **Lain-lain**
   - Skrin penuh, sorok home indicator, kawasan notch (safe area).
   - Pad Bluetooth (MFi/Xbox/PS) lewat SDL GameController, sama macam port Linux.
8. **CI** (siap 8 Dis 2026, `.github/workflows/ios.yml`)
   - GitHub Actions `macos-latest` (macOS 26, Xcode 26.6), CMake + Ninja (bukan Xcode): `MalayCity.app` tanpa tandatangan, zip `Payload/` jadi `MalayCity.ipa`.
   - Artifact: `MalayCity-ipa`, `MalayCity-dSYM`, `ios-compile-log` (30 hari / 90 hari).
   - ccache disimpan antara run (walaupun build gagal): run kedua ~880/881 objek dari cache.
   - Semua bahagian pustaka OBJECT dipaut terus (macam port Linux), `-dead_strip`. Bundle ID `com.eeykal46.malaycity`, versi 0.1.0, nombor build = nombor run CI.
   - `Info.plist` (`app/Info.plist.in`): landskap, skrin penuh, status bar tersorok, `UIFileSharingEnabled` + `LSSupportsOpeningDocumentsInPlace`, `UILaunchScreen` kosong (tanpa storyboard, iOS 14+). Belum ada ikon.
   - SDL dibina tanpa HIDAPI (gamepad lewat GameController.framework; HIDAPI iOS guna Bluetooth, perlu izin dalam Info.plist).
   - Link: hanya 2 simbol tak jumpa: `Telemetry.cpp` panggil `CStats::GetPercentageProgress` / `GetTimesMissionAttempted` lewat label asm dengan nama ELF; di Mach-O nama C++ ada `_` tambahan. `platform/mc_ios_symbols.cpp` takrif label tu.
9. **Pasang**
   - User biasa pasang IPA terus di iPhone guna **ESign**. Atau PC Windows: **Sideloadly** + Apple ID percuma. Atau SideStore/AltStore.
   - Apple ID percuma: tandatangan tamat dalam 7 hari (pasang semula), had 3 app.
   - iPhone perlu **Developer Mode** dihidupkan.
   - Sokongan iOS 26 untuk setiap alat: **belum disahkan**, semak sebelum uji.

## Lapisan iOS (langkah 2, 8 Dis 2026): apa yang dibuat dan kenapa
Semua ni compile di CI, **belum diuji di iPhone**.
- **Tetingkap:** skrin penuh landskap, saiz piksel sebenar Retina (`SDL_GL_GetDrawableSize`), RGBA8 (lalai SDL di iOS RGB565), depth 24 + stencil 8, tanpa retained backing.
- **Sentuhan:** `SDL_FINGER*` → `NV_EVENT_MULTITOUCH`, 2 slot tetap (jari ketiga diabaikan). Setiap acara bawa tindakan + kedudukan kedua-dua slot. Slot kosong kekal dengan kedudukan terakhir, bukan (0,0): `ProcessEvents` (ANDMain) anggap (0,0) di slot kedua sebagai "jari diangkat" dan boleh tukar slot. `ANDPointing.cpp` asal yang hantar ke `LIB_InputEvent`. Tetikus palsu SDL dimatikan.
- **Kitar hayat:** `SDL_APP_WILLENTERBACKGROUND` dipanggil terus dalam pam acara: kesan `NV_EVENT_PAUSE` dibuat di situ (`OSET_Pause` kalau game dah mula), kemudian tunggu thread GL lepaskan konteks (`GraphicsThread` RenderQueue.cpp berhenti bila `IsAndroidPaused`), had 2 s, dengan `glFinish`. Swap dilangkau bila di latar belakang. Kembali ke depan → `NV_EVENT_RESUME`.
- **Semafor:** Darwin tak sokong `sem_init` (pulang -1); tanpa ganti `RenderQueue::Flush/Finish` tak tunggu thread GL. Diganti mutex + cond dalam `OSWrapperIOS.cpp`.
- **Stack thread:** lalai Darwin 512 KiB, bionic ~1 MiB. `NVThreadSpawnJNIThread` beri sekurang-kurangnya 1 MiB.
- **Fail:** `Documents/gamedata/` (data, `chdir` ke sini; OBB nama `main.obb`/`patch.obb` atau nama asal Android `main.8.com.rockstargames.gtasa.obb`), `Documents/save/` (`StorageRootBuffer`), laluan mutlak untuk OBB (`ZIPFile` simpan dalam `char[260]`, laluan iOS ~105 aksara). Kalau `main.obb` atau `assets/` tiada, app tunjuk mesej (Bahasa Inggeris) dan keluar.
- **Log:** `Documents/log.txt` (stderr + stdout, ditulis semula setiap buka): model, versi iOS, alamat muat binari, dan bila crash: isyarat, pc/lr/sp, backtrace. Setiap thread ada tindanan isyarat ganti (crash stack penuh pun tercatat).
- **Peranti:** `AND_DeviceType` = RAM MB << 6 | teras > 1 | telefon (bukan iPad). `AND_GetDeviceInfo(1)` = 1 (ada skrin sentuh). Kesan sampingan: menu Settings tunjuk butang Social Club (stub, tak buat apa-apa).
- **GL:** `eglGetProcAddress` lewat SDL; `glAlphaFuncQCOM` dapat fungsi kosong.
- **Risiko yang diketahui:** pemuatan awal game (`OS_ApplicationInitialize/Startup`) di thread utama tanpa pam acara UIKit: kalau lama, iOS mungkin bunuh app (watchdog). Susun atur semula view SDL (`layoutSubviews`) guna konteks GL di thread utama: hanya berlaku bila saiz berubah.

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
- Papan kekunci skrin (`OS_KeyboardRequest`): stub, macam port Linux.
- Sendeng (accelerometer, `NV_EVENT_ACCEL`): belum disambung.
- Prestasi GLES di atas Metal (dalaman Apple) pada iPhone baru: dijangka OK, belum diuji.
