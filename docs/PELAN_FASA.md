# MALAYCITY Engine: Pelan Fasa

Matlamat: **satu source GTA SA (mobile 2.10) + satu source SA-MP** untuk **iOS, Android dan PC**.
Hasil akhir:
- iOS: `MalayCity.app`
- Android: `libmalaycity.so` (32 + 64-bit)
- PC: `malaycity.exe`

Projek lama (`malaycity_full`, PC `mcclient`) **tidak disentuh**. Backupnya ialah `MALAYCITY_PROJEK_LAMA_20261208_1026.zip`.

Keputusan asas (8 Dis 2026):
- Source GTA: `Almamu/gtasa-android-matching` (GPL-3), disalin ke `game/` dan **tak diubah**. Kod kita duduk dalam `source/` + `platform/`. Baris "GTA panggil kita" disimpan sebagai fail `.patch` kecil dalam `source/doors/`.
- SA-MP disalin dari **client Android sekarang**. `malaycity.dll` PC tak diguna. Sistem yang PC ada tapi Android tiada ditulis semula dengan bersih.
- Semua platform guna satu set data game 2.10 (`malaycity.com/mobile/`), dimuat turun oleh launcher.
- Lesen: GPL-3. Source projek ni public bila diedar. Kredit Almamu + notis hak cipta Rockstar dikekalkan.
- Turutan platform: **iOS dulu**, lepas tu Android, lepas tu PC.

## Arahan user 8 Dis 2026 (malam): urutan iOS
Matlamat: app iOS jadi macam app Android lama: **buka app → launcher → muat turun data → main SA-MP di server MALAYCITY**.
1. Launcher masuk app, butang MAIN berfungsi (**F2**).
2. Data dimuat turun, game boleh boot; main biasa sekali untuk uji (**F3**).
3. SA-MP asas: connect, spawn, jalan kaki, chat (**F4**).

Launcher = launcher iOS dalam `MALAYCITY_FULL/ios`. Data = yang launcher muat turun (fail lepas, sama macam Android): tiada
OBB, tiada assets.zip, user tak salin fail sendiri. Fail APK GTA (Fonts, Text, Textures, data, audio, scache*) dari
`MALAYCITY_FULL/mobile/app/src/main/assets` dibundle dalam app, **tak masuk repo public ni**. `MALAYCITY_FULL` dibaca
sahaja: jangan ubah, jangan push.

## Peraturan SA-MP (WAJIB)
1. **TIADA HOOK langsung**: tiada tampal alamat memori, tiada pustaka hook (ARMHook, Dobby, Substrate dll), tiada offset
   atau alamat libGTASA.
2. `game/` tak diubah, dan fail SA-MP tak dicampur dengan fail GTA. Semua kod SA-MP dalam folder sendiri:
   - `source/samp/core`: rangkaian, RakNet, RPC, pemain, kenderaan, objek. Tiada kod GTA di sini.
   - `source/samp/game_mobile`: jambatan ke GTA. Panggil fungsi GTA terus ikut nama (contoh `CPed::SetPosition`), tanpa
     alamat.
   - `source/doors`: fail `.patch` kecil untuk tempat GTA perlu panggil SA-MP (contoh setiap frame, lukis HUD). Ditampal ke
     SALINAN masa build. Satu baris panggilan sahaja setiap pintu (pintu data had: satu baris `#include`, contoh saiz
     stor model). Semua pintu disenaraikan dalam `source/doors/README.md`.
3. Logik SA-MP diambil dari client Android kita (`MALAYCITY_FULL/mobile`), ditulis semula tanpa hook ikut cara di atas.
4. Separuh-separuh. Mula dengan asas: connect, spawn, jalan kaki, chat. Setiap batch ada panduan uji + skrip PAWN untuk
   user uji di server.

## Peraturan semua platform (WAJIB, arahan user 9 Dis 2026)
"Kau kena ingat setiap kali buat skrip: Android 32 dan 64 bit, PC dan iOS, aku nak semua sama fungsi."
1. Setiap fungsi (game, launcher, SA-MP, tetapan) mesti sama di Android armeabi-v7a, Android arm64-v8a, PC dan iOS.
2. Kod yang boleh dikongsi ditulis sekali dalam `platform/shared/` (atau `source/` untuk SA-MP); lapisan platform nipis
   sahaja (tetingkap, sentuhan, fail, sesi audio).
3. Perangai ikut Android asal bila ragu (contoh bunyi: format OpenSL Android, bunyi tetap keluar dalam mod senyap,
   bercampur dengan muzik app lain).
4. Setiap batch: `docs/SAMBUNG.md` catat platform mana dah ada fungsi tu, mana belum (iOS dulu, ikut urutan fasa).
5. **Sokong semua peranti** (arahan user 23 Dis 2026: "kalau buat ios support semua telefon ios, android semua telefon android, pc semua
   pc"): iOS 15 ke atas, iPhone RAM 2 GB sampai Pro Max, 60 dan 120 Hz; Android 32 + 64-bit, RAM rendah, GPU lama; semua PC. Had memori,
   tekstur dan kadar skrin dibaca dari peranti.
6. **Layout ikut skrin masing-masing** (arahan yang sama): setiap UI muat dan boleh ditekan pada semua saiz, di luar takuk / pulau dinamik /
   kamera lubang / bar rumah. Semak dengan `tools/layout_check` sebelum push. Yang lapisan platform mesti buat:
   - **Android (F5):** WebView `setUseWideViewPort(true)` + `setLoadWithOverviewMode(false)` supaya `<meta viewport>` dipakai (halaman
     mcui sentiasa 360-480 px tinggi); tetingkap `layoutInDisplayCutoutMode = shortEdges`; tepi `DisplayCutout` dihantar ke mcui
     sebagai `edges` `{l,r,t,b}` (pecahan skrin) dan ke game lewat `mc_samp_platform_side_inset`; dibaca semula bila telefon dipusing.
     Halaman perlukan Android System WebView 88 ke atas (`max()`, `inset`, `aspect-ratio`): semak versi masa mula, minta kemas kini di
     Play Store kalau lebih lama.
   - **PC (F6):** zum halaman WebView2 = tinggi tetingkap / 760 (31 Dis; susun atur sendiri, `mcui/pc.css`); `mc_samp_platform_side_inset` = 0; dikira semula bila tetingkap
     diubah saiz.

## Cara asingkan bug: SA-MP, GTA asal, atau port kita (soalan user 9 Dis 2026)
Tiga lapisan, setiap satu dalam folder sendiri: `game/` = GTA asal (kod sama tepat dengan libGTASA Android 2.10, tak
diubah), `platform/` = port kita (skrin, sentuhan, fail, bunyi), `source/samp` + `source/doors` = SA-MP.
1. **Suis SA-MP** (mod pembangun launcher, semua platform): OFF = enjin yang sama tanpa SA-MP (pintu tak buat apa-apa;
   pintu data had kekal, cuma tatasusunan lebih besar, logik GTA sama).
   Bug masih ada bila OFF → bukan SA-MP.
2. Bug ada bila OFF → cuba benda yang sama dalam GTA SA Android 2.10 asal. Ada juga di sana → bug GTA asal. Tiada →
   bug port kita (`platform/`).
3. Bug cuma bila ON → SA-MP. Uji dengan skrip PAWN kecil kita untuk asingkan gamemode server; banding dengan client
   Android lama MALAYCITY di server yang sama.
4. Log bertanda ikut lapisan: `[MC-IOS]` (launcher/platform), `bunyi:`, `fail baca/tulis` (GTA buka fail), `[SAMP]`
   (semua kod SA-MP). Crash: alamat dalam log + dSYM run tu → nama fungsi + fail → folder tunjuk lapisan.
5. SA-MP masuk GTA lewat pintu sahaja (`source/doors/README.md`): pintu boleh dimatikan satu-satu untuk cari punca.
6. Batch kecil (connect → spawn → jalan → chat), ipa setiap run CI disimpan 30 hari: bug muncul lepas batch N → kod
   batch N; ipa lama boleh dipasang semula untuk banding.

---

## F0: Persediaan
- [x] Backup projek lama, zip dihantar kepada user.
- [x] Rangka folder projek baru + salinan source GTA (`game/`, submodule, commit dalam `game/UPSTREAM.txt`).
- [x] Pelan fasa (fail ni) + `docs/NOTA.txt` + titik sambung `docs/SAMBUNG.md` + `CLAUDE.md`.
- [x] Repo GitHub `Eeykal46/malaycity-engine` (public). Satu-satunya repo yang Claude dibenarkan push. `game/` ialah submodule Almamu.
- [ ] CI: build automatik iOS (macOS runner), Android (Linux), Windows. (iOS: .ipa terhasil di CI 8 Dis)

## F1: iOS, enjin GTA asas
- [x] Uji compile semua unit GTA untuk arm64 dengan clang moden + `char` bertanda (ABI Apple): 709/709 lulus (header Android NDK). Header iOS SDK 26.5 di CI: 709/709 + OS wrapper lulus (8 Dis).
- [x] Build: CMake + Ninja, arm64, `.ipa` tanpa tandatangan (CI macOS). (ipa terhasil + disemak di CI 8 Dis: arm64, iOS 15+, plist sah)
- [x] Pasang di iPhone user guna sideload (ESign / Sideloadly / SideStore). (8 Dis: ESign 5.0.2, iPhone 13 Pro iOS 27.2.1, app buka)
- [ ] Lapisan platform iOS (`platform/ios/`), ikut port Linux Almamu: (ditulis + compile di CI 8 Dis; diuji bila game boot, F3)
  - [x] Tetingkap + OpenGL ES 2 (SDL2/EAGL). (uji 9 Dis 09:10: menu utama keluar lepas ikat semula renderbuffer paparan SDL sebelum swap; GL Apple A15 "OpenGL ES 2.0 Metal")
  - [x] Sentuhan: jari SDL → acara `NV_EVENT_MULTITOUCH`, laluan asal Android yang uruskan. (uji 9 Dis: menu dan tetapan Audio ditekan, log `sentuhan` 20-343 / 5 s)
  - [x] Fail: fail APK GTA dalam `MalayCity.app/assets/`, data dari launcher + fail user (simpanan, `gta_sa.set`, `Adjustable.cfg`) dalam `Documents/`, macam folder `files/` Android. (uji 8 Dis 22:51: `TEXT\AMERICAN.GXT` → `assets/Text`, texdb/*.pvr.* + data/ + audio/ → Documents, Adjustable.cfg dari kawasan user)
  - [ ] Bunyi: OpenAL.framework Apple → tiada bunyi (uji 9 Dis). Diganti OpenAL Soft 1.15.1 GAME (sama dengan Android) + backend SDL `platform/shared/openal` (format OpenSL Android, sesi iOS Playback + campur); diuji di Linux (nada 440 Hz keluar, jeda/sambung, HRTF). Uji iPhone 9 Dis 10:34 (run 48210550656): pemandu coreaudio, sesi Playback + campur, Speaker, 21.6 campur/s, puncak 20-68% sepanjang main, dijeda bila ke latar belakang. Tunggu user sahkan dengar.
  - [x] App ke latar belakang: jeda render (iOS matikan app kalau GL dipanggil di latar belakang). (uji 9 Dis: 6 kali ke latar belakang dan kembali, game sambung tanpa crash)
  - [ ] Stub: Social Club, billing, cloud, haptik, video (sama macam port Linux).

## F2: iOS, launcher dalam app + butang MAIN (urutan 1)
- [x] Launcher iOS (`MALAYCITY_FULL/ios`) dipindah ke `platform/ios/launcher`: WKWebView + `index.html` + jambatan `MCNative` 11/11, muat turun, tetapan, query server. Swift compile + dipaut dalam MalayCity, `index.html` dalam bundle (CI run 48070786327, 8 Dis). Belum diuji di iPhone.
- [x] Launcher keluar bila app dibuka di iPhone (landskap). (uji 8 Dis 22:29 + 22:48: tema CYBER, fon dimuat, tetapan disorok)
- [x] Muat turun data dari `malaycity.com/mobile/` di iPhone (tekstur PVR sahaja). (uji 8 Dis 22:48: 329 fail, 787.6 MB, ~5 MB/s, selepas baiki strim ke .mcpart)
- [x] PLAY: launcher ditutup, enjin GTA mula (uji 8 Dis 22:51: `log.txt` "launcher ditutup, enjin GTA mula", indeks 122 fail APK + 331 fail data).
- [x] Tema CYBER (index.html + media Android, keputusan user 8 Dis selepas demo gambar) + jambatan sama dengan LauncherActivity terkini: `copyText`, `launcher.json`, video latar, mod pembangun, `lowRam`, `pause`/`resume`, `manifest.php` + sandaran. Tetapan yang belum berfungsi di iOS disorok (firstPerson, voice, muzik + butang bunyi). Compile + paut + bundle di CI (run 48075956558). Belum diuji di iPhone.
- [ ] Belum dibawa dari Android: fail dikunci (`lock`, UJI70) + buang fail tambahan (UJI71) sebelum main, cache video latar, `.mc_dev` untuk client game.

## F3: iOS, data + game boot (urutan 2)
- [x] Fail APK GTA dibundle dalam app (CMake `MC_APK_ASSETS`, ikut `assetfile.txt` sahaja), tak masuk repo. Keputusan user 8 Dis: CI ambil dari repo awam `kuzia15/samp-mobile` (GTA-2.10, commit `c67c8bd`; 123 fail sama md5 dengan MALAYCITY_FULL). Disemak di CI run 48080686851: 122 fail dalam `MalayCity.app/assets/` (JapaneseFont.png memang tiada). Belum diuji di iPhone.
- [x] Game boot ke menu utama. (uji 9 Dis 09:10, ipa run 48088999232: menu utama "Start Game" + tetapan Audio keluar, 30 FPS, sentuhan OK; selepas baiki skrin hitam GL 0x502)
- [ ] Main biasa sekali (single player): mission pertama, simpan/muat, bunyi, sentuhan, jeda/sambung. Panduan uji.
- [x] `MODELS\MINFO.BIN` (cache model) ditulis ke `models/` macam storan Android yang tak beza huruf (9 Dis: gagal tulis di iOS → dibaiki, fopen cari ejaan sebenar). (uji 9 Dis 10:35: "fail tulis MODELS\MINFO.BIN -> Documents/ (fopen)" berjaya; baca pada buka seterusnya belum disemak)

## F4: iOS, SA-MP asas (urutan 3), ikut Peraturan SA-MP di atas
Pelan penuh + perbandingan app lama dan kuzia15/SAMP-Mobile: **`docs/SAMP_FASA.md`** (v2, disetuju user 9 Dis 11:45:
**semua SA-MP asli dulu (senarai open.mp), MALAYCITY kemudian**). Senarai item + status setiap platform:
**`docs/SENARAI_SAMP.md`**.
- [x] S0 Asas: `source/samp`, suis SA-MP ON/OFF (tetapan launcher), fail `SAMP/`, 22 pintu, matikan single player,
  `ScriptCommand`, UI mcui. **Diuji iPhone 9 Dis 16:11 (ON) + 16:13 (OFF): lulus** (`source/samp/test/S0_PANDUAN.md`).
  Uji pertama (14:36): ON crash masa muat `SAMP/peds.ide` (stor model ped penuh) → pintu data had stor model. Selepas
  uji: kad mcui disorok bila menu GTA terbuka, cache muat GTA (`MINFO.BIN`, `CINFO.BIN`) berasingan untuk ON
  (`platform/shared/cache`): siap, diuji bersama build seterusnya.
- [ ] S1 Sambung: RakNet + jabat tangan 0.3.7 (host, port, kata laluan dari launcher, dalam memori: `mc_launcher_*`),
  medan server ujian dalam mod pembangun. **Kod siap 9 Dis, tunggu uji**: server ujian di laptop user (WiFi sama), game
  cari sendiri (`lan_search.cpp`, port 7777). Panduan `source/samp/test/S1_PANDUAN.md`. Protokol lulus CI 10 Dis
  (open.mp Linux + `samp_test`); belum ditanda sebab uji iPhone + laptop belum.
- [ ] S2 Spawn + pemain sendiri. 10 Dis: user pilih skrin A2 gaya launcher; kod siap 14:10 (pilih kelas, spawn, mati
  asas, RPC skrip pemain sendiri, kamera 157/158/162 dari S16), CI lulus (iOS + SA-MP test bot). Tunggu uji iPhone
  (`source/samp/test/S2_PANDUAN.md`).
- [ ] S3 Jalan kaki + pemain lain (sync on-foot).
- [ ] S4 Chat.
- [ ] S5 Sync pemain penuh (aim, senjata dipegang, special action, animasi).
- Setiap fasa: panduan uji + skrip PAWN (CI compile `.amx`). Diuji di server ujian (server MALAYCITY perlukan CEF, M1).

## F5: Android, dari source yang sama
- [ ] `libmalaycity.so` (armv7 + arm64) dari source yang sama, dalam rangka APK baru (package lain supaya tak bertembung dengan app lama masa uji).
- [ ] Uji sama tepat dengan `libGTASA.so` asal (single player), kemudian launcher + SA-MP asas yang sama.

- 27 Dis 2026: ditulis. Satu APK dua ABI, launcher + SA-MP + UI sama dengan iOS, kod kongsi `platform/shared` (`platform/README.md`, `platform/android/README.md`).
  Bukan rangka APK Rockstar: SDL2 + kod Java sendiri. Petak di atas ditanda bila user dah uji di telefon.

## F6: PC (Windows)
- [ ] Lapisan Windows: SDL2 + ANGLE (GLES → D3D11) + OpenAL Soft, keyboard/mouse/pad (dah ada dalam source mobile).
- [ ] `malaycity.exe` 32-bit dulu. 64-bit: dicuba 30 Dis, 3 daripada 1,098 fail sahaja kena dibetulkan (`docs/KAJIAN_PC.md` bahagian 4), masuk P6.
- [ ] Launcher HTML yang sama dalam WebView2, SA-MP asas yang sama.

**Pecahan v2, 30 Dis 2026 21:30: 7 fasa (dulu 5). Dipersetujui 21:36 ("sambung").** Kajian, senarai semak lawan SA-MP PC asal, dan sebab setiap satu: **`docs/KAJIAN_PC.md`**.
Soalan dia 21:10, tepat: "aku nak test semua fasa dah siap baru aku test, nak kena lagi ka fasa atau dah cukup fasa tu? cuba kaji lebih dalam lagi".
**Keputusan dia:** PC diuji sekali sahaja, lepas semua fasa PC siap (macam S0-S20). "sambung" = terus fasa seterusnya, jangan tawar ujian atau pautan PC di tengah jalan; setiap
fasa dibuktikan di Windows sebenar dalam CI ("PC screens").
- [ ] P1 `malaycity.exe` buka game: bina untuk Windows, tetingkap SDL2 + ANGLE, bunyi, data, sampai jalan di peta. **Kod siap 30 Dis 21:04**, diuji di Windows 11 (mesin GitHub)
  dengan data penuh, 0 gagal; tanda bila dia dah uji di PC dia (`source/samp/test/PC_PANDUAN.md`). Isi: `platform/pc/README.md`
- [ ] P2 kawalan macam GTA PC: (a) jalan kaki + senjata (tahan klik kanan bidik, ALT jalan), (b) kenderaan, motor, kapal terbang, (c) pengawal; butang sentuh hilang.
  **Kod siap 31 Dis 00:48**, di Windows 11 (mesin GitHub) 0 gagal: setiap kekunci sampai ke server selagi ditahan, bidik, teropong, kereta, motor, helikopter, kapal terbang, jetpack,
  payung terjun, tembak dari tingkap. Isi + senarai kekunci: `source/controls/README.md`. Pengawal diuji dengan pengawal palsu sahaja (mesin GitHub tiada pengawal)
- [ ] P3 launcher + semua UI dalam game (WebView2): muat turun data, tetapan, status server, loading, pilih kelas, chat, senarai pemain, dialog, notifikasi.
  **Kod siap 31 Dis 11:55**, semua semakan UI lulus di Windows 11 (mesin GitHub), dari launcher sampai `/q` dengan data dan server sebenar. Dia pilih susun atur 1 KLASIK SA-MP + launcher dengan tab GRAPHICS + CONTROLS
  (09:15) dan radar atas kiri macam Android (09:50 "A"). Isi: `platform/pc/README.md` bahagian "Launcher dan UI", hasil: `docs/KAJIAN_PC.md` bahagian 3, panduan uji: `source/samp/test/PC_PANDUAN.md`
- [ ] P4 SA-MP cara PC: `` ` `` / F6 chat, F1-F10, pilih kelas dengan anak panah + SHIFT, menu server + TextDraw + edit objek dengan tetikus dan kekunci, voice tekan B, ALT-TAB, tutup tetingkap beritahu
  server (T, TAB dan dialog dah siap dalam P3). **Kod siap 31 Dis**, dengan F1, F5 (graf, gaya 5 di kiri) dan tab Voice launcher (ganti F11, susunan A).
  Isi: `source/controls/README.md` "Kekunci SA-MP", `platform/pc/README.md` "Dalam game"
- [ ] P5 rupa PC + tetapan (**baru**): HUD, tetingkap boleh ditarik + ALT-ENTER, FPS lebih 90 (dengan semakan fizik), kelicinan tepi, tukar kekunci (tab CONTROLS), suis tetikus. Radar kekal atas kiri (pilihan dia).
  **Kod siap 31 Dis**, diuji dalam game penuh di Windows CI (run 52963082911). Isi: `docs/KAJIAN_PC.md` "P5 dalam source", panduan: `source/samp/test/PC_PANDUAN.md`
- [ ] P6 semua PC (dulu P5): 32 + 64-bit, PC lemah, pemasang + kemas kini exe, WebView2 dipasang bila tiada, laporan crash, peranti bunyi / grafik bertukar, dua GPU.
  **Kod siap 1 Jan 2027**, dengan pemasang `MALAYCITY_Setup.exe` (dia pilih rupa 1 SATU KAD, 00:33). Isi: `docs/KAJIAN_PC.md` "P6 dalam source", `platform/pc/README.md` "Pemasang"
- [ ] P7 ujian akhir (**baru**): S0-S20 dengan skrip PAWN + dua client + main lama di Windows CI, lajur PC `SENARAI_SAMP.md` (312 item) diisi, kemudian satu panduan; **dia uji sekali** *(2 Jan 2027: lulus di Windows 11 CI dengan build PC 53, lajur PC penuh; belum dia uji)*
CEF di PC = C6 (`docs/PELAN_MALAYCITY.md`).

**Nota untuk P2 (dari kerja P1; dah dibuat 31 Dis, disimpan sebagai rujukan):** susun atur sekarang = `CHIDKeyboardPC::DoDefaultMappings` game mudah alih (TAB naik kereta, klik kanan tukar senjata, Q bidik). Game sendiri baca
`KeyboardMappings.cfg` dari folder data (`LoadMappingsFromDisk`), jadi nama kekunci boleh ditukar lewat fail tu. **Tak cukup untuk rasa PC (kajian 21:10):** bidik ialah togol, ALT jalan dan condong motor tiada, jadi perlu
pintu kecil juga. Butang sentuh yang masih keluar: `>>` langkau cutscene dan
beberapa butang konteks: ikut `game/gtasa-android-matching/port/linux/patches` (HIDKeyboard `InternalReplaces`, hud, credits_overlay) sebagai pintu yang hidup di PC sahaja.
**P6:** GPU kuat pada komputer riba dua GPU (`NvOptimusEnablement`, `AmdPowerXpressRequestHighPerformance`), peranti grafik hilang.
Ujian 30 Dis: seluruh enjin (GTA + SA-MP) dibina untuk x86 32-bit dengan clang NDK: hanya 1 fail gagal, `mc_android_crash.c` (khas Android). (Sebelum P1. Sejak P1 dah dipaut dan jalan di Windows.)
Kod dikongsi ~50,000 baris; khas iPhone ~4,000, khas Android ~4,300. Grafik + data = versi telefon; mod PC (ASI, CLEO, SAMPFUNCS) tak jalan.

**KEPUTUSAN 30 Dis 19:17: SATU SOURCE untuk semua (pilihan B di bawah), sama macam keputusan dia 8 Dis.** Tepat: "masalahnya kalau kita guna source code pc nanti susah nak fix sebab dia pun masih tengah fix , pastu ios dan
android guna 1 source kalau pc guna source sama android dan ios boleh ke bagus atau tak? aku nak fix mudah sebab 1 source support semua platform".
- Lebih mudah dari yang disangka: source mobile dah ada port komputer `game/gtasa-android-matching/port/linux` (i386, SDL2, GLES2, keyboard + tetikus susun atur PC `CHIDKeyboardPC`, butang sentuh disorok sendiri). P1 / P2 ikut situ,
  diganti lapisan Windows. Had dia: 32-bit sahaja, filem (movie) stub.
- Data PC = set `.dxt.` hosting yang sama dengan Android. `sa_modern` hanya rujukan bila cari cara baiki bug (GPL-3, kredit), bukan source kita.

**Perbandingan masa tu (rujukan):**
- **A (dicadang): `Almamu/sa_modern`** (GPL-3, commit 539d65b 30 Dis 2026) = GTA SA PC 1.0 dari source, bina exe Windows x86 / x64 (D3D9 / 11 / 12, OpenGL, Vulkan), keyboard + tetikus + pad PC sedia ada. Submodule
  kedua dalam `game/`. **Data PC 1.0 asal** (`gta3.img`, TXD), asing dari data telefon.
  Padanan dengan kod kita: 317 / 368 fungsi GTA dan 500 / 506 medan yang `source/samp/game_mobile` guna ada dengan nama sama (yang tiada: hampir semua widget sentuh); 135 / 146 header; 75 / 88 fail yang ada pintu.
  `source/samp/core` (~27,500 baris) tak sentuh GTA langsung. Kerja: pintu ditulis semula untuk source tu, grafik `RQ` / GL diganti RenderWare biasa.
  Had yang mereka tulis: jelajah bebas dah dimain, misi belum disemak penuh (kita tak guna misi). **Belum dibina atau dijalankan oleh kita.**
- B: source telefon 2.10 yang sama + ANGLE. Data = set `.dxt.` Android, rupa telefon. Satu source sahaja, tapi tetingkap, keyboard, menu PC semua kena dibuat.
- gta-reversed: bukan exe sendiri, masih DLL yang disuntik ke `gta_sa.exe` asal. Tak sesuai (tiada hook).
- `gtasa-windows-matching`: untuk padanan byte sahaja, bukan untuk main.

## F7: SA-MP penuh, ikut `docs/SAMP_FASA.md` S6-S20, separuh demi separuh
- S6-S8 kenderaan, S9 senjata + mati, S10 dialog + senarai pemain, S11 textdraw, S12-S13 objek, S14 pickup + checkpoint + peta, S15 gang zone + label 3D, S16 kamera + spectate, S17 bunyi + audio stream, S18 menu + actor, S19 arahan client, S20 tetapan `sa-mp.cfg`. **Kod S6-S20 siap 23 Dis 2026, tunggu ujian telefon (`source/samp/test/UJIAN_AKHIR.md`).**
- Setiap batch: skrip PAWN uji + panduan uji.

## F8: Sistem MALAYCITY (`docs/SAMP_FASA.md` M1-M4), lepas semua SA-MP asli
- M1 CEF + log masuk server MALAYCITY, M2 ikon nametag + IFP + anim group, M3 baju + kenderaan/senjata kustom, M4 voice chat.

## F9: UI MALAYCITY penuh (`docs/SAMP_FASA.md` M5)
- HTML mcui yang sama untuk 3 platform: menu ESC, peta, Tetapan Game, Edit HUD, gaya radar, cinema, emoji, first person, had/LOD/modloader.

## Masa depan: grafik HD + model DFF berat (soalan user 30 Dis 19:19, belum diputuskan)
"aku nak tanya lagi satu untuk masa depan nak tambah graphics lawa hd atau lain2 boleh ke? pastu support high dff ke macam pc?"
- Grafik: boleh. Shader dibina dalam source (`RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp`) dan `CPostEffects` ada, jadi kesan baru lewat pintu, tiada hook. Susunan dicadang: tekstur HD (pek pilihan) -> bayang, cahaya malam, pantulan
  kereta -> bloom / warna / FXAA -> air. Tahap Low / Medium / High ikut peranti; telefon lemah kekal rupa sekarang. Tetapan baru = UI, tanya dia dulu.
- DFF berat: fail DFF format sama dengan PC. Had format (PC pun sama): 65,535 bucu setiap geometri (indeks 16-bit), pecah kepada beberapa bahagian. Memori model dah dinaikkan 50 MB -> 128-512 MB ikut RAM (pintu #73).
  Tekstur mesti ditukar ke pangkalan tekstur mudah alih. Telefon lemah: LOD atau versi ringan. Belum diukur dengan model berat sebenar.
- Memori model ikut RAM (soalan user 19:22: "128-512 MB kan sekarang semua ni fon dah ram besar boleh ke ikut ram terus tu macam pc?"): sekarang pun ikut RAM (`mc_samp_streaming_limits` dalam
  `engine_limits_gta.cpp`) tapi berhenti di 512 MB untuk 5 GB ke atas. Dicadang untuk 64-bit: 4 GB 384, 6 GB 768, 8 GB 1024, 12 GB ke atas 1536 MB; 32-bit (Android v7a, PC 32-bit) had 512 MB sebab ruang alamat;
  iPhone semak juga `os_proc_available_memory`; turunkan sendiri bila sistem beri amaran memori. Nombor belum diuji. Tunggu "ok" dia.

- **Dijumpai 30 Dis masa buat PC:** telefon melukis dunia **960 piksel lebar** sahaja kemudian dibesarkan (iPhone 13 Pro ada 2532), jarak pandang 55%, sebab game anggap cip kita "Android tak dikenali"
  (`MobileSettings::Initialize`). GTA iOS asal beri cip A7 ke atas resolusi penuh + jarak 100%. PC dah dapat set tertinggi (`MC_BEST_PICTURE`). Di telefon: gambar lebih tajam terus, tapi GPU
  kerja lebih = panas / FPS. Boleh dicuba sekarang tanpa kod: menu GTA > Display > Resolution. Tukar lalai untuk telefon baru = tanya dia dulu.

## F10: Keselamatan & prestasi
- Semakan anti-cheat di server (source client terbuka).
- Laporan crash dengan nama fungsi, auto-LOD ikut telefon, memori.

## F11: Edaran
- Android: ganti APK lama.
- PC: installer.
- iOS: sideload dulu. Edaran awam diputuskan kemudian (App Store / TestFlight besar kemungkinan tolak).
- Terbit source GPL + kredit. Saluran kemas kini.

## F12: Selenggara
- Ambil pembaikan baru dari Almamu (sebab `game/` tak disentuh).
- Naik taraf grafik PC.
- Pilihan: `source/samp/game_pc` (sa_modern) kalau suatu hari pemain PC nak grafik PC asli.

---

## Risiko yang dipantau
- Repo Almamu boleh kena DMCA. Kita ada salinan dalam `game/` + backup.
- iOS 26: OpenGL ES (deprecated) dan alat sideload. Kena uji awal.
- Patch Linux Almamu `hud.cpp.patch` tak padan dengan commit `3522df1`: patch upstream pun boleh basi, jadi pintu kita mesti kecil dan disemak setiap kali kemas kini.
- Data game tetap hak cipta Rockstar. Fail APK GTA tak masuk repo; tapi `.ipa` yang mengandungi fail tu ialah edaran juga.
- `manifest.json` dikongsi dengan Android: kalau `app.minVersionCode` dinaikkan melebihi `CFBundleVersion` iOS (nombor run CI), launcher iOS minta "kemas kini app" dengan pautan APK.
- Apple umum (WWDC 2025) kitar hayat UIScene wajib untuk app yang dibina dengan SDK selepas iOS 26. SDL2 2.32 dan launcher guna kitar hayat lama: bila runner CI dapat Xcode/SDK iOS 27, kunci versi Xcode atau tambah sokongan UIScene.
