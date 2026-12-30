# Untuk Claude (baca dulu)

Projek: **MALAYCITY Engine**. GTA SA (source mobile 2.10 Almamu) + client SA-MP MALAYCITY, satu source untuk iOS, Android, PC.
Pemilik: Eeykal46. Dia boleh sambung dari mana-mana akaun/chat. **Repo ini ialah satu-satunya ingatan bersama.**

## Mula setiap sesi
1. `git submodule update --init` (source GTA dalam `game/gtasa-android-matching`, dikunci pada commit dalam `game/UPSTREAM.txt`; SDL2 dalam `deps/SDL2`).
2. Baca **`docs/SAMBUNG.md`**: fasa sekarang dan langkah seterusnya. Mula dari situ.
3. Rujuk `docs/PELAN_FASA.md` (F0–F12, urutan iOS: F2 launcher → F3 data + boot → F4 SA-MP asas) dan rancangan fasa (contoh `platform/ios/RANCANGAN_F1.md`, `platform/ios/launcher/README.md`). Kerja SA-MP: **`docs/SAMP_FASA.md`** (S0–S20 SA-MP asli dulu, M1–M5 MALAYCITY kemudian; perbandingan app lama + kuzia15), senarai item + status setiap platform **`docs/SENARAI_SAMP.md`** (bahagian SAMBUNG DI SINI), panduan uji `source/samp/test/<fasa>_PANDUAN.md`.

**Keputusan user 16 Dis 2026 (cara uji):** buat SEMUA fasa SA-MP asli ikut susunan dulu (S8d drive-by, S8e keretapi,
S9 ... S20), setiap batch lulus CI. Uji telefon SEKALI bila semua siap, di server SA-MP awam yang besar (sistem SA-MP
asal, bukan server MALAYCITY: M1-M5 tak perlu untuk ujian tu). User kata "sambung" / "langkah seterusnya" = terus fasa
seterusnya, jangan tawar uji telefon. Crash masa ujian akhir: `crash.txt` (`source/samp/test/CRASH_PANDUAN.md`).

**Keputusan user 30 Dis 2026 21:10 (PC):** "aku nak test semua fasa dah siap baru aku test". PC diuji oleh dia SEKALI, lepas semua fasa PC siap (P1-P7, `docs/PELAN_FASA.md` F6). "sambung" =
terus fasa PC seterusnya, jangan tawar ujian atau pautan PC di tengah jalan; setiap fasa dibuktikan di Windows sebenar dalam CI (`tools/pc/drive.py`).

## Tamat setiap sesi (WAJIB)
- Kemas kini `docs/SAMBUNG.md`: tukar "Langkah seterusnya", tambah satu baris log.
- Tambah catatan dalam `docs/NOTA.txt`. Tambah sahaja, jangan padam. Masa: `TZ=Asia/Kuala_Lumpur date`.
- Tick `docs/PELAN_FASA.md` hanya untuk benda yang **dah diuji**.
- Commit + push ke repo ini (`Eeykal46/malaycity-engine`, branch `main`).

## Peraturan tetap
- Jawab dalam **Bahasa Melayu santai, pendek**. Ajar langkah demi langkah dengan ayat mudah.
- **Kod semua English** (arahan user 10 Dis 2026): nama fail/folder kod, fungsi, pembolehubah, jenis, makro, teks log,
  teks UI, rentetan, nama langkah CI. Yang boleh Melayu: komen (`// ...`) dan dokumen (`docs/`, `*.md`, panduan uji).
- Push **hanya** ke repo ini. Repo lain milik user (`MalayCity`, `malaycity-ios`, `MALAYCITY_FULL`, `gtav-malaycity`) jangan sentuh. `MALAYCITY_FULL` (private) boleh **dibaca sahaja**: sumber launcher iOS dan client SA-MP Android.
- **Jangan ubah `game/`.** Kod MALAYCITY dalam `source/` dan `platform/`. Kalau GTA perlu panggil kita, guna fail `.patch` kecil dalam `source/doors/`, ditampal ke salinan masa build.
- SA-MP disalin dari client Android MALAYCITY, bukan dari `malaycity.dll` PC. **TIADA HOOK langsung** (tiada alamat memori, offset libGTASA atau pustaka hook); kod dalam `source/samp/core` + `source/samp/game_mobile`, pintu satu baris dalam `source/doors` (senarai: `source/doors/README.md`). Butiran: `docs/PELAN_FASA.md` bahagian "Peraturan SA-MP".
- Kerja separuh-separuh. Setiap batch ada panduan uji, dan skrip PAWN bila sudah sampai SA-MP.
- **SA-MP asal dan sistem MALAYCITY jangan bercampur** (user 30 Dis 2026): sistem baru MALAYCITY masuk folder sendiri, bukan `source/samp`. Folder client = `source/` (dulu `mc/`, ditukar 30 Dis 2026 atas permintaan dia); kod server / plugin `malaycity.dll` dalam `server/`, tak dicampur dengan client. Pelan: `docs/PELAN_MALAYCITY.md`.
- **Sama fungsi di semua platform** (arahan user 9 Dis 2026): setiap skrip/kod mesti beri fungsi yang sama di Android 32-bit (armeabi-v7a), Android 64-bit (arm64-v8a), PC dan iOS. Kod yang dikongsi dalam `platform/shared/` (contoh bunyi: OpenAL Soft game + backend SDL), lapisan khusus platform nipis sahaja. Setiap batch: catat dalam `docs/SAMBUNG.md` platform mana dah ada fungsi tu dan mana belum.
- **Sokong semua peranti** (arahan user 23 Dis 2026): kerja iOS mesti jalan di **semua iPhone** (iPhone kecil RAM 2 GB sampai Pro Max,
  60 Hz dan 120 Hz, dengan / tanpa takuk), kerja Android di **semua telefon Android** (32-bit + 64-bit, RAM rendah, GPU lama), kerja PC di
  **semua PC**. Had memori, format tekstur dan kadar skrin dibaca dari peranti, jangan ditetapkan untuk satu telefon sahaja.
- **Layout ikut skrin masing-masing** (arahan user 23 Dis 2026): semua UI (launcher, mcui, butang sentuh, teks server, HUD, peta) mesti muat dan
  boleh ditekan di semua saiz skrin iOS, Android dan PC: tak terkeluar, tak bertindih, tak masuk takuk / pulau dinamik / bar rumah. Setiap UI
  baru atau yang diubah: semak dengan `tools/layout_check` (semua saiz) sebelum push.
- UI: tiada warna kuning. Tunjuk demo gambar dulu, user pilih, baru tulis kod.
- **UI baru ATAU butang tambahan: tanya user dulu, setiap kali** (diulang 30 Dis 2026: "pastikan kalau nak buat ui atau nak tambah button pastikan tanya aku dulu macam biasa"). Termasuk butang kecil, tab dan suis.
- **Notifikasi dalam game: semua English**, pulau gaya launcher (`source/ui/mcui` `#isl`). **Notifikasi lain, chat lain**:
  jangan letak notifikasi dalam chat (arahan user 10 Dis 2026).
- Jangan hantar fail build (ipa/apk/exe) kecuali user minta.
- Data game (APK/OBB/IMG) jangan masuk repo.
- Kredit Almamu + GPL-3 kekal (`KREDIT.md`, `LICENSE`).
