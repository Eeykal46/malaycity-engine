# SAMBUNG DARI SINI

**Fasa sekarang:** F1 iOS, GTA SA biasa (belum SA-MP)
**Kemas kini terakhir:** 08 Dec 2026 18:20

## Dah siap
- Langkah 1: CI iOS (`.github/workflows/ios.yml`) compile **709/709 unit GTA + OS wrapper** untuk iOS arm64 (Xcode 26.6, iOS SDK 26.5), 0 ralat. Run lulus: https://github.com/Eeykal46/malaycity-engine/actions/runs/48015636335
- Langkah 2: lapisan iOS ditulis dan compile di CI, 0 ralat (983 langkah Ninja: unit GTA + SDL2 + lapisan iOS). Run lulus: https://github.com/Eeykal46/malaycity-engine/actions/runs/48038265096
  - `deps/SDL2` (submodule SDL 2.32.10), `platform/SDL_ios.cpp`, `platform/Stubs.cpp`, `platform/mc_ios_sistem.c`, `OSWrapperIOS.cpp` (+ `ANDPointing.cpp` asal, semafor Darwin).
  - **Belum diuji di iPhone.** Butiran dalam `platform/ios/RANCANGAN_F1.md` bahagian "Lapisan iOS (langkah 2)".

## Langkah seterusnya
1. **Langkah 3: link + `MalayCity.app` + `.ipa`** dalam CI:
   - Sasaran `add_executable(MalayCity MACOSX_BUNDLE ...)` link `gtasa_game`, `gtasa_thirdparty`, `oswrapper_ios`, `sistem_ios`, `SDL2main`, `SDL2-static`, `OpenAL.framework` (keputusan: cuba OpenAL.framework Apple dulu, lihat RANCANGAN_F1 bahagian Bunyi).
   - Baiki simbol tak jumpa (tambah stub ikut senarai link error, macam port Linux).
   - `Info.plist`: landskap sahaja, `UIFileSharingEnabled` + `LSSupportsOpeningDocumentsInPlace` (folder app nampak dalam Files), `UIRequiresFullScreen`, status bar tersorok, nama papar MALAYCITY. `LaunchScreen.storyboard`.
   - `.app` tanpa tandatangan → zip `Payload/` jadi `MalayCity.ipa` (artifact Actions). Simpan juga binari bersimbol untuk baca log crash.
2. User: pasang ipa (ESign di iPhone, atau Sideloadly di PC), salin data ke Files > On My iPhone > MALAYCITY > gamedata: folder `assets/` dari APK, `main.obb`, `patch.obb`.
3. Uji ikut senarai dalam RANCANGAN_F1. Kalau crash: kongsi `log.txt` (folder MALAYCITY dalam Files).

## Tunggu user
- Pasang ipa + salin data (selepas langkah 3).

## Log sesi (tambah satu baris setiap sesi, terbaru di bawah)
| Tarikh | Akaun/chat | Apa dibuat |
|---|---|---|
| 8 Dis 2026 | eeeykal46 | Backup projek lama, rangka projek, pelan F0–F11, uji compile 709/709 arm64, rancangan F1, repo GitHub + submodule GTA. |
| 8 Dis 2026 | chat lain | F1 langkah 1: CI iOS (CMake+Ninja, iOS SDK 26.5), 709/709 unit + OS wrapper compile; baiki zlib/libpng (TARGET_OS_MAC) + ANDThread (gettid/affinity/setname) tanpa ubah `game/`. |
| 8 Dis 2026 | chat lain | F1 langkah 2: lapisan iOS (SDL2 2.32.10, sentuhan NV_EVENT_MULTITOUCH, parkir GL sebelum latar belakang, semafor + stack thread Darwin, Documents, log/crash). CI compile 0 ralat. Belum link. |
| 8 Dis 2026 | eeeykal46 | Semak langkah 1+2: betul (game/ tak diubah, flag ikut asal, logik sentuhan OK, CI lulus). Tiada perubahan kod. |
