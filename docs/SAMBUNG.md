# SAMBUNG DARI SINI

**Fasa sekarang:** F3 iOS: enjin GTA dah jalan di iPhone (60 FPS) tapi skrin hitam → dibaiki, tunggu uji
**Kemas kini terakhir:** 09 Dec 2026 08:56

## Arahan user terkini (8 Dis 2026 malam; penuh dalam `docs/NOTA.txt` dan `docs/PELAN_FASA.md`)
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

## Langkah seterusnya (beri user satu langkah setiap mesej, tunggu jawapan)
1. **[dah diberi]** Pasang ipa run 48088999232 (tindih; data kekal, tak muat turun semula), buka, tekan PLAY. Dijangka:
   skrin GTA keluar (logo / loading / menu). Minta screenshot + `log.txt` (cari `paparan GL SDL`, `swap 1..3`:
   "diikat semula" lepas render target dicipta, "selepas present 0"; `status:` ralat GL patut 0, "ikat semula" > 0).
2. Kalau masih hitam: bandingkan framebuffer terikat masa swap dengan `paparan` (backBuffer RQ mungkin 0) → ikat
   framebuffer paparan juga.
3. Menu utama keluar → main biasa sekali (F3): mula permainan baru, sentuhan (log `sentuhan N`), bunyi, simpan/muat,
   jeda/sambung (app ke latar belakang) + panduan uji.
4. F4 SA-MP asas separuh-separuh: connect → spawn → jalan kaki → chat; setiap batch panduan uji + skrip PAWN
   (Peraturan SA-MP dalam PELAN_FASA). Logik dari client Android MALAYCITY_FULL/mobile, tulis semula tanpa hook. Server
   dari launcher dalam memori (`mc_launcher_*`). Bila client sokong First Person / Voice, buang dari
   `MCConfig.tetapanBelumAda`.
5. `Documents/gamedata` (salinan manual lama) boleh dipadam bila user perlukan ruang (ajar bila sesuai).

## Tunggu user
- Pasang ipa run 48088999232, tekan PLAY, hantar screenshot + `log.txt`.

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
