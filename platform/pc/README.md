# platform/pc

App Windows MALAYCITY (F6) untuk Windows 10 / 11: dua `malaycity.exe` dari source yang sama, 64-bit (`x64`) dan 32-bit (`x86`). Kod game, SA-MP, bunyi, fail dan log **sama** dengan
iOS dan Android (`source/` + `platform/shared`, padanan fail: `platform/README.md`); di sini hanya yang khusus Windows. Data game = set DXT hosting
yang sama dengan Android (298 fail, 2.04 GB).

| Folder / fail | Isi |
|---|---|
| `cpp/SDL_pc.cpp` | tetingkap SDL2, OpenGL ES lewat ANGLE (Direct3D 11, atau 9 pada GPU lama), `main` |
| `cpp/os_mouse.inl` | tetikus: butang, roda, gerakan setiap frame, penunjuk disorok / dilepas. Apa yang setiap kekunci buat: `source/controls` |
| `cpp/mc_os_thread.inl` | thread game atas winpthreads: tanpa ikatan CPU, tanpa keutamaan (di telefon semuanya sama) |
| `cpp/mc_pc_system.c` | masa, tidur tepat, rand 31 bit, nama PC / GPU / memori untuk log, fail dalam `assets/`, pintasan "Sticky Keys" mati selagi game di depan |
| `cpp/mc_pc_crash.c` | crash (`crash.txt` dengan nama fungsi; 32-bit dan 64-bit membaca tindanan dengan cara lain), game beku (`*** FROZEN` dalam `log.txt`), bahagi dengan sifar macam ARM |
| `cpp/mc_pc_game.cpp` | jambatan kecil ke kelas GTA yang nama simbolnya lain di Windows 32-bit |
| `cpp/mc_pc_ui.cpp` | UI dalam game (P3): event SA-MP ke halaman mcui, tetikus dan papan kekunci antara game dan halaman, atas tetingkap semasa GTA memuat dan dalam gambar game selepasnya |
| `cpp/key_bindings.cpp` | kekunci yang pemain tukar dalam launcher: yang ditekan → kekunci asal, sebelum GTA, SA-MP dan voice chat nampak |
| `cpp/mc_pc_microphone.cpp` | mikrofon voice chat lewat SDL2, senarai dan pilihan mikrofon + pembesar suara untuk ujian dalam tab Voice launcher (`platform/shared/microphone`) |
| `cpp/mc_pc_picture.cpp` | F8: frame yang dilukis (dengan UI) disimpan sebagai PNG dalam `data/SAMP/screens` |
| `webview/` | halaman web (WebView2). `web_layer` = halaman, tetikus, papan kekunci, jambatan `mcNative`; `web_picture` = gambarnya dilukis dalam frame game; `winrt_abi.h` = antara muka Windows yang tiada dalam header mingw |
| `launcher/` | tetingkap launcher (`launcher.cpp`, `page.js`), `malaycity.ini` (`launcher_settings`), muat turun data (`downloader`: peraturan tekstur sama dengan Android; `file_fetch`: satu fail, HTTPS WinHTTP, sambung semula, disahkan), bilangan pemain server (`server_query`), baris arahan (`pc_main.cpp`) |
| `include/mc_pc_posix.h` | fungsi POSIX yang Windows tiada atau buat lain; dipaksa masuk ke kod kita sahaja, bukan unit GTA |
| `include/mc_pc_random.h` | `rand()` 31 bit; dipaksa masuk ke unit GTA |
| `angle/` | senarai fungsi `libGLESv2.dll` + `libEGL.dll` (`tools/pc/make_gl_def.py`) untuk pustaka import |
| `app/`, `icons.py`, `package.py` | ikon, manifest (UTF-8, DPI), `download.bat`; susun folder MALAYCITY |
| `hosting.py` | folder `pc_app` untuk hosting: dibaca oleh pemasang dan oleh kemas kini app sendiri |
| `setup/` | `MALAYCITY_Setup.exe`, pemasang yang diberi kepada pemain: rupa (`setup_page`), tetingkap (`setup_window`), pasang (`installer`, `webview2_runtime`), buang (`uninstaller`) |

## Pemasang (`setup/`)
Pemain muat turun **satu fail kecil, `MALAYCITY_Setup.exe`** (~1 MB, 32-bit, sama untuk semua PC). Rupa: "1 SATU KAD" yang dipilih dia 1 Jan 2027 (`tools/demo/demo_setup.html`). Tanpa admin,
untuk pengguna tu sahaja:
1. app 64-bit atau 32-bit ikut PC dari `pc_app/` hosting (kod yang sama dengan kemas kini app), ke `%LOCALAPPDATA%\Programs\MALAYCITY` atau folder pilihan. Folder yang berisi benda lain
   dapat folder `MALAYCITY` di dalamnya;
2. shortcut desktop (boleh dimatikan) + menu Start, Settings > Apps, pautan `samp://` **kalau belum ada program lain memegangnya** (SA-MP asal, launcher open.mp dibiarkan);
3. Microsoft WebView2 kalau tiada (pemasang kecil Microsoft, tandatangannya disemak).

Dijalankan sekali lagi = dibaiki. Data game, simpanan dan tetapan tak disentuh. **Buang** lewat Settings > Apps: app + data game hilang; gambar F8, simpanan GTA, fail `/save`, dan fail yang
bukan milik kita kekal (`app_files.txt` = senarai fail app). Tiada tetingkap sendiri semasa membuang: Windows yang bertanya.

Pemasang tak ada nombor build dan source yang sama memberi fail yang sama bait demi bait, jadi ia **dimuat naik sekali sahaja**: setiap kali dibuka ia mengambil app yang terbaru. Ini juga cara
SmartScreen mengenalinya tanpa sijil. Pilihan baris arahan (`--silent`, `--folder`): kepala `setup/setup_main.cpp`. Log: `%TEMP%\MALAYCITY_Setup.log`.

## Folder app di PC pemain
```
MALAYCITY/
  malaycity.exe  libEGL.dll  libGLESv2.dll  WebView2Loader.dll  download.bat  malaycity.ini  uninstall.exe  app_files.txt
  assets/        fail APK GTA + UI, sama dengan dalam APK Android
  data/          dicipta sendiri: data game, simpanan, log.txt, crash.txt
```
Kalau folder tu tak boleh ditulis (Program Files): `malaycity.ini` dan `data` duduk dalam `%LOCALAPPDATA%\MALAYCITY`. Simpanan halaman WebView2 sentiasa di situ (`browser`).

## Launcher dan UI (P3)
`malaycity.exe` buka tetingkap launcher: halaman yang sama dengan telefon (`source/ui/launcher`, mod PC), bar atasnya menyeret tetingkap. PC baru terus memuat turun (2 GB, boleh ditutup dan disambung),
kemudian nama + PLAY. Tetingkap launcher kekal sampai halaman game siap, dan balik sendiri kalau data tak lengkap.
- Jambatan `window.MCNative` = nama fungsi yang sama dengan Android / iOS (`launcher/page.js` di halaman, `Launcher::call` di C++) + `minimize`, `pickFolder`, `drag`. Thread lain hantar hasil lewat `Outbox`.
- Tab: SA-MP, Graphics, Controls, Voice, Launcher, Game Files.
- `malaycity.ini`: `name`, `samp` (1 = SA-MP, asal; 0 = GTA tanpa server), `address` (host:port, kosong = cari server ujian di PC / rangkaian yang sama), `fullscreen`, `window` (`1280x720`), `data` (folder lain),
  `developer`, `microphone`. Grafik: `picture` (seluruh skrin, saiz gambar dunia; kosong = skrin), `antialiasing` (0, 2, 4), `drawdistance` (0-100). Kawalan: `mouse` (1-100, asal 40), `flywithmouse`,
  `steerwithmouse`, dan bahagian `[keys]` dengan yang ditukar sahaja (`forward = KeyE`, `fire = Mouse1`). Had FPS dan volume voice = `data/SAMP/sa-mp.cfg` macam SA-MP.
- Tetapan yang GTA juga ada dalam menu jedanya (kelajuan tetikus, Draw Distance, Resolution): satu nilai, ditukar di mana-mana (`source/controls/pc_options.cpp`).
- Tanpa internet: senarai fail yang lepas (`data/.mc_manifest.json`, tanpa bahagian server) dipakai, jadi game yang lengkap tetap boleh dibuka.
- Baris arahan masih ada: `--offline` atau `--server host:port` terus ke game; `download.bat` = muat turun dalam konsol. Senarai penuh: kepala `launcher/pc_main.cpp`.

Dalam game (`cpp/mc_pc_ui.cpp`): halaman `source/ui/mcui` + `pc.css` + `pc.js`, dizum supaya tingginya 760 piksel CSS pada semua resolusi (tetingkap kecil: tak kurang daripada 0.9).
- **Kekunci SA-MP (P4):** F4, F7, F9, F10, anak panah + SHIFT dalam pilih kelas = `mc_samp_key`; F8 = gambar; setiap kekunci lain = `mc_samp_voice_key` dengan kod kekunci maya Windows, sebab skrip
  server menamakan kekunci voice begitu (`SvAddKey`). Panel terbuka: `pc.js` hantar yang sama (`hotkey`, `vkey`, `picture`). Senarai: `source/controls/README.md`.
- **Tetingkap lain di depan** (`window_left`): semua kekunci dilepaskan (voice juga), chat dan senarai pemain ditutup, dialog menunggu. X dan ALT+F4: server diberitahu dulu (`mc_samp_leave`).
- **Papan kekunci:** game yang pegang. T, `` ` `` dan F6 buka chat, TAB buka dan tutup senarai pemain, ESC ditanya kepada halaman dulu dan hanya sampai ke menu jeda GTA kalau tiada panel terbuka. Panel terbuka
  (chat, dialog, ...) = halaman yang pegang, dan kekuncinya dibaca dalam `pc.js`. **Senarai pemain lain:** ia ambil tetikus sahaja, jadi pemain masih boleh berjalan dan server nampak TAB (KEY_ACTION) selagi
  ditahan, macam SA-MP PC; kotak cariannya baru memegang papan kekunci bila diklik (`mcNative.takeKeys`).
- **Tetikus:** milik halaman bila panel terbuka atau penunjuk atas butangnya; penunjuk dilepaskan juga untuk pilih kelas, senarai pemain, pilih / edit objek (SPACE ditahan = kamera), dan menu server
  bila pemain dibekukan (`mcNative.setPointer` 1, 3, 2). Penunjuk di luar halaman tak pernah menembak: ia pergi ke editor objek (`mc_samp_pointer`). Selain tu = kamera.
- **Tiga thread:** tetingkap (`main`: acara Windows, WebView2), game (`MainThread`: logik GTA, SA-MP, sistem MALAYCITY) dan lukisan (`RenderQueue`). WebView2 hanya boleh disentuh dalam thread tetingkap (`mc_pc_web.cpp` beratur), SA-MP hanya
  dalam thread game (`hotkeys.cpp`, `mc_samp_leave` beratur). Log menulis nama thread setiap baris.
- **Halaman server (CEF,** `webview/web_pages.cpp`, arahan dari `cpp/mc_pc_web.cpp`**):** satu WebView2 setiap halaman dalam pokok visual yang sama dengan halaman mcui, di bawahnya; yang memegang input naik ke atas. Hanya thread
  tetingkap boleh menyentuhnya, jadi arahan thread game beratur. Senyap bila tetingkap lain di depan. Papan klip dibaca hanya selepas pemain menekan sesuatu; mikrofon ditanya dalam kotak mcui; `alert`, `confirm`, `prompt` dan senarai
  `<select>` ialah tetingkap Edge sendiri. F8 dan ALT+ENTER tetap milik game.
- **Semasa memuat** GTA menyekat thread tetingkap, jadi Windows sendiri menindan halaman atas tetingkap dan skrin muat terus bergerak; selepas 20 pusingan lancar halaman masuk ke dalam gambar game.
- Tiada WebView2 di PC tu (pemasang biasanya dah memasangnya): launcher beri mesej + laman muat turun Microsoft.
- Kali pertama selepas PC dibuka, Windows perlu 7 - 15 saat untuk memuat WebView2 (diukur di mesin GitHub); launcher dah tunjuk tetingkap + logo sejak awal, dan halaman dalam game selepas tu siap dalam ~0.2 saat.
  Membuka tetingkap atau halaman lebih 4 saat: `log.txt` dapat `*** SLOW: ...` dengan apa yang setiap thread sedang buat.

Kekunci = lalai GTA SA PC (P2): W A S D, SPACE lari, SHIFT kiri lompat, F / ENTER naik kereta, G penumpang, tahan klik kanan bidik, klik kiri tembak, ESC menu.
Senarai penuh: `source/controls/README.md`.

## Kemas kini app sendiri
Launcher membaca `https://malaycity.com/pc_app/version.json` (sebelah folder `mobile`) selepas senarai fail game. Build baru: kotak "New Version" (halaman launcher yang sama dengan telefon),
**Update** = hanya fail yang berbeza dimuat turun dan disahkan (SHA-256), ditukar sekali gus, program dibuka semula (`launcher/app_update.cpp`). `minimum` dalam `version.json` = build
paling rendah yang masih boleh main ("Update Required"). Tiada `version.json` = tiada apa berlaku. Dalam konsol: `malaycity.exe --update`.

Untuk mengeluarkan versi baru: artifact `MALAYCITY-pc-hosting` dari workflow PC → muat naik folder nombornya ke `pc_app/` (sebelah folder `mobile`), kemudian `version.json` **yang akhir**.
Kali pertama sahaja: `MALAYCITY_Setup.exe` dalam artifact yang sama, untuk butang Download laman web.

## Beza Windows yang dah diselesaikan
Kod game mudah alih hanya pernah jalan di telefon. Yang Windows / x86 buat lain, diberi hasil yang sama dengan telefon:
- `rand()` Windows 0-32767; game bahagi dengan 2147483648, jadi semua nombor rawak jadi yang paling rendah → 31 bit.
- integer dibahagi dengan sifar: ARM beri 0, x86 crash → 0, dicatat dalam log sekali setiap tempat.
- `fopen "r"` menukar CR LF → semua fail dibuka tepat. `rename` gagal bila nama dah wujud → diganti. Sleep 1-16 ms → pemasa 0.5 ms.
- UCRT menutup app bila fungsi C dipanggil dengan nilai pelik → dicatat, fungsi tu pulangkan ralat macam di telefon.
- `char` tak bertanda, medan bit susunan GCC, SSE2 (bukan x87): flag dalam `CMakeLists.txt`. Float ke 8 / 16-bit: sama dengan arm64.
- `gl*` ialah stdcall di Windows 32-bit: pustaka import dibuat dari `angle/*.def`; dua fungsi yang game isytihar sendiri dijambat (`mc_pc_game.cpp`).
- **64-bit:** source GTA memilih susunan 64-bitnya dengan `__aarch64__` sahaja, jadi `platform/shared/cmake/units.py` menukar syarat tu dalam SALINAN (folder build). `long` 4 bait
  di Windows: pintu #202. Crash: Windows 64-bit mencari pengendali lewat tindanan, jadi crash dalam kod kita ditulis sebelum pencarian tu (`first_look`).
- **Pemacu GPU dimulakan semula** (tersekat, dikemas kini): tekstur GTA hilang dan tak boleh dimuat semula. Server diberitahu, program dibuka semula, launcher menerangkannya (`McGraphicsLost`, sama dengan Android).
- **Komputer riba dua GPU:** exe meminta yang kuat (`NvOptimusEnablement`, `AmdPowerXpressRequestHighPerformance`).
- **Tiada pemacu GPU** (Windows melukis dengan CPU): tepi panel dalam game berhenti bergerak dan tiada kabur (`NoGpu`, `html.still` dalam `source/ui/mcui/pc.css`).
- **Pembesar suara / fon kepala dicucuk kemudian:** bunyi keluar sendiri (`platform/shared/openal/alc_sdl.c`); tanpa apa-apa peranti game berjalan dalam senyap.

## Build
CI: `.github/workflows/pc.yml`, artifact `MALAYCITY-pc-x64` + `MALAYCITY-pc-x86` (folder di atas tanpa data) dan `...-symbols`. Di Linux (atau Windows dengan
llvm-mingw sendiri):
```sh
git submodule update --init
python3 tools/pc/get_deps.py deps_pc                 # llvm-mingw 20240619 (clang 18, UCRT) + ANGLE + WebView2, SHA-256 dikunci
cmake -S platform/pc -B build/pc -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/platform/pc/cmake/windows-x64.cmake -DMC_LLVM_MINGW=$PWD/deps_pc/llvm-mingw   # atau windows-x86.cmake
ninja -C build/pc malaycity
python3 platform/pc/package.py build/pc deps_pc <folder assets APK GTA> out/MALAYCITY
```

## Uji
| Alat | Apa |
|---|---|
| `tools/pc/crash_check.py` | 12 cara crash / beku / nilai ditolak, laporan mesti ada nama fungsi yang betul |
| `tools/pc/download_check.py` | muat turun lawan server HTTP palsu yang sengaja rosak; alamat dan kata laluan server tak ditulis di mana-mana |
| `tools/pc/update_check.py` | app mengemas kini dirinya dari hosting palsu: exe yang sedang jalan, putus, fail rosak, fail sedang dipakai, senarai jahat |
| `tools/pc/setup_check.py` | pemasang sebenar: pasang, baiki, buang, folder pilihan, `samp://` milik program lain, hosting mati, fail rosak, putus di tengah; di Windows juga tetingkapnya dengan tetikus dan papan kekunci sebenar, dan WebView2 dipasang betul-betul |
| `tools/pc/setup_proof/` + `setup_look.py` | rupa pemasang dilukis pada skala Windows 80% - 300%, lawan reka bentuk yang dipilih dalam Chrome |
| `tools/pc/lan_check.py` | server ujian di PC yang sama dijumpai |
| `tools/pc/ui_check.py` + `ui_proof/`, workflow **"PC UI layer"** | `webview/` tanpa game: warna, klik, menaip, saiz, game sibuk, proses Edge mati, ALT+F4, tiada WebView2, laju |
| `tools/pc/ui_check.py` bahagian `game_keys` + `ui_proof/keys_proof.cpp` | `cpp/mc_pc_ui.cpp` sebenar dengan game palsu, pada 100 dan 8 frame sesaat: siapa dapat huruf bila chat dibuka dan ditutup |
| `tools/pc/ui_proof/edges_proof.cpp`, workflow "PC UI layer" | Anti-Aliasing (`source/graphics`) dalam Direct3D, piksel dibaca balik |
| `tools/pc/gpu_check/`, workflow "PC UI layer" | `d3d11.dll` ujian: PC jadi macam ada kad grafik lama (`MC_TEST_LEVEL=10.0`), atau pemacunya dimulakan semula (`lost_check.c`) |
| `tools/pc/window_check.py` | exe sebenar tanpa data: tetingkap, ANGLE, bunyi, thread, halaman UI terbuka sebelum GTA memuat |
| `tools/pc/launcher_check.py` | launcher sebenar dengan tetikus dan papan kekunci, hosting + server SA-MP palsu: muat turun, tetapan, tukar kekunci, tab Voice (bunyi dari fail, `SDL_AUDIODRIVER=disk`), butang Update, seret, PLAY, tanpa internet, tanpa WebView2 |
| `tools/demo/check_pc.py` | halaman PC (launcher + dalam game) dalam Chrome: setiap kekunci dan butang |
| `tools/pc/drive.py`, workflow **"PC screens"** (tangan sahaja: muat turun data dari hosting; `cpu` = x64 / x86) | main sebenar di Windows: menu, cerita baru, langkau cutscene, jalan, menu jeda; dari launcher ke server open.mp dengan setiap UI (`ui`); semua kekunci kawalan (`samp`); kekunci SA-MP, menu server, TextDraw, edit objek, ALT+TAB, X (`pcway`); tetapan dan tetingkap (`options`); pemacu grafik dimulakan semula (`gpu`); seluruh skrin |
| `tools/pc/phases.py` + `final.py` + `samp_bot/`, workflow "PC screens" dengan `parts=phases,connect,two,voice,tour` | ujian akhir P7: semua ujian SA-MP S1 - S20 dalam game sebenar, dua `malaycity.exe` serentak, voice chat antara keduanya (nada masuk mikrofon, bunyi keluar diukur), PC tidur, keliling peta; `installed` = app yang dipasang oleh `MALAYCITY_Setup.exe` |
| `tools/ci/pc_symbolize.py` | `crash.txt` / `log.txt` → fungsi + fail:baris |

Dengan Wine di Linux: `unset TMPDIR` dulu (Wine 9 Ubuntu crash kalau `TMPDIR` ditetapkan), pasang `wine32:i386`, `xvfb`, dan Mesa 32-bit
(`libgl1-mesa-dri:i386`). `d3d11.dll` ujian perlu `WINEDLLOVERRIDES="d3d11=n,b"`.

## Belum ada
Senarai penuh lawan SA-MP PC asal: `docs/KAJIAN_PC.md`.
- P7 semua fungsi SA-MP diuji di Windows.
- Laporan game beku hanya di PC; Android dan iPhone belum.
