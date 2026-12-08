# SAMBUNG DARI SINI

**Fasa sekarang:** F2 iOS siap kod (launcher tema CYBER + PLAY mula enjin), tunggu uji user; F3 tunggu keputusan fail APK GTA
**Kemas kini terakhir:** 08 Dec 2026 22:05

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

## Langkah seterusnya (beri user satu langkah setiap mesej, tunggu jawapan)
1. **[dah diberi]** Pasang ipa run 48076553010 (artifact `MalayCity-ipa`) guna ESign, buka app. Dijangka: launcher
   CYBER (splash "MALAY CITY", semak kemas kini) terus ke skrin muat turun (tekstur PVR sahaja). Minta screenshot +
   `log.txt` (cari `[JS] [MC-IOS] fon:` = fon tema dimuat? `tetapan disorok`, `launcher.json`). Ipa run 48070786327
   (launcher lama "Pulau Dinamik") dah lapuk.
2. Biar muat turun habis. Tetapan > Launcher / Game Files: semua butang patut berfungsi (Check & Repair, salin Device
   ID, Visual Effects, Effect Style).
3. Taip nama, tekan PLAY. Dijangka: launcher tutup, mesej "This build of the app does not contain the GTA files from
   the APK yet..." (F3 belum), kembali ke launcher. `log.txt`: "launcher ditutup, enjin GTA mula".
4. F3, keputusan user (dah ditanya 22:05, tunggu jawapan): cara fail APK GTA masuk iPhone.
   - A: bundle dalam ipa. User buat token GitHub baca-sahaja (fine-grained, `MALAYCITY_FULL`, Contents: Read), simpan
     sebagai secret Actions dalam repo ni; CI sparse checkout `mobile/app/src/main/assets`, `-DMC_APK_ASSETS`. Kesan:
     ipa artifact repo public mengandungi fail Rockstar (boleh dimuat turun sesiapa yang log masuk GitHub).
   - B (dicadang): launcher ambil fail tersenarai dalam `assets/assetfile.txt` dari APK Android yang memang awam di
     `manifest.app.apkUrl` (`malaycity.com/mobile/MALAYCITY.apk`): baca direktori zip (HTTP Range kalau pelayan
     sokong, kalau tidak muat turun penuh sekali), simpan dalam folder peribadi app; enjin cari di situ selepas
     bundle. Tiada token, tiada fail Rockstar dalam GitHub, user tak buat apa-apa.
5. Lepas game boot (F3): main biasa sekali, panduan uji. Kemudian F4 SA-MP asas separuh-separuh: connect → spawn →
   jalan kaki → chat; setiap batch panduan uji + skrip PAWN (Peraturan SA-MP dalam PELAN_FASA). Bila client SA-MP
   sokong First Person / Voice, buang dari `MCConfig.tetapanBelumAda`.
6. `Documents/gamedata` (salinan manual lama) boleh dipadam bila user perlukan ruang (ajar bila sesuai).

## Tunggu user
- Pasang ipa run 48076553010, buka app, hantar screenshot launcher + `log.txt`.
- Jawapan A/B untuk fail APK GTA (F3).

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
