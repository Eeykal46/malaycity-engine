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
| **`platform/pc/`** | app Windows (F6, belum mula) | PC sahaja |

Peraturan: baiki bug atau tambah fungsi di tempat **kongsi** dulu. Kalau kena ubah satu folder platform sahaja (contoh papan kekunci),
semak dan buat padanannya di folder platform lain dalam batch yang sama.

## Siapa buat apa (padanan fail)

| Kerja | iOS | Android |
|---|---|---|
| Buka launcher (HTML) | `ios/launcher/LauncherViewController.swift`, `MCLauncher.swift` | `launcher/LauncherActivity.java` |
| Jambatan `MCNative` | `ios/launcher/Bridge/MCBridge.swift` | `LauncherActivity.Bridge` |
| Muat turun data | `Bridge/MCDownloader.swift`, `MCManifest.swift` | `launcher/Downloader.java`, `GameFile.java` |
| Tetapan, status server | `MCSettings`, `MCIni`, `MCQuery`, `MCConfig` | `SettingsFile`, `IniFile`, `ServerQuery`, `LauncherConfig` |
| UI dalam game (mcui) + skrin muat (`shared/loading`, `source/ui/mcui/loading.js`) | `ios/platform/MCUiOverlay.swift` | `game/UiOverlay.java`, `TouchRouter.java`, `KeyboardHeight.java` |
| Tetingkap game, `main` | `ios/platform/SDL_ios.cpp` | `game/GameActivity.java`, `cpp/SDL_android.cpp` |
| Bunyi (sesi telefon) | `ios/platform/MCAudioSession.swift` | `GameActivity.logAudio` (Android urus sendiri) |
| Log + crash, maklumat telefon | `ios/platform/mc_ios_system.c` | `cpp/mc_android_system.c`, `mc_android_crash.c` |
| Folder data nampak dalam app Files | Info.plist | `FilesProvider.java` |
| Hidup sekejap di latar belakang | `beginBackgroundTask` | `KeepAliveService.java` |
| Build + CI | `ios/CMakeLists.txt`, `.github/workflows/ios.yml` | `android/cpp/CMakeLists.txt` + `app/build.gradle`, `android.yml` |

(Fail Android: `platform/android/app/src/main/java/com/eeykal46/malaycity/`.)
