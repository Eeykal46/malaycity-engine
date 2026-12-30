# platform/: satu folder untuk setiap platform

Arahan user 27 Dis 2026: iOS, Android dan PC **jangan bercampur**, tapi fungsi **sama**. Jadi kod yang sama duduk **sekali sahaja**, dan
folder platform cuma ada benda yang memang lain di telefon / PC tu.

| Folder | Isi | Siapa guna |
|---|---|---|
| `source/samp/` | client SA-MP | semua |
| `source/doors/` | pintu satu baris dalam GTA | semua |
| `source/ui/launcher/`, `source/ui/mcui/` | HTML launcher + UI dalam game | semua |
| `platform/shared/` | enjin (CMake), fail, bunyi, sentuhan, gambar, log + crash, cache, skrip launcher | semua |
| **`platform/ios/`** | app iPhone / iPad: Swift, Info.plist, header Apple | iOS sahaja |
| **`platform/android/`** | app Android 32-bit + 64-bit: Java, manifest, Gradle, JNI | Android sahaja |
| **`platform/pc/`** | app Windows 32-bit: tetingkap, tetikus, muat turun data, log + crash (F6, P1; `platform/pc/README.md`) | PC sahaja |

Peraturan: baiki bug atau tambah fungsi di tempat **kongsi** dulu. Kalau kena ubah satu folder platform sahaja (contoh papan kekunci),
semak dan buat padanannya di folder platform lain dalam batch yang sama.

## Siapa buat apa (padanan fail)

| Kerja | iOS | Android | PC |
|---|---|---|---|
| Buka launcher (HTML) | `ios/launcher/LauncherViewController.swift`, `MCLauncher.swift` | `launcher/LauncherActivity.java` | P3 (sekarang baris arahan + `malaycity.ini`: `pc/launcher/pc_main.cpp`) |
| Jambatan `MCNative` | `ios/launcher/Bridge/MCBridge.swift` | `LauncherActivity.Bridge` | P3 |
| Muat turun data | `Bridge/MCDownloader.swift`, `MCManifest.swift` | `launcher/Downloader.java`, `GameFile.java` | `pc/launcher/downloader.cpp`, `https.cpp` |
| Tetapan, status server | `MCSettings`, `MCIni`, `MCQuery`, `MCConfig` | `SettingsFile`, `IniFile`, `ServerQuery`, `LauncherConfig` | `pc/launcher/ini_file.cpp`, `json.cpp`; status server P3 |
| UI dalam game (mcui) + skrin muat (`shared/loading`, `source/ui/mcui/loading.js`) | `ios/platform/MCUiOverlay.swift` | `game/UiOverlay.java`, `TouchRouter.java`, `KeyboardHeight.java` | P3 (`pc/cpp/mc_pc_ui.cpp` kosong) |
| Tetingkap game, `main` | `ios/platform/SDL_ios.cpp` | `game/GameActivity.java`, `cpp/SDL_android.cpp` | `pc/cpp/SDL_pc.cpp` |
| Sentuhan / tetikus | `shared/oswrapper/os_input.inl` | sama | `pc/cpp/os_mouse.inl` |
| Bunyi (sesi telefon) | `ios/platform/MCAudioSession.swift` | `GameActivity.logAudio` (Android urus sendiri) | tiada (WASAPI lewat SDL) |
| Log + crash, maklumat telefon | `ios/platform/mc_ios_system.c` | `cpp/mc_android_system.c`, `mc_android_crash.c` | `pc/cpp/mc_pc_system.c`, `mc_pc_crash.c` (juga laporan game beku) |
| Folder data nampak dalam app Files | Info.plist | `FilesProvider.java` | folder `data` sebelah exe |
| Hidup sekejap di latar belakang | `beginBackgroundTask` | `KeepAliveService.java` | tak perlu |
| Build + CI | `ios/CMakeLists.txt`, `.github/workflows/ios.yml` | `android/cpp/CMakeLists.txt` + `app/build.gradle`, `android.yml` | `pc/CMakeLists.txt` (llvm-mingw, dibina di Linux), `pc.yml` |

(Fail Android: `platform/android/app/src/main/java/com/eeykal46/malaycity/`.)
