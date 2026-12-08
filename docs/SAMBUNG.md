# SAMBUNG DARI SINI

**Fasa sekarang:** F1 iOS, GTA SA biasa (belum SA-MP)
**Kemas kini terakhir:** 08 Dec 2026 20:15

## Dah siap
- Langkah 1: CI iOS (`.github/workflows/ios.yml`) compile **709/709 unit GTA + OS wrapper** untuk iOS arm64 (Xcode 26.6, iOS SDK 26.5), 0 ralat. Run lulus: https://github.com/Eeykal46/malaycity-engine/actions/runs/48015636335
- Langkah 2: lapisan iOS ditulis dan compile di CI, 0 ralat (983 langkah Ninja: unit GTA + SDL2 + lapisan iOS). Run lulus: https://github.com/Eeykal46/malaycity-engine/actions/runs/48038265096
  - `deps/SDL2` (submodule SDL 2.32.10), `platform/SDL_ios.cpp`, `platform/Stubs.cpp`, `platform/mc_ios_sistem.c`, `OSWrapperIOS.cpp` (+ `ANDPointing.cpp` asal, semafor Darwin).
  - **Belum diuji di iPhone.** Butiran dalam `platform/ios/RANCANGAN_F1.md` bahagian "Lapisan iOS (langkah 2)".
- Langkah 3: **`MalayCity.ipa` terhasil di CI** (2.8 MB, arm64, iOS 15+, SDK 26.5, tanpa tandatangan). Run: https://github.com/Eeykal46/malaycity-engine/actions/runs/48043616225
  - Artifact `MalayCity-ipa` (pasang), `MalayCity-dSYM` (baca alamat crash), `ios-compile-log`. Simpan 30 hari.
  - Link cuma perlukan satu baiki: label asm `Telemetry.cpp` (nama ELF CStats) → `platform/mc_ios_simbol.cpp`.
  - **Uji pertama di iPhone (8 Dis 19:00):** iPhone 13 Pro, **iOS 27.2.1**, dipasang guna ESign 5.0.2 (sijil pihak ketiga). App buka, landskap, mesej "Game data not found" keluar. Data game belum disalin, jadi game sendiri belum diuji.

## Langkah seterusnya
**Keputusan user 8 Dis 2026: data iOS = fail lepas sahaja (tiada OBB, tiada muat turun).** Kod dah ikut (`platform/mc_ios_fail.cpp`, `SDL_ios.cpp`). Panduan penuh: `docs/PANDUAN_DATA_IOS.md`.
1. **User sediakan data** (ajar satu langkah satu masa, tunggu user jawab), ikut `docs/PANDUAN_DATA_IOS.md`:
   - B: main OBB → rename `.zip` → extract → folder `main` (semak isi: `texdb`, `audio`, `data`... terus di dalam).
   - C: patch OBB → folder `patch` (asing, jangan gabung ke `main`).
   - A: `assets` dari repo MALAYCITY_FULL (Download ZIP di Safari) → `gamedata/assets`, buang `cef`, `launcher`, `mcui`, `settings.ini`.
2. Pasang ipa baru (fail lepas + log terperinci): https://github.com/Eeykal46/malaycity-engine/actions/runs/48057379206 (artifact `MalayCity-ipa`), buka app, hantar **fail** `log.txt` (dan `fail.txt`, `log_sebelum.txt` kalau ada) sebagai lampiran, bukan screenshot.
3. Baiki ikut `log.txt` (alamat crash dibaca dengan artifact `MalayCity-dSYM`).
4. Lepas main menu keluar: ikon app (tunjuk demo gambar dulu), video intro, papan kekunci skrin.

## Tunggu user
- **Keadaan data sekarang (8 Dis 20:07):** isi main OBB diextract terus ke akar `gamedata` (data/, texdb/, models/, audio/, anim/, scache*, stream.ini, version). Patch diextract dengan "Keep Both" jadi `data 2`, kemudian isi `data 2` ditampal ke `data` (fail sama nama: versi patch kini menindih main, bertentangan dengan susunan asal; kalau ada subfolder yang di-Replace, fail main di dalamnya hilang). Belum ada `assets/`. Dicadang buat semula bersih (main/ + patch/ asing); user minta log terperinci dulu.
- Pasang ipa log terperinci, buka app, hantar `log.txt` + `fail.txt`.

## Log sesi (tambah satu baris setiap sesi, terbaru di bawah)
| Tarikh | Akaun/chat | Apa dibuat |
|---|---|---|
| 8 Dis 2026 | eeeykal46 | Backup projek lama, rangka projek, pelan F0–F11, uji compile 709/709 arm64, rancangan F1, repo GitHub + submodule GTA. |
| 8 Dis 2026 | chat lain | F1 langkah 1: CI iOS (CMake+Ninja, iOS SDK 26.5), 709/709 unit + OS wrapper compile; baiki zlib/libpng (TARGET_OS_MAC) + ANDThread (gettid/affinity/setname) tanpa ubah `game/`. |
| 8 Dis 2026 | chat lain | F1 langkah 2: lapisan iOS (SDL2 2.32.10, sentuhan NV_EVENT_MULTITOUCH, parkir GL sebelum latar belakang, semafor + stack thread Darwin, Documents, log/crash). CI compile 0 ralat. Belum link. |
| 8 Dis 2026 | eeeykal46 | Semak langkah 1+2: betul (game/ tak diubah, flag ikut asal, logik sentuhan OK, CI lulus). Tiada perubahan kod. |
| 8 Dis 2026 | chat lain | F1 langkah 3: link MalayCity.app (pustaka OBJECT, OpenAL.framework, SDL2main, -dead_strip) + Info.plist + .ipa artifact di CI, ccache. Baiki label asm CStats (Mach-O). Belum dipasang. |
| 8 Dis 2026 | chat lain | Uji pertama: MalayCity.ipa dipasang (ESign) di iPhone 13 Pro iOS 27.2.1, app buka dalam landskap, mesej data tiada keluar. Data belum disalin. |
| 8 Dis 2026 | chat lain | Keputusan user: data iOS fail lepas (tiada OBB). Indeks gamedata (assets → main → patch → akar, tanpa kira huruf; main menang atas patch macam asal), OBB tak dibuka. Panduan `docs/PANDUAN_DATA_IOS.md`. MALAYCITY_FULL dibaca sahaja. |
| 8 Dis 2026 | chat lain | Log terperinci (masa + thread, laporan data + fail.txt, setiap fail dibuka, GL, FPS/memori 5 s, thread, log_sebelum.txt). Data user: main digabung di akar, patch ditampal ke data. |
