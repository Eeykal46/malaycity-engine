# Kredit

- **Source GTA SA (mobile 2.10):** [Almamu/gtasa-android-matching](https://github.com/Almamu/gtasa-android-matching) dan semua penyumbangnya. GPL-3.0. Commit yang disalin ada dalam `game/UPSTREAM.txt`.
- **Lapisan platform** dalam `platform/` bermula dari `port/linux` dalam repo yang sama (GPL-3.0), diubah untuk iOS/Android/Windows.
- **Pustaka pihak ketiga** (dalam `game/.../thirdparty/`): zlib 1.1.3, libjpeg 6b, libpng 1.6.34, mpg123 1.13.3, OpenAL Soft 1.15.1, pembantu NVIDIA Tegra. Lesen masing-masing kekal.
- **SDL2** 2.32.10 (`deps/SDL2`, submodule [libsdl-org/SDL](https://github.com/libsdl-org/SDL)): zlib licence. Android: kod Java SDL2 (`deps/SDL2/android-project`) masuk APK, tak diubah.
- **Launcher** (`source/ui/launcher`, `platform/ios/launcher`, `platform/android/.../launcher`): kod + `index.html` tema CYBER + gambar dari projek MALAYCITY sendiri (`MALAYCITY_FULL`). Fon dalam `source/ui/launcher/media/fonts/`: Tektur, Share Tech Mono (Carrois Type Design), Inter: SIL Open Font License 1.1 (fail `OFL_*.txt` di situ).
  Pemasang PC (`platform/pc/setup/media`): fon yang sama, dikecilkan ke huruf Latin dan dinamakan semula "MALAYCITY ..." seperti yang lesen tu minta (`setup/fonts.py`).
- **Bunyi (9 Dis 2026):** OpenAL Soft 1.15.1 dari `game/.../thirdparty` (LGPL-2, tak diubah) dicompile untuk iOS dan Android dengan backend SDL kita (`platform/shared/openal`, GPL-3).
- **RakNet 2.x** (Jenkins Software / Kevin Jenkins, lesen pilihan GPL v2 "or later") edisi **RakSAMP** (P3ti: `SAMP/` jabat
  tangan, kunci auth, penyulitan SA-MP 0.3.7), disalin dari client Android MALAYCITY ke `source/samp/vendor/raknet`.
  Perubahan kecil disenaraikan dalam `source/samp/vendor/README.md`.
- **Nametag SA-MP (13 Dis 2026):** fon **Liberation Sans Bold** 2.1.5 (Red Hat / Google, SIL Open Font License 1.1,
  nama fon simpanan "Liberation"; fail asal tak diubah) dalam `source/ui/mcui/f/` dengan lesen `LiberationSans-OFL.txt`.
  **stb_truetype** v1.19 (Sean Barrett, MIT / domain awam; salinan asal dari vendor ImGui client Android) dalam
  `source/samp/vendor/stb/`.
- **Audio stream SA-MP (23 Dis 2026):** **dr_mp3** 0.7.5 (David Reid, dari minimp3 oleh lieff; domain awam / MIT-0) dalam
  `source/samp/vendor/dr_mp3/`; **libogg** + **libvorbis** (Xiph.Org Foundation, BSD 3 fasal, `COPYING` disertakan, kod tak
  diubah) dalam `source/samp/vendor/xiph/`. Ganti `bass.dll` SA-MP PC (Un4seen, berlesen, tak dipakai).
- **Lagu `https://` (23 Dis 2026):** **Mbed TLS** 4.1.2 + TF-PSA-Crypto (The Mbed TLS Contributors, Apache-2.0 atau GPL-2.0-or-later,
  `LICENSE` disertakan, kod tak diubah) dalam `source/samp/vendor/mbedtls/`; senarai akar sijil **Mozilla** (MPL-2.0, dari pakej
  Python `certifi`) dalam `source/ui/mcui/ca/cacert.pem`.
- **Voice chat SA-MP (28 Dis 2026):** teras client **SampVoice Plus** 1.8.1 ([Walter-Correa](https://github.com/Walter-Correa/SampVoice-Plus),
  MPL-2.0, `LICENSE` disertakan, kod tak diubah, header lesen kekal) dalam `source/samp/vendor/sampvoice/`; protokol dan plugin asal **SampVoice**
  oleh [CyberMor](https://github.com/CyberMor/sampvoice) (MIT). Kodek **opus** 1.5.2 (Xiph.Org, Skype, Octasic dan lain-lain, BSD) dalam
  `source/samp/vendor/opus/`, pembuang bising **RNNoise** (Jean-Marc Valin, Mozilla, Xiph.Org, BSD) dalam `source/samp/vendor/rnnoise/`. BASS
  (Un4seen, berlesen) tak dipakai: bunyi suara dicampur oleh kod sendiri (`source/samp/core/voice_sound.cpp`).
- **PC Windows (30 Dis 2026):** **ANGLE** (The ANGLE Project Authors / Google, BSD 3 fasal; OpenGL ES atas Direct3D): `libEGL.dll` + `libGLESv2.dll` 32-bit
  yang tak diubah dari keluaran Electron 42.11.18 (OpenJS Foundation, MIT), diambil masa build (`tools/pc/get_deps.py`), lesen `ANGLE_LICENSE.txt` di sebelah
  `malaycity.exe`. Dibina dengan **llvm-mingw** (Martin Storsjö): pustaka jalan LLVM libc++ / compiler-rt (Apache-2.0 dengan pengecualian LLVM) dan **mingw-w64** +
  winpthreads (ZPL 2.1 / MIT) dipaut ke dalam exe.
- **UI PC (31 Dis 2026):** SDK **Microsoft Edge WebView2** 1.0.3800.47 (Microsoft Corporation, BSD 3 fasal): `WebView2Loader.dll` 32-bit yang tak diubah dan `WebView2.h`, diambil masa build
  (`tools/pc/get_deps.py`; `tools/pc/webview2_check.py` menyemak tandatangan Microsoft). IID antara muka tangkapan Windows dalam `platform/pc/webview/winrt_abi.h`:
  [microsoft/windows-rs](https://github.com/microsoft/windows-rs) (MIT / Apache-2.0).
- **Kawalan PC (31 Dis 2026):** tingkah laku papan kekunci, tetikus, kamera dan kenderaan GTA SA PC dibaca dari
  [Almamu/sa_modern](https://github.com/Almamu/sa_modern) (Almamu dan penyumbangnya, GPL-3.0); `source/controls` ditulis atas source mobile, GPL-3.0.
- **CEF (2 Jan 2027):** `server/include/cef.inc` ialah include asal [ZOTTCE/samp-cef](https://github.com/ZOTTCE/samp-cef) (GPL-3.0, commit `f14fe4f`, tak diubah). Plugin (`server/plugin`) dan
  kod dalam app (`source/malaycity`) ditulis sendiri mengikut kelakuan samp-cef. Plugin dibina dengan SDK **open.mp** dan **open.mp-network** (MPL-2.0) serta header AMX pawn (ITB CompuPhase, lesen zlib),
  diambil masa build (`server/plugin/get_deps.sh`).
- **SA-MP:** protokol dan client asal milik pasukan SA-MP. Kod client dalam `source/samp/` disalin dari client Android MALAYCITY.

Grand Theft Auto: San Andreas © Rockstar Games / Take-Two Interactive. Repo ni **tidak** mengandungi data game (APK, OBB, model, tekstur, audio). Fail APK GTA dalam `.ipa` dan `.apk` diambil masa build oleh CI dari repo awam [kuzia15/samp-mobile](https://github.com/kuzia15/samp-mobile) (cawangan GTA-2.10, commit dikunci dalam `.github/workflows/ios.yml` dan `android.yml`); data lain dimuat turun oleh launcher dari `malaycity.com`.
