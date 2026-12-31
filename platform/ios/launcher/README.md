# platform/ios/launcher

Launcher iOS (WKWebView + `index.html` + jambatan `window.MCNative`). Swift dari `Eeykal46/MALAYCITY_FULL` folder `ios/`,
`index.html` + `media/` tema **CYBER** dari `mobile/app/src/main/assets/launcher` (commit `ef822ea`, 8 Dis 2026; repo itu
dibaca sahaja). HTML dikongsi dengan Android: `source/ui/launcher`. Kod, HTML dan gambar launcher ialah milik projek MALAYCITY sendiri; fon SIL OFL (`media/fonts/OFL_*.txt`).

## Aliran
1. App buka → SDL panggil `SDL_main` (`platform/SDL_ios.cpp`) → `mc_launcher_run()` (`MCLauncher.swift`).
2. Launcher dipapar dalam `UIWindow` sendiri, penuh skrin landskap. Run loop utama dijalankan di situ (bersarang, cara
   SDL_PumpEvents) sampai pemain tekan **PLAY**.
3. PLAY: nama ditulis ke `Documents/SAMP/settings.ini` (nama sahaja). Folder data, nama, host, port, kata laluan dan versi
   server disimpan dalam memori (`platform/shared/launcher/mc_launcher.c`), macam Intent extras `SAMP.EXTRA_*` di Android.
4. Tetingkap launcher ditutup, WKWebView dilepas, enjin GTA mula. Kalau data masih tak lengkap, mesej keluar dan
   launcher dibuka semula.

## Jambatan (sama dengan `LauncherActivity.java` terkini, kecuali yang ditanda)
| HTML → native | iOS |
|---|---|
| `ready`, `check` | semak manifest (`manifest.php`, kalau gagal `manifest.json`) + muat `launcher.json` (salinan dulu, kemudian hosting) |
| `download`, `verifyAll` | muat turun / semak & baiki (tekstur PVR sahaja; peraturan: `platform/android/README.md` "Tekstur") |
| `query` | status server (UDP) |
| `setNick`, `setSetting`, `getSettings` (segerak, dari cache) | `settings.ini`; `devMode` = suis mod pembangun; `samp`, `sampAddress` = UserDefaults; `sampFps`, `voice`, `voicesVolume`, `micVolume` = `fpslimit`, `voicechat`, `voicevolume`, `micvolume` dalam `SAMP/sa-mp.cfg`; `microphone` = UserDefaults; `screenHz` (baca sahaja) |
| `microphones`, `micTest` | tab Voice: senarai mikrofon, ujian mikrofon (`platform/MCMicrophone.swift`). Kali pertama iOS tanya kebenaran, kemudian ujian bermula sendiri |
| `copyText` | salin ke papan klip (ID peranti) |
| `play` | tutup launcher, mula enjin |
| `openUrl`, `exitApp` | Safari, `exit(0)` |
| `minimize`, `pickFolder` | tiada di iOS (butang PC sahaja, tak dipapar di telefon) |

Native → HTML (`MCL.on`): `state` (+ `lowRam`), `checking`, `check` (+ `dev`), `progress`, `done`, `dlerror`,
`nospace`, `query`, `settings`, `playError`, `content` (launcher.json), `bg` (video latar terus dari link https, kosong =
gambar), `pause` / `resume` (app ke latar belakang). Tiada `back` (tiada butang Back di iPhone).

## Tetapan yang disorok (arahan user: butang yang tak berfungsi jangan letak)
Skrip kongsi `platform/shared/launcher/hide_settings.js` tapis `TABS` selepas HTML dimuat; `index.html` tak diubah.
- `firstPerson`: buang dari `MCConfig.settingsNotYetAvailable` bila `source/samp` sokong.
- `music` + butang bunyi: disorok selagi `media/music.mp3` tiada (fail tu memang tiada dalam projek).
Ditambah oleh skrip kongsi: `voice_settings.js`, tab **Voice** yang sama dengan PC, dan `samp_settings.js` (S20), tab **SA-MP** di depan (Server Address, SA-MP Client, FPS Limit). Alamat
yang ditaip dipakai untuk PLAY dan kiraan pemain di skrin utama; kosong = cari server ujian dalam WiFi.
Yang tinggal: Visual Effects, Effect Style, Check & Repair Files, Files Folder, App Version, Device ID (salin),
Developer Mode (keluar bila ID peranti ada dalam manifest `devDevices`).

## Fail
| Fail | Asal | Ubah |
|---|---|---|
| `MCLauncher.swift` | baru | pintu masuk C (`@_cdecl`), tetingkap + run loop, `mcLog` ke `Documents/log.txt` |
| `LauncherViewController.swift` | `ios/Sources/` | landskap penuh skrin, fon `file://`, `console.log`/ralat JS ke log, tapis tetapan iOS, muat semula bila proses WebContent mati, `tutup()` |
| `Bridge/MCBridge.swift` | `ios/Sources/Bridge/` | `play` mula enjin; `copyText`, `launcher.json`, video latar, mod pembangun (ID peranti), `lowRam`, `pause`/`resume` |
| `Bridge/MCDownloader.swift` | `ios/Sources/Bridge/` | `manifest.php` + sandaran `.json`, mod pembangun, indeks dalam folder peribadi, `launcher.json` |
| `Bridge/MCConfig.swift`, `MCManifest.swift` | `ios/Sources/Bridge/` | URL baru, PVR sahaja, senarai tetapan disorok; `devDevices` |
| `Bridge/MCQuery`, `MCSettings`, `MCIni`, `MCMd5` | `ios/Sources/Bridge/` | `NSLog` → `mcLog` sahaja |
| `source/ui/launcher/` | `mobile/app/src/main/assets/launcher/` | tepi takuk + butang Back; satu salinan untuk semua platform |
| `mc_launcher_swift.h` | baru | fungsi C yang Swift panggil (`swiftc -import-objc-header`) |

Belum dibawa dari Android: fail dikunci (`lock`, UJI70) + buang fail tambahan (UJI71) sebelum main, cache video latar
(McBgVideo), fail `.mc_dev` untuk client game.

## Build
`platform/ios/CMakeLists.txt`: `swiftc` dipanggil terus, semua fail Swift jadi satu `MCLauncher.o` (whole module,
Swift 5, iOS 15), dipaut oleh clang++ bersama objek GTA. Fail `source/ui/` masuk `MalayCity.app/assets/` (susunan sama
dengan APK Android). CI semak `assets/launcher/index.html` dan simbol `mc_launcher_run` dalam app.

## Demo gambar
`tools/demo/demo_launcher.py source/ui/launcher <hasil> [--video]`: gambar setiap skrin pada saiz iPhone 13 Pro
landskap (mod demo HTML sendiri).
