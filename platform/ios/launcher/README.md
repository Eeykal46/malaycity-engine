# platform/ios/launcher

Launcher iOS (WKWebView + `index.html` + jambatan `window.MCNative`), dipindah dari repo private
`Eeykal46/MALAYCITY_FULL`, folder `ios/` (commit `ef822ea`, 8 Dis 2026). Repo itu dibaca sahaja: tiada ubah, tiada push.
Kod launcher ialah kod projek MALAYCITY sendiri (bukan Rockstar, bukan Almamu).

## Aliran
1. App buka → SDL panggil `SDL_main` (`platform/SDL_ios.cpp`) → `mc_launcher_jalankan()` (`MCLauncher.swift`).
2. Launcher dipapar dalam `UIWindow` sendiri. Run loop utama dijalankan di situ (bersarang, cara SDL_PumpEvents)
   sampai pemain tekan **MAIN**. Semak manifest, muat turun data, tetapan, query server: sama macam sebelum ini.
3. MAIN: nama ditulis ke `Documents/SAMP/settings.ini` (nama sahaja). Folder data, nama, host, port, kata laluan dan versi
   server disimpan dalam memori (`platform/mc_ios_launcher.c`), macam Intent extras `SAMP.EXTRA_*` di Android.
4. Tetingkap launcher ditutup, WKWebView dilepas, enjin GTA mula. Kalau data masih tak lengkap, mesej keluar dan
   launcher dibuka semula.

## Fail
| Fail | Asal | Ubah |
|---|---|---|
| `MCLauncher.swift` | baru | pintu masuk C (`@_cdecl`), tetingkap + run loop, `mcLog` ke `Documents/log.txt` |
| `LauncherViewController.swift` | `ios/Sources/` | landskap (macam Android `sensorLandscape`), WebView dalam kawasan selamat kiri-kanan, `console.log`/ralat JS ke log, muat semula bila proses WebContent mati, `tutup()` |
| `Bridge/MCBridge.swift` | `ios/Sources/Bridge/` | `play`: ganti mesej "Enjin game belum tersedia" dengan `onPlay` (mula enjin) |
| `Bridge/MCConfig.swift` | `ios/Sources/Bridge/` | tekstur PVR sahaja (`allGPUTextures = false`, `gpuType = "pvr"`): enjin iOS sentiasa guna PVR |
| `Bridge/MCDownloader.swift`, `MCManifest`, `MCQuery`, `MCSettings`, `MCIni`, `MCMd5` | `ios/Sources/Bridge/` | `NSLog` → `mcLog` sahaja |
| `assets/launcher/index.html` | `ios/Resources/assets/launcher/` | tiada (salinan 23 Okt dari Android) |
| `mc_launcher_swift.h` | baru | fungsi C yang Swift panggil (`swiftc -import-objc-header`) |

`AppDelegate.swift` asal tak dibawa: app delegate ialah SDL (`SDLUIKitDelegate`).

## Build
`platform/ios/CMakeLists.txt`: `swiftc` dipanggil terus, semua fail Swift jadi satu `MCLauncher.o` (whole module,
Swift 5, iOS 15), dipaut oleh clang++ bersama objek GTA. Fail `assets/` masuk `MalayCity.app/assets/` (susunan sama
dengan APK Android). CI semak `assets/launcher/index.html` dan simbol `mc_launcher_jalankan` dalam app.

## Beza dengan launcher Android sekarang
`index.html` ni salinan 23 Okt 2026 (gaya "Pulau Dinamik", 11 kaedah `MCNative`). Launcher Android dalam
MALAYCITY_FULL sekarang tema CYBER (UJI83+) dengan berita `launcher.json`, video latar, mod pembangun, `copyText`,
semakan fail dikunci sebelum main. Belum dibawa ke iOS.
