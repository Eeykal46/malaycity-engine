# SAMBUNG DARI SINI

**Fasa sekarang:** F1 iOS, GTA SA biasa (belum SA-MP)
**Kemas kini terakhir:** 08 Dec 2026 18:52

## Dah siap
- Langkah 1: CI iOS (`.github/workflows/ios.yml`) compile **709/709 unit GTA + OS wrapper** untuk iOS arm64 (Xcode 26.6, iOS SDK 26.5), 0 ralat. Run lulus: https://github.com/Eeykal46/malaycity-engine/actions/runs/48015636335
- Langkah 2: lapisan iOS ditulis dan compile di CI, 0 ralat (983 langkah Ninja: unit GTA + SDL2 + lapisan iOS). Run lulus: https://github.com/Eeykal46/malaycity-engine/actions/runs/48038265096
  - `deps/SDL2` (submodule SDL 2.32.10), `platform/SDL_ios.cpp`, `platform/Stubs.cpp`, `platform/mc_ios_sistem.c`, `OSWrapperIOS.cpp` (+ `ANDPointing.cpp` asal, semafor Darwin).
  - **Belum diuji di iPhone.** Butiran dalam `platform/ios/RANCANGAN_F1.md` bahagian "Lapisan iOS (langkah 2)".
- Langkah 3: **`MalayCity.ipa` terhasil di CI** (2.8 MB, arm64, iOS 15+, SDK 26.5, tanpa tandatangan). Run: https://github.com/Eeykal46/malaycity-engine/actions/runs/48043616225
  - Artifact `MalayCity-ipa` (pasang), `MalayCity-dSYM` (baca alamat crash), `ios-compile-log`. Simpan 30 hari.
  - Link cuma perlukan satu baiki: label asm `Telemetry.cpp` (nama ELF CStats) → `platform/mc_ios_simbol.cpp`.
  - **Belum dipasang / belum diuji di iPhone.**

## Langkah seterusnya
1. **User pasang dan uji** (ajar satu langkah satu masa, tunggu user jawab):
   1. Muat turun artifact `MalayCity-ipa` dari run Actions terbaru (perlu log masuk GitHub) → buka zip dalam Files → `MalayCity.ipa`.
   2. Pasang guna ESign (atau Sideloadly di PC).
   3. Buka app sekali: keluar mesej "Game data not found" dan folder `gamedata` dicipta.
   4. Files > On My iPhone > MALAYCITY > gamedata: salin folder `assets` dari APK GTA SA 2.10, dan dua OBB (`main...obb`, `patch...obb`; nama asal Android pun diterima).
   5. Buka app, uji ikut senarai dalam RANCANGAN_F1. Kalau crash/hitam: kongsi `log.txt` (folder MALAYCITY).
2. Baiki ikut `log.txt` (alamat crash dibaca dengan artifact `MalayCity-dSYM`).
3. Lepas main menu keluar: ikon app (tunjuk demo gambar dulu), video intro, papan kekunci skrin.

## Tunggu user
- Pasang ipa + salin data + hantar keputusan/`log.txt`.

## Log sesi (tambah satu baris setiap sesi, terbaru di bawah)
| Tarikh | Akaun/chat | Apa dibuat |
|---|---|---|
| 8 Dis 2026 | eeeykal46 | Backup projek lama, rangka projek, pelan F0–F11, uji compile 709/709 arm64, rancangan F1, repo GitHub + submodule GTA. |
| 8 Dis 2026 | chat lain | F1 langkah 1: CI iOS (CMake+Ninja, iOS SDK 26.5), 709/709 unit + OS wrapper compile; baiki zlib/libpng (TARGET_OS_MAC) + ANDThread (gettid/affinity/setname) tanpa ubah `game/`. |
| 8 Dis 2026 | chat lain | F1 langkah 2: lapisan iOS (SDL2 2.32.10, sentuhan NV_EVENT_MULTITOUCH, parkir GL sebelum latar belakang, semafor + stack thread Darwin, Documents, log/crash). CI compile 0 ralat. Belum link. |
| 8 Dis 2026 | eeeykal46 | Semak langkah 1+2: betul (game/ tak diubah, flag ikut asal, logik sentuhan OK, CI lulus). Tiada perubahan kod. |
| 8 Dis 2026 | chat lain | F1 langkah 3: link MalayCity.app (pustaka OBJECT, OpenAL.framework, SDL2main, -dead_strip) + Info.plist + .ipa artifact di CI, ccache. Baiki label asm CStats (Mach-O). Belum dipasang. |
