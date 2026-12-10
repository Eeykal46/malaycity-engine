# SAMBUNG DARI SINI

**Fasa sekarang:** F4 SA-MP **S1 Sambung: kod siap 9 Dis, tunggu uji** (server ujian di laptop user, WiFi sama;
`mc/samp/uji/S1_PANDUAN.md`). S0 lulus 9 Dis 16:11; pembaikan S0 (kad mcui dalam menu, cache ikut mod) diuji sekali.
Senarai item SA-MP + status: `docs/SENARAI_SAMP.md`. Pelan: `docs/SAMP_FASA.md` (v2, disetuju).
**Kemas kini terakhir:** 09 Dec 2026 19:30

## Arahan user terkini (8-9 Dis 2026; penuh dalam `docs/NOTA.txt` dan `docs/PELAN_FASA.md`)
- Matlamat: buka app → launcher → muat turun data → main SA-MP di server MALAYCITY (macam app Android lama).
- Launcher = launcher iOS `MALAYCITY_FULL/ios` (repo tu **baca sahaja**). MAIN mula enjin GTA kita.
- Data = yang launcher muat turun (fail lepas). Tiada OBB, tiada assets.zip, user tak salin fail sendiri. Fail APK GTA
  dibundle dalam app, **tak masuk repo public**.
- SA-MP: **TIADA HOOK**; `mc/samp/core`, `mc/samp/game_mobile`, `mc/pintu` (+ `mc/pintu/README.md`). Separuh-separuh,
  setiap batch panduan uji + PAWN.
- **Ajar user SATU langkah setiap kali.**
- 8 Dis 21:49: user pilih **tema CYBER** (lepas demo gambar). "Butang di setting pastikan berfungsi, kalau tak berfungsi
  jangan letak." **Teruskan sampai boleh main SA-MP.**
- 8 Dis 22:17: fail APK GTA → "kau ambik dalam ni https://github.com/kuzia15/SAMP-Mobile/tree/GTA-2.10" (jawapan soalan
  A/B). Repo awam tu: `app/src/main/assets` = 123 fail GTA sama md5 dengan MALAYCITY_FULL; juga ada client SA-MP 2.10
  (guna ShadowHook) — rujukan sahaja kalau perlu, peraturan tiada hook tetap.
- 9 Dis 09:43: "check balik dan yang lain, sound tak bunyi" + **"kau kena ingat setiap kali buat skrip android 32 dan 64
  bit sama pc dan ios aku nak semua sama fungsi"** → peraturan tetap (CLAUDE.md, PELAN_FASA "Peraturan semua
  platform"): kod dikongsi dalam `platform/kongsi/`, lapisan platform nipis.
- 9 Dis 10:37: soalan "kalau tambah SA-MP, macam mana nak tahu bug SA-MP atau bug GTA ori?" → dijawab; cara direkod
  dalam PELAN_FASA "Cara asingkan bug" (suis SA-MP ON/OFF dalam mod pembangun, banding GTA Android asal, log bertanda
  ikut lapisan, pintu satu-satu, batch kecil + ipa lama).
- 9 Dis 10:46: **"kau fikir lebih dalam lagi aku nak start mula project samp dah, kau check app lama kita dan check
  yang ni sama untuk bandingkan https://github.com/kuzia15/SAMP-Mobile/tree/GTA-2.10 atau di app kita cyberpunk tema
  android, kau buat list fasa, pastu nanti baru buat ikut fasa"** → `docs/SAMP_FASA.md` (perbandingan + S0-S12,
  M1-M5). Belum tulis kod SA-MP.
- 9 Dis 11:05: user cadang cara "SA-MP CLIENT IKUT FASA OPEN.MP": `docs/SENARAI_SAMP.md` baru dari senarai lama
  (A, B, C, D, F; tanpa E alamat), lajur iOS/Android/PC, separuh-separuh, "SAMBUNG DI SINI", tick diuji hanya lepas
  user OK. Aku setuju + cadang: Android 32/64 lajur berasingan, lajur Fasa, status "tak berkenaan".
- 9 Dis 11:25: **"aku kalau boleh tu nak fungsi semua system samp ori dulu dari list openmp pastu nanti baru tambah
  fungsi lain, cuba bagi list fasa aku nak tengok"** → `docs/SAMP_FASA.md` draf v2: S0-S20 SA-MP asli (setiap item
  A/B/C/D + arahan client + sa-mp.cfg masuk tepat satu fasa, disemak skrip), M1-M5 MALAYCITY kemudian.
- 9 Dis 11:45: **"teruskan, pastikan siap fasa ajar cara guna untuk test, pastu bagi tahu apa yang sudah tambah fasa
  tu bagi tahu information"** (= setuju draf v2; soalan server ujian belum dijawab, tak perlu untuk S0). 13:51:
  "sambung". → `docs/SENARAI_SAMP.md` + **S0** siap: kod `mc/samp`, 21 pintu, suis SA-MP launcher, UI mcui,
  ScriptCommand, CI PAWN. Panduan uji `mc/samp/uji/S0_PANDUAN.md`.

## Fungsi ikut platform (peraturan 9 Dis: semua mesti sama)
| Fungsi | iOS | Android 32/64 (F5) | PC (F6) |
|---|---|---|---|
| Launcher CYBER + muat turun + Check & Repair | diuji | app lama sahaja | belum |
| Enjin GTA boot ke menu, sentuhan, latar belakang | diuji | belum | belum |
| Bunyi: OpenAL Soft 1.15.1 game (`platform/kongsi/openal`) | backend SDL, log OK, tunggu sahkan dengar | backend OpenSL asal | backend SDL |
| Tulis fail tanpa kira huruf (MINFO.BIN) | diuji (tulis OK) | storan asal | belum |
| Cache muat GTA ikut suis SA-MP + cop data (`platform/kongsi/cache`) | siap (uji Linux lulus), tunggu uji | belum (F5, kod sama) | belum (F6, kod sama) |
| Suis SA-MP ON/OFF (tetapan launcher, skrip kongsi `platform/kongsi/launcher/tetapan_samp.js`) | diuji | belum (F5, skrip sama) | belum (F6, skrip sama) |
| SA-MP S0 asas: `mc/samp` + 22 pintu (+ had stor model) + fail `SAMP/` + ScriptCommand | diuji (9 Dis 16:11) | belum build (kod sama) | belum build (kod sama) |
| UI mcui dalam game (`mc/ui/mcui`, WebView lutsinar) | diuji; sorok dalam menu GTA siap, tunggu uji |
| SA-MP S1 sambung: RakNet vendor + `rangkaian.cpp` (12 item) + cari server WiFi (`cari_lan.cpp`) | siap (uji Linux: RakNet, kunci auth 5/5, cari LAN, tiada server), tunggu uji | belum (WebView) | belum (WebView2) |
| SA-MP S1-S20 + M1-M5 (`docs/SENARAI_SAMP.md`) | belum | belum | belum |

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

- F2 tema CYBER (8 Dis 22:00): `index.html` + `media/` Android, jambatan sama dengan `LauncherActivity` terkini
  (`copyText`, `launcher.json`, video latar terus dari link, mod pembangun + ID peranti, `lowRam`, `pause`/`resume`,
  `manifest.php` dulu), tetapan belum berfungsi disorok oleh skrip `MCTetapanIOS` (diuji atas HTML sebenar di Chrome).
  Run 48075956558 lulus (0 amaran Swift, 19 fail launcher dalam bundle, ipa 3.5 MB); run 48076553010 = mesej "PLAY".

- F3 fail APK GTA (8 Dis 22:30): CI checkout repo awam `kuzia15/samp-mobile` commit `c67c8bd` (sparse
  `app/src/main/assets`, tanpa token), `-DMC_APK_ASSETS` → 122 fail unik dalam `MalayCity.app/assets/` (ikut
  `assetfile.txt`; JapaneseFont.png memang tiada). ipa ~10 MB. Run 48079943932 lulus; run 48080686851 = kira tanpa pendua.

- Uji iPhone 8 Dis 22:31 (ipa run 48080686851): launcher CYBER keluar, fon dimuat (Tektur, Mono, Inter), tetapan
  disorok betul, muat turun mula (674 MB, "UPDATING") TAPI bar kaku di 86 KB, 0 KB/s, `texdb/gta_int.img`. Punca:
  RangeFetch lama muat ke fail sementara + salin ke .mcpart bila selesai, kemajuan dari task.progress → bar kaku
  sepanjang fail besar, putus = bait fail hilang. Dibaiki (19e5930): strim terus ke .mcpart (macam Android), log
  kemajuan setiap 10 s, semakan disirikan, masa latar belakang iOS. Run 48083243203.

- **Uji iPhone 8 Dis 22:48–22:53 (ipa run 48083243203):** muat turun OK (329 fail, 787.6 MB, ~5 MB/s, log 10 s).
  PLAY → launcher tutup → enjin GTA mula: indeks 122 fail APK + 331 data, GL Apple A15 (OpenGL ES 2.0 Metal, PVRTC
  ada), fail game dimuat (text, texdb PVR, data, audio), thread CdStream/RenderQueue/MainThread/BankLoader/
  StreamThread, frame pertama, 60 FPS, memori 70–91 MB. TAPI **skrin hitam**, "ralat GL 0x502" setiap 5 s.
  Punca: iOS present renderbuffer yang terikat masa SDL_GL_SwapWindow; game (rqTargetCreate) biar renderbuffer render
  target terikat → GL_INVALID_OPERATION. Dibaiki (1c66bcc + 977995b): ikat semula renderbuffer warna paparan SDL sebelum swap bila
  lain yang terikat; log 3 swap pertama + 3 swap pertama yang perlu ikat semula, status "ikat semula N". **Run 48088999232 lulus** (ipa 10.6 MB).

- **Uji iPhone 9 Dis 09:10 (ipa run 48088999232):** skrin hitam BAIK: menu utama "Start Game" + tetapan Audio
  keluar. Log: swap 1 renderbuffer 4 → diikat semula, "selepas present 0"; kemudian "ikat semula 1" sekali-sekala
  (render target baru). 60 FPS masa muat, 30 FPS di menu (had frame game), memori 340-363 MB, sentuhan 20-343 / 5 s,
  6 kali ke latar belakang + kembali tanpa crash. Check & Repair diuji: 328 fail (329 tolak 1 fail `keep`), 787.6 MB
  disahkan dalam 1.3 s. Masalah: **tiada bunyi** (OpenAL.framework Apple); `MODELS\MINFO.BIN` gagal ditulis (iOS
  beza huruf, folder `models/`); ralat GL 0x500 sekali-sekala (belum dikaji, tak menjejas paparan).
- **Bunyi dibaiki (fca57b0, run 48210550656 LULUS, CFBundleVersion 22):** OpenAL Soft 1.15.1 game (sama dengan
  Android) + backend SDL `platform/kongsi/openal` (format OpenSL Android 44100 Hz stereo 16-bit 2 x 2048, jeda bila
  game jeda), sesi iOS Playback + mixWithOthers (`MCBunyiSesi.swift`). OpenAL.framework dibuang. Uji Linux (SDL
  pemacu disk): nada 440 Hz keluar betul, jeda/sambung, HRTF. `MINFO.BIN`: fopen cari ejaan sebenar folder.

- **Uji iPhone 9 Dis 10:33 (ipa run 48210550656, build 22):** bunyi JALAN ikut log: `pemandu coreaudio`, OpenAL
  Soft game 44100 Hz stereo 2 x 2048, sesi `AVAudioSessionCategoryPlayback pilihan 1` (campur), 48000 Hz, Speaker,
  volum telefon 30%, campur pertama di thread `AudioQueue`, status `bunyi: main, 107-109 campur` / 5 s (= 44100
  sampel/s), `puncak 20-68%` sepanjang 2 minit; `bunyi: dijeda (game jeda)` bila ke latar belakang. `MODELS\MINFO.BIN`
  ditulis OK. Simpanan jeda `GTASAsf10.b` ditulis bila ke latar belakang (macam Android). Ralat GL 0x500 sekali-sekala
  masih (frame render target dicipta/dipadam; belum dikaji). Launcher semak semula 328 fail (1.5 s) setiap kali ipa
  baru dipasang: indeks fail disahkan tak padan lepas pasang semula (punca belum tahu; uji buka kali kedua tanpa
  pasang semula).

- **9 Dis 10:46-11:30 kajian SA-MP (tiada kod):** app lama `MALAYCITY_FULL/mobile/app/src/main/cpp/samp` (sparse
  checkout baca sahaja) dan `kuzia15/samp-mobile` GTA-2.10 (`app/src/main/cpp/samp`) dibanding: keturunan sama (555 fail
  sama nama, 423 sama tepat), app lama + 32 fail MALAYCITY, 544 tempat hook (kuzia15 379), 153 RPC (kuzia15 122), UI
  HTML mcui, CEF RPC 240-248, BASS untuk audio stream + suara. Hasil: `docs/SAMP_FASA.md`.

## Langkah seterusnya (beri user satu langkah setiap mesej, tunggu jawapan)
0. **S1 kod siap** (9 Dis malam). User (18:50): "aku guna laptop aku buka server localhost pastu guna wifi yang sama,
   sambung" → server ujian = laptop user dalam WiFi sama. Game cari sendiri (query SA-MP unicast port 7777, izin
   Local Network iOS), tiada medan IP. Beri user **satu langkah** dari `mc/samp/uji/S1_PANDUAN.md`: langkah 1 (server
   open.mp di laptop) dulu, kemudian `mc_uji.amx` (artifact amx run PAWN), config, firewall, IPA, Allow Local Network.
   Bila tersambung: semak baris log dalam panduan; pembaikan S0 (menu + cache) disemak dari log yang sama.
   IPA: https://github.com/Eeykal46/malaycity-engine/actions/runs/48286511055/artifacts/16274965819 ; amx:
   https://github.com/Eeykal46/malaycity-engine/actions/runs/48286511125/artifacts/16274241502
   Langkah 1 ditukar dua kali (9 Dis): 19:05 samp-server 0.3.7 (sama server MALAYCITY sebenar); 19:14 user: laptop
   **tiada samp-server** dan sa-mp.mp kini cuma ada client (tiada pakej server) → **Langkah 1 kini (diberi 19:30): muat
   turun `open.mp-win-x86.zip` (GitHub releases/latest/download), Extract All, cari `omp-server.exe` dalam folder
   `Server`.** **Langkah 1 SIAP 22:48**: laptop Windows, `D:\Developer\SAMP\Gamemode\open.mp-win-x86\Server`,
   open.mp 1.6.7.3218 jalan (mod contoh gungame, `Legacy Network started on port 7777`, amaran announce 406 = biasa).
   **Langkah 2 diberi 22:50**: tutup server, muat turun artifact amx run PAWN 48291995757
   (https://github.com/Eeykal46/malaycity-engine/actions/runs/48291995757/artifacts/16278096372, luput 8 Jan 2027),
   salin `mc_uji.amx` ke `Server\gamemodes`. Seterusnya: langkah 3 `config.json` `main_scripts` `["gungame 1"]` →
   `["mc_uji 1"]` (rcon biar), langkah 4 SmartScreen + firewall Private/Public, IPA.
   **22:57 user tukar ke samp-server 0.3.7-R2** (zip sendiri `samp037_svr_R2-2-1_win32.zip`, exe `v0.3.7-R2`, isi
   standard). **22:58 server jalan**: `filterscripts = ""`, 0 plugin, `[UJI] gamemode ujian MALAYCITY Engine, fasa S1`.
   **Langkah iPhone diberi 23:06**: WiFi sama, IPA run 48330956878 (81338c8, RakNet `-DNDEBUG`, unit gagal 0/1162,
   https://github.com/Eeykal46/malaycity-engine/actions/runs/48330956878/artifacts/16298044808), SA-MP ON, MAIN, Allow
   Local Network; hantar gambar + konsol. Tak jumpa server dalam 30 s = semak firewall samp-server.
   **Uji 1 (23:15 + 23:16) CRASH** sebelum rangkaian: SIGSEGV 0x0 `CBoundingBox::CBoundingBox` dari
   `CFileLoader::LoadCollisionFileFirstTime` ← `CColStore::LoadAllBoundingBoxes` (SA-MP ON, cache CINFO SA-MP belum ada,
   jadi kolisi dimuat kali pertama). Sebab: pool ColModel 10150 penuh dengan kolisi `SAMPCOL.IMG`, `new CColModel` = NULL.
   Uji S0 dulu terlepas sebab guna CINFO mod OFF. Baiki: **pintu #23** `Pools.cpp` → `mc_samp_besarkan_pool()` (ON:
   ColModel 50000, macam client lama + kuzia15). Imbas WiFi: iPhone = hotspot (`bridge100 172.20.10.1/28`, 13 alamat),
   izin Local Network OK (cubaan 2: 13/13); belum tahu server jawab (crash sebelum cubaan seterusnya). Log thread kini
   tulis `cari server WiFi: jawapan dari ...` terus. CI iOS 48335662606 (0fa4079) lulus selepas run semula (run
   pertama tiada runner macOS 15 min): `patched/Code/Core/Pools.cpp` dicompile, unit gagal 0/1162, IPA
   https://github.com/Eeykal46/malaycity-engine/actions/runs/48335662606/artifacts/16301179041 (diberi 23:56).
   Seterusnya: user pasang IPA ni, uji semula (muat pertama SA-MP ON bina cache CINFO, lambat sikit sekali).
   **Uji 2 (10 Dis 08:52 + 08:54, user di luar, tiada laptop/WiFi): LULUS bahagian muat** — log `pool ColModel 10150 ->
   50000`, run 1 tulis `mc_cache/samp_cinfo.bin` (634084 bait), run 2 guna cache (muat 9.6 s → 4.4 s), dunia SA-MP
   mula, 30 FPS, ~235 MB, sorok/tunjuk mcui ikut menu, Start Game + simpanan jeda dihalang, latar belakang/depan OK.
   Kad: "tiada WiFi, sambung WiFi yang sama dengan laptop" (betul). **Sambungan server belum diuji** → bila user ada
   laptop: server samp-server jalan, laptop + iPhone satu rangkaian (semalam laptop guna hotspot iPhone 172.20.10.x),
   SA-MP ON, MAIN; cari `cari server WiFi: jawapan dari` dalam log. Sementara itu: CI baru `Uji SA-MP`
   (`.github/workflows/uji_samp.yml`): open.mp Linux x86 + mc_uji.amx + 2 client `uji_s1` (sambung, ClientCheck,
   skor 77, WorldTime 21, join/quit, gmx). Lepas S1 lulus: **S2 Spawn** (`docs/SAMP_FASA.md`).
   **CI `Uji SA-MP` LULUS 10 Dis 09:05** (run 48445231222, selepas tambah `libatomic1:i386`): 10/10 semakan (kunci
   auth, ClientJoin, InitGame, ClientCheck diterima server, skor 77, jam 21, join/quit, gmx + InitGame semula).
   **S2 dimulakan dengan demo UI** (CLAUDE.md: demo dulu): skrin pilih kelas A (sama app Android lama UIA10/07: plat
   `CLASS 03 / 12 · SKIN 280` atas `< SPAWN >`) dan B (butang tepi ikut ibu jari, SPAWN besar bawah, plat atas);
   `tools/demo/demo_spawn.html` + `demo_spawn.py`, gambar dihantar 09:10. **Tunggu user pilih A/B**, kemudian kod S2
   (RPC 128/129/52/68/74/12/13/19/153/156/118/15/14/66 + `CWorld::Players` 1004) + PAWN S2 + panduan.
   **09:13 user: "aku nak a tapi yang notification tu buat macam android kat atas ... aku nak pastikan ui aku semua
   hidup ... bagi demo dulu aku nak pilih"** → demo set 8 gambar (09:2x, `tools/demo/demo_mcui.py` guna mcui SEBENAR +
   `demo_spawn.py`): notis sambungan pilihan 1 = baris chat SA-MP atas kiri (macam app Android: "Connecting to
   Server..." kelabu, "Connected to ..." biru, tiada kad tengah), pilihan 2 = pulau atas tengah (SEARCHING / NO WIFI /
   LOCAL NETWORK / CONNECTING, gaya RECONNECTING sedia ada) + jalur semua keadaan; spawn A1 = plat atas butang (app
   lama), A2 = info kelas dalam pulau atas; UI sedia ada: pulau + kill feed + notis "dibunuh oleh kau", senarai pemain,
   dialog LIST. **Tunggu: notis 1/2 (atau dua-dua) + spawn A1/A2**, lepas tu kod.
   **10:58 user (gambar demo 5 A2 + demo 1 chat): "tapi aku nak ubah notification macam app lama check balik bagi demo
   notification dia macam kat launcher game"** → demo gaya PULAU LAUNCHER (`tools/demo/demo_notis.py` +
   `pulau_launcher.css` = salinan `.cb`/`#island`/`.dot`/`.spin` launcher; baris rujukan = `island()` launcher
   sebenar): 1 = "CONNECTING TO SERVER…" dalam game, 2 = semua keadaan (cari, NO WIFI, izin, SERVER OFFLINE,
   menyambung, joining, connected + notis mcui sedia ada dalam gaya ini: kiraan pemain, reconnecting, restart,
   reconnected, kill), 3 = spawn A2 dengan info kelas dalam pulau gaya launcher. **Tunggu: gaya launcher untuk notis
   sambungan sahaja atau semua notis dalam game; spawn A2 gaya launcher OK?**
   **11:03 user: "dah ok tapi aku nak notification semua bahasa english, kau kena ingat, ni notification lain chat
   lain"** → diterima: notis gaya launcher (semua notis dalam game) + spawn A2 gaya launcher. Peraturan disimpan:
   CLAUDE.md (Peraturan tetap) + mc/ui/README.md. **Dibina 11:1x (batch notis)**: mcui `#isl` = salinan `#island.cb`
   launcher (sudut potong 9px, bingkai merah 1px, 32px, spin/dot/dot.w, err merah jambu), semua teks notis English
   (~25 flash/pushNote: kill, HUD, settings, voice, map, wanted, PM Reply); kad tengah `#cn` tak dipapar; event baru
   `cst` {k,t,s}: native `notis()` (rangkaian.cpp) untuk searching / no WiFi / allow local network / server search
   failed / server offline / server full / connecting / joining / connected · <server> / reconnecting / server
   restarting / disconnected / banned / wrong password / rejected (ConnectionRejected 0-4) / address not found;
   `cari_lan_keadaan()` (enum KeadaanLan). Garis debug GTA dipindah ke bawah skrin (0.955). uji_s1: semakan
   `notis:<teks>`; CI Uji SA-MP tambah 4 semakan notis. `tools/demo/semak_notis.py` render mcui sebenar = sama
   rujukan launcher. **Seterusnya: S2 Spawn** (skrin A2 gaya launcher dalam mcui + RPC S2 + PAWN + panduan);
   bila user ada laptop: uji S1 + notis baru (`S1_PANDUAN.md` langkah 7 dikemas kini).
   CI (b2b92b3): iOS 48462496796 LULUS (IPA https://github.com/Eeykal46/malaycity-engine/actions/runs/48462496796/
   artifacts/16362096018), Uji SA-MP 48462496417 LULUS (Uji_A 11/11 termasuk 4 notis, Uji_B 3/3).
1. Kalau tak jumpa server: semak `cari server WiFi: ... 0/253` (izin) atau firewall / AP isolation (panduan bahagian
   akhir). Cadangan: hotspot iPhone.
2. Selepas S1 lulus: S2 Spawn (RequestClass/RequestSpawn, kamera pilih kelas, `CWorld::Players` 1004).
3. (Tak menghalang) Uji CI dengan server open.mp Linux + `uji_s1` (client tanpa GTA) supaya protokol disemak tanpa
   telefon; GL 0x500; Start Game dihalang.

## Tunggu user
- Uji S1 dengan server laptop (log telefon + konsol server).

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
| 8 Dis 2026 | chat lain | Demo gambar tema CYBER (tools/demo); user setuju. F2: launcher iOS tema CYBER (HTML + media Android), jambatan disamakan dengan LauncherActivity terkini (copyText, launcher.json, video latar, mod pembangun, manifest.php), tetapan yang belum berfungsi disorok. CI lulus. |
| 8 Dis 2026 | chat lain | F3: fail APK GTA dibundle masa build dari repo awam kuzia15/samp-mobile (pilihan user; 123 fail sama md5 dengan MALAYCITY_FULL), tanpa token, tak masuk repo. CI lulus (ipa ~10 MB). |
| 8 Dis 2026 | chat lain | Uji iPhone: launcher CYBER OK, muat turun kaku di 86 KB. Dibaiki: strim terus ke .mcpart (kemajuan + sambung di tengah fail), log muat turun 10 s, semakan disirikan, masa latar belakang. |
| 8 Dis 2026 | chat lain | Uji iPhone: muat turun OK (787.6 MB), PLAY → enjin GTA jalan 60 FPS tapi skrin hitam (GL 0x502). Dibaiki: ikat renderbuffer paparan SDL sebelum swap. PELAN_FASA: tick F2 (launcher, muat turun, PLAY) + fail F1 yang diuji. |
| 9 Dis 2026 | chat lain | Uji iPhone: menu utama keluar (skrin hitam baik), tiada bunyi. Bunyi diganti OpenAL Soft 1.15.1 game + backend SDL (`platform/kongsi/openal`, sama dengan Android), sesi iOS Playback + campur; MINFO.BIN ditulis ikut ejaan folder; peraturan baru semua platform sama fungsi. Run 48210550656 lulus. |
| 9 Dis 2026 | chat lain | Uji iPhone build 22: bunyi jalan ikut log (puncak 20-68%, jeda bila latar belakang), MINFO.BIN ditulis. Jawab soalan asingkan bug SA-MP vs GTA asal → PELAN_FASA "Cara asingkan bug" + suis SA-MP ON/OFF (F4). |
| 9 Dis 2026 | chat lain | Kajian SA-MP: app lama vs kuzia15/SAMP-Mobile GTA-2.10 (keturunan sama, hook 544 vs 379, RPC 153 vs 122), pelan fasa `docs/SAMP_FASA.md` (S0-S12, M1-M5). Tiada kod. Tunggu user setuju + pilih server ujian. |
| 9 Dis 2026 | chat lain | User mahu SA-MP asli dulu: `docs/SAMP_FASA.md` draf v2 (S0-S20 SA-MP asli ikut senarai open.mp, setiap item satu fasa; M1-M5 MALAYCITY kemudian). Tiada kod. Tunggu setuju + server ujian. |
| 9 Dis 2026 | chat lain | User setuju ("teruskan"). `docs/SENARAI_SAMP.md` (256 baris ikut fasa). **S0 siap:** `mc/samp` (teras + game_mobile), 21 pintu (`mc/pintu`, -include mc_pintu.h), suis SA-MP launcher (skrip kongsi), fail `SAMP/` + data dulu, ScriptCommand lewat CRunningScript, UI mcui WKWebView, CI PAWN (`pawn.yml`), semak sintaks aarch64 di Linux (`tools/uji_compile/semak_a64.sh`). CI iOS run 48241369522 lulus (ipa 11 MB, simbol pintu + mcui dalam bundle; run 48241091404 gagal: sifat SOURCE CMake tak faham `SHELL:`), CI PAWN lulus tanpa amaran (`mc_uji.amx`). Tunggu uji user. |
| 9 Dis 2026 | chat lain | Uji 1 S0: SA-MP ON crash SIGSEGV 0x38 `CFileLoader::LoadPedObject` (stor model ped 278 penuh, `SAMP/peds.ide` ~311 ped). Pintu data #22 `ModelInfo.cpp` → `mc/pintu/mc_had_model.h` (ped 1000, atomik 20000, kenderaan 600, damage/senjata/clump 300, tobj 500), `units.py` -iquote mc/pintu, semak aarch64 + static_assert lulus. RET populasi/cheat/cutscene app lama dikaji, tak diikut (sebab dalam `mc/pintu/README.md`). CI iOS run 48247154566 lulus (unit gagal 0, ipa 10.9 MB). Tunggu uji 2. |
| 9 Dis 2026 | chat lain | **S0 diuji iPhone, lulus** (16:11 ON, 16:13 OFF; user: "semua dah ok, cuma ui tu saja bertindih masuk dalam map"). Ditick: PELAN_FASA, SENARAI_SAMP (16 baris diuji, Start Game belum dicuba, SP 10/14). Log ON jumpa ~1000 `Too many objects without modelinfo structures`: ON baca cache MINFO/CINFO mod OFF → `platform/kongsi/cache/mc_cache.cpp` (cache ON dalam `mc_cache/`, cop data setiap mod; uji Linux lulus). Kad mcui disorok bila menu GTA terbuka (`mc_ui_tunjuk`). Soalan server ujian S1 ditanya. |
| 9 Dis 2026 | chat lain | **S1 kod siap**: RakNet 2.x edisi RakSAMP disalin ke `mc/samp/vendor/raknet` (+ `serasi/` main.h/malloc.h, `arch_ulong` uint32; `gen_auth_key` 5/5 pasangan jadual server), `mc/samp/core/rangkaian.cpp` (ClientJoin 4057 + gpci client lama, InitGame, Rejected, Join/Quit, gmx, TimerUpdate, WorldTime, ClientCheck, skor & ping, sambung semula), `cari_lan.cpp` (server WiFi, user guna laptop 18:50), `teks.cpp`, pintu: jam ditahan + cuaca InitGame + teks status. iOS: `mc_samp_server_lan(7777)`, NSLocalNetworkUsageDescription. `mc_uji.pwn` S1, `S1_PANDUAN.md`, client Linux `tools/uji_rangkaian/uji_s1.cpp`. CI iOS 48286511055 lulus (unit gagal 0/1162, ipa artifact 16274965819), PAWN 48286511125 lulus (amx artifact 16274241502). |
| 9 Dis 2026 | chat lain | Server ujian S1: user tanya open.mp/samp (19:04) → samp-server 0.3.7 (sama server sebenar); user tiada samp-server (19:14), sa-mp.mp tiada pakej server → **open.mp** dari GitHub (v1.6.7.3218, `open.mp-win-x86.zip`). `S1_PANDUAN.md` langkah 1–4 dibetulkan (rcon `changeme` halang server mula, SmartScreen, firewall `Allow access`). Langkah 1 siap 22:48 (open.mp jalan di laptop Windows, port 7777), langkah 2 (amx) diberi; 22:57 user pilih samp-server 0.3.7-R2 (jalan 22:58 dengan `mc_uji`), langkah iPhone diberi. RakNet `-DNDEBUG` (assert mati, ikut build release client lama). Uji 1 crash muat kolisi (pool ColModel penuh) → pintu #23 pool ColModel 50000 bila SA-MP ON. 10 Dis: uji 2 tiada crash (muat + cache + menu OK, tiada WiFi); CI `Uji SA-MP` (open.mp Linux + uji_s1) LULUS 10/10; demo skrin pilih kelas S2 (A/B) dihantar; user pilih A + minta notis di atas macam Android + demo semua UI → 8 gambar dihantar (notis 1/2, spawn A1/A2, UI sedia ada); 10:58 user minta notis macam launcher → demo pulau gaya launcher (3 gambar); 11:03 diterima (semua English, notis lain chat lain) → notis pulau gaya launcher + status sambungan `cst` dibina. |
