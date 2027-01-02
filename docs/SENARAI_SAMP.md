# SENARAI SA-MP: semua item ikut fasa (MALAYCITY Engine)

Senarai kerja SA-MP client, satu baris setiap item. Pelan + sebab susunan: `docs/SAMP_FASA.md`. Peraturan:
`docs/PELAN_FASA.md` ("Peraturan SA-MP", "Peraturan semua platform"). Sumber item: `SENARAI_SAMP.md` lama
(MALAYCITY_FULL, baca sahaja) bahagian A (RPC server → client), B (RPC client → server), C (paket sync), D (sistem),
F (MALAYCITY), dan `OPENMP_DOCS.md` (arahan client, `sa-mp.cfg`). Bahagian E (alamat/offset) tak dipakai: kita
panggil fungsi GTA ikut nama dari source, tiada hook.

**Status:** `belum` · `siap` (kod siap + build CI lulus, belum diuji user) · `diuji` (user uji di telefon dan kata OK) ·
`tak berkenaan`. Lajur platform: iOS, Android 32-bit (armeabi-v7a), Android 64-bit (arm64-v8a), PC. Kod SA-MP sama
untuk semua platform; Android dan PC jadi `siap` bila build F5/F6 ada.

**Tick `diuji` hanya selepas user uji dan kata OK.** Satu fasa = satu batch: panduan uji (`source/samp/test/`) + skrip
PAWN bila ada server.

## SAMBUNG DI SINI

- **Sync dua skrin (2 Jan 2027)**: apa yang seorang buat dan orang lain nampak ada senarainya sendiri: `docs/SYNC_SENARAI.md` (177 situasi, `tools/gta_harness/two_phones`).
- **PC (F6 P7, 2 Jan 2027)**: lajur PC ditukar `belum` -> `siap` untuk setiap baris yang Android dah `siap`: kod yang sama, dan S3 - S20 dijalankan dengan skrip PAWN yang sama dalam
  game penuh di Windows 11 sebenar (`tools/pc/final.py`). Butang sentuh di PC = kekunci (`source/controls/README.md`). `diuji` hanya bila dia uji di PC sebenar.
- **PC (F6 P2, 31 Dis 2026)**: kekunci dan tetikus macam SA-MP PC, disemak lawan server open.mp di Windows sebenar (`mc_keys.pwn`): semua kekunci `GetPlayerKeys` dan
  `OnPlayerKeyStateChange` selagi ditahan, naik / turun kenderaan, senjata, jetpack, payung terjun, tembak dari tingkap. Lajur PC masih `belum` sampai UI (P3) dan P4 siap.
- **PC (F6 P1, 30 Dis 2026)**: kod `source/samp` yang sama kini dibina dan jalan di Windows (masuk server open.mp, pilih kelas). Lajur PC kekal `belum` sampai P3 (UI) dan P4 (kekunci, tetikus,
  dialog) siap, sebab pemain belum boleh spawn di PC.
- **Android 32-bit + 64-bit (F5, 27 Dis 2026)**: lajur Android ditukar `belum` -> `siap` untuk setiap baris yang iOS dah `siap`: kod `source/samp` yang sama, kini
  dibina dan dimainkan dalam emulator setiap ABI (`tools/android_screen_check`). `diuji` hanya bila user uji di telefon Android.
- **16 Dis 2026 semakan liputan**: semua 154 RPC + 12 paket dalam open.mp `Shared/NetCode` (166 id) ada baris dalam
  senarai ni, kecuali 181 RequestDFF / 182 RequestTXD / 184 FinishDownload (+ 179 / 183 / 185, muat turun model kustom
  0.3.DL): "Tak berkenaan" sebab server MALAYCITY 0.3.7. Kalau server pakai open.mp + model kustom, tambah fasa 0.3.DL.
- **Uji telefon 2 (24 Dis pagi)**: build 162 gambar keluar, 60 FPS, tiada crash. Permintaan user 04:27 siap semua (CI 66cdfdd, build 169, pintu #151-#156):
  warna radar, app di latar belakang, fungsi khas kenderaan macam PC, pemain lain tepat di tempatnya. Senarai `docs/SAMP_TERTINGGAL.md` J, apa nak cuba
  `source/samp/test/UJIAN_AKHIR.md` "Pusingan 3". Tunggu jawapan user.
- **Uji telefon 1 (23-24 Dis malam)**: server UIF, build 154: sambungan, chat, kill feed jalan; 2 crash + skrin hitam dibaiki (`e4f971c`, pintu
  #149 + #150), layout semua UI + butang GTA pada 31 saiz skrin. `source/samp/test/UJIAN_AKHIR.md` jadual keputusan.
- **Pengesan crash (16 Dis)**: `crash.txt` (iOS) dengan nama fungsi + konteks SA-MP, `source/samp/test/CRASH_PANDUAN.md`.
- **S8e keretapi (17 Dis pagi) siap, CI 5482b91 lulus** (`S8_PANDUAN.md` bahagian S8e, `/s8e`): S8 habis. Seterusnya
  **S9 senjata + mati** (`docs/SAMP_FASA.md`).
- **S9a (CI f93011c) + S9b peluru + rosak + friendly fire (17 Dis pagi, CI bae5098) siap** (`S9_PANDUAN.md`, `/s9a`,
  `/s9b`; pintu #37-#39). Seterusnya **S9c kill feed** (RPC 55, UI baru: demo gambar dulu, user pilih).
- **Semakan semula S0-S9b lawan SA-MP ori (17 Dis 11:13, permintaan user)**: protokol lengkap; yang tertinggal (pemain
  lain menyerang kita, tetapan server, visual kecil) disenarai dalam **`docs/SAMP_TERTINGGAL.md`** dengan batch baru
  S9d / S9e / S9f lepas S9c (kini S9d-S9g: S9d asal dipecah dua). Baris baru ditambah dalam S9, S19, S20 di bawah.
- **S9c kill feed (17 Dis tengah hari) siap, CI 5850b98 lulus** (`S9_PANDUAN.md` bahagian S9c, `/s9c`): user pilih **gaya A
  tanpa notifikasi pulau atas**; RPC 55 (+ ToPlayer, baris kosong), fon `gtaweap3.ttf` dari data
  (`samp/fonts/gtaweap3.ttf`, ada dalam hosting sejak 27 Dis). Seterusnya **S9d** (`docs/SAMP_TERTINGGAL.md`).
- **S9d tumbukan + drive-by pemandu pemain lain (17 Dis petang) siap, CI 1464d3b lulus** (`S9_PANDUAN.md` bahagian S9d,
  `/s9d`; tiada pintu baru): A1 + A2 dari `SAMP_TERTINGGAL.md`. S9d asal (A1-A4) dipecah dua (kerja separuh-separuh):
  seterusnya **S9e** = A3 tembakan semula macam PC + A4 lagcomp mati, kemudian S9f (A5, A6, C4), S9g (B1-B4, A7).
- **S9e peluru pemain lain = peluru GTA sebenar (17 Dis petang) siap, CI d859c66 lulus** (`S9_PANDUAN.md` bahagian S9e,
  `/s9e`; pintu #40 `CWeapon::FireInstantHit`): A3 (206 dimain semula dari ped penembak, garis macam hook lagcomp PC) +
  A4 (lag compensation 0 = tembakan S5c / S8d jadi peluru GTA). Seterusnya **S9f** (A5 projektil, A6 senjata kenderaan,
  C4), kemudian S9g (B1-B4, A7).
- **S9f projektil + senjata kawasan pemain lain (17 Dis petang) siap, CI affe89e lulus** (`S9_PANDUAN.md` bahagian S9f,
  `/s9f`, NPC `mc_arms.rec`; pintu #41 `CWorld::UseDetonator`): A5. S9f asal dipecah dua (kerja separuh-separuh):
  seterusnya **S9g** = A6 senjata kenderaan pemain lain + C4, kemudian **S9h** = B1-B4 tetapan server + A7 carjack.
- **S9g senjata kenderaan udara pemain lain (17 Dis petang) siap, lulus CI** (`S9_PANDUAN.md` bahagian S9g, `/s9g`;
  tiada pintu baru): S9g asal (A6 + C4) dipecah dua. Seterusnya **S9h** = turret Rhino + pancutan air bomba / SWAT,
  kemudian **S9i** = C4 (payung terjun, muncung Hydra, nitro, hidraulik), **S9j** = B1-B4 + A7.
- **S9h turret pemain lain (17 Dis petang) siap, lulus CI** (`S9_PANDUAN.md` bahagian S9h, `/s9h`; tiada pintu baru):
  meriam Rhino + air bomba / SWAT ikut kekunci 200, turret ikut depan kamera aim 203 (mod 18); aim sendiri setiap
  kitaran sync 200 dalam kenderaan turret. Seterusnya **S9i** = C4, kemudian **S9j** = B1-B4 + A7.
- **S9i payung terjun, muncung Hydra, nitro pemain lain (17 Dis malam) siap, CI e0a80c7 lulus** (`S9_PANDUAN.md`
  bahagian S9i, `/s9i`, NPC `mc_para.rec`; tiada pintu baru): objek payung 3131 + animasi objek ikut animasi PARACHUTE
  dia (port R5), sudut muncung Hydra u32 dalam 200 (hantar + pakai), nitro GTA ikut KEY_FIRE dia + butang nitro telefon =
  KEY_FIRE. C4 dipecah dua (kerja separuh-separuh): seterusnya **S9j** = hidraulik pemain lain, kemudian **S9k** =
  B1-B4 + A7.
- **S9j hidraulik pemain lain (17 Dis malam) siap, CI ed20d46 lulus** (`S9_PANDUAN.md` bahagian S9j, `/s9j`, NPC
  `mc_low.rec`; jambatan baru `hydraulics_gta.cpp`, tiada pintu baru): `HydraulicControl` GTA setiap frame lewat cabang
  kereta misi dengan kekunci 200 dia (hon = naik / turun, KEY_ANALOG_* = roda), butang hidraulik kau = KEY_ANALOG_*.
  Seterusnya **S9k** = B1-B4 + A7.
- **S9k tetapan server + carjack (17 Dis malam) siap, CI 883c1c5 lulus** (`S9_PANDUAN.md` bahagian S9k, `/s9k`; jambatan
  baru `server_settings_gta.cpp`, tiada pintu baru): B1 nama kawasan ikut InitGame 1 s lepas spawn, B2 tiada kesan dalam
  SA-MP 0.3.7 (tiada kerja), B3 penanda masuk / keluar dimatikan, B4 bonus stunt = global $709 skrip SA-MP, A7 kita
  dirampas = keluar 1 m atas + "Car jacked!". **S9 habis.** Seterusnya **S10** dialog + senarai pemain.
- **S10 dialog + senarai pemain (17 Dis malam) siap, CI 11c71b8** (`source/samp/test/S10_PANDUAN.md`, `/s10`; teras baru
  `dialogs.cpp`, tiada jambatan / pintu baru): UI gaya B "bingkai launcher" pilihan user (demo `tools/demo/demo_dialog.py`),
  RPC 61 6 gaya + sorok (id -1), RPC 62 jawapan macam client SA-MP (teks item tanpa kod warna, lajur pertama, tajuk
  TABLIST_HEADERS bukan item, input maks 128, kata laluan tak dilog), RPC 23 ketik pemain (sumber 0); senarai pemain
  tanpa NPC (R5); user: butang tetapan game / HUD / suara dibuang, pulau tiada bilangan pemain. Seterusnya **S11**
  TextDraw + teks skrin.
- **S11a GameText, masa, jam HUD, cuaca, skrin lebar (18 Dis pagi) siap, CI 5ed44d8** (`source/samp/test/S11_PANDUAN.md`,
  `/s11a`; teras baru `world.cpp` + `gta_text.cpp`, jambatan baru `world_gta.cpp`, pintu #42 jam HUD): RPC 73 (teks
  0-200, gaya 0-7, CLEAR_PRINTS + AddBigMessage macam R5, dibersih macam client lama), 29, 30 (jam HUD tersorok bila
  tersambung sampai server hidupkan, macam SA-MP), 152 (jam mati = terus, jam hidup = beransur), 111. S11 dipecah tiga:
  seterusnya **S11b** TextDraw papar / sorok / tukar teks (134, 135, 105), kemudian **S11c** pilih + klik (83) + model
  preview.
- **S11b TextDraw papar / sorok / tukar teks (18 Dis) siap, CI 60091cc** (`source/samp/test/S11_PANDUAN.md` bahagian S11b,
  `/s11b`; teras baru `textdraws.cpp`, jambatan baru `textdraw_gta.cpp` dalam pintu 2D #2, tiada pintu baru): 2304 slot
  (pemain id + 2048), format open.mp NetCode, teks 800+ kosong (R5), fon 0-3 CFont macam R5 (skala lebar + tinggi
  berasingan), kotak, garis / bayang, sprite fon 4 dari pangkalan tekstur mudah alih, papan skor dibuka = tersorok.
  Seterusnya **S11c** pilih + klik (83, butang ESC: demo UI dulu) + model preview fon 5.
- **S11c pilih + klik TextDraw (18 Dis) siap, CI f36e234** (`source/samp/test/S11_PANDUAN.md` bahagian S11c, `/s11c`; UI gaya C2
  pilihan user dari demo A-E: tiada notis, ESC dalam panel kekunci selepas TAB masa mod pilih sahaja): RPC 83 dua arah
  macam R5 (hover semua textdraw di bawah jari, klik = id terbesar, kotak boleh pilih R5, CancelSelectTextDraw = client
  balas 65535), HUD + kawalan + butang sentuh GTA disorok lewat bit sendiri `DisablePlayerControls` (beku server tak
  terusik), lapisan sentuh mcui `#tds` (native modal), ketik teks chat masih buka bar chat. Bug app lama tak disalin:
  ESC luar mod pilih (65535 palsu), hover basi. Model preview fon 5 dipindah ke **S11d** (seterusnya).
- **S11d model preview fon 5 (18 Dis petang) siap, CI 51ac8d2** (`source/samp/test/S11_PANDUAN.md` bahagian S11d, `/s11d`; tiada UI
  baru): teras `textdraw_preview_plan` = pemetaan R5 Native0B30A0 (ped / 400-611 / 321-373 + 615+, 570 → 538, 569 → 537,
  tiada maklumat atau 1373 / 3118 / 3552 / 3553 → 18631), tukar teks fon 5 tak lukis semula (R5 SetText); jambatan baru
  `model_preview_gta.cpp` (babak R5 CModelPreview: kamera RW (0, 0, 50), cahaya ambien putih, ped / kenderaan GTA
  sementara + RenderOneNonRoad, objek CreateInstance; sasaran GL RGB565 ditukar RGBA8888 berkongsi satu penimbal
  kedalaman = latar telus macam PC), `textdraw_gta.cpp` (pintu #1: 4 gambar setiap frame, had 100, gagal sementara
  dicuba lagi ~2 s; dilukis macam sprite v terbalik). Tiada pintu baru. **S11 habis.** Seterusnya **S12** objek.
- **S12a objek server (18 Dis petang) siap, CI dfad9de** (`source/samp/test/S12_PANDUAN.md` bahagian S12a, `/s12a`; teras baru
  `objects.cpp`, jambatan baru `object_gta.cpp`, pintu #23 dibesarkan + pintu baru #43): RPC 44 (tiada maklumat model /
  model ped / kenderaan = tanda soal 18631), 45, 46, 47, 99 (garis lurus ikut laju, putaran slerp ikut jarak, henti dulu
  + kedudukan semasa server macam client lama), 122; objek dicipta macam badan CREATE_OBJECT (tanpa ClearSpace, model
  distream GTA); had game macam R5 (objek 3000, matriks 6000, kenderaan 710, ped 240 ...). Seterusnya **S12b** bahan +
  teks bahan (84), RemoveBuilding (43), objek dilekat (CreateObject, 75, 113), surfing objek, jarak lukis + NoCameraCol.
- **S12b objek dilekat + surfing objek (18 Dis malam) siap, CI 9dbd55e** (`source/samp/test/S12_PANDUAN.md` bahagian S12b,
  `/s12b`; tiada pintu baru): CreateObject dilekat ke kenderaan / objek + AttachObjectToPlayer 75 = badan arahan skrip
  ATTACH_OBJECT_TO_CAR / _OBJECT / _CHAR (CPhysical::AttachEntityToEntity), dilekat setiap frame bila sasaran ada (R5);
  surfing objek bergerak / dilekat ke kenderaan (sync on-foot id 2000 + objek, pemain lain diletak atas objek). S12
  dipecah lagi: seterusnya **S12c** objek pada tulang pemain (113), kemudian **S12d** bahan + teks bahan (84),
  RemoveBuilding (43), jarak lukis + NoCameraCol.
- **S12c objek pada tulang pemain (18 Dis malam) siap, CI f4bd2a7** (`source/samp/test/S12_PANDUAN.md` bahagian S12c,
  `/s12c`; teras baru `player_objects.cpp`, jambatan baru `player_object_gta.cpp`, pintu baru #44): RPC 113, 10 slot
  pemain sendiri + dalam strim, tulang SA-MP 1-18 (luar = abai, objek lama kekal), objek diletak setiap frame di matriks
  tulang lepas CRenderer::PreRender (offset, RwMatrixRotate X / Y / Z PRECONCAT, skala) macam client lama. Seterusnya
  **S12d** bahan + teks bahan (84; warna bahan objek tulang juga), RemoveBuilding (43), jarak lukis + NoCameraCol.
- **S12d bahan objek tekstur + warna (18 Dis malam) siap, CI 458754f** (`source/samp/test/S12_PANDUAN.md` bahagian S12d,
  `/s12d`; jambatan baru `material_gta.cpp`, pintu baru #45 dalam CObject::Render): bahan jenis 1 dalam CreateObject +
  RPC 84 (u16 model, txd, tekstur, warna ABGR; `"none"` = tekstur asal, warna sahaja; nama >= 32 aksara abai), tekstur
  dicari dalam pangkalan tekstur mudah alih (tiada = tekstur asal + log), ditukar sebelum objek dilukis + dipulihkan
  lepas (macam hook render client lama, tanpa hook); warna objek tulang S12c pada bahan 0 + 1. Teks bahan (jenis 2)
  dibaca + dilog sahaja. open.mp hantar bahan objek global sebagai CreateObject semula, objek pemain guna RPC 84. S12
  dipecah lagi: seterusnya **S12e** teks bahan (tekstur teks dijana), kemudian **S12f** RemoveBuilding (43), jarak lukis
  + NoCameraCol (169).
- **S12e teks bahan objek (18 Dis malam) siap, CI 001dd04** (`source/samp/test/S12_PANDUAN.md` bahagian S12e, `/s12e`; teras
  baru `material_text.cpp`, tiada pintu baru): RPC 84 jenis 2 + teks dalam CreateObject dilukis jadi gambar RGBA macam
  client lama (jadual saiz bahan, saiz fon x 0.75 (semakan 22 Dis: kini saiz penuh macam PC), kiri = atas kiri, tengah = tengah-tengah, kanan = atas kanan, kod
  warna {RRGGBB}, baris baru, tab, cp1252), fon ikut nama: fail fon Windows dalam `SAMP/fonts/` data dulu, lain fon
  Liberation dalam app (Sans / Serif / Mono, tebal), fon simbol tiada = latar sahaja; 2 sebingkai, teks sama = satu
  tekstur dikongsi. Seterusnya **S12f** RemoveBuilding (43), jarak lukis + NoCameraCol (169).
- **S12f RemoveBuilding + jarak lukis + kamera tembus (19 Dis pagi) siap, CI 37d406c** (`source/samp/test/S12_PANDUAN.md`
  bahagian S12f, `/s12f`; teras baru `buildings.cpp`, jambatan baru `building_gta.cpp`, pintu baru #46 hujung
  CGame::Process, #47 CRenderer::SetupEntityVisibility, #48 CVisibilityPlugins::RenderEntity): senarai macam client lama
  (jejari salah abai, entri sama sekali, had 1000; kekal bila gmx, dipulihkan bila putus), bangunan / dummy / objek peta
  disorok dengan bendera GTA sendiri (tak nampak + tiada perlanggaran, yang distream kemudian pun), occluder 500 m; jarak
  lukis = jarak model ditukar sementara masa objek tu diproses; kamera tembus = salinan CObjectInfo objek (bait CreateObject
  + RPC 169). **S12 habis.** Seterusnya **S13** edit objek (27, 117, 116, 28; UI baru: demo gambar dulu, user pilih).
- **S13 edit objek (22 Dis petang) siap, CI 506f63c** (`source/samp/test/S13_PANDUAN.md`, `/s13`; teras baru `object_edit.cpp`
  + `gizmo.cpp`, jambatan baru `object_edit_gta.cpp`, pintu baru #49 dalam CTouchInterface::Clear): user pilih gaya A
  (pemegang X / Y / Z pada objek + bar bawah macam app lama). Pilih objek dengan ketikan (kolisi GTA, kemudian kotak objek
  di skrin), edit objek dunia / objek pemain (RPC 117: kemas kini 4 kali sesaat, simpan, batal), edit objek pada badan
  (RPC 116, skala juga), CancelEdit; gema kedudukan sendiri dari server diabai supaya objek tak tersentak. **S13 habis.**
  Seterusnya **S14** pickup + checkpoint + peta (95, 63, 131, 107, 37, 38, 39, 56, 144, 119).
- **S14 pickup + checkpoint + peta (22 Dis petang) siap, CI 5912654** (`source/samp/test/S14_PANDUAN.md`, `/s14`; teras baru
  `pickups.cpp` + `map_markers.cpp`, jambatan baru `pickup_gta.cpp` + `map_marker_gta.cpp`, pintu baru #50 CPickup::Update,
  #51 PlaceRedMarker, #52 + #53 Interior_c): pickup GTA sebenar macam PC (senjata / nyawa / armor diberi GTA, jenis 14
  kenderaan, 131 terus + setiap 2.1 s), silinder + checkpoint lumba GTA dengan petak merah radar, 100 ikon peta (4 gaya,
  warna jenis 0, ikon yang crash jadi ikon duit), klik peta jeda -> 119. Tiada UI baru. **S14 habis.** Dijumpa: benda
  single player GTA (hadiah kereta, kereta parkir, orang dalam bangunan, ...) belum dimatikan dalam mod SA-MP,
  `docs/SAMP_TERTINGGAL.md` bahagian F = cadangan batch **S14d** sebelum **S15** gang zone + label 3D (108, 120, 121, 85, 36, 58, 17).
- **S14d dunia SA-MP bersih + semakan semula S0–S14 (23 Dis pagi) siap, CI 8c87988** (`source/samp/test/S14D_SEMAKAN_PANDUAN.md`,
  `docs/AUDIT_S0_S14.md`; permintaan user "check semua balik dari awal ... fix semua"): 15 fungsi GTA seorang pemain
  dimatikan (pintu #54-#68) dan lebih 100 masalah dibaiki (pintu #69-#137). Paling besar: tembak orang lain tak pernah
  hantar `OnPlayerGiveDamage`, nyawa penuh 125, kenderaan jatuh sebelum tanah dimuat, enjin mati masih boleh dipandu,
  kapal terbang / bot pemain lain tanpa enjin, pemain lain mati lemas dan tak boleh panjat, menembak semasa isi semula, berjalan sambil bidik mustahil di 60 FPS, had memori / senarai lukis yang
  buat crash di peta server padat, cuaca 23-255, bahan model 0, saiz teks bahan. **S14 habis.** Seterusnya **S15** gang
  zone + label 3D (108, 120, 121, 85, 36, 58, 17).
- **S15 zon geng + label 3D + sempadan dunia (23 Dis pagi) siap, CI b662f9e** (`source/samp/test/S15_PANDUAN.md`, `/s15`; teras baru
  `gang_zones.cpp` + `labels.cpp` + `world_bounds.cpp`, jambatan baru `gang_zone_gta.cpp` + `world_bounds_gta.cpp`, label dilukis
  `nametags_gta.cpp`, pintu baru #138 CRadar::DrawRadarGangOverlay): zon di radar + peta jeda dengan pemotongan sendiri (tepat
  walaupun radar berpusing), kelip serentak 0.5 saat; label dunia / kepala pemain / kenderaan / label pemain dengan jarak,
  garis pandang, kod warna, banyak baris; sempadan: melompat balik ke dalam macam PC, kereta ditolak balik. Lukisan teks 3.5 kali
  lebih ringan (garis hitam siap dalam atlas fon). Tiada UI baru. **S15 habis.**
- **S16 kamera + spectate (23 Dis pagi) siap, CI f3ec07b** (`source/samp/test/S16_PANDUAN.md`, `/s16`; teras baru `camera.cpp` +
  `spectate.cpp` + `camera_target.cpp`, jambatan baru `camera_gta.cpp` + `spectate_gta.cpp`, pintu baru #139 CCamera::Process + #140
  CCam::Process_FollowPed_SA): kamera meluncur, kamera ikut objek, menonton pemain (biasa / tetap / sisi) dan kenderaan, sync
  penonton dengan butang telefon, berhenti menonton = spawn atau pilih kelas, sasaran kamera. Tiada UI baru. **S16 habis.**
- **S17 bunyi + lain (23 Dis petang) siap, CI 3707056** (`source/samp/test/S17_PANDUAN.md`, `/s17`, `/s17radio`; teras baru `sounds.cpp`,
  `audio_stream.cpp`, `http_stream.cpp`, `audio_decoder.cpp`, jambatan baru `sound_gta.cpp` + `audio_out.cpp`, pustaka `dr_mp3` +
  `libogg` / `libvorbis`, pintu baru #141 sampai #144): bunyi GTA dari server, radio polis, nama kedai, lagu + radio internet
  (MP3 / OGG / WAV, Shoutcast / Icecast, senarai main, sambung semula sendiri) ikut slider radio GTA. Tajuk lagu = pulau
  notifikasi sedia ada, tiada UI baru. **S17 habis.** Fail `audio/SFX/SCRIPT.osw` tiada dalam data launcher: bunyi 2000 ke atas +
  radio polis senyap sampai fail tu ditambah ke hosting.
- **S18 aktor + menu server (23 Dis petang) siap, CI 88a4f9b** (`source/samp/test/S18_PANDUAN.md`, `/s18`; teras baru `actors.cpp` +
  `menus.cpp`, jambatan baru `actor_gta.cpp`, mcui `#mn`, pintu baru #145 CPed::IsPointerValid): orang yang server letak (berdiri,
  animasi, kebal, ditembak = `OnPlayerGiveDamageActor`, mati, tak jatuh tembus lantai yang belum dimuat) dan menu server gaya B
  pilihan user (ketik = tanda, ketik lagi / SELECT = pilih, EXIT = keluar; joystick + kamera bebas semasa menu terbuka). **S18 habis.**
- **S19 arahan client + ikon AFK + chatlog + lagu https + peluru objek (23 Dis malam) siap, CI 13cbd0c** (`source/samp/test/S19_PANDUAN.md`,
  `/s19`, `/s19radio`; teras baru `client_commands.cpp`, `client_settings.cpp`, `chat_log.cpp`, `debug_text.cpp`; pustaka baru
  `source/samp/vendor/mbedtls`; tiada pintu baru): ikon jeda gaya B pilihan user di kiri nama pemain yang berhenti hantar sync, arahan
  client PC yang tinggal, `SAMP/chatlog.txt`, lagu + radio `https://` dengan sijil disemak, tembakan kita yang kena objek server.
  **S19 habis.**
- **S20 tetapan `sa-mp.cfg` + had FPS + `/f4` + tab SA-MP launcher (23 Dis malam) siap, CI 479c082** (`source/samp/test/S20_PANDUAN.md`, `/s20`; teras
  baru `config_file.cpp`, `frame_limit.cpp`; pintu baru #146 sampai #148; launcher `samp_settings.js`): tetapan kekal lepas app ditutup, 60 FPS (120
  kalau skrin sokong) ganti had 30 FPS GTA mobile, alamat server awam. **S20 habis, SA-MP asli S0 sampai S20 habis.** Seterusnya **uji
  telefon sekali** di server awam (`source/samp/test/UJIAN_AKHIR.md`), kemudian M1.

- **S0 Asas: diuji iPhone 9 Dis 16:11 (ON) + 16:13 (OFF), lulus** (`source/samp/test/S0_PANDUAN.md` "Keputusan uji").
  Uji 1 (14:36) crash muat `SAMP/peds.ide` → had stor model. Uji 2 jumpa dua perkara, dibaiki, tunggu uji bersama build
  seterusnya: kad mcui bertindih menu jeda/peta GTA, dan mod SA-MP guna cache `MINFO.BIN`/`CINFO.BIN` mod OFF.
- Seterusnya: **S1 Sambung** (RakNet, ClientJoin, InitGame). Perlu server ujian (soalan kepada user: server ujian
  sendiri atau bawa M1 CEF naik lepas S4).
- **S1 uji 1 (9 Dis 23:15, 23:16)**: server samp-server 0.3.7-R2 di laptop (hotspot iPhone 172.20.10.x). SA-MP ON crash
  0x0 masa muat kolisi (pool ColModel 10150 penuh, cache CINFO SA-MP belum ada) sebelum sampai rangkaian → pintu #23
  pool ColModel 50000. **Uji 2 (10 Dis 08:52 + 08:54, tanpa laptop): tiada crash**, SA-MP ON masuk dunia, cache
  kolisi SA-MP dibina sekali (muat 9.6 s → 4.4 s), sorok mcui dalam menu, Start Game + simpanan jeda dihalang, kad
  "tiada WiFi" betul. Sambungan ke server belum diuji (user di luar; uji laptop kemudian). CI `SA-MP test` (open.mp
  Linux + `samp_test`) uji protokol S1 tanpa telefon: **LULUS 10 Dis 09:05** (run 48445231222): kunci auth, ClientJoin,
  InitGame, ClientCheck (server terima jawapan), skor 77, WorldTime 21, join/quit pemain lain, gmx + InitGame semula.
  Seterusnya: uji iPhone + laptop (cari server WiFi), dan **S2 Spawn**: demo skrin pilih kelas A/B dihantar, tunggu
  pilihan user (`tools/demo/demo_spawn.html`).
- **S2 Spawn: kod siap 10 Dis 2026 (14:10), CI lulus, tunggu uji iPhone.** User pilih skrin A2 gaya launcher (pulau
  kelas + butang `<` `SPAWN` `>`), dibuat sama tepat (`tools/demo/check_spawn.py`). Skop ditambah: kamera 157/158/162
  (dari S16) dan mati asas 53 (dari S9: open.mp tak jawab RequestClass/RequestSpawn bila pemain spawn dan belum mati).
  CI Test_C (bot) lalui semua: pilih 3 kelas, spawn ditolak, spawn, langkah 1-14, SpawnPlayer, mati + spawn semula,
  ForceClassSelection + pilih kelas semula. Uji seterusnya: iPhone + laptop samp-server 0.3.7-R2 ikut
  `source/samp/test/S2_PANDUAN.md` (sekali uji S1).
- **S3 Jalan kaki + pemain lain: kod siap 13 Dis 2026, CI lulus, tunggu uji iPhone** (`source/samp/test/S3_PANDUAN.md`,
  NPC `MC_Walker` di laptop). Pemain lain = ped skrip GTA (CCivilianPed MISSION_CHAR, kalis cedera) digerak task
  `CTaskSimpleGoToPoint` ikut sync 207, tiada hook, tiada pintu baru; pintu `CWorld::Players` → 1004 **tak perlu**
  (ped pemain lain bukan CPlayerPed; dikaji semula di S5/S9 kalau aim/senjata pemain lain perlukan). RPC 48 tak
  berkenaan untuk 0.3.7 (server tak hantar). **Nametag gaya B** (user pilih 13 Dis 12:15): kod siap, semak lawan
  demo Chrome lulus (`tools/nametag_check`), build iOS lulus (c4a3c74). User boleh uji S1 + S2 + S3 sekali
  (`S3_PANDUAN.md` bahagian "Uji S1 + S2 + S3 sekali").
- **S4 Chat: kod siap 13 Dis 2026 (malam), CI a6d583a lulus, tunggu uji iPhone** (`source/samp/test/S4_PANDUAN.md`). User pilih log
  chat **gaya A** (SA-MP asal, 20:33): mcui `#ch` (teks tebal bergaris hitam, 9 baris, kiri atas bawah pulau, ketik =
  buka bar chat), sama tepat dengan demo (`tools/demo/check_chat.py`). Teras `source/samp/core/chat.cpp` (93, 101 dua
  arah, 50, 59, paket 201 /rcon, arahan client /q /quit /save /savepos /rs /interior, cp1252 ⇄ UTF-8), gelembung
  chat atas nametag (`bubble_layout`, disemak lawan demo `tools/nametag_check/check_bubble.py`), papan kekunci iPhone
  (`MCUiOverlay.swift`). Tiada pintu baru. "50 PlayerCommandMessage server → client" dalam senarai lama dibuang: 50
  hanya client → server. Boleh uji S1 + S2 + S3 + S4 sekali.
- **S5 Sync pemain penuh: dibahagi 3 batch** (13 Dis 20:59, user "langkah seterusnya"): **S5a keadaan pemain**
  (wang 18/20, wanted 133, mabuk 35, graviti 146, laju 90, skil 34, gaya lawan 89, animasi 86/87) **kod siap 13 Dis,
  CI 46258ee lulus, tunggu uji** (`source/samp/test/S5_PANDUAN.md`, `/s5`); **S5b special action kod siap 13 Dis (malam),
  CI c84f16b lulus, tunggu uji** (`S5_PANDUAN.md` bahagian S5b, `/s5b`): 88 + lapor dalam sync 207 (susunan R5) + animasi
  u32 jadual 1811 + pemain lain ikut sync, panel kekunci gaya C13 app lama (user pilih 13 Dis), pintu #27 + #28;
  **S5c aim + senjata kod siap 14 Dis (pagi), CI ba202f0 lulus, tunggu uji** (`S5_PANDUAN.md` bahagian S5c, `/s5c`): RPC 22 / 21 /
  67 / 145 dipindah dari S9 (aim perlu senjata untuk diuji), paket 203 + 204 hantar, 203 terima, kekunci bidik + tembak
  dalam 207, pemain lain: senjata di tangan + bidik (task `CTaskSimpleUseGun` macam AI GTA, strafe) + tembakan visual
  (0 peluru dalam game kita; peluru + damage = S9 bullet sync 206). Tiada pintu baru, tiada UI baru. Pintu baru S5a:
  #24 (bintang wanted HUD), #25 + #26 (graviti, pintu data).
- **S6 Kenderaan 1: dibahagi 2 batch** (14 Dis 11:37, user "nanti aku test, langkah seterusnya"). **S6a kenderaan +
  pemain sendiri kod siap 14 Dis (tengah hari), CI 12231ca lulus, tunggu uji** (`source/samp/test/S6_PANDUAN.md`, `/s6`): StreamIn/Out 164/165
  (kenderaan dicipta sendiri macam CREATE_CAR tanpa letak atas jalan; warna 128-255, keretapi, kerosakan, komponen =
  S7/S8), naik / keluar sendiri = RPC 26 / 154 ke server, sync pemandu 200 + penumpang 211, RPC 159 / 160 / 147 / 91 /
  70 / 71 (RemovePlayerFromVehicle tanpa RPC 154 macam SA-MP PC), pemain sendiri keluar serta-merta bila SetPlayerPos /
  SpawnPlayer / ClearAnimations dalam kenderaan. Teras `vehicles.cpp`, jambatan `vehicle_gta.cpp`; tiada pintu / UI
  baru. **S6b pemain lain dalam kenderaan kod siap 14 Dis (petang), CI e18d1bc lulus, tunggu uji** (`S6_PANDUAN.md` bahagian S6b,
  `/s6b`): terima 200 (ped duduk pemandu, kenderaan ikut sync macam client R5: laju + tolakan ke kedudukan / lompat bila
  jauh, putaran dilicinkan, pedal + stereng dari kekunci dengan status main semula GTA, nyawa kenderaan, hon, siren,
  condong motosikal; heli / kapal terbang / bot dipegang ikut ramalan) + 211 (kerusi penumpang), 207 = keluar terus,
  RPC 26 / 154 dari server = animasi naik / keluar GTA. Teras `vehicles.cpp`, jambatan baru `remote_vehicle_gta.cpp`;
  tiada pintu / UI baru. NPC laptop: rakaman pemandu `mc_drive.rec` (NPC tiada sync penumpang / RPC 26 / 154: perlu
  peranti kedua). **S6c butang G kod siap 14 Dis 17:30, CI 62c749c lulus, tunggu uji** (`S6_PANDUAN.md` bahagian S6c, `/s6c`): user pilih
  demo 3b1 hidup (14 Dis 16:50, `tools/demo/demo_g_live.html`): titik pintu kenderaan terdekat 8-15 m, panel kerusi
  < 8 m (nama GXT, kerusi kosong, Driver seat + Passenger seat dengan ikon user), ketik = task naik GTA client R5
  (3 s), RPC 26 dari laluan S6a. **31 Dis: panel dibuang**, penumpang = satu butang ikon kerusi sebelah butang kereta GTA (PC: G),
  pemandu = butang kereta GTA (PC: F / ENTER). Teras `passenger_button.cpp`, jambatan `seat_gta.cpp`, mcui `#pb`; tiada pintu.
- **S7 Kenderaan 2: dibahagi 2 batch** (14 Dis 17:58, user "langkah seterusnya"; 21:42 "sambung"). **S7a keadaan
  kenderaan kod siap 14 Dis (malam), CI 92ed7ec lulus, tunggu uji** (`source/samp/test/S7_PANDUAN.md`, `/s7`): RPC 24 SetVehicleParams (+ 161
  versi lama) = enjin, lampu, penggera 20 s, kunci, bonet, but, objektif (blip + anak panah warna SA-MP 1006), siren, 4
  pintu, 4 tingkap; enjin + lampu setiap frame macam R5 (mod biasa / ManualVehicleEngineAndLights); kerosakan RPC 106
  dua arah + kerosakan StreamIn 164 (CDamageManager + SetupDamageAfterLoad, kurang rosak = Fix dulu); kenderaan bukan
  dipandu kita kebal (R5); RPC 136 bila musnah / tenggelam (sekali) + bangkai dibuang 15 s; RPC 123 plat; RPC 65
  interior. Teras baru `vehicle_state.cpp`, jambatan baru `vehicle_state_gta.cpp`; tiada pintu / UI baru. **S7b sync
  kenderaan tambahan kod siap 14 Dis (malam), CI lulus (SA-MP test 4f7654c), tunggu uji** (23:03 user "langkah seterusnya"; `S7_PANDUAN.md` bahagian
  S7b, `/s7b`): sync 209 hantar (kenderaan kosong bergerak, kita paling dekat / penumpang pertama, 100 ms, maks 3
  sebingkai) + terima (ikut, lompat > 6 / 3 m), RPC 148 / 149 (SetTowLink / BreakTowLink), treler dalam sync 200
  hantar (0 = tiada) + terima (sambung / lepas), sync 210 hantar + terima, RPC 167 + pintu #29-#32
  `mc_samp_no_collision` dalam 4 `ProcessEntityCollision`. Teras baru `vehicle_sync.cpp`, jambatan baru
  `vehicle_sync_gta.cpp`. Di luar senarai (siap dalam semakan 22 Dis): blip pudar kenderaan kosong dalam 200 m ("car scanner" app lama,
  warna 1004; risiko slot blip radar 175 penuh).
- **S8 Kenderaan 3: dibahagi 2 batch** (15 Dis 08:22, user "sambung" lepas S7b). **S8a mod kenderaan + bengkel mod kod
  siap 15 Dis, CI 2270a21 lulus, tunggu uji** (`source/samp/test/S8_PANDUAN.md`, `/s8`): StreamIn 164 warna 0-255 (bait warna + warna
  badan, macam R5 `CVehiclePool::Create` + `ScrWorldVehicleAdd`) + 14 komponen + paintjob + addsiren; RPC 96 dari server
  (paintjob, komponen dengan jadual sah open.mp, warna, pemain lain masuk / keluar bengkel = penumpang ikut interior +
  kawalan mati); RPC 57; warna server dikekalkan setiap frame kecuali dalam bengkel (R5 UpdateColor); bengkel mod =
  skrip SA-MP carmod1 09C6 -> RPC 96 keluar (OnEnterExitModShop / OnVehicleMod / OnVehiclePaintjob / OnVehicleRespray),
  09D3 hanya pemandu. Teras baru `vehicle_mods.cpp` + `vehicle_components.cpp`, jambatan baru `vehicle_mods_gta.cpp`,
  pintu #33-#36 (09C6, 09D3, warna 128-255, UsesSiren). S8b gari penumpang (15 Dis petang, ikut bajet: had mingguan 92%) siap, CI 0123112 lulus;
  S8c surfing kenderaan (16 Dis malam) siap, lulus CI tempatan; S8d drive-by penumpang (16 Dis malam) siap, CI a9ad755 lulus; S8e keretapi (17 Dis pagi) siap, CI 5482b91 lulus.

## S0 Asas, tiada server (19)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| — | Kod `source/samp/core` + `source/samp/game_mobile` dalam build | asas | diuji | siap | siap | siap |
| — | Suis SA-MP ON/OFF dalam tetapan launcher (lalai ON) | asas | diuji | siap | siap | siap |
| — | Fail `SAMP/`: main.scm, script.img, gta.dat, peds.ide, vehicles.ide, handling.cfg, weapon.dat; fail lain dari folder data dulu (macam client lama) | asas | diuji | siap | siap | siap |
| — | Arkib `texdb/SAMP.IMG` + `SAMPCOL.IMG`, pangkalan tekstur `samp` | asas | diuji | siap | siap | siap |
| — | Pintu setiap frame (`CGame::Process`) | asas | diuji | siap | siap | siap |
| — | Pintu lukis 2D (`Render2dStuff`) + teks status SA-MP | asas | diuji | siap | siap | siap |
| — | Pintu terus mula game dari menu utama | asas | diuji | siap | siap | siap |
| — | Pintu halang Start Game (menu jeda) | asas | diuji | siap | siap | siap |
| — | Pintu halang simpanan jeda (`SaveGameForPause`) | asas | diuji | siap | siap | siap |
| — | Matikan single player: 14 fungsi ikut `patches.cpp` app lama | asas | diuji (10/14; 4 kesan roda bila ada kenderaan) | siap | siap | siap |
| — | Had stor model GTA (pintu data `mc_model_limits.h`): ped 1000, atomik 20000, kenderaan 600; data `SAMP/` lebih had asal | asas | diuji | siap | siap | siap |
| — | Pool ColModel 10150 → 50000 bila SA-MP ON (pintu #23 `mc_samp_enlarge_pool`): kolisi objek SA-MP `SAMPCOL.IMG` (crash 0x0 uji 9 Dis 23:15) | asas | diuji | siap | siap | siap |
| — | Peta terbuka penuh (`CTheZones`) | asas | diuji | siap | siap | siap |
| — | Crash yang pemain SA-MP / GTA laporkan di luar + permainan rawak (pintu #157 sampai #167, nod sektor 100000, `docs/KAJIAN_BUG.md`) | asas | siap | siap | siap | siap |
| — | `ScriptCommand` lewat `CRunningScript` (tanpa alamat) | asas | diuji | siap | siap | siap |
| — | Log `[SAMP]` dalam log.txt | asas | diuji | siap | siap | siap |
| — | WebView lutsinar mcui (WKWebView) + jambatan `mcNative` / `MC.recv` | asas | diuji | siap | siap | siap |
| — | CI compile skrip PAWN jadi `.amx` | asas | siap | siap | siap | siap |
| — | Sorok lapisan mcui bila menu GTA (jeda, peta, tetapan) terbuka (`mc_ui_show`) | asas | diuji (log) | siap | siap | siap |
| — | Cache muat GTA ikut mod: SA-MP ON guna `mc_cache/samp_minfo.bin` + `samp_cinfo.bin`, cop data buang cache lapuk (`platform/shared/cache`) | asas | diuji | siap | siap | siap |

## S1 Sambung (12, + 5 asas)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 139 | PlayerInit | RPC server → client | siap | siap | siap | siap |
| 130 | ConnectionRejected (SA-MP) | RPC server → client | siap | siap | siap | siap |
| 137 | PlayerJoin | RPC server → client | siap | siap | siap | siap |
| 138 | PlayerQuit | RPC server → client | siap | siap | siap | siap |
| 40 | PlayerClose | RPC server → client | siap | siap | siap | siap |
| 60 | SendGameTimeUpdate | RPC server → client | siap | siap | siap | siap |
| 94 | SetPlayerWorldTime | RPC server → client | siap | siap | siap | siap |
| 103 | ClientCheck | RPC server → client | siap | siap | siap | siap |
| 155 | SendPlayerScoresAndPings | RPC server → client | siap | siap | siap | siap |
| 25 | ClientJoin (sambung) | RPC client → server | siap | siap | siap | siap |
| 103 | OnClientCheckResponse | RPC client → server | siap | siap | siap | siap |
| 155 | minta skor & ping | RPC client → server | siap | siap | siap | siap |
| — | RakNet edisi RakSAMP (`source/samp/vendor/raknet`) + kunci auth 0.3.7 (diuji 5 pasangan jadual server) | asas | siap | siap | siap | siap |
| — | Cari server dalam WiFi yang sama (query SA-MP unicast, `lan_search.cpp`) ganti medan host:port | asas | siap | siap | siap | siap |
| — | Sambung semula bila sambungan putus (app kembali dari latar belakang) + kad mcui / pulau / papan skor | asas | siap | siap | siap | siap |
| — | Status sambungan dalam pulau (`cst`: searching / no WiFi / allow local network / server offline / connecting / joining / connected) ganti kad tengah | asas | siap (lulus CI notis) | siap | siap | siap |
| — | Pulau notis gaya launcher (kotak sudut potong, bingkai merah, spin/dot) + semua notis English (user pilih 10 Dis) | asas | siap | siap | siap | siap |

## S2 Spawn + pemain sendiri (25)

Kod siap 10 Dis 2026 (`source/samp/core/local_player.cpp`, `source/samp/game_mobile/player_gta.cpp`, mcui `#spw`).
CI lulus 10 Dis: iOS (run 48484267691) + SA-MP test client bot Test_C (run 48484267715, semua semakan client +
server). Uji iPhone: `source/samp/test/S2_PANDUAN.md`. Pintu data `CWorld::Players` → 1004 dipindah ke S3.

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 128 | PlayerRequestClass / PlayerRequestClassResponse | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 129 | PlayerRequestSpawnResponse / ImmediatelySpawnPlayer (SpawnPlayer) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 68 | SetSpawnInfo | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 74 | ForcePlayerClassSelection (berkesan lepas mati) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 12 | SetPlayerPosition (kolisi tujuan dimuat dulu; dalam kenderaan = keluar serta-merta S6a) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 13 | SetPlayerPositionFindZ (kolisi dimuat dulu; tanah tak jumpa = z server) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 19 | SetPlayerFacingAngle | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 153 | SetPlayerSkin (pemain sendiri; pemain lain S3, lulus CI 13 Dis) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 156 | SetPlayerInterior | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 15 | TogglePlayerControllable | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 14 | SetPlayerHealth | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 66 | SetPlayerArmour | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 157 | SetPlayerCameraPosition (dari S16) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 158 | SetPlayerCameraLookAt (dari S16) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 162 | SetPlayerCameraBehindPlayer (dari S16) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 128 | OnPlayerRequestClass | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 129 | OnPlayerRequestSpawn | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 52 | OnPlayerSpawn (RequestSpawn/Spawn) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 118 | OnPlayerInteriorChange | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 53 | OnPlayerDeath asas: sebab lemas/jatuh/lain, pembunuh tiada (dari S9; pembunuh S9) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| — | Skrin muat bila tak tersambung (kamera atas LS, ped disimpan, HUD + butang kawalan sorok) | asas | siap (lulus CI) | siap | siap | siap |
| — | Skrin pilih kelas mcui A2 gaya launcher (pulau kelas + skin, butang < SPAWN >, notis Spawn denied) | asas | siap (lulus CI) | siap | siap | siap |
| — | Spawn semula lepas mati (titik hidup semula = tempat spawn) / pilih kelas semula | asas | siap (lulus CI) | siap | siap | siap |
| — | Senjata spawn (model dimuat dulu, senjata pertama dipegang) | asas | siap (lulus CI) | siap | siap | siap |
| — | UsePlayerPedAnims (InitGame jalan CJ) masa tukar skin | asas | siap (lulus CI) | siap | siap | siap |
| — | Skin 0 = CJ dengan baju asal SA-MP (dibina sekali masa game mula, `cj_gta.cpp`; J38) | asas | siap (31 Dis) | siap | siap | siap |

## S3 Jalan kaki + pemain lain (13)

Kod siap 13 Dis 2026: teras `source/samp/core/remote_players.cpp` + hantar 207/205 dalam `local_player.cpp`, jambatan
`source/samp/game_mobile/remote_gta.cpp`. CI 13 Dis: SA-MP test bot `MC_Walker` (jalan) + `Test_D` (urutan S3) lulus,
iOS build lulus. Uji iPhone: `source/samp/test/S3_PANDUAN.md`.

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 32 | PlayerStreamIn (ped pemain lain dicipta: skin, kedudukan, sudut, warna, pasukan) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 163 | PlayerStreamOut | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 11 | SetPlayerName | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 72 | SetPlayerColor (warna blip; alfa 0 = blip disorok) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 80 | ShowPlayerNameTagForPlayer (disimpan; nametag dilukis bila gaya dipilih) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 69 | SetPlayerTeam | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 48 | SetPlayerVirtualWorld (server 0.3.7 tak hantar, RPC 0.3.DL; kesan = StreamOut/In, lulus CI) | RPC server → client | tak berkenaan (0.3.7) | tak berkenaan | tak berkenaan | tak berkenaan |
| 207 | On-foot (hantar 68 bait kadar client lama; terima: ped jalan/lari/pecut ikut laju, teleport > 4 m) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| 205 | Stats (wang, mabuk) | paket sync, hantar | siap (lulus CI) | siap | siap | siap |
| 208 | Markers (blip pemain luar strim) | paket sync, terima | siap (CI: diterima) | siap | siap | siap |
| — | Ped pemain lain: ped skrip CCivilianPed (MISSION_CHAR, kalis cedera; reaksi AI bila dilanggar belum diuji), jalan CJ bila UsePlayerPedAnims | asas | siap (semak arm64 + build iOS) | siap | siap | siap |
| — | Blip radar pemain (ikut ped dalam strim, koordinat luar strim), warna + saiz SA-MP (24 Dis, CI 66cdfdd) | asas | siap (build iOS) | siap | siap | siap |
| — | Nametag gaya B atas kepala: "Nama (id)" warna pemain bergaris hitam, bar perisai + nyawa; jarak + garis pandang InitGame (fon Liberation Sans Bold + stb_truetype, `nametags.cpp` + `nametags_gta.cpp`) | asas | siap (semak lawan demo + build iOS) | siap | siap | siap |

## S4 Chat (13)

Kod siap 13 Dis 2026: teras `source/samp/core/chat.cpp`, log chat + bar mcui (`source/ui/mcui` `#ch` `#cb`), gelembung dalam
`nametags.cpp` + `game_mobile/nametags_gta.cpp`, papan kekunci `platform/ios/platform/MCUiOverlay.swift`. Uji iPhone:
`source/samp/test/S4_PANDUAN.md`. Senarai lama ada "50 PlayerCommandMessage server → client": tiada (50 client → server
sahaja, open.mp `PlayerRequestCommandMessage`), dibuang; paket 201 /rcon + UI ditambah.

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 93 | SendClientMessage (warna + `{RRGGBB}`, maks 255 huruf, cp1252) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 101 | PlayerChatMessage ("Nama: teks", nama warna pemain; warna 0 = palet lalai SA-MP ikut id) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 59 | SetPlayerChatBubble (atas nametag, jarak + masa server, < 145 huruf; ASCII sahaja buat masa ini) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 101 | OnPlayerText (chat, maks 128) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 50 | OnPlayerCommandText (arahan, maks 128) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 201 | /rcon (paket ID_RCON_COMMAND, isi tak dilog) | paket client → server | siap (lulus CI) | siap | siap | siap |
| — | /quit (/q): keluar server + tutup app | arahan client | siap (lulus CI) | siap | siap | siap |
| — | /save /savepos (savedpositions.txt dalam SAMP/, format PC) | arahan client | siap (lulus CI) | siap | siap | siap |
| — | /rs (rawpositions.txt / rawvehicles.txt) | arahan client | siap (lulus CI) | siap | siap | siap |
| — | /interior ("Current Interior: N") | arahan client | siap (lulus CI) | siap | siap | siap |
| — | Log chat gaya A mcui (9 baris, simpan 100, ketik = buka bar, skrol semasa menaip) | asas | siap (semak lawan demo) | siap | siap | siap |
| — | Bar chat mcui (sedia ada) dihubung: hantar, sejarah, cip arahan | asas | siap (lulus CI) | siap | siap | siap |
| — | Papan kekunci telefon (tinggi ke mcui, bar atas papan kekunci, WebView tak skrol) | asas | siap (lulus CI) | siap | siap | siap |

## S5 Sync pemain penuh (23)

S5a (keadaan pemain) kod siap 13 Dis 2026: teras `source/samp/core/player_state.cpp`, jambatan
`source/samp/game_mobile/state_gta.cpp` (+ animasi pemain lain `remote_gta.cpp`), pintu #24-#26. Uji:
`source/samp/test/S5_PANDUAN.md`. S5b (special action) kod siap 13 Dis 2026: teras `special_action.cpp` + `keys.cpp` +
`anim_names.cpp`, jambatan `special_gta.cpp`, pintu #27 + #28, mcui panel kekunci `#kp`. S5c (aim + senjata) kod siap
14 Dis 2026: teras `weapons.cpp`, jambatan `player_gta.cpp` (pemain sendiri) + `weapon_gta.cpp` (pemain lain), RPC 22 /
21 / 67 / 145 dari S9.

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 88 | SetPlayerSpecialAction (jetpack, angkat tangan, telefon, tari 1-4, bir / rokok / wain / sprunk, kencing, gari, angkat barang; DUCK / masuk / keluar kenderaan / duduk = lapor sahaja macam R5) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 86 | ApplyPlayerAnimation (pemain sendiri + pemain lain forcesync; pustaka dimuat dulu, had 5 s) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 87 | ClearPlayerTasks (ClearAnimations; pemain sendiri macam CPed::Teleport, dalam kenderaan = keluar serta-merta S6a) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 89 | SetPlayerFightingStyle (pemain sendiri + pemain lain + StreamIn; 4 5 6 7 15 16) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 34 | SetPlayerSkillLevel (pemain sendiri = stat GTA 69-79; pemain lain disimpan + StreamIn) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 90 | SetPlayerVelocity (ped diangkat dari tanah dulu, macam SA-MP PC) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 35 | SetPlayerDrunkLevel (turun 1 setiap frame, kesan > 2000, paket 205; kenderaan berayun = S6) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 146 | SetPlayerGravity + graviti InitGame (pintu #25 + #26) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 133 | SetPlayerWantedLevel (paparan HUD sahaja, pintu #24) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 18 | GivePlayerMoney | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 20 | ResetPlayerMoney | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 22 | GivePlayerWeapon (model dimuat, senjata terus di tangan; dari S9) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 21 | ResetPlayerWeapons (dari S9) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 67 | SetPlayerArmedWeapon (senjata yang ada sahaja, GTA tukar sendiri macam SA-MP PC; dari S9) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 145 | SetPlayerAmmo (senjata yang ada sahaja, macam client lama; dari S9) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 203 | Aim (hantar: kamera aktif, pitch, zum, aspek, keadaan senjata, kadar R5; terima: titik bidik pemain lain) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| 204 | Weapons update (13 slot yang berubah + sasaran kunci, 100 ms) | paket sync, hantar | siap (lulus CI) | siap | siap | siap |
| — | Skil senjata pemain lain (data StreamIn + RPC 34 disimpan S5a; POOR / STD / PRO pada ped, PRO = berkembar) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Senjata pemain lain: di tangan ikut sync 207, bidik (KEY_HANDBRAKE / mod kamera 203) + strafe, tembak (KEY_FIRE) = animasi + kilat + asap + bunyi + kelongsong tanpa peluru (peluru S9); kekunci bidik + tembak pemain sendiri dalam 207 | sistem | siap (lulus CI) | siap | siap | siap |
| — | Special action penuh: tari ikut kayu bedik (8 arah + pecut), F hentikan, butang tumbuk = teguk / sedut (mabuk +1250), objek di tangan, kesan air kencing, gari tangan ke belakang + had lari / lompat / tumbuk, angkat barang | sistem | siap (lulus CI) | siap | siap | siap |
| — | Special action dilapor dalam sync on-foot 207 (susunan client R5) + pemain lain ikut sync (mula / henti, jetpack dilukis, cuba semula 500 ms) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Animasi dalam sync 207 (ID jadual 1811 animasi + bendera R5, animasi asli GTA bit 15) + animasi pemain lain ikut sync (ApplyAnimation forcesync tak dimula semula) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Panel kekunci SA-MP gaya C13 app lama: ALT (KEY_WALK), F, 2, Y / N / H (kekunci tambahan bait senjata), TAB senarai pemain; tip F + tumbuk; ESC (S11) kemudian; G = panel kerusi S6c (bukan butang panel kekunci) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Gamepad: Y / N / H (kekunci tambahan), 2, G penumpang dari anak panah + R3, F = Y gamepad (`pad_keys_gta.cpp`; J41, sebahagian K6) | sistem | siap (31 Dis) | siap | siap | siap |

## S6 Kenderaan 1 (17)

S6a (kenderaan + pemain sendiri) kod siap 14 Dis 2026: teras `source/samp/core/vehicles.cpp`, jambatan
`source/samp/game_mobile/vehicle_gta.cpp` (+ `player_gta.cpp` / `state_gta.cpp`: keluar serta-merta bila SetPlayerPos /
SpawnPlayer / ClearAnimations dalam kenderaan). Uji: `source/samp/test/S6_PANDUAN.md`. S6b (pemain lain dalam kenderaan)
kod siap 14 Dis 2026: teras `vehicles.cpp` (terima 200 / 211, RPC 26 / 154, keluar bila 207), jambatan
`source/samp/game_mobile/remote_vehicle_gta.cpp`. S6c naik sebagai penumpang (butang ikon kerusi, PC: G; panel lama dibuang 31 Dis 2026): teras
`source/samp/core/passenger_button.cpp`, jambatan `source/samp/game_mobile/seat_gta.cpp`, mcui `#pb` + ikon `source/ui/mcui/i/seat.png`.

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 164 | StreamInVehicle (model, kedudukan, sudut, warna, nyawa, interior; kerosakan dipakai S7a; warna 0-255 + warna badan, komponen, paintjob, siren = S8a; keretapi = S8e: lokomotif 537 / 538 + trem 449 di landasan terdekat, 3 gerabak id + 1..3 dicipta client) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 165 | StreamOutVehicle (pemain dalam kenderaan dikeluarkan dulu) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 26 | EnterVehicle (pemain lain mula naik: task GTA lari ke pintu, buka, duduk; pemandu / penumpang pintu terdekat) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 154 | ExitVehicle (pemain lain mula keluar: TASK_LEAVE_ANY_CAR dengan animasi) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 70 | PutPlayerInVehicle (terus duduk, kerusi ikut client lama: treler tiada pemandu, kerusi berpenghuni diabaikan) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 71 | RemovePlayerFromVehicle (keluar dengan animasi, tiada RPC 154 macam SA-MP PC) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 159 | SetVehiclePosition | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 160 | SetVehicleZAngle | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 91 | SetVehicleVelocity + SetVehicleAngularVelocity (kenderaan pemain sendiri) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 147 | SetVehicleHealth | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 26 | OnPlayerEnterVehicle (task naik GTA bermula) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 154 | OnPlayerExitVehicle (task keluar GTA bermula, bukan sebab RemovePlayerFromVehicle) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 200 | In-car (pemandu): hantar (63 bait, kadar + 500 ms macam client lama) + terima S6b (ped duduk pemandu, kenderaan ikut sync R5: laju + tolakan / lompat bila jauh, putaran licin, pedal + stereng dari kekunci, nyawa, hon, siren, condong; heli / kapal terbang / bot ikut ramalan; treler = S7b) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| 211 | Passenger (penumpang): hantar (24 bait, saluran 1) + terima S6b (kerusi sync, kerusi mesti wujud + kosong, pindah kerusi = keluar dulu; drive-by + gari = S8) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| — | Animasi masuk/keluar kenderaan pemain lain (RPC 26 / 154; sync ditunggu 3 s / 2.5 s supaya animasi habis) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Pemain lain keluar terus bila sync 207 sampai semasa dalam kenderaan (kecuali aksi khas 3 / 4) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Butang G (S6c, gaya 3b1 pilihan user): titik pintu kenderaan terdekat 8-15 m + panel kerusi < 8 m (nama GXT, kerusi penumpang kosong, Driver seat / Passenger seat ikon user), ketik = naik dengan animasi (task R5 3 s) + RPC 26 penumpang / pemandu, "Entering..." semasa naik (juga butang kereta GTA) | sistem | siap (lulus CI) | siap | siap | siap |

## S7 Kenderaan 2 (13)

S7a (keadaan kenderaan, 8 item) kod siap 14 Dis 2026: teras `source/samp/core/vehicle_state.cpp` (+ `vehicles.cpp`:
kerosakan StreamIn, bangkai), jambatan `source/samp/game_mobile/vehicle_state_gta.cpp`. Uji: `source/samp/test/S7_PANDUAN.md`.
S7b (5 item) kod siap 14 Dis 2026, CI lulus (SA-MP test 4f7654c, iOS 1ea31b2): teras `source/samp/core/vehicle_sync.cpp` (+ `vehicles.cpp`: treler dalam sync 200),
jambatan `source/samp/game_mobile/vehicle_sync_gta.cpp`, pintu #29-#32 (`source/doors/README.md`).

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 148 | AttachTrailer (SetTowLink, treler lompat ke penyambung; treler sama dengan kenderaan diabaikan macam fixes.inc) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 149 | DetachTrailer (BreakTowLink) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 106 | SetVehicleDamageStatus (panel, pintu, lampu: kereta biasa; tayar: kereta + motosikal; kurang rosak = Fix dulu; juga kerosakan StreamIn 164) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 24 | SetVehicleParams (+ 161 versi lama objektif + kunci): enjin + lampu setiap frame macam R5 (mod biasa: enjin hidup bila ada pemandu; ManualVehicleEngineAndLights: ikut server sahaja), kunci, objektif (blip + anak panah warna 1006), siren; 255 = tak diubah | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 123 | SetVehiclePlate (tanpa kod warna, huruf besar, 8 aksara) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 65 | LinkVehicleToInterior | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 167 | DisableRemoteVehicleCollisions (kenderaan sama-sama berpemandu tembus; pintu #29-#32 dalam ProcessEntityCollision) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 106 | OnVehicleDamageStatusUpdate (pemandu sahaja, bila kerosakan berubah; status server = garis dasar) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 136 | OnVehicleDeath (musnah / tenggelam dalam 200 m, sekali; bangkai dibuang 15 s; kenderaan bukan dipandu kita kebal macam R5) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 209 | Unoccupied (hantar: kenderaan kosong bergerak dalam 90 m, kita paling dekat atau penumpang pertama, 100 ms, maks 3 sebingkai, paksi ortonormal; terima: ikut + lompat > 6 / 3 m, langkau 100 ms selepas sync pemain lain) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| 210 | Trailer (hantar selepas sync 200 bila tarik treler; terima: treler mesti sama dengan sync 200 pemain tu, sambung + ikut) + id treler dalam sync 200 (hantar 0 bila tiada; terima: sambung / lepas) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| — | SetVehicleParamsEx: pintu, tingkap, bonet, but (OPEN_CAR_DOOR_A_BIT, tingkap = kaca pintu disorok) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Alarm kenderaan (20 s, macam client lama) | sistem | siap (lulus CI) | siap | siap | siap |

## S8 Kenderaan 3 (11)

S8a (6 item) kod siap 15 Dis 2026, CI 2270a21 lulus: teras `source/samp/core/vehicle_mods.cpp` + `vehicle_components.cpp` (+ `vehicles.cpp`:
StreamIn warna badan + siren), jambatan `source/samp/game_mobile/vehicle_mods_gta.cpp`, pintu #33-#36
(`source/doors/README.md`). S8b (gari penumpang, 2 item) kod siap 15 Dis petang (teras `special_action.cpp` + `vehicles.cpp`, tiada pintu /
jambatan baru). S8c (surfing kenderaan, 1 item) kod siap 16 Dis malam (teras `surfing.cpp`, jambatan `surf_gta.cpp` +
`remote_gta.cpp`, tiada pintu); S8d drive-by penumpang (16 Dis malam) siap, CI a9ad755 lulus; S8e keretapi (17 Dis pagi) siap, CI 5482b91 lulus.

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 57 | RemoveVehicleComponent (S8a: komponen dibuang; open.mp juga hantar bila skrip tolak dalam OnVehicleMod) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 96 | OnVehicleMod / Paintjob / Respray / OnEnterExitModShop (S8a: event skrip carmod1 09C6 jenis 1-4, RELIABLE_ORDERED macam client lama) + terima dari server (paintjob, komponen, warna, masuk / keluar bengkel pemandu = penumpang ikut interior) | RPC dua arah | siap (lulus CI) | siap | siap | siap |
| — | Surfing kenderaan (S8c: hantar = kenderaan berpemandu / gerabak 569 570 di bawah ped dalam 30 m, id + offset ruang kenderaan dalam sync 207, kunci ped bila kayu bedik dilepas, henti bila lompat / naik / mati / SetPlayerPos / dibuang; terima = ped di matriks kenderaan x offset setiap frame, kolisi ped mati, offset >= 100 m diabaikan) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| — | Keretapi (S8e, client R5: lokomotif 538 / 537 = keretapi misi GTA jenis 5 / 3 di landasan terdekat + 3 gerabak id + 1..3 dicipta client, trem 449 jenis 9; pandu = laju landasan dalam sync 200, kamera belakang keretapi, keluar = lompat 2.5 m tanpa RPC 154; pemain lain pandu = laju landasan sync + letak semula > 10 m; gerabak 570 dari panel G = duduk terus; tiada sync 209 untuk keretapi) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Komponen + paintjob kenderaan (S8a: StreamIn 14 slot + paintjob, kereta sahaja, komponen tak sah diabaikan; warna 0-255 + warna badan, warna server dikekalkan setiap frame; pintu #35 warna 128-255) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Event bengkel mod GTA → server (0x09C6; S8a pintu #33: 4 parameter dibaca walau jenis lain, kasino / payung terjun tak rosak) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Hanya pemandu mula bengkel (0x09D3; S8a pintu #34) | sistem | siap (lulus CI) | siap | siap | siap |
| — | addsiren (S8a: StreamIn siren, pintu #36 UsesSiren + masa dicipta) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Drive-by penumpang (hantar: H panel + sebarang senapang / pistol, bit 6, aim 203 100 ms; papar: task drive-by AI ke titik aim 203 + kesan tembakan, S8d) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Penumpang bergari (hantar: sync 211 bit 7 bila gari, S8b) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Penumpang bergari (papar pemain lain: 211 bit 7 → pose gari pintu #27 dalam kenderaan, S8b) | sistem | siap (lulus CI) | siap | siap | siap |

## S9 Senjata + mati (21)

RPC 22 / 21 / 67 / 145 (beri / buang / pegang senjata, peluru) dipindah ke S5c (14 Dis 2026): aim + senarai senjata
perlu senjata untuk diuji.

S9 dibahagi 3 batch (17 Dis): **S9a** mati + letupan + stunt (kod siap 17 Dis pagi, CI f93011c lulus, `source/samp/test/S9_PANDUAN.md`),
**S9b** peluru 206 + rosak 115 + kita mangsa + friendly fire (kod siap 17 Dis pagi, CI bae5098 lulus, pintu #37-#39),
**S9c** kill feed 55 (gaya A tanpa notifikasi pulau, pilihan user 17 Dis; kod siap 17 Dis, CI 5850b98 lulus, `/s9c`).

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 166 | PlayerDeath (pemain lain mati: TASK_DIE, keluar kenderaan dulu, mayat sampai strim semula; S9a) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 55 | SendDeathMessage + SendDeathMessageToPlayer (kill feed gaya A: 3 baris, hilang 6 s, baris kau merah, tiada notis pulau; mangsa tak bersambung = baris kosong; S9c) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| — | Fon ikon senjata `gtaweap3.ttf` dari folder data (`SAMP/fonts/` atau akar, base64 ke mcui; tiada fon = nama senjata pendek; S9c) | sistem | siap (lulus CI) | siap | siap | siap |
| 79 | CreateExplosion (jenis 0..13, goncang kamera nilai R5; S9a) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 104 | EnableStuntBonusForPlayer (dicatat, tiada kesan mobile = client lama; S9a) | RPC server → client | siap (lulus CI) | siap | siap | siap |
| 115 | OnPlayerGiveDamage / OnPlayerTakeDamage (pintu #38 `ComputeDamageResponse`: semua rosak GTA, x 0.33, bahagian badan 3..9; S9b) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 53 | OnPlayerDeath penuh: pembunuh + senjata pemain lain (asas sudah S2; pembunuh S9a, peluru pemain lain S9b) | RPC client → server | siap (lulus CI) | siap | siap | siap |
| 206 | Bullet (hantar: garis tembakan GTA lewat pintu #37 + #40, sniper teropong #39; titik kena ikut lag compensation server macam R5; terima: S9b jejak + kesan hentaman, S9e ped penembak tembak peluru GTA sebenar lalu titik kena dia, pintu #40) | paket sync, hantar + terima | siap (lulus CI) | siap | siap | siap |
| — | TakeDamage (kita mangsa: peluru pemain lain = peluru GTA sejak S9e, tumbukan / letupan / jatuh / lemas terus dari GTA, semua lalu pintu #38; S9b) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Friendly fire (pasukan sama dari RPC 69 diri sendiri: tiada rosak dua hala; EnableVehicleFriendlyFire untuk kenderaan kita; S9b) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Tumbuk / senjata jarak dekat pemain lain kena kita (KEY_FIRE baru = CTaskSimpleFight pada ped dia, rosak lalu pintu #38; S9d, `SAMP_TERTINGGAL.md` A1) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Drive-by pemandu (SMG keluar tingkap: hantar KEY_LOOK_LEFT / RIGHT + FIRE dalam 200, papar animasi + peluru GTA sebenar; S9d, A2) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Tembakan semula peluru pemain lain macam PC (pintu #40 `FireInstantHit`, peluru GTA sebenar) + server lag compensation mati = tembakan S5c / S8d jadi peluru GTA (S9e, A3 + A4) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Projektil pemain lain: roket (+ pencari haba kunci 1.5 s), bom tangan, gas, molotov, satchel + detonator (satchel dia sahaja, pintu #41), flamethrower, spray, pemadam api; dibuat setiap game ikut KEY_FIRE + bidik dia (S9f, A5, `projectile_gta.cpp`) | sistem | siap (lulus CI) | siap | siap | siap |
| — | Senjata kenderaan udara pemain lain: Hunter (senapang + roket), Seasparrow / RC Baron / Rustler (senapang), Hydra (flare, peluru berpandu, kunci pencari haba); hantar kekunci pad PC sendiri dari masa tembakan GTA (S9g, A6 separuh 1) | sistem | siap (CI 355e86b) | siap | siap | siap |
| — | Turret pemain lain: Rhino (meriam), pancutan air bomba / SWAT, arah turret ikut aim 203 mod 18; aim sendiri setiap kitaran sync 200 bila pandu kenderaan turret (S9h, A6 separuh 2) | sistem | siap (CI d784283) | siap | siap | siap |
| — | Payung terjun pemain lain (objek 3131 + animasi objek ikut animasi PARACHUTE dia, dibuang bila senjata bukan 46 / naik kenderaan), muncung Hydra (u32 dalam 200, hantar + pakai), nitro pemain lain (KEY_FIRE dipegang = nitro GTA) + butang nitro telefon = KEY_FIRE (S9i, C4 separuh 1) | sistem | siap (CI e0a80c7) | siap | siap | siap |
| — | Hidraulik pemain lain (hon KEY_CROUCH = naik / turun, KEY_ANALOG_* = roda; `HydraulicControl` GTA lewat cabang kereta misi) + butang hidraulik sendiri = KEY_ANALOG_* (S9j, C4 separuh 2) | sistem | siap (CI ed20d46) | siap | siap | siap |
| — | Tetapan server: EnableZoneNames (nama kawasan 1 s lepas spawn), DisableInteriorEnterExits (CEntryExit::flags = 0), bonus stunt (global $709 skrip SA-MP); AllowInteriorWeapons tiada kesan dalam SA-MP 0.3.7 (S9k, B1-B4) | sistem | siap (CI 883c1c5) | siap | siap | siap |
| — | Ghost mode open.mp `TogglePlayerGhostMode` (aksi khas 3 dalam 207; S9l, pintu #169, #170, #172) | sistem | siap (CI c071afa) | siap | siap | siap |
| — | Peluru kena pemain tanpa kolisi: sedang naik kenderaan, menumpang (S9l, pintu #171) | sistem | siap (CI c071afa) | siap | siap | siap |
| — | Carjack: pemain lain rampas kereta yang kita pandu = kita keluar 1 m atas + "Car jacked!" (S9k, A7) | sistem | siap (CI 883c1c5) | siap | siap | siap |
| — | Peluru kena objek (jenis 3 / 4; tertinggal, dibuat dalam S19: `SAMP_TERTINGGAL.md` G6) | sistem | siap (CI 13cbd0c) | siap | siap | siap |

## S10 Dialog + senarai pemain (4)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 61 | ShowDialog | RPC server → client | siap (CI 11c71b8) | siap | siap | siap |
| 62 | OnDialogResponse | RPC client → server | siap (CI 11c71b8) | siap | siap | siap |
| 23 | OnPlayerClickPlayer | RPC client → server | siap (CI 11c71b8) | siap | siap | siap |
| — | Senarai pemain macam R5 (tanpa NPC, pemain sendiri dulu, bilangan tanpa NPC), UI gaya B, pulau tanpa bilangan pemain (S10) | UI | siap (CI 11c71b8) | siap | siap | siap |

## S11 TextDraw + teks skrin (13)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 134 | PlayerShowTextDraw | RPC server → client | siap (CI 60091cc) | siap | siap | siap |
| 135 | PlayerHideTextDraw | RPC server → client | siap (CI 60091cc) | siap | siap | siap |
| 105 | PlayerTextDrawSetString | RPC server → client | siap (CI 60091cc) | siap | siap | siap |
| 83 | PlayerBeginTextDrawSelect | RPC server → client | siap (CI f36e234) | siap | siap | siap |
| 73 | SendGameText | RPC server → client | siap (CI 5ed44d8) | siap | siap | siap |
| 111 | ToggleWidescreen | RPC server → client | siap (CI 5ed44d8) | siap | siap | siap |
| 30 | TogglePlayerClock | RPC server → client | siap (CI 5ed44d8) | siap | siap | siap |
| 29 | SetPlayerTime | RPC server → client | siap (CI 5ed44d8) | siap | siap | siap |
| 152 | SetPlayerWeather | RPC server → client | siap (CI 5ed44d8) | siap | siap | siap |
| 83 | OnPlayerClickTextDraw / PlayerTextDraw | RPC client → server | siap (CI f36e234) | siap | siap | siap |
| — | Jam HUD tersorok bila tersambung sampai TogglePlayerClock 1 (R5 EnableClock; pintu #42), cuaca InitGame terus, GameText dibersih macam client lama (`~k~` jadi label, tilde ganjil, ruang hujung) (S11a) | sistem | siap (CI 5ed44d8) | siap | siap | siap |
| — | Mod pilih TextDraw gaya C2 (pilihan user): tiada notis, ESC dalam panel kekunci selepas TAB masa mod pilih sahaja, panel nampak walaupun belum spawn, lapisan sentuh telus, kotak boleh pilih + hover macam R5, HUD + kawalan GTA disorok (S11c) | UI | siap (CI f36e234) | siap | siap | siap |
| — | Model preview fon 5 (TextDrawSetPreviewModel / Rot / VehCol: model ped / kenderaan / objek dilukis ke tekstur RGBA 256 x 256 macam R5, latar alfa 0 telus, pemetaan R5 570 → 538 dll., tukar teks = gambar kekal; 18631 tanda soal = S12) (S11d) | sistem | siap (CI 51ac8d2) | siap | siap | siap |

## S12 Objek 1 (15)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 44 | CreateObject | RPC server → client | siap (CI dfad9de) | siap | siap | siap |
| 45 | SetObjectPosition | RPC server → client | siap (CI dfad9de) | siap | siap | siap |
| 46 | SetObjectRotation | RPC server → client | siap (CI dfad9de) | siap | siap | siap |
| 47 | DestroyObject | RPC server → client | siap (CI dfad9de) | siap | siap | siap |
| 99 | MoveObject | RPC server → client | siap (CI dfad9de) | siap | siap | siap |
| 122 | StopObject | RPC server → client | siap (CI dfad9de) | siap | siap | siap |
| 84 | SetPlayerObjectMaterial | RPC server → client | siap: bahan tekstur + warna (CI 458754f) + teks bahan (CI 001dd04), juga dalam CreateObject | siap | siap | siap |
| 43 | RemoveBuildingForPlayer | RPC server → client | siap (CI 37d406c) | siap | siap | siap |
| 75 | AttachObjectToPlayer | RPC server → client | siap (CI 9dbd55e) | siap | siap | siap |
| 113 | SetPlayerAttachedObject | RPC server → client | siap (CI f4bd2a7; warna bahan sejak S12d CI 458754f) | siap | siap | siap |
| — | Surfing objek (id + MAX_VEHICLES) | paket sync, hantar + terima | siap (CI 9dbd55e) | siap | siap | siap |
| — | CreateObject dilekat ke kenderaan / objek (AttachObjectToVehicle / AttachObjectToObject: server cipta semula objek) | sistem | siap (CI 9dbd55e) | siap | siap | siap |
| — | Objek 0.3.7 (SAMP.ide, samp.img, SAMPCOL.img): data dimuat sejak S0, CreateObject guna model 18631-19999 (S12a) | sistem | siap (CI dfad9de) | siap | siap | siap |
| — | Had game macam R5 ApplyGameLimitPatches: objek 3000, matriks 6000 (pintu #43), nod sektor, bangunan, dummy, kenderaan 710, ped 240, task, event (S12a, pintu #23) | sistem | siap (CI dfad9de) | siap | siap | siap |
| — | CreateObject: jarak lukis + tanpa kolisi kamera (NoCameraCol, juga RPC 169) | sistem | siap (CI 37d406c) | siap | siap | siap |

## S13 Objek 2 (edit) (8)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 27 | PlayerBeginObjectSelect | RPC server → client | siap (CI 506f63c) | siap | siap | siap |
| 117 | PlayerBeginObjectEdit | RPC server → client | siap (CI 506f63c) | siap | siap | siap |
| 116 | PlayerBeginAttachedObjectEdit | RPC server → client | siap (CI 506f63c) | siap | siap | siap |
| 28 | PlayerCancelObjectEdit | RPC server → client | siap (CI 506f63c) | siap | siap | siap |
| 27 | OnPlayerSelectObject | RPC client → server | siap (CI 506f63c) | siap | siap | siap |
| 117 | OnPlayerEditObject | RPC client → server | siap (CI 506f63c) | siap | siap | siap |
| 116 | OnPlayerEditAttachedObject | RPC client → server | siap (CI 506f63c) | siap | siap | siap |
| — | Editor gaya A (pilihan user): pemegang X / Y / Z pada objek dilukis GTA, bar bawah CANCEL / MOVE / ROTATE / SCALE / SAVE + nilai mcui, seret tempat kosong = kamera, butang tindakan GTA disorok; mod pilih: ketik objek, 4 bucu merah, ESC dalam panel kekunci (pintu #49) | UI | siap (CI 506f63c) | siap | siap | siap |

## S14 Pickup + checkpoint + peta (14)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 95 | PlayerCreatePickup | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 63 | PlayerDestroyPickup | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 107 | SetCheckpoint | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 37 | DisableCheckpoint | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 38 | SetRaceCheckpoint | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 39 | DisableRaceCheckpoint | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 56 | SetPlayerMapIcon | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 144 | RemovePlayerMapIcon | RPC server → client | siap (CI 5912654) | siap | siap | siap |
| 131 | OnPlayerPickUpPickup | RPC client → server | siap (CI 5912654) | siap | siap | siap |
| 119 | OnPlayerClickMap | RPC client → server | siap (CI 5912654) | siap | siap | siap |
| — | Pickup GTA sendiri dimatikan bila SA-MP ON: duit / senjata rawak rumah berperabot, buang pickup server masa keluar rumah (pintu #52, #53), senjata pemain lain yang mati | kelakuan | siap (CI 5912654) | siap | siap | siap |
| — | S14d sisa GTA seorang pemain dimatikan: trafik, kereta parkir, orang, kapal terbang, hadiah kereta, kotak bantuan, "Wasted", lapar, animasi bosan, tembakan jauh, cheat (pintu #54-#68) | kelakuan | siap (CI 8c87988) | siap | siap | siap |
| — | Semakan semula S0-S14 lawan SA-MP PC 0.3.7 + R5 + client lama + open.mp (`docs/AUDIT_S0_S14.md`, pintu #69-#137) | kelakuan | siap (CI 8c87988) | siap | siap | siap |
| — | Titik radar kenderaan kosong (200 m) + pemain, warna SA-MP | kelakuan | siap (CI 8c87988) | siap | siap | siap |

## S15 Gang zone + label 3D (7)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 108 | ShowGangZone | RPC server → client | siap (CI b662f9e) | siap | siap | siap |
| 120 | HideGangZone | RPC server → client | siap (CI b662f9e) | siap | siap | siap |
| 121 | FlashGangZone | RPC server → client | siap (CI b662f9e) | siap | siap | siap |
| 85 | StopFlashGangZone | RPC server → client | siap (CI b662f9e) | siap | siap | siap |
| 36 | PlayerShowTextLabel | RPC server → client | siap (CI b662f9e) | siap | siap | siap |
| 58 | PlayerHideTextLabel | RPC server → client | siap (CI b662f9e) | siap | siap | siap |
| 17 | SetWorldBounds | RPC server → client | siap (CI b662f9e) | siap | siap | siap |

## S16 Kamera + spectate (8)

CameraPos (157), LookAt (158), Behind (162) dibawa naik ke S2 (10 Dis).

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 82 | InterpolateCamera | RPC server → client | siap (CI f3ec07b) | siap | siap | siap |
| 81 | AttachCameraToObject | RPC server → client | siap (CI f3ec07b) | siap | siap | siap |
| 124 | TogglePlayerSpectating | RPC server → client | siap (CI f3ec07b) | siap | siap | siap |
| 126 | PlayerSpectatePlayer | RPC server → client | siap (CI f3ec07b) | siap | siap | siap |
| 127 | PlayerSpectateVehicle | RPC server → client | siap (CI f3ec07b) | siap | siap | siap |
| 170 | SetPlayerCameraTargeting | RPC server → client | siap (CI f3ec07b) | siap | siap | siap |
| 168 | OnPlayerCameraTarget (GetPlayerCameraTarget*) | RPC client → server | siap (CI f3ec07b) | siap | siap | siap |
| 212 | Spectator | paket sync, hantar | siap (CI f3ec07b) | siap | siap | siap |

## S17 Bunyi + lain (8)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 16 | PlayerPlaySound | RPC server → client | siap (CI 3707056; ID 2000 ke atas `audio/SFX/SCRIPT.osw` ada dalam hosting sejak 27 Dis) | siap | siap | siap |
| 41 | PlayAudioStreamForPlayer | RPC server → client | siap (CI 3707056) | siap | siap | siap |
| 42 | StopAudioStreamForPlayer | RPC server → client | siap (CI 3707056) | siap | siap | siap |
| 112 | PlayCrimeReport | RPC server → client | siap (CI 3707056; `audio/SFX/SCRIPT.osw` ada dalam hosting sejak 27 Dis) | siap | siap | siap |
| 33 | SetPlayerShopName | RPC server → client | siap (CI 3707056) | siap | siap | siap |
| 96 | SCMEvent | RPC server → client | siap (S8a, disemak semula S17) | siap | siap | siap |
| — | Nama kedai (m_pEnex + LoadShop) | sistem | siap (CI 3707056) | siap | siap | siap |
| — | Crime report (scanner polis) | sistem | siap (CI 3707056; `audio/SFX/SCRIPT.osw` ada dalam hosting sejak 27 Dis) | siap | siap | siap |

## S18 Menu GTA + actor (13)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 76 | PlayerInitMenu | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 77 | PlayerShowMenu | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 78 | PlayerHideMenu | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 171 | ShowActorForPlayer | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 172 | HideActorForPlayer | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 173 | ApplyActorAnimationForPlayer | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 174 | ClearActorAnimationsForPlayer | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 175 | SetActorFacingAngleForPlayer | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 176 | SetActorPosForPlayer | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 178 | SetActorHealthForPlayer | RPC server → client | siap (CI 88a4f9b) | siap | siap | siap |
| 132 | OnPlayerSelectedMenuRow | RPC client → server | siap (CI 88a4f9b) | siap | siap | siap |
| 140 | OnPlayerExitedMenu | RPC client → server | siap (CI 88a4f9b) | siap | siap | siap |
| 177 | OnPlayerGiveDamageActor | RPC client → server | siap (CI 88a4f9b) | siap | siap | siap |

## S19 Arahan client (15)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 201 | RCON command (siap dalam S4: `/rcon`, paket ID_RCON_COMMAND) | paket sync, hantar | siap (S4, lulus CI) | siap | siap | siap |
| — | RPC berganda dalam satu frame | sistem | siap (CI 13cbd0c) | siap | siap | siap |
| — | /timestamp | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /dl | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /nametagstatus | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /mem | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /audiomsg | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /fontsize | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /ctd | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /rcon (dengan RCON 201; siap dalam S4) | arahan client | siap (S4, lulus CI) | siap | siap | siap |
| — | Ikon AFK (jeda) atas nametag pemain yang berhenti hantar sync (sistem untuk /nametagstatus; `SAMP_TERTINGGAL.md` C1) | sistem | siap (CI 13cbd0c) | siap | siap | siap |
| — | Fail chatlog.txt (log chat SA-MP; C3) | sistem | siap (CI 13cbd0c) | siap | siap | siap |
| — | /hudscalefix | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| — | /testdw (8 baris contoh kill feed; ada dalam SA-MP PC) | arahan client | siap (CI 13cbd0c) | siap | siap | siap |
| 41 | PlayAudioStreamForPlayer lewat `https://` (user guna `http` dan `https`; `SAMP_TERTINGGAL.md` G5 + H) | sistem | siap (CI 13cbd0c) | siap | siap | siap |

## S20 Tetapan sa-mp.cfg (19)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| — | /fpslimit 20-120 (juga dalam tab SA-MP launcher; ganti had 30 FPS GTA mobile, pintu #146) | arahan client | siap (CI 479c082) | siap | siap | siap |
| — | /pagesize 5-20 | arahan client | siap (CI 479c082) | siap | siap | siap |
| — | Kekunci F4: pilih kelas lepas mati seterusnya = arahan `/f4` (`SAMP_TERTINGGAL.md` G1) | sistem | siap (CI 479c082) | siap | siap | siap |
| — | Alamat server awam dalam launcher (tab SA-MP: `IP:port`, kosong = cari dalam WiFi) | sistem | siap (CI b598e7c) | siap | siap | siap |
| — | /headmove (kepala menoleh ikut kamera, kita + pemain lain; semakan 22 Dis) | arahan client | siap (CI 8c87988) | siap | siap | siap |
| — | Kepala pemain lain ikut arah kamera dia (head move; `SAMP_TERTINGGAL.md` C2; siap masa semakan 22 Dis) | sistem | siap (CI 8c87988) | siap | siap | siap |
| — | pagesize | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | fpslimit | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | disableheadmove | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | timestamp | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | ime | sa-mp.cfg | tak berkenaan (dikekalkan dalam fail) | tak berkenaan | tak berkenaan | tak berkenaan |
| — | audiomsgoff | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | multicore | sa-mp.cfg | tak berkenaan (dikekalkan dalam fail) | tak berkenaan | tak berkenaan | tak berkenaan |
| — | directmode | sa-mp.cfg | tak berkenaan (dikekalkan dalam fail) | tak berkenaan | tak berkenaan | tak berkenaan |
| — | audioproxyoff | sa-mp.cfg | tak berkenaan (dikekalkan dalam fail) | tak berkenaan | tak berkenaan | tak berkenaan |
| — | nonametagstatus | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | fontface | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | fontweight | sa-mp.cfg | siap (CI 479c082) | siap | siap | siap |
| — | nohudscale | sa-mp.cfg | tak berkenaan (dikekalkan dalam fail) | tak berkenaan | tak berkenaan | tak berkenaan |

## M1 CEF + log masuk server MALAYCITY (2)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 240-248 | CEF / UI web (WKWebView ikut id browser) | MALAYCITY | belum | belum | belum | belum |
| — | McClientCheck (log masuk server MALAYCITY) | MALAYCITY | belum | belum | belum | belum |

## M2 Nametag + animasi (3)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 227-231 | Nametag + ikon | MALAYCITY | belum | belum | belum | belum |
| 232-234 | IFP ganti / pulih / muat | MALAYCITY | belum | belum | belum | belum |
| 235-236 | Anim group | MALAYCITY | belum | belum | belum | belum |

## M3 Baju + kustom (2)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 249-254 | Baju + tattoo | MALAYCITY | belum | belum | belum | belum |
| 220, 222, 223 | Kenderaan / senjata kustom | MALAYCITY | belum | belum | belum | belum |

## M4 Voice chat (4)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| paket 222 + UDP | M4a: dengar pemain lain (SampVoice 3.1 + Plus; semua orang, pemain, kenderaan, objek, tempat; `M4_PANDUAN.md`) | MALAYCITY | siap | siap | siap | siap |
| paket 222 (17, 18) | M4b: mikrofon + butang TALK (rupa app lama; tahan / ketik dua kali = kunci) | MALAYCITY | siap | siap | siap | siap |
| — | M4c: tetapan voice, sekat pemain, ikon atas kepala, radio diperlahankan | MALAYCITY | belum | belum | belum | belum |
| paket 222 (21, 22) | M4d: kesan suara skrip server (`SvEffect*`) + kesan SampVoice Plus | MALAYCITY | belum | belum | belum | belum |

## M5 UI MALAYCITY penuh + lain (3)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| — | Menu ESC, peta, Tetapan Game, Edit HUD | MALAYCITY | belum | belum | belum | belum |
| — | Gaya radar, cinema, emoji, first person | MALAYCITY | belum | belum | belum | belum |
| — | Had / LOD / modloader | MALAYCITY | belum | belum | belum | belum |

## Tak berkenaan (8)

| ID | Item | Jenis | iOS | Android 32 | Android 64 | PC |
|---|---|---|---|---|---|---|
| 179 | ModelRequest | RPC server → client | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |
| 183 | ModelUrl | RPC server → client | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |
| 185 | DownloadCompleted | RPC server → client | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |
| 181/182/184 | RequestDFF / RequestTXD / FinishDownload (0.3.DL) | RPC client → server | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |
| 54 | NPCConnect | RPC client → server | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |
| — | Model kustom 0.3.DL | sistem | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |
| — | /vw (arahan server (gamemode), bukan client) | arahan client | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |
| — | /logurls, /togobjlight, /cmpstat (arahan pembangun PC tanpa kesan dalam 0.3.7; dihantar ke server macam arahan biasa) | arahan client | tak berkenaan | tak berkenaan | tak berkenaan | tak berkenaan |

Jumlah: 318 baris (31 Dis: +1 skin 0 CJ, +1 gamepad; 24 Dis: +1 crash yang dilaporkan di luar; 23 Dis malam: +1 kekunci F4, +1 alamat server; 23 Dis: 313, dikira semula dengan skrip, +1 lagu `https`, +1 `/testdw`, +1 arahan pembangun PC; 17 Dis: 294, kiraan lama 271 tak dikemas kini sejak S5; semakan SA-MP ori +10 baris, 2 baris S19 RCON ditanda siap S4; 9 Dis: +1 had stor model, +2 sorok mcui dalam menu + cache ikut mod, +3 asas S1, +1 pool ColModel;
10 Dis: +2 notis pulau gaya launcher + status sambungan; S2: 3 kamera dari S16 dipindah, +1 mati asas, +5 asas).

