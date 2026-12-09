# SAMBUNG DARI SINI

**Fasa sekarang:** F3 iOS: menu + bunyi jalan (log). Seterusnya main single player sekali, kemudian F4 SA-MP
**Kemas kini terakhir:** 09 Dec 2026 10:41

## Arahan user terkini (8-9 Dis 2026; penuh dalam `docs/NOTA.txt` dan `docs/PELAN_FASA.md`)
- Matlamat: buka app → launcher → muat turun data → main SA-MP di server MALAYCITY (macam app Android lama).
- Launcher = launcher iOS `MALAYCITY_FULL/ios` (repo tu **baca sahaja**). MAIN mula enjin GTA kita.
- Data = yang launcher muat turun (fail lepas). Tiada OBB, tiada assets.zip, user tak salin fail sendiri. Fail APK GTA
  dibundle dalam app, **tak masuk repo public**.
- SA-MP: **TIADA HOOK**; `mc/samp/core`, `mc/samp/game_mobile`, `mc/pintu` (+ `mc/pintu/README.md`). Separuh-separuh,
  setiap batch panduan uji + PAWN.
- **Ajar user SATU langkah setiap kali.**
- 8 Dis 21:49: user pilih **tema CYBER** (lepas demo gambar). "Butang di setting pastikan berfungsi, kalau tak berfungsi
  jangan letak." **Teruskan sampai boleh main SA-MP.**
- 8 Dis 22:17: fail APK GTA → "kau ambik dalam ni https://github.com/kuzia15/SAMP-Mobile/tree/GTA-2.10" (jawapan soalan
  A/B). Repo awam tu: `app/src/main/assets` = 123 fail GTA sama md5 dengan MALAYCITY_FULL; juga ada client SA-MP 2.10
  (guna ShadowHook) — rujukan sahaja kalau perlu, peraturan tiada hook tetap.
- 9 Dis 09:43: "check balik dan yang lain, sound tak bunyi" + **"kau kena ingat setiap kali buat skrip android 32 dan 64
  bit sama pc dan ios aku nak semua sama fungsi"** → peraturan tetap (CLAUDE.md, PELAN_FASA "Peraturan semua
  platform"): kod dikongsi dalam `platform/kongsi/`, lapisan platform nipis.
- 9 Dis 10:37: soalan "kalau tambah SA-MP, macam mana nak tahu bug SA-MP atau bug GTA ori?" → dijawab; cara direkod
  dalam PELAN_FASA "Cara asingkan bug" (suis SA-MP ON/OFF dalam mod pembangun, banding GTA Android asal, log bertanda
  ikut lapisan, pintu satu-satu, batch kecil + ipa lama).

## Fungsi ikut platform (peraturan 9 Dis: semua mesti sama)
| Fungsi | iOS | Android 32/64 (F5) | PC (F6) |
|---|---|---|---|
| Launcher CYBER + muat turun + Check & Repair | diuji | app lama sahaja | belum |
| Enjin GTA boot ke menu, sentuhan, latar belakang | diuji | belum | belum |
| Bunyi: OpenAL Soft 1.15.1 game (`platform/kongsi/openal`) | backend SDL, log OK, tunggu sahkan dengar | backend OpenSL asal | backend SDL |
| Tulis fail tanpa kira huruf (MINFO.BIN) | diuji (tulis OK) | storan asal | belum |
| Suis SA-MP ON/OFF (asingkan bug) | belum (F4) | belum | belum |

## Dah siap
- F1 enjin asas: CI compile 709/709 + SDL2 + lapisan iOS, `MalayCity.ipa`, dipasang ESign di iPhone 13 Pro iOS 27.2.1.
- F2 kod (8 Dis): launcher dalam `platform/ios/launcher` (baca `README.md` di situ). `SDL_main` buka launcher dulu
  (Swift, run loop bersarang), MAIN → enjin. Folder data + fail user = `Documents/` (folder launcher, macam `files/`
  Android), fail APK dari `MalayCity.app/assets/`, tekstur PVR sahaja. Data tak lengkap → mesej → kembali ke launcher.
  - Run 48069127650: Swift + link lulus, tapi `index.html` tiada dalam bundle (Ninja cuma salin fail bundle bila target
    ada unit sendiri) → `mc_ios_launcher.c` dicompile terus dalam MalayCity.
  - **Run 48070786327 LULUS** (61d02af): https://github.com/Eeykal46/malaycity-engine/actions/runs/48070786327
    `MalayCity.ipa` 2.9 MB, `assets/launcher/index.html` dalam bundle, WebKit + Swift (`/usr/lib/swift`, tiada
    `@rpath`) dipaut, tiada amaran Swift. Fail APK GTA: 0 (F3). **Belum diuji di iPhone.**

- F2 tema CYBER (8 Dis 22:00): `index.html` + `media/` Android, jambatan sama dengan `LauncherActivity` terkini
  (`copyText`, `launcher.json`, video latar terus dari link, mod pembangun + ID peranti, `lowRam`, `pause`/`resume`,
  `manifest.php` dulu), tetapan belum berfungsi disorok oleh skrip `MCTetapanIOS` (diuji atas HTML sebenar di Chrome).
  Run 48075956558 lulus (0 amaran Swift, 19 fail launcher dalam bundle, ipa 3.5 MB); run 48076553010 = mesej "PLAY".

- F3 fail APK GTA (8 Dis 22:30): CI checkout repo awam `kuzia15/samp-mobile` commit `c67c8bd` (sparse
  `app/src/main/assets`, tanpa token), `-DMC_APK_ASSETS` → 122 fail unik dalam `MalayCity.app/assets/` (ikut
  `assetfile.txt`; JapaneseFont.png memang tiada). ipa ~10 MB. Run 48079943932 lulus; run 48080686851 = kira tanpa pendua.

- Uji iPhone 8 Dis 22:31 (ipa run 48080686851): launcher CYBER keluar, fon dimuat (Tektur, Mono, Inter), tetapan
  disorok betul, muat turun mula (674 MB, "UPDATING") TAPI bar kaku di 86 KB, 0 KB/s, `texdb/gta_int.img`. Punca:
  RangeFetch lama muat ke fail sementara + salin ke .mcpart bila selesai, kemajuan dari task.progress → bar kaku
  sepanjang fail besar, putus = bait fail hilang. Dibaiki (19e5930): strim terus ke .mcpart (macam Android), log
  kemajuan setiap 10 s, semakan disirikan, masa latar belakang iOS. Run 48083243203.

- **Uji iPhone 8 Dis 22:48–22:53 (ipa run 48083243203):** muat turun OK (329 fail, 787.6 MB, ~5 MB/s, log 10 s).
  PLAY → launcher tutup → enjin GTA mula: indeks 122 fail APK + 331 data, GL Apple A15 (OpenGL ES 2.0 Metal, PVRTC
  ada), fail game dimuat (text, texdb PVR, data, audio), thread CdStream/RenderQueue/MainThread/BankLoader/
  StreamThread, frame pertama, 60 FPS, memori 70–91 MB. TAPI **skrin hitam**, "ralat GL 0x502" setiap 5 s.
  Punca: iOS present renderbuffer yang terikat masa SDL_GL_SwapWindow; game (rqTargetCreate) biar renderbuffer render
  target terikat → GL_INVALID_OPERATION. Dibaiki (1c66bcc + 977995b): ikat semula renderbuffer warna paparan SDL sebelum swap bila
  lain yang terikat; log 3 swap pertama + 3 swap pertama yang perlu ikat semula, status "ikat semula N". **Run 48088999232 lulus** (ipa 10.6 MB).

- **Uji iPhone 9 Dis 09:10 (ipa run 48088999232):** skrin hitam BAIK: menu utama "Start Game" + tetapan Audio
  keluar. Log: swap 1 renderbuffer 4 → diikat semula, "selepas present 0"; kemudian "ikat semula 1" sekali-sekala
  (render target baru). 60 FPS masa muat, 30 FPS di menu (had frame game), memori 340-363 MB, sentuhan 20-343 / 5 s,
  6 kali ke latar belakang + kembali tanpa crash. Check & Repair diuji: 328 fail (329 tolak 1 fail `keep`), 787.6 MB
  disahkan dalam 1.3 s. Masalah: **tiada bunyi** (OpenAL.framework Apple); `MODELS\MINFO.BIN` gagal ditulis (iOS
  beza huruf, folder `models/`); ralat GL 0x500 sekali-sekala (belum dikaji, tak menjejas paparan).
- **Bunyi dibaiki (fca57b0, run 48210550656 LULUS, CFBundleVersion 22):** OpenAL Soft 1.15.1 game (sama dengan
  Android) + backend SDL `platform/kongsi/openal` (format OpenSL Android 44100 Hz stereo 16-bit 2 x 2048, jeda bila
  game jeda), sesi iOS Playback + mixWithOthers (`MCBunyiSesi.swift`). OpenAL.framework dibuang. Uji Linux (SDL
  pemacu disk): nada 440 Hz keluar betul, jeda/sambung, HRTF. `MINFO.BIN`: fopen cari ejaan sebenar folder.

- **Uji iPhone 9 Dis 10:33 (ipa run 48210550656, build 22):** bunyi JALAN ikut log: `pemandu coreaudio`, OpenAL
  Soft game 44100 Hz stereo 2 x 2048, sesi `AVAudioSessionCategoryPlayback pilihan 1` (campur), 48000 Hz, Speaker,
  volum telefon 30%, campur pertama di thread `AudioQueue`, status `bunyi: main, 107-109 campur` / 5 s (= 44100
  sampel/s), `puncak 20-68%` sepanjang 2 minit; `bunyi: dijeda (game jeda)` bila ke latar belakang. `MODELS\MINFO.BIN`
  ditulis OK. Simpanan jeda `GTASAsf10.b` ditulis bila ke latar belakang (macam Android). Ralat GL 0x500 sekali-sekala
  masih (frame render target dicipta/dipadam; belum dikaji). Launcher semak semula 328 fail (1.5 s) setiap kali ipa
  baru dipasang: indeks fail disahkan tak padan lepas pasang semula (punca belum tahu; uji buka kali kedua tanpa
  pasang semula).

## Langkah seterusnya (beri user satu langkah setiap mesej, tunggu jawapan)
1. **[dah diberi]** TANPA pasang ipa baru: buka app semula, PLAY, Start Game (single player), tengok intro, main ±5
   minit (jalan, naik kereta), dengar bunyi. Minta: dengar bunyi atau tidak (menu + dalam game), masalah yang nampak,
   `log.txt`. Semak dalam log: (a) launcher TAK semak semula 328 fail (kalau semak lagi = indeks tak tersimpan walaupun
   tanpa pasang semula → tambah log punca dalam `MCDownloader.check`), (b) `fail baca MODELS\MINFO.BIN -> models/MINFO.BIN`,
   (c) intro: `ANIM\CUTS.IMG`, `CUTSCENE.osw` (data MALAYCITY tiada `TEXDB\CUTSCENE.IMG`: kalau intro rosak, sebab
   data), (d) status FPS/memori/bunyi semasa main.
2. Kaji ralat GL 0x500 (frame render target dicipta/dipadam): cari panggilan GL yang beri GL_INVALID_ENUM di iOS.
3. F4 SA-MP asas: mula dengan suis SA-MP ON/OFF (mod pembangun) + log `[SAMP]`, kemudian connect → spawn → jalan
   kaki → chat; setiap batch panduan uji + skrip PAWN (Peraturan SA-MP + "Cara asingkan bug" dalam PELAN_FASA). Logik
   dari client Android MALAYCITY_FULL/mobile, tulis semula tanpa hook. Server dari launcher dalam memori
   (`mc_launcher_*`). Kod SA-MP dikongsi semua platform (`mc/`).
4. `Documents/gamedata` (salinan manual lama) boleh dipadam bila user perlukan ruang (ajar bila sesuai).

## Tunggu user
- Buka app semula (tanpa pasang ipa baru), Start Game, main ±5 minit, beritahu bunyi + masalah, hantar `log.txt`.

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
| 8 Dis 2026 | chat lain | Arahan baru user (launcher → data → SA-MP, tiada hook). F2: launcher iOS MALAYCITY_FULL/ios dalam `platform/ios/launcher` (Swift dipaut ke MalayCity, MAIN mula enjin), data + fail user dalam folder launcher, APK dari bundle, PVR sahaja. PELAN_FASA disusun semula (F0–F12). |
| 8 Dis 2026 | chat lain | Demo gambar tema CYBER (tools/demo); user setuju. F2: launcher iOS tema CYBER (HTML + media Android), jambatan disamakan dengan LauncherActivity terkini (copyText, launcher.json, video latar, mod pembangun, manifest.php), tetapan yang belum berfungsi disorok. CI lulus. |
| 8 Dis 2026 | chat lain | F3: fail APK GTA dibundle masa build dari repo awam kuzia15/samp-mobile (pilihan user; 123 fail sama md5 dengan MALAYCITY_FULL), tanpa token, tak masuk repo. CI lulus (ipa ~10 MB). |
| 8 Dis 2026 | chat lain | Uji iPhone: launcher CYBER OK, muat turun kaku di 86 KB. Dibaiki: strim terus ke .mcpart (kemajuan + sambung di tengah fail), log muat turun 10 s, semakan disirikan, masa latar belakang. |
| 8 Dis 2026 | chat lain | Uji iPhone: muat turun OK (787.6 MB), PLAY → enjin GTA jalan 60 FPS tapi skrin hitam (GL 0x502). Dibaiki: ikat renderbuffer paparan SDL sebelum swap. PELAN_FASA: tick F2 (launcher, muat turun, PLAY) + fail F1 yang diuji. |
| 9 Dis 2026 | chat lain | Uji iPhone: menu utama keluar (skrin hitam baik), tiada bunyi. Bunyi diganti OpenAL Soft 1.15.1 game + backend SDL (`platform/kongsi/openal`, sama dengan Android), sesi iOS Playback + campur; MINFO.BIN ditulis ikut ejaan folder; peraturan baru semua platform sama fungsi. Run 48210550656 lulus. |
| 9 Dis 2026 | chat lain | Uji iPhone build 22: bunyi jalan ikut log (puncak 20-68%, jeda bila latar belakang), MINFO.BIN ditulis. Jawab soalan asingkan bug SA-MP vs GTA asal → PELAN_FASA "Cara asingkan bug" + suis SA-MP ON/OFF (F4). |
