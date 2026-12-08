# MALAYCITY Engine: Pelan Fasa

Matlamat: **satu source GTA SA (mobile 2.10) + satu source SA-MP** untuk **iOS, Android dan PC**.
Hasil akhir:
- iOS: `MalayCity.app`
- Android: `libmalaycity.so` (32 + 64-bit)
- PC: `malaycity.exe`

Projek lama (`malaycity_full`, PC `mcclient`) **tidak disentuh**. Backupnya ialah `MALAYCITY_PROJEK_LAMA_20261208_1026.zip`.

Keputusan asas (8 Dis 2026):
- Source GTA: `Almamu/gtasa-android-matching` (GPL-3), disalin ke `game/` dan **tak diubah**. Kod kita duduk dalam `mc/` + `platform/`. Baris "GTA panggil kita" disimpan sebagai fail `.patch` kecil dalam `mc/pintu/`.
- SA-MP disalin dari **client Android sekarang**. `malaycity.dll` PC tak diguna. Sistem yang PC ada tapi Android tiada ditulis semula dengan bersih.
- Semua platform guna satu set data game 2.10 (`malaycity.com/mobile/`).
- Lesen: GPL-3. Source projek ni public bila diedar. Kredit Almamu + notis hak cipta Rockstar dikekalkan.
- Turutan platform: **iOS dulu**, lepas tu Android, lepas tu PC.

---

## F0: Persediaan
- [x] Backup projek lama, zip dihantar kepada user.
- [x] Rangka folder projek baru + salinan source GTA (`game/`, submodule, commit dalam `game/UPSTREAM.txt`).
- [x] Pelan fasa (fail ni) + `docs/NOTA.txt` + titik sambung `docs/SAMBUNG.md` + `CLAUDE.md`.
- [x] Repo GitHub `Eeykal46/malaycity-engine` (public). Satu-satunya repo yang Claude dibenarkan push. `game/` ialah submodule Almamu.
- [ ] CI: build automatik iOS (macOS runner), Android (Linux), Windows. (iOS: .ipa terhasil di CI 8 Dis)

## F1: iOS, GTA SA biasa (single player), belum ada SA-MP
- [x] Uji compile semua unit GTA untuk arm64 dengan clang moden + `char` bertanda (ABI Apple): 709/709 lulus (header Android NDK). Header iOS SDK 26.5 di CI: 709/709 + OS wrapper lulus (8 Dis).
- [ ] Lapisan platform iOS (`platform/ios/`), ikut port Linux Almamu: (ditulis + compile di CI 8 Dis; belum diuji di iPhone)
  - [ ] Tetingkap + OpenGL ES 2 (SDL2/EAGL). Pelan B: ANGLE (GLES → Metal) kalau GLES tiada di iOS 26.
  - [ ] Sentuhan: jari SDL → acara `NV_EVENT_MULTITOUCH`, laluan asal Android yang uruskan.
  - [ ] Fail: data di `Documents/` app (boleh disalin guna app Files), simpanan permainan di `Documents/save/`.
  - [ ] Bunyi: OpenAL.framework Apple dulu; OpenAL Soft (CoreAudio) kalau gagal di iOS 26.
  - [ ] App ke latar belakang: jeda render (iOS matikan app kalau GL dipanggil di latar belakang).
  - [ ] Stub: Social Club, billing, cloud, haptik, video (sama macam port Linux).
- [x] Build: CMake + Ninja, arm64, `.ipa` tanpa tandatangan (CI macOS). (ipa terhasil + disemak di CI 8 Dis: arm64, iOS 15+, plist sah; belum dipasang)
- [x] Pasang di iPhone user guna sideload (ESign / Sideloadly / SideStore). (8 Dis: ESign 5.0.2, iPhone 13 Pro iOS 27.2.1, app buka)
- [ ] Panduan uji F1: masuk menu, main mission pertama, simpan/muat, bunyi, sentuhan, jeda/sambung.

## F2: Android, GTA SA biasa dari source
- [ ] `libmalaycity.so` (armv7 + arm64) dari source yang sama, dalam rangka APK baru (package lain supaya tak bertembung dengan app lama masa uji).
- [ ] Uji sama tepat dengan `libGTASA.so` asal (single player).

## F3: PC (Windows), GTA SA biasa
- [ ] Lapisan Windows: SDL2 + ANGLE (GLES → D3D11) + OpenAL Soft, keyboard/mouse/pad (dah ada dalam source mobile).
- [ ] `malaycity.exe` 32-bit dulu (64-bit x86 belum compile dalam source ni).
- [ ] Panduan uji F3.

## F4: Launcher sama untuk 3 platform
- [ ] Launcher HTML yang sama (dari launcher Android sekarang) dalam webview setiap platform: Android WebView, iOS WKWebView, Windows WebView2.
- [ ] Muat turun + semak data dari `malaycity.com/mobile/` (manifest.php sedia ada), tetapan, kemas kini.

## F5: Asas SA-MP (online)
- [ ] Salin teras client Android ke `mc/samp/core`: RakNet, sambung server, RPC asas.
- [ ] `mc/samp/game_mobile`: panggil GTA terus ikut nama (tiada alamat).
- [ ] Pintu pertama (`mc/pintu/*.patch`): setiap frame, ped update, lukis HUD.
- [ ] Sambung ke server MALAYCITY: spawn, jalan kaki, chat. Uji di 3 platform (kod sama).

## F6: SA-MP penuh, ikut `SENARAI_SAMP.md`, separuh demi separuh
- Kenderaan, objek, textdraw, label 3D, dialog, pickup, checkpoint, menu, gang zone, objek lekat, audio stream, kamera, dan lain-lain.
- Setiap batch: skrip PAWN uji + panduan uji.

## F7: UI MALAYCITY
- Chat, dialog, scoreboard, ESC, settings, HUD, panel emoji: satu set fail HTML untuk 3 platform.

## F8: Sistem MALAYCITY
- Voice, CEF/pelayar, baju, cinema, mod loader, kenderaan/ID baru, limit (sekarang terus dalam source, bukan patch FLA), emoji.

## F9: Keselamatan & prestasi
- Semakan anti-cheat di server (source client terbuka).
- Laporan crash dengan nama fungsi, auto-LOD ikut telefon, memori.

## F10: Edaran
- Android: ganti APK lama.
- PC: installer.
- iOS: sideload dulu. Edaran awam diputuskan kemudian (App Store / TestFlight besar kemungkinan tolak).
- Terbit source GPL + kredit. Saluran kemas kini.

## F11: Selenggara
- Ambil pembaikan baru dari Almamu (sebab `game/` tak disentuh).
- Naik taraf grafik PC.
- Pilihan: `mc/samp/game_pc` (sa_modern) kalau suatu hari pemain PC nak grafik PC asli.

---

## Risiko yang dipantau
- Repo Almamu boleh kena DMCA. Kita ada salinan dalam `game/` + backup.
- iOS 26: OpenGL ES (deprecated) dan alat sideload. Kena uji awal.
- Patch Linux Almamu `hud.cpp.patch` tak padan dengan commit `3522df1`: patch upstream pun boleh basi, jadi pintu kita mesti kecil dan disemak setiap kali kemas kini.
- Data game tetap hak cipta Rockstar.
