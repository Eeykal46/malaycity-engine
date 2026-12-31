# platform/android

App Android MALAYCITY (F5): **satu APK** untuk telefon 32-bit (`armeabi-v7a`) dan 64-bit (`arm64-v8a`), Android 5.0 ke atas. Kod game,
SA-MP, UI, bunyi, fail dan log sama dengan iOS (`source/` + `platform/shared`); di sini hanya yang khusus Android. Padanan fail iOS:
`platform/README.md`.

| Folder / fail | Isi |
|---|---|
| `app/src/main/java/com/eeykal46/malaycity/` | `Engine` (jambatan ke C++), `Microphone` (AudioRecord: voice chat + tab Voice launcher), `Screen` (takuk, Hz), `KeepAliveService`, `FilesProvider`, `RestartActivity` |
| `.../launcher/` | launcher: `LauncherActivity` (WebView + `MCNative`), `Downloader`, tetapan, status server |
| `.../game/` | game: `GameActivity` (SDLActivity), `UiOverlay` (mcui), `TouchRouter` (jari: UI atau game), `KeyboardHeight` |
| `cpp/` | `libmalaycity.so`: `SDL_android.cpp` (tetingkap, `main`), `mc_android_jni.cpp`, `mc_android_system.c`, `mc_android_crash.c` |
| `app/build.gradle` | APK: pilihan `mc.*`, fail assets, tandatangan |
| `icons.py` | ikon app dari logo launcher |
| `test.keystore` | kunci tandatangan **ujian, awam** (lihat bawah) |

Java SDL2 diambil terus dari `deps/SDL2/android-project` (tak diubah). Tiada AndroidX, Kotlin atau pustaka Rockstar / NVIDIA.

## Aliran
`LauncherActivity` → semak manifest → muat turun → **PLAY** → `Engine.play` (hasil launcher dalam memori, cache, indeks fail, data
lengkap?) → `GameActivity` → thread SDL → `SDL_main` → enjin GTA. Satu proses, macam iOS. Game ditutup = proses ditamatkan.

## Fail di telefon
- Data game, tetapan, simpanan dan log: `Android/data/com.eeykal46.malaycity/files/`. Dari telefon: app **Files** → menu tepi →
  **MALAYCITY** (`FilesProvider`); boleh juga dipilih terus masa lampirkan fail dalam app lain.
- `log.txt`, `log_previous.txt` ... `log_previous_5.txt`, `crash.txt`, `files.txt`: sama dengan iOS.
- Folder peribadi: `.mc_index.json` (fail yang dah disahkan), `.mc_manifest.json`, `.mc_launcher.json`.
- Buang app = data pun terbuang.

## Tekstur
**Setiap telefon ambil tekstur GPU dia sahaja** (keputusan user 27 Dis 2026: "ikut cpu tak berat telefon", menggantikan "semua jenis" 20 Okt):
2594 MB di hosting, telefon ambil 1992 MB (PVR), 2085 MB (DXT, GPU ATC pun) atau 2099 MB (ETC). iPhone = PVR. Peraturan yang sama di kedua-dua
platform (`GameFile.wanted` / `MCManifest.wanted`):
- set `mobile txd gta3 gta_int cutscene samp`: jenis GPU telefon (`GpuType`, pilihan yang sama dengan `batexdb_runtime.cpp`). GPU tak dapat dibaca =
  jenis yang lepas, atau semua jenis kalau belum pernah.
- `menu` dan `player`: set `.pvr.` di semua telefon (game paksa; isinya RGBA4444 / RGB565 dan DXT, bukan PVRTC, jadi semua GPU boleh).
- tak pernah diambil: `.unc.`, `.360.`, `playerhi` (baju HD, `UseHiDetailPlayer()` = false), `menu` / `player` jenis lain. Game tak pernah membukanya.
- fail tekstur yang tak diperlukan dan dah ada dalam telefon dibuang masa semakan (`Downloader.tidy`): `texdb/` sahaja, ikut nama; mod pembangun tidak.
Ujian: `tools/android_check` (JVM) dan `tools/ios_launcher_check` (launcher Swift sebenar di Mac CI). Data di hosting: `tools/hosting_check`.

## Build
CI: `.github/workflows/android.yml` (dua ABI serentak, kemudian APK). Artifact `MALAYCITY-android.apk` terus boleh dipasang.

Di PC sendiri (JDK 17+, Android SDK, NDK 27.3.13750724, CMake, Ninja), atau buka folder ni dalam Android Studio:
```sh
git submodule update --init          # GTA + SDL2
cd platform/android
./gradlew :app:assembleRelease -Pmc.apkAssets=<folder assets APK GTA>     # hasil: app/build/outputs/apk/release/app-release.apk
```
Pilihan lain (`-Pmc.abis=arm64-v8a`, `mc.nativeLibs`, `mc.build`): kepala `app/build.gradle`.

Uji di PC tanpa telefon: `tools/android_check/run.sh` (muat turun, tetapan, status server, mikrofon), `./gradlew :app:lintRelease`,
`tools/ci/check_apk.py` (APK siap).

## Tandatangan
Android cuma terima APK baru atas app lama kalau kuncinya sama. `test.keystore` sengaja ada dalam repo supaya semua build ujian (CI, PC,
akaun lain) boleh ditindih tanpa buang app dan 2 GB data. Sebab ia awam, sesiapa boleh tandatangan dengan kunci tu: **sebelum app
diberi kepada pemain ramai**, buat kunci peribadi dan letak dalam GitHub Secrets repo: `MC_KEYSTORE_B64` (fail `.jks` dalam base64),
`MC_KEYSTORE_PASSWORD`, `MC_KEY_ALIAS`, `MC_KEY_PASSWORD`. CI guna kunci tu sendiri bila ada. Simpan salinannya: hilang kunci = tak boleh
kemas kini app lagi.
