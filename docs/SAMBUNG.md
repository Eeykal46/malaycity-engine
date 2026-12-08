# SAMBUNG DARI SINI

**Fasa sekarang:** F2 iOS: launcher dalam app + butang MAIN (urutan user: F2 launcher → F3 data + boot → F4 SA-MP asas)
**Kemas kini terakhir:** 08 Dec 2026 21:44

## Arahan user terkini (8 Dis 2026 malam; penuh dalam `docs/NOTA.txt` dan `docs/PELAN_FASA.md`)
- Matlamat: buka app → launcher → muat turun data → main SA-MP di server MALAYCITY (macam app Android lama).
- Launcher = launcher iOS `MALAYCITY_FULL/ios` (repo tu **baca sahaja**). MAIN mula enjin GTA kita.
- Data = yang launcher muat turun (fail lepas). Tiada OBB, tiada assets.zip, user tak salin fail sendiri. Fail APK GTA
  dibundle dalam app, **tak masuk repo public**.
- SA-MP: **TIADA HOOK**; `mc/samp/core`, `mc/samp/game_mobile`, `mc/pintu` (+ `mc/pintu/README.md`). Separuh-separuh,
  setiap batch panduan uji + PAWN.
- **Ajar user SATU langkah setiap kali.**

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

## Langkah seterusnya (beri user satu langkah setiap mesej, tunggu jawapan)
0. **User nak tema CYBER (cyberpunk) untuk launcher iOS** (8 Dis 21:37). Demo gambar + video dihantar (21:44):
   `index.html` Android CYBER (MALAYCITY_FULL `mobile/app/src/main/assets/launcher`) dalam mod demo sendiri, saiz
   iPhone 13 Pro landskap (`tools/demo/demo_launcher.py`). Warna merah/hitam/putih, tiada kuning. **Tunggu user
   setuju**, kemudian port: salin `index.html` + `media/` (bg.jpg, logo.png, news*.jpg, ic_*.png, fonts OFL) ke
   `platform/ios/launcher/assets/launcher/`, dan tambah jambatan Swift ikut `LauncherActivity.java` terkini:
   `copyText` (UIPasteboard), `launcher.json` (berita/kandungan, `MCL.on("content")`, cache), video latar
   (`McBgVideo`, `MCL.on("bg")`), mod pembangun (`deviceId`, `devAllowed`, `devMode`, `devDevices` manifest),
   `guardBeforePlay` (fail dikunci), acara `pause`/`resume`, `lowRam`; `minimize`/`pickFolder` tiada di iOS.
   WebView boleh penuh skrin (HTML CYBER guna `env(safe-area-inset-left/right)` sendiri).
1. **[dah diberi]** Pasang ipa dari run 48070786327 (artifact `MalayCity-ipa`) guna ESign, buka app. Dijangka: launcher
   keluar (landskap, gaya "Pulau Dinamik"), semak kemas kini, terus ke skrin muat turun. Minta screenshot + `log.txt`.
2. Biar muat turun habis (wifi, app kekal terbuka; skrin tak auto-kunci semasa muat turun).
3. Taip nama, tekan MAIN. Dijangka: launcher tutup, mesej "This build of the app does not contain the GTA files from the
   APK yet..." (F3 belum), kembali ke launcher. `log.txt`: "launcher ditutup, enjin GTA mula", "tiada assetfile.txt".
4. F3, keputusan user (dah ditanya, tunggu jawapan): cara fail APK GTA masuk app.
   - A (ikut arahan "bundle"): user buat token GitHub baca-sahaja untuk `MALAYCITY_FULL` (fine-grained, Contents: Read)
     dan simpan sebagai secret Actions dalam repo ni; CI sparse checkout `mobile/app/src/main/assets`, build dengan
     `-DMC_APK_ASSETS` (bundle ikut `assetfile.txt` sahaja). Kesan: `.ipa` artifact repo public mengandungi fail
     Rockstar, boleh dimuat turun sesiapa yang log masuk GitHub (30 hari), macam APK Android yang diedar.
   - B: user letak fail APK GTA di malaycity.com (manifest), launcher muat turun; enjin baca dari `Documents/`.
5. Lepas game boot: ikon app (demo gambar dulu), video intro, papan kekunci skrin.
6. `Documents/gamedata` (salinan manual lama) boleh dipadam bila user perlukan ruang (ajar bila sesuai).
7. Pilihan kemudian (keputusan user): samakan launcher iOS dengan launcher Android terkini (tema CYBER, `launcher.json`,
   video latar, mod pembangun, `copyText`, semakan fail dikunci).

## Tunggu user
- Pasang ipa baru, buka app, hantar screenshot launcher + `log.txt`.
- Jawapan A/B untuk fail APK GTA (F3).
- Setuju / ubah tema CYBER selepas tengok demo.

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
