# platform/pc

App Windows MALAYCITY (F6): `malaycity.exe` 32-bit untuk Windows 10 / 11, 32-bit dan 64-bit. Kod game, SA-MP, bunyi, fail dan log **sama** dengan
iOS dan Android (`source/` + `platform/shared`, padanan fail: `platform/README.md`); di sini hanya yang khusus Windows. Data game = set DXT hosting
yang sama dengan Android (298 fail, 2.04 GB).

| Folder / fail | Isi |
|---|---|
| `cpp/SDL_pc.cpp` | tetingkap SDL2, OpenGL ES lewat ANGLE (Direct3D 11, atau 9 pada GPU lama), `main` |
| `cpp/os_mouse.inl` | tetikus: butang, roda, gerakan setiap frame, penunjuk disorok / dilepas. Apa yang setiap kekunci buat: `source/controls` |
| `cpp/mc_os_thread.inl` | thread game atas winpthreads: tanpa ikatan CPU, tanpa keutamaan (di telefon semuanya sama) |
| `cpp/mc_pc_system.c` | masa, tidur tepat, rand 31 bit, nama PC / GPU / memori untuk log, fail dalam `assets/`, pintasan "Sticky Keys" mati selagi game di depan |
| `cpp/mc_pc_crash.c` | crash (`crash.txt` dengan nama fungsi), game beku (`*** FROZEN` dalam `log.txt`), bahagi dengan sifar macam ARM |
| `cpp/mc_pc_game.cpp` | jambatan kecil ke kelas GTA yang nama simbolnya lain di Windows |
| `cpp/mc_pc_ui.cpp` | lapisan UI: **P1 kosong** (event dicatat sahaja), P3 = sambungan ke `webview/` |
| `webview/` | halaman web lutsinar tanpa tetingkap sendiri (WebView2). `web_layer` = halaman, tetikus, papan kekunci, jambatan `mcNative`; `web_picture` = gambarnya dilukis dalam frame game; `winrt_abi.h` = antara muka Windows yang tiada dalam header mingw. **Belum disambung ke malaycity.exe** (P3) |
| `launcher/` | baris arahan, `malaycity.ini`, muat turun data (HTTPS WinHTTP, MD5, sambung semula, peraturan tekstur sama dengan Android) |
| `include/mc_pc_posix.h` | fungsi POSIX yang Windows tiada atau buat lain; dipaksa masuk ke kod kita sahaja, bukan unit GTA |
| `include/mc_pc_random.h` | `rand()` 31 bit; dipaksa masuk ke unit GTA |
| `angle/` | senarai fungsi `libGLESv2.dll` + `libEGL.dll` (`tools/pc/make_gl_def.py`) untuk pustaka import |
| `app/`, `icons.py`, `package.py` | ikon, manifest (UTF-8, DPI), `download.bat`; susun folder MALAYCITY |

## Folder yang diberi kepada pemain
```
MALAYCITY/
  malaycity.exe  libEGL.dll  libGLESv2.dll  download.bat  malaycity.ini
  assets/        fail APK GTA + UI, sama dengan dalam APK Android
  data/          dicipta sendiri: data game, simpanan, log.txt, crash.txt
```
Kalau folder tu tak boleh ditulis (Program Files): `%LOCALAPPDATA%\MALAYCITY\data`.

**Sekarang (P1, belum ada launcher):** `download.bat` (sekali, 2 GB, boleh ditutup dan disambung), kemudian `malaycity.exe`. Tetapan dalam
`malaycity.ini`: `name`, `samp` (0 = GTA tanpa server, 1 = SA-MP; asal 0 sampai P3 / P4 beri UI untuk spawn), `address` (host:port), `window`
(contoh `1280x720`, kosong = seluruh skrin), `data`. Pilihan baris arahan: kepala `launcher/pc_main.cpp`. SA-MP dengan alamat kosong = cari server ujian
di PC yang sama, kemudian dalam rangkaiannya.

Kekunci = lalai GTA SA PC (P2): W A S D, SPACE lari, SHIFT kiri lompat, F / ENTER naik kereta, G penumpang, tahan klik kanan bidik, klik kiri tembak, ESC menu.
Senarai penuh: `source/controls/README.md`.

## Beza Windows yang dah diselesaikan
Kod game mudah alih hanya pernah jalan di telefon. Yang Windows / x86 buat lain, diberi hasil yang sama dengan telefon:
- `rand()` Windows 0-32767; game bahagi dengan 2147483648, jadi semua nombor rawak jadi yang paling rendah → 31 bit.
- integer dibahagi dengan sifar: ARM beri 0, x86 crash → 0, dicatat dalam log sekali setiap tempat.
- `fopen "r"` menukar CR LF → semua fail dibuka tepat. `rename` gagal bila nama dah wujud → diganti. Sleep 1-16 ms → pemasa 0.5 ms.
- UCRT menutup app bila fungsi C dipanggil dengan nilai pelik → dicatat, fungsi tu pulangkan ralat macam di telefon.
- `char` tak bertanda, medan bit susunan GCC, SSE2 (bukan x87): flag dalam `CMakeLists.txt`. Float ke 8 / 16-bit: sama dengan arm64.
- `gl*` ialah stdcall: pustaka import dibuat dari `angle/*.def`; dua fungsi yang game isytihar sendiri dijambat (`mc_pc_game.cpp`).

## Build
CI: `.github/workflows/pc.yml`, artifact `MALAYCITY-pc` (folder di atas tanpa data) dan `MALAYCITY-pc-symbols`. Di Linux (atau Windows dengan
llvm-mingw sendiri):
```sh
git submodule update --init
python3 tools/pc/get_deps.py deps_pc                 # llvm-mingw 20240619 (clang 18, UCRT) + ANGLE + WebView2, SHA-256 dikunci
cmake -S platform/pc -B build/pc -G Ninja -DCMAKE_TOOLCHAIN_FILE=$PWD/platform/pc/cmake/windows-x86.cmake -DMC_LLVM_MINGW=$PWD/deps_pc/llvm-mingw
ninja -C build/pc malaycity
python3 platform/pc/package.py build/pc deps_pc/angle <folder assets APK GTA> out/MALAYCITY
```

## Uji
| Alat | Apa |
|---|---|
| `tools/pc/crash_check.py` | 12 cara crash / beku / nilai ditolak, laporan mesti ada nama fungsi yang betul |
| `tools/pc/download_check.py` | muat turun lawan server HTTP palsu yang sengaja rosak; alamat dan kata laluan server tak ditulis di mana-mana |
| `tools/pc/lan_check.py` | server ujian di PC yang sama dijumpai |
| `tools/pc/ui_check.py` + `ui_proof/`, workflow **"PC UI layer"** | `webview/` tanpa game: warna, klik, menaip, saiz, game sibuk, proses Edge mati, ALT+F4, tiada WebView2, laju |
| `tools/pc/window_check.py` | exe sebenar tanpa data: tetingkap, ANGLE, bunyi, thread |
| `tools/pc/drive.py`, workflow **"PC screens"** (tangan sahaja: muat turun data dari hosting) | main sebenar di Windows: menu, cerita baru, langkau cutscene, jalan, menu jeda, server open.mp + semua kekunci kawalan, seluruh skrin |
| `tools/ci/pc_symbolize.py` | `crash.txt` / `log.txt` → fungsi + fail:baris |

Dengan Wine di Linux: `unset TMPDIR` dulu (Wine 9 Ubuntu crash kalau `TMPDIR` ditetapkan), pasang `wine32:i386`, `xvfb`, dan Mesa 32-bit
(`libgl1-mesa-dri:i386`).

## Belum ada
Senarai penuh lawan SA-MP PC asal: `docs/KAJIAN_PC.md`.
- P3 launcher + semua UI dalam game (loading masih gelap, tiada butang pilih kelas, chat, dialog). P4 cara PC untuk SA-MP
  (T, TAB, F-key, tetikus dalam dialog, voice B, ALT+TAB); tutup tetingkap belum beritahu server. P5 radar + HUD cara PC, saiz tetingkap boleh ubah,
  tetapan grafik. P6 64-bit, peranti grafik hilang, fon kepala dipasang selepas game dibuka tanpa peranti bunyi (kekal senyap sampai dibuka
  semula), pemasang. P7 semua fungsi SA-MP diuji di Windows.
- Laporan game beku hanya di PC; Android dan iPhone belum.
