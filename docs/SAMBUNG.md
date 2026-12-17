# SAMBUNG DARI SINI

**Fasa sekarang:** F4 SA-MP **S9h turret pemain lain (meriam Rhino, air bomba / SWAT, arah turret ikut aim 203):
kod siap 17 Dis petang, CI d784283 lulus** (`docs/SAMP_TERTINGGAL.md` A6 separuh 2, jambatan baru `turret_gta.cpp`, tiada
pintu baru); seterusnya **S9i** = C4 (payung terjun, muncung Hydra, nitro, hidraulik pemain lain), lepas tu S9j =
B1-B4 + A7 (keputusan user 16 Dis: semua fasa dulu, uji telefon sekali di hujung). S9g senjata kenderaan udara pemain
lain siap 17 Dis petang (CI 355e86b). S9f roket, bom tangan, molotov, satchel, api pemain lain siap 17 Dis petang (CI affe89e).
S9e peluru pemain lain = peluru GTA sebenar siap 17 Dis petang (CI d859c66). S9d tumbukan + drive-by pemandu pemain lain siap 17 Dis petang (CI 1464d3b). S9c kill feed siap 17 Dis tengah
hari (CI 5850b98; fon `gtaweap3.ttf` dari data: **user perlu letak dalam hosting** `mobile/files/SAMP/fonts/`).
S9b peluru + rosak + friendly fire siap 17 Dis pagi (CI bae5098). S9a mati + letupan siap 17 Dis pagi (CI f93011c). Sejarah: **S8b penumpang bergari: kod siap 15 Dis petang, CI 0123112 lulus; tunggu uji iPhone S1
hingga S8b sekali.** User 15 Dis 13:38 "nanti aku test, langkah seterusnya, ikut bajet" (gambar: had mingguan 92%, reset
Rabu 18:59) → S8b dikecilkan ke gari penumpang (2 item, teras sahaja); S8c (keretapi, surfing, drive-by) kemudian.
S8a mod kenderaan + bengkel mod: kod siap 15 Dis pagi, CI 2270a21 lulus. User 15 Dis 08:22 "sambung" (lepas S7b, belum uji) → S8 Kenderaan 3 dibahagi 2 batch: S8a (komponen +
paintjob + warna 0-255 + addsiren, RPC 57, RPC 96 dua arah, bengkel mod 09C6 + 09D3) dulu, S8b (keretapi, surfing,
drive-by, penumpang bergari) kemudian. Teras `mc/samp/core/vehicle_mods.cpp` + `vehicle_components.cpp` (jadual komponen
sah open.mp SDK), jambatan `mc/samp/game_mobile/vehicle_mods_gta.cpp`, pintu #33-#36, PAWN `/s8`, panduan
`mc/samp/test/S8_PANDUAN.md`.
S7b sync kenderaan tambahan: kod siap 14 Dis malam, CI lulus (S7 Kenderaan 2 lengkap: S7a + S7b). User 23:03 "nanti aku test, langkah seterusnya" (lepas S7a) → S7b dibina: sync 209
kenderaan kosong (hantar + terima), treler RPC 148 / 149 + treler dalam sync 200 + sync 210, RPC 167 + pintu #29-#32
`mc_samp_no_collision` (4 `ProcessEntityCollision`). Teras `mc/samp/core/vehicle_sync.cpp`, jambatan
`mc/samp/game_mobile/vehicle_sync_gta.cpp`, PAWN `/s7b`, panduan `S7_PANDUAN.md` bahagian S7b.
S7a keadaan kenderaan: kod siap 14 Dis malam, CI 92ed7ec lulus
(`mc/samp/test/S7_PANDUAN.md` + `S6_PANDUAN.md` + `S5_PANDUAN.md`). User 17:58 "ok, nanti aku test, langkah seterusnya"
(lepas S6c) → S7 Kenderaan 2 dibahagi 2 batch; 21:42 "sambung" → S7a dibina: RPC 24 (+ 161) params (enjin, lampu,
penggera, kunci, bonet, but, objektif, siren, pintu, tingkap), kerosakan 106 dua arah + StreamIn 164, kebal R5, RPC 136
mati / tenggelam + bangkai 15 s, plat 123, interior 65. Teras `mc/samp/core/vehicle_state.cpp`, jambatan
`mc/samp/game_mobile/vehicle_state_gta.cpp`, PAWN `/s7`. S7b (209, 210, 148, 149, 167) belum.
S6c butang G (panel kerusi 3b1) kod siap 14 Dis 17:30, CI 62c749c lulus. User 16:50 OK demo animasi 3b1 ("ok, nanti aku test,
langkah seterusnya") → dibina: titik pintu kenderaan server terdekat 8-15 m, panel kerusi < 8 m (nama GXT, kerusi
kosong, Driver seat ikon stereng + Passenger seat ikon kerusi user), ketik = task naik GTA client R5 3 s + RPC 26
(laluan S6a), "Entering..." semasa naik. Teras `mc/samp/core/seat_panel.cpp`, jambatan `mc/samp/game_mobile/seat_gta.cpp`,
mcui `#gx` + `mc/ui/mcui/i/`, PAWN `/s6c`. S6b pemain lain dalam kenderaan kod siap 14 Dis petang, CI e18d1bc lulus.
S6a kenderaan + pemain sendiri kod siap 14 Dis tengah hari, CI 12231ca lulus. S5c aim + senjata kod siap 14 Dis pagi,
CI ba202f0 lulus. S5b special action + panel kekunci kod siap 13 Dis malam, CI c84f16b lulus. S5a keadaan pemain kod
siap 13 Dis malam, CI 46258ee lulus. S4 Chat kod siap 13 Dis malam (log chat gaya A), CI a6d583a lulus
(`mc/samp/test/S4_PANDUAN.md` + `S3_PANDUAN.md`, NPC `MC_Walker` di laptop). S3 Jalan kaki + pemain lain kod siap 13
Dis, nametag gaya B siap 13:10, CI lulus. S2 Spawn kod siap 10 Dis (S1 + S2 diuji sekali: `mc/samp/test/S2_PANDUAN.md`),
S1 kod siap 9 Dis; kedua-dua lulus CI, iPhone belum sampai server. S0 lulus 9 Dis 16:11. Senarai item SA-MP + status:
`docs/SENARAI_SAMP.md`.
Pelan: `docs/SAMP_FASA.md` (v2, disetuju).
**Kemas kini terakhir:** 17 Dec 2026 18:41 (S9h turret pemain lain siap, CI d784283 lulus; seterusnya S9i = C4 payung terjun / muncung Hydra / nitro / hidraulik, lepas tu S9j = B1-B4 + A7)

## Arahan user terkini (8-9 Dis 2026; penuh dalam `docs/NOTA.txt` dan `docs/PELAN_FASA.md`)
- Matlamat: buka app → launcher → muat turun data → main SA-MP di server MALAYCITY (macam app Android lama).
- Launcher = launcher iOS `MALAYCITY_FULL/ios` (repo tu **baca sahaja**). MAIN mula enjin GTA kita.
- Data = yang launcher muat turun (fail lepas). Tiada OBB, tiada assets.zip, user tak salin fail sendiri. Fail APK GTA
  dibundle dalam app, **tak masuk repo public**.
- SA-MP: **TIADA HOOK**; `mc/samp/core`, `mc/samp/game_mobile`, `mc/doors` (+ `mc/doors/README.md`). Separuh-separuh,
  setiap batch panduan uji + PAWN.
- **Ajar user SATU langkah setiap kali.**
- 8 Dis 21:49: user pilih **tema CYBER** (lepas demo gambar). "Butang di setting pastikan berfungsi, kalau tak berfungsi
  jangan letak." **Teruskan sampai boleh main SA-MP.**
- 8 Dis 22:17: fail APK GTA → "kau ambik dalam ni https://github.com/kuzia15/SAMP-Mobile/tree/GTA-2.10" (jawapan soalan
  A/B). Repo awam tu: `app/src/main/assets` = 123 fail GTA sama md5 dengan MALAYCITY_FULL; juga ada client SA-MP 2.10
  (guna ShadowHook) — rujukan sahaja kalau perlu, peraturan tiada hook tetap.
- 9 Dis 09:43: "check balik dan yang lain, sound tak bunyi" + **"kau kena ingat setiap kali buat skrip android 32 dan 64
  bit sama pc dan ios aku nak semua sama fungsi"** → peraturan tetap (CLAUDE.md, PELAN_FASA "Peraturan semua
  platform"): kod dikongsi dalam `platform/shared/`, lapisan platform nipis.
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
  ScriptCommand, CI PAWN. Panduan uji `mc/samp/test/S0_PANDUAN.md`.

- 10 Dis 14:15: **"sebelum test aku nak kau tukar semua dalam project kita dalam bahasa english aku tak mahu ada
  bahasa melayu contoh yang .cpp dan .h ... kalau yang ni ok untuk bahasa melayu contoh //maklumat"** + pilihan:
  nama fail/folder tukar sekali, teks log English, dokumen kekal Melayu → peraturan tetap "Kod semua English"
  (CLAUDE.md). Siap 14:50: fail/folder, nama, log, UI, CI, PAWN English; komen + dokumen kekal Melayu.
- 13 Dis 11:22: **"nanti aku test, langkah seterusnya"** → S3 dibina (uji S1 + S2 + S3 kemudian). Demo nametag gaya
  A (app lama) / B (SA-MP asal) / C (pulau launcher) dihantar (`tools/demo/demo_nametag.html`).
- 13 Dis 12:15: **"aku nak B, pastu kalau aku nak test S1 + S2 + S3 boleh ka?"** → nametag gaya B dibina (sama
  dengan demo, disemak `tools/nametag_check`); jawapan: boleh sekali, NPC dari awal, S2 (polis) → `gmx` → CLASS 01
  SPAWN = S3 (`S3_PANDUAN.md` "Uji S1 + S2 + S3 sekali"). Langkah 1 laptop (amx + `npcmodes`) dah diberi.
- 13 Dis 20:20: **"nanti aku test, langkah seterusnya"** → S4 Chat: demo log chat A (SA-MP asal) / B / C dihantar
  (`tools/demo/demo_chat.html`, `demo_chat.py`). 20:33: **"aku nak A"** → S4 dibina (log chat gaya A + bar chat +
  papan kekunci iPhone + gelembung chat + arahan client). Uji S1-S4 sekali kemudian.
- 13 Dis 20:59: **"nanti aku test, langkah seterusnya"** (lepas S4 siap) → S5 Sync pemain penuh, dibahagi 3 batch
  (S5a keadaan pemain, S5b special action, S5c aim + senjata; diberitahu kepada user). S5a dibina.
- 14 Dis 01:20: **"nanti aku test, langkah seterusnya"** (lepas S5b siap dalam chat lain) → S5c aim + senjata dibina
  (RPC 22 / 21 / 67 / 145 dipindah dari S9; peluru + damage tunggu S9; tiada UI baru, tiada demo).
- 14 Dis 11:37: **"nanti aku test, langkah seterusnya"** (lepas S5c) → S6 dibahagi 2 batch; S6a kenderaan + pemain
  sendiri dibina (tiada UI baru, tiada demo). S6b: pemain lain dalam kenderaan + butang G (UI: demo dulu).
- 14 Dis 12:24: **"nanti aku test, langkah  seterusnya"** (lepas S6a) → demo butang G 4 konsep dihantar (1: G dalam
  panel C13 macam app lama, LED biru dekat kereta; 2: plat G berasingan sebelah butang kereta GTA; 3: pil "G PASSENGER
  3 SEATS" atas kereta; 4: G + pilih kerusi, tambahan bukan SA-MP asal); user belum pilih. S6b tanpa UI dibina dulu
  (pemain lain pandu, jadi penumpang, animasi naik / keluar).
- 14 Dis 13:12-16:50 butang G: pusingan 2 (bulat G / FiveM 3a-3d), 13:25 "g_3b tapi aku nak theme macam launcher kita",
  16:42 pilih **3b1** + 2 ikon dia (stereng = pemandu, kerusi = penumpang) + "aku nak ui ni semua hidup" → demo
  animasi `tools/demo/demo_g_live.html`; 16:50 **"ok, nanti aku test, langkah seterusnya"** → S6c dibina (panel kerusi
  hidup dalam mcui, ikon user `mc/ui/mcui/i/`, PAWN `/s6c`).
- 14 Dis 17:58: **"ok, nanti aku test, langkah  seterusnya"** (lepas S6c) → S7 Kenderaan 2 dibahagi 2 batch: S7a
  keadaan kenderaan (8 item, tiada UI baru) dulu, S7b treler + tanpa pemandu + 167 kemudian. 21:42 **"sambung"** → S7a
  dibina (PAWN `/s7`). 23:03 **"nanti aku test, langkah  seterusnya"** (lepas S7a) → S7b dibina (PAWN `/s7b`, pintu
  #29-#32, tiada UI baru).
- 15 Dis 08:22: **"sambung"** (lepas S7b, belum uji; dianggap fasa seterusnya, beritahu user: "siap" = teruskan uji) →
  S8 Kenderaan 3 dibahagi 2 batch: S8a mod kenderaan + bengkel mod dulu (PAWN `/s8`, pintu #33-#36, tiada UI baru:
  menu bengkel = menu GTA), S8b keretapi + surfing + drive-by + gari kemudian. 09:51 user tunjuk kuota Claude (sesi 70 %,
  mingguan 91 %, reset Rabu 5:59 PM) + "banyak ni cukup ka, langkah seterusnya" → aku kata tak cukup untuk S8b penuh;
  user pilih **"Uji S1-S8a dulu"** (S8b lepas uji / lepas reset kuota). Langkah 1 laptop (amx S8a) dah diberi.

## Fungsi ikut platform (peraturan 9 Dis: semua mesti sama)
| Fungsi | iOS | Android 32/64 (F5) | PC (F6) |
|---|---|---|---|
| Launcher CYBER + muat turun + Check & Repair | diuji | app lama sahaja | belum |
| Enjin GTA boot ke menu, sentuhan, latar belakang | diuji | belum | belum |
| Bunyi: OpenAL Soft 1.15.1 game (`platform/shared/openal`) | backend SDL, log OK, tunggu sahkan dengar | backend OpenSL asal | backend SDL |
| Tulis fail tanpa kira huruf (MINFO.BIN) | diuji (tulis OK) | storan asal | belum |
| Cache muat GTA ikut suis SA-MP + cop data (`platform/shared/cache`) | siap (uji Linux lulus), tunggu uji | belum (F5, kod sama) | belum (F6, kod sama) |
| Suis SA-MP ON/OFF (tetapan launcher, skrip kongsi `platform/shared/launcher/samp_settings.js`) | diuji | belum (F5, skrip sama) | belum (F6, skrip sama) |
| SA-MP S0 asas: `mc/samp` + 22 pintu (+ had stor model) + fail `SAMP/` + ScriptCommand | diuji (9 Dis 16:11) | belum build (kod sama) | belum build (kod sama) |
| UI mcui dalam game (`mc/ui/mcui`, WebView lutsinar) | diuji; sorok dalam menu GTA siap, tunggu uji |
| SA-MP S1 sambung: RakNet vendor + `network.cpp` (12 item) + cari server WiFi (`lan_search.cpp`) | siap (uji Linux: RakNet, kunci auth 5/5, cari LAN, tiada server), tunggu uji | belum (WebView) | belum (WebView2) |
| SA-MP S2 pilih kelas + spawn + mati asas + RPC pemain sendiri + kamera (`local_player.cpp`, `player_gta.cpp`, mcui `#spw`) | siap (CI: build iOS + SA-MP test bot lalui semua langkah), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| Notis dalam game gaya pulau launcher, semua English (`cst`, `#isl`) | siap (CI notis), tunggu uji | belum (WebView) | belum (WebView2) |
| SA-MP S3 pemain lain + sync on-foot (`remote_players.cpp`, `remote_gta.cpp`: ped skrip + task jalan, blip) | siap (CI: bot jalan + bot urutan S3, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| Nametag gaya B pemain lain (`nametags.cpp` + fon Liberation Sans Bold, `nametags_gta.cpp`) | siap (semak lawan demo Chrome lulus, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| SA-MP S4 chat teras (`chat.cpp`: 93/101/50/59, paket 201 /rcon, arahan client, cp1252) | siap (CI: bot taip chat + arahan, server + fail lulus), tunggu uji | belum build (kod sama) | belum build (kod sama) |
| Log chat gaya A + bar chat mcui (`#ch`, `#cb`), papan kekunci (`MCUiOverlay.swift`) | siap (semak lawan demo, build iOS), tunggu uji | belum (WebView + lapisan Android) | belum (WebView2 + lapisan PC) |
| Gelembung chat atas nametag (`bubble_layout`, `nametags_gta.cpp`) | siap (semak lawan demo, build iOS), tunggu uji | belum build (kod sama) | belum (jambatan GTA PC F6) |
| `/save` `/rs` folder data `SAMP/` + `/q` tutup app (`mc_samp_platform_data_path`, `mc_samp_platform_quit`) | siap (CI client ujian + build iOS), tunggu uji | belum (lapisan Android) | belum (lapisan PC) |
| SA-MP S5a keadaan pemain (`player_state.cpp` + `state_gta.cpp`: wang, wanted, mabuk, graviti, laju, skil, gaya lawan, animasi) | siap (CI: bot Test_D /s5 lulus, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| Pintu #24 bintang wanted HUD, #25 + #26 graviti (`mc/doors`) | siap (build iOS, unit gagal 0), tunggu uji | belum build (patch sama) | belum (F6) |
| SA-MP S5b special action (`special_action.cpp` + `anim_names.cpp` + `special_gta.cpp`: RPC 88, lapor sync 207, pemain lain + animasi ikut sync) | siap (CI: Test_D /s5b + MC_Walker lulus, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| Panel kekunci C13 (`keys.cpp` + mcui `#kp`: ALT F 2 Y N H TAB) | siap (CI kekunci sampai server, render Playwright, build iOS), tunggu uji | belum (WebView) | belum (WebView2) |
| Pintu #27 tulang gari + #28 jetpack pemain lain (`mc/doors/Code/Peds/Ped.cpp.patch`) | siap (build iOS, unit gagal 0), tunggu uji | belum build (patch sama) | belum (F6) |
| SA-MP S5c aim + senjata (`weapons.cpp` + `player_gta.cpp` + `weapon_gta.cpp`: RPC 22/21/67/145, paket 203 + 204, kekunci bidik + tembak 207, pemain lain pegang + bidik + tembak visual) | siap (CI: Test_D /s5c + MC_Walker bidik / tembak lulus, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| SA-MP S6a kenderaan + pemain sendiri (`vehicles.cpp` + `vehicle_gta.cpp`: RPC 164/165/159/160/147/91/70/71, RPC 26/154 hantar, paket 200 + 211 hantar; keluar serta-merta bila SetPlayerPos / SpawnPlayer / ClearAnimations dalam kenderaan) | siap (CI: Test_D /s6 + MC_Walker lulus, server 59/59, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| SA-MP S6b pemain lain dalam kenderaan (`vehicles.cpp` terima 200 / 211 + RPC 26 / 154 + keluar bila 207, `remote_vehicle_gta.cpp`: ped duduk / keluar, task naik / keluar GTA, kenderaan ikut sync R5 dengan status main semula + pedal dari kekunci) | siap (CI e18d1bc: Test_D /s6b + MC_Walker lulus, server 67/67, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| SA-MP S6c butang G panel kerusi 3b1 (`seat_panel.cpp` + `seat_gta.cpp` + mcui `#gx`, ikon `mc/ui/mcui/i/`: titik pintu 8-15 m, panel < 8 m, ketik = task naik R5 + RPC 26 penumpang / pemandu) | siap (CI 62c749c: Test_D /s6c + MC_Walker lulus, server 73/73, build iOS; mcui Chromium), tunggu uji | belum (kod + mcui sama, WebView) | belum (kod sama; PC kekunci G + jambatan F6) |
| SA-MP S7a keadaan kenderaan (`vehicle_state.cpp` + `vehicle_state_gta.cpp`: RPC 24/161/106/123/65 terima, 106/136 hantar, kerosakan StreamIn, kebal R5, enjin / lampu setiap frame, objektif, bangkai 15 s) | siap (CI 92ed7ec: Test_D /s7 + MC_Walker + server lulus, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| SA-MP S7b sync kenderaan tambahan (`vehicle_sync.cpp` + `vehicle_sync_gta.cpp`: sync 209 hantar + terima, RPC 148 / 149 / 167, treler dalam sync 200 + sync 210 hantar + terima; pintu #29-#32 `mc_samp_no_collision`) | siap (CI lulus: SA-MP test 4f7654c Test_D /s7b + MC_Walker + server, iOS 1ea31b2), tunggu uji | belum build (kod + patch sama) | belum build (kod sama; jambatan GTA PC F6) |
| Pintu #29-#32 `ProcessEntityCollision` (Automobile / Bike / MonsterTruck / Physical, `mc/doors`) | siap (iOS 1ea31b2 dibina dengan 4 fail bertampal), tunggu uji | belum build (patch sama) | belum (F6) |
| SA-MP S8a mod kenderaan + bengkel mod (`vehicle_mods.cpp` + `vehicle_components.cpp` + `vehicle_mods_gta.cpp`: StreamIn warna 0-255 + komponen + paintjob + siren, RPC 96 dua arah, RPC 57, warna server dikekalkan, event bengkel carmod1 09C6 + 09D3) | siap (CI 2270a21 lulus: Test_D /s8 + MC_Walker + server 107/107, build iOS), tunggu uji | belum build (kod sama) | belum build (kod sama; jambatan GTA PC F6) |
| Pintu #33-#36 (`script13.cpp` 09C6 + 09D3, `VehicleModelInfo.cpp` warna 128-255, `Vehicle.cpp` UsesSiren, `mc/doors`) | siap (iOS 2270a21 dibina dengan 3 fail bertampal), tunggu uji | belum build (patch sama) | belum (F6) |
| SA-MP S9b peluru + rosak (`combat.cpp` + `combat_gta.cpp`: paket 206 hantar + terima, RPC 115 Give / TakeDamage, friendly fire RPC 69, kenderaan kita kena peluru; pintu #37 `DoBulletImpact`, #38 `ComputeDamageResponse`, #39 `CBulletInfo::Update`) | siap (CI bae5098: server 130/130, iOS dibina dengan 3 fail bertampal), tunggu uji akhir | belum build (kod + patch sama) | belum (F6) |
| SA-MP S9c kill feed (`kill_feed.cpp`: RPC 55 + ToPlayer, baris kosong; fon `gtaweap3.ttf` dari folder data base64 ke mcui; mcui `addKill` gaya A tanpa notis pulau, tiada fon = nama senjata) | siap (CI 5850b98: server 131/131, build iOS), tunggu uji akhir + fon dalam hosting | belum (kod + mcui sama, WebView) | belum (kod sama; WebView2 F6) |
| SA-MP S9d tumbukan pemain lain + drive-by pemandu (`weapons.cpp`: KEY_FIRE baru = serangan, sync 200 LOOK + FIRE; `weapon_gta.cpp`: CTaskSimpleFight dikawal setiap frame, animasi + peluru GTA drive-by pemandu; `vehicle_gta.cpp`: hantar LOOK_LEFT / RIGHT) | siap (CI 1464d3b: server 140/140, iOS dibina), tunggu uji akhir | belum build (kod sama) | belum (jambatan GTA PC F6) |
| SA-MP S9e peluru pemain lain = peluru GTA sebenar (`combat_gta.cpp`: 206 dimain semula dengan `FireInstantHit` dari ped penembak, garis macam hook lagcomp PC; lag compensation 0 = tembakan S5c / S8d jadi peluru GTA, `weapon_gta.cpp`; pintu #40 `FireInstantHit`) | siap (CI d859c66: server 146/146, iOS dibina dengan Weapon.cpp bertampal 2 pintu), tunggu uji akhir | belum build (kod + patch sama) | belum (F6) |
| SA-MP S9f projektil + senjata kawasan pemain lain (`weapons.cpp`: KEY_FIRE baling / detonator / sembur; `projectile_gta.cpp`: roket pada masa tembak animasi, task baling GTA + projektil, FireAreaEffect setiap frame; pintu #41 `UseDetonator` satchel ikut pemilik) | siap (CI affe89e: server 154/154, iOS dibina dengan World.cpp bertampal 2 pintu), tunggu uji akhir | belum build (kod + patch sama) | belum (F6) |
| SA-MP S9g senjata kenderaan udara pemain lain (`vehicle_weapons.cpp`: kekunci 200 macam pad PC = senapang KEY_ACTION ditahan, roket / flare KEY_FIRE, peluru berpandu KEY_ACTION + kunci KEY_HANDBRAKE 1.5 s; `vehicle_weapon_gta.cpp`: FirePlaneGuns, FireUnguidedMissile, flare AddProjectile, FireHeatSeakingMissile ke kita / kenderaan kita; hantar kekunci sendiri dari masa tembakan GTA kenderaan) | siap (CI 355e86b: server 162/162, iOS dibina), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| SA-MP S9h turret pemain lain (`vehicle_weapons.cpp`: kekunci 200 Rhino = meriam KEY_FIRE / KEY_ACTION baru, bomba / SWAT = air ditahan, aim 203 pemandu turret; `turret_gta.cpp`: arah turret ikut depan kamera mod 18 dengan kadar + had GTA, meriam = DoTankDoomAiming + letupan TANK_GRENADE pencipta ped dia, air = CWaterCannons::UpdateOne; kekunci sendiri dari LastTimeBigGunFired / GetCarGunFired; `vehicles.cpp`: aim 203 setiap kitaran sync 200 dalam kenderaan turret) | siap (CI d784283: server 169/169, iOS dibina), tunggu uji akhir | belum build (kod sama) | belum (F6) |
| SA-MP S9i-S20 + M1-M5 (`docs/SENARAI_SAMP.md`) | belum | belum | belum |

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
  `manifest.php` dulu), tetapan belum berfungsi disorok oleh skrip `MCSettingsIOS` (diuji atas HTML sebenar di Chrome).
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
  Android) + backend SDL `platform/shared/openal` (format OpenSL Android 44100 Hz stereo 16-bit 2 x 2048, jeda bila
  game jeda), sesi iOS Playback + mixWithOthers (`MCAudioSession.swift`). OpenAL.framework dibuang. Uji Linux (SDL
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
**Keputusan user 16 Dis 22:48-23:00 (juga dalam `CLAUDE.md`): buat SEMUA fasa SA-MP asli ikut susunan dulu (S8d, S8e,
S9 ... S20), uji telefon sekali bila semua siap, di server SA-MP awam yang besar (sistem SA-MP asal, BUKAN server
MALAYCITY, jadi M1-M5 tak perlu untuk ujian tu).** Jadi: bila user kata "sambung" / "langkah seterusnya" = fasa
seterusnya terus (jangan tawar uji telefon). Setiap batch tetap lulus CI (open.mp + bot) sebelum push. Crash masa uji
akhir dikesan dengan `crash.txt` (`mc/samp/test/CRASH_PANDUAN.md`). User mungkin sambung dari akaun / chat lain: repo
ni satu-satunya ingatan, jadi setiap batch mesti dicatat di sini + push.
Fasa seterusnya: **S9i** dari semakan semula 17 Dis (**`docs/SAMP_TERTINGGAL.md`** C4: payung terjun pemain lain
(objek payung + animasi), muncung Hydra pemain lain (medan tujahan Hydra dalam sync 200), nitro + hidraulik pemain lain;
semak dulu apa yang client lama + R5 buat untuk setiap satu). Lepas tu **S9j** tetapan server + carjack (B1-B4, A7),
baru S10 dialog + senarai pemain. **S9h turret pemain lain siap 17 Dis petang** (`S9_PANDUAN.md` bahagian S9h;
meriam Rhino + air bomba / SWAT ikut kekunci 200, turret ikut depan kamera aim 203 mod 18; aim turret sendiri setiap
kitaran sync 200; NPC laptop tak pandu Rhino, uji turret pemain lain = peranti kedua / server awam). **S9g senjata kenderaan
udara pemain lain siap 17 Dis petang** (`S9_PANDUAN.md` bahagian S9g; kekunci 200 = pad PC, GTA tembak ikut kekunci;
NPC laptop tak boleh terbang, uji pemain lain tembak kau = peranti kedua / server awam). **S9f roket, bom tangan, molotov, satchel + detonator, flamethrower / spray / pemadam api
pemain lain siap 17 Dis petang** (`S9_PANDUAN.md` bahagian S9f; SA-MP tiada sync projektil: game buat sendiri ikut
KEY_FIRE + bidik dia; pintu #41 satchel ikut pemilik; NPC laptop rakaman `mc_arms.rec` cukup untuk uji). **S9e
peluru pemain lain = peluru GTA sebenar siap 17 Dis petang** (`S9_PANDUAN.md` bahagian S9e, pintu #40: 206 dimain
semula macam PC, lag compensation mati = tembakan pemain lain jadi peluru GTA). **S9d tumbukan + drive-by pemandu siap
17 Dis petang** (`S9_PANDUAN.md` bahagian S9d; S9d asal A1-A4 dipecah dua ikut peraturan kerja separuh-separuh).
**S9c kill feed siap 17 Dis tengah hari** (gaya A tanpa notifikasi pulau, `S9_PANDUAN.md` bahagian S9c; user perlu
upload `gtaweap3.ttf` ke hosting `mobile/files/SAMP/fonts/gtaweap3.ttf` sebelum uji akhir). S9b peluru + rosak +
friendly fire siap 17 Dis pagi (CI bae5098), S9a mati + letupan siap 17 Dis pagi (`mc/samp/test/S9_PANDUAN.md`). S8 habis: S8d drive-by penumpang (16 Dis malam) + **S8e
keretapi (17 Dis pagi)** siap.
0. **(Ditangguh ke uji akhir, keputusan user 16 Dis) Uji iPhone S1 hingga S8e sekali: 18 langkah** (user 15 Dis 09:51 pilih uji dulu sebelum S8b; senarai disemak
   semula 15 Dis atas permintaan user: 3 pembetulan skrip + 1 semakan baru, butiran dalam log). Server: laptop Windows
   user, **samp-server 0.3.7-R2**, `gamemode0 mc_test 1`, port 7777, laptop + iPhone satu rangkaian (9 Dis: hotspot
   iPhone 172.20.10.x). NPC MC_Walker id 0, telefon id 1, pulau 2 PLAYERS. **Satu langkah setiap mesej** (tunggu
   "siap"); butiran setiap langkah dalam panduan `mc/samp/test/S2_PANDUAN.md` hingga `S8_PANDUAN.md`:
   1. **Laptop: amx** (run PAWN 50029864563, d784283): https://github.com/Eeykal46/malaycity-engine/actions/runs/50029864563/artifacts/17104855322 , salin `mc_test.amx` ke `gamemodes`
      (ganti), folder `npcmodes` ke folder server (ganti semua: `mc_walk.amx` + `recordings/mc_walk.rec` + `mc_show.rec` +
      `mc_aim.rec` + `mc_drive.rec` + `mc_surf.rec` + `mc_arms.rec`). amx sebelum 16 Dis malam tiada `/s8c` + `mc_surf.rec`, sebelum 17 Dis
      pagi tiada `/s8e` + `/s9a` + `/s9b`, sebelum 17 Dis tengah hari tiada `/s9c`, sebelum 17 Dis petang tiada `/s9d`
      + `/s9e` + `/s9f` (+ `mc_arms.rec`), sebelum 17 Dis 17:15 tiada `/s9g`, sebelum 17 Dis 18:20 tiada `/s9h`.
   2. **Laptop: server.** `server.cfg` tambah `maxnpc 1` (baris lain kekal), pastikan `samp-npc.exe` ada, jalankan
      `samp-server.exe` (Windows Firewall tanya: tanda Private + Public, Allow access). Konsol `phase S9h` (`phase S8a` hingga `S9g`
      = amx lama: ganti dengan amx langkah 1),
      `[TEST S6] vehicles created: 1 (Infernus), 2 (Sultan), 3 (NRG-500)`, `ConnectNPC MC_Walker`,
      `[npc:join] MC_Walker ...`, `walker MC_Walker spawned`.
   3. **iPhone: pasang IPA** (run iOS 50029864564, d784283; ada kod client S9h):
      https://github.com/Eeykal46/malaycity-engine/actions/runs/50029864564/artifacts/17105410359, SA-MP ON, MAIN. iOS tanya
      Local Network: **Allow** (tertekan Don't Allow: Tetapan > MalayCity > Local Network ON).
   4. **S2** (`S2_PANDUAN.md` langkah 4-10): skrin muat, pilih kelas, `>` `>` SPAWN ditolak, `<` **SPAWN polis
      CLASS 02**, 14 langkah automatik setiap 5 s (spawn semula langkah 12 kini di y -1680, jauh dari kenderaan), SPAWN
      lepas ForceClassSelection (konsol `[TEST S2] done`).
   5. **S1 gmx** (S2 langkah 11): taip `gmx` dalam konsol. Telefon `SERVER RESTARTING…` → `RECONNECTED` → pilih kelas
      `CLASS 01`. Tunggu konsol `walker MC_Walker spawned` + `[TEST S1] id 1: N test values kept from before gmx cleared`.
   6. **S3** (`S3_PANDUAN.md` langkah 5-8): kekal CLASS 01, SPAWN, langkah S3 1-12 automatik + nametag, langgar NPC,
      jalan jauh > 70 m.
   7. **S4** (`S4_PANDUAN.md` langkah 4-10; langkah 11 `/q` buat paling akhir): berdiri dekat MC_Walker (gelembung
      langkah 6), ketik log chat, `hello`, `/s4`, `/nosuchcommand`, `/interior`, `/save rumah cj`, `/rs rumah cj`,
      (pilihan `/rcon login`).
   8. **S5a** (`S5_PANDUAN.md` langkah 4-6): `/s5`: bintang, mabuk, kung fu, graviti, campak, tarian, MC_Walker
      melambai, wang.
   9. **S5b** (bahagian S5b langkah 3-6): panel kekunci ALT 2 Y N H TAB, lepas tu `/s5b`: jetpack, angkat tangan + F,
      telefon, tari + kayu bedik + F, bir + butang tumbuk, rokok, wain, sprunk + F, kencing, gari, angkat barang, lepas
      tu MC_Walker buat semua termasuk jetpack.
   10. **S5c** (bahagian S5c langkah 3-4; jangan `/q` langkah 5): `/s5c`: Desert Eagle bidik MC_Walker + tembak, M4
       bidik, SetPlayerArmedWeapon, SetPlayerAmmo, Reset, lepas tu MC_Walker pegang M4, bidik, tembak, Desert Eagle.
   11. **S6a** (`S6_PANDUAN.md` langkah 3-7): 3 kenderaan di jalan utara spawn, pilihan naik NRG-500, lepas tu `/s6`:
       naik Infernus sendiri, pandu, asap, lompat balik, pusing selatan, melonjak **sambil berpusing** (baru:
       SetVehicleAngularVelocity), RemovePlayerFromVehicle, Sultan pemandu, penumpang, keluar sendiri.
   12. **S6b** (langkah 8-9; langkah 10 perlu peranti kedua): `/s6b`: Sultan pindah ke jalan MC_Walker, MC_Walker
       duduk pemandu lalu pandu ke barat, brek, asap nyawa 600, undur balik, keluar terus dan jalan semula.
   13. **S6c** (langkah 11-12): `/s6c`: titik pintu merah Sultan dari 11 m, panel kerusi di sisi Sultan, ketik
       Passenger seat = lari + naik penumpang, keluar, ketik Driver seat = naik pemandu.
   14. **S7a** (`S7_PANDUAN.md` langkah 3-5): `/s7`: Buffalo hitam, enjin + lampu + bonet + but + anak panah, pintu +
       tingkap, penggera + kunci, kerosakan, hilang + muncul dengan kerosakan, plat MC S7A + respawn, interior 5 / 0,
       kau pandu + langgar, keluar, nyawa 0 = meletup 25 m di depan, bangkai hilang.
   15. **S7b** (langkah 6-8): `/s7b`: trak + treler, rempuh NRG-500 sampai tumbang, penumpang Sultan, treler lompat ke
       trak, pandu trak + treler ke barat, treler dilepas, MC_Walker pandu Sultan tembus trak kau.
   16. **S8a** (`S8_PANDUAN.md` langkah 3-6): `/s8`: Savanna warna 128 / 200, komponen + paintjob + warna dari server,
       dunia maya 10 -> 0, hon = siren (MC_Walker NPC tak ikut naik: biasa), Loco Low Co sebagai penumpang (bengkel tak
       buka) lalu pemandu (beli + Respray + keluar). Pilihan: Infernus ke Pay 'n' Spray Idlewood, warna patut kekal
       merah.
       Lepas tu **S8b** (`S8_PANDUAN.md` bahagian S8b): `/s8b`: kereta polis, kau penumpang depan, tangan bergari
       di belakang sambil duduk, gari dibuka, keluar. Log telefon `cuffed bit on` / `off`.
       Lepas tu **S8c** (`S8_PANDUAN.md` bahagian S8c): `/s8c`: kau atas bumbung Sultan masa MC_Walker pandu (kau
       kekal atas, jangan sentuh kayu bedik), lepas tu kau pandu Sultan perlahan dan MC_Walker atas bumbung ikut
       kereta. Log telefon `surfing: on vehicle 2` + `MC_Walker (id 0) surfing on vehicle 2`.
       Lepas tu **S8d** (`S8_PANDUAN.md` bahagian S8d): `/s8d`: Greenwood, penumpang depan dengan Micro Uzi, H =
       drive-by, bidik + tembak keluar tingkap, H = duduk semula, keluar.
       Lepas tu **S8e** (`S8_PANDUAN.md` bahagian S8e): `/s8e`: Unity Station, Brown Streak + 3 gerabak, kau pandu
       (pecut, kamera belakang keretapi), brek, keluar = lompat 2.5 m, duduk gerabak 1, RemovePlayerFromVehicle. Log
       telefon `train N (model 538): carriages ... (3 of 3)` + `exit train N: jumped out 2.5 m`.
       Lepas tu **S9a** (`S9_PANDUAN.md`): `/s9a`: kau mati + spawn semula, letupan kecil 12 m timur, stunt bonus
       off / on (log). Lepas tu **S9b**: `/s9b`: Desert Eagle, tembak MC_Walker (konsol `OnPlayerWeaponShot` +
       `OnPlayerGiveDamage ... 46.2`), tembak dinding (`hit type 0`), pasukan 3 = tembak lagi tanpa `GiveDamage`.
   17. **Latar belakang** (baru, S1 sambung semula belum ada langkah uji): Home, tunggu 30 s, buka app: `RECONNECTING…`,
       ~10-20 s lepas tu pilih kelas semula, SPAWN. Konsol `id 1 left, reason 0` lalu `joined`.
   18. **`/q`** (app tutup), lepas tu hantar `log.txt` + konsol laptop + `SAMP/savedpositions.txt` +
       `SAMP/rawpositions.txt` + gambar/rakaman skrin (S5b: jetpack, tari, botol, gari, MC_Walker jetpack, panel kekunci;
       S5c: kau tembak, MC_Walker bidik + tembak; S6a: langkah 1-10; S6b: langkah 2-5; S6c: langkah 1-5 panel kerusi +
       kamera dipusing; S7a: langkah 1-14; S7b: langkah 1-11; S8a: langkah 1-10; S8b: langkah 3; S8c: langkah 2 + 6;
       S8d: langkah 2-3; S8e: langkah 1, 2 (pandu), 4 (keluar), 6 (dalam gerabak)).
   Lepas user OK: tick `diuji` dalam `SENARAI_SAMP.md` (S1 + S2 + S3 + S4 + S5a + S5b + S5c + S6a + S6b + S6c + S7a + S7b +
   S8a + S8b + S8c + S8d + S8e + notis + nametag + chat + panel kekunci + panel kerusi; sambung semula lepas latar belakang (langkah 17);
   "Matikan single player" jadi 14/14 kalau `log.txt` ada `single player disabled:` untuk
   `SurfaceInfos_c::CreatesWheelDust` / `CreatesWheelSpray` + `Fx_c::AddWheelDust` / `AddWheelSpray` (kereta dipandu
   S6a)) dan `PELAN_FASA.md`. Gagal: "Kalau pelik" dalam panduan S2/S3/S4/S5/S6/S7/S8; masalah sambungan:
   `S1_PANDUAN.md` bahagian akhir (firewall, Local Network).
1. **S5a + S5b + S5c + S6a** (kod siap 13-14 Dis, CI 46258ee + c84f16b + ba202f0 + 12231ca lulus): diuji sekali
   dengan langkah 0. Perkara S5b yang hanya telefon boleh sahkan (CI tiada GTA): pose gari (pintu #27, nilai tulang R5
   + w dikira semula), jetpack MC_Walker nampak (pintu #28), botol di tangan kanan (ofset client lama), butang tumbuk
   keluar masa pegang botol, kesan air kencing, gerak tari ikut kayu bedik. S5c: senjata di tangan MC_Walker, pose
   bidik (task senjata + IK lengan ke titik), strafe semasa bidik, kilat / asap / bunyi / kelongsong tembak MC_Walker
   tanpa peluru, mod kamera + sasaran kunci telefon sampai server (konsol langkah 2-3). S6a: kenderaan duduk atas
   jalan (z + 0.25), butang kereta + animasi naik, kekunci dari pedal (minyak / brek / brek tangan) + butang hon,
   asap nyawa 500, SetVehiclePos dengan kau dalam kereta, pusing 180, lonjak 0.2, animasi keluar RemovePlayerFromVehicle,
   PutPlayerInVehicle pemandu lalu penumpang (keluar kerusi lama dulu), keluar penumpang, sudut z dalam sync (konsol
   langkah 6). S6b (CI tiada GTA): Sultan NPC bergerak licin ikut sync (pedal dari kekunci dengan status
   `STATUS_PLAYER_PLAYBACKFROMBUFFER`, pembetulan R5, putaran slerp), tak tenggelam / terapung (z rakaman 13.2
   anggaran), tayar berpusing + roda depan membelok, asap nyawa 600, undur dengan muka kekal ke barat, ped duduk
   pemandu dengan tangan di stereng, keluar terus bila sync 207; dengan peranti kedua: kerusi penumpang, animasi lari ke
   pintu + duduk (TASK_ENTER_CAR), animasi keluar (TASK_LEAVE_ANY_CAR).
2. **S6c butang G** (kod siap 14 Dis 17:30): diuji sekali dengan langkah 0. Perkara yang hanya telefon boleh sahkan
   (CI tiada GTA; mcui diuji dalam Chromium dengan mesej palsu): titik pintu betul-betul di pintu (sisi kotak kenderaan,
   aras kerusi; unjuran `CSprite::CalcScreenCoors`), titik + wayar licin ikut kamera, panel tak tutup chat / panel
   kekunci / butang GTA (zon 44-82 % lebar, 37-74 % tinggi), ketik baris kena panel (kawasan sentuh `setHots`) bukan
   game, task naik R5 (lari ke pintu, 3 s lalu duduk terus), nama GXT betul (contoh Sultan / NRG-500), "Entering..."
   juga bila naik dengan butang kereta GTA, panel hilang bila beku (`TogglePlayerControllable 0`). Ubah ikutan
   permintaan user lepas uji (jarak 8 / 15 m, zon panel, ikon). Panel kekunci: ESC ditambah di S11.
3. **S7a keadaan kenderaan** (kod siap 14 Dis malam): diuji sekali dengan langkah 0. Perkara yang hanya telefon boleh
   sahkan (CI tiada GTA): bunyi enjin + lampu ikut params, bonet / but / pintu terbuka (OPEN_CAR_DOOR_A_BIT) dan kekal,
   kaca tingkap hilang (`SetWindowOpenFlag` nod pintu), penggera (CarAlarmState 20 s), pintu berkunci (task naik gagal),
   anak panah + blip objektif warna 1006 (`ChangeBlipColour` lepas `SetEntityBlip`), kerosakan nampak (bampar / bonet
   tercabut, cermin retak, lampu pecah, tayar pancit) dan dibaiki bila respawn (`Fix` dulu), plat `MC S7A`
   (`CustomCarPlate_TextureCreate`), kereta bukan dipandu kebal (tembak / langgar tak kemek), langgar = RPC 106,
   nyawa 0 = api + letupan, bangkai hilang (server 0.3.7 respawn ~10 s dulu).
4. **S7b sync kenderaan tambahan** (kod siap 14 Dis malam): diuji sekali dengan langkah 0. Perkara yang hanya telefon
   boleh sahkan: motosikal tumbang = sync 209 (bacaan matriks GTA lulus semakan paksi open.mp), kenderaan kosong pemain
   lain ikut licin, treler lompat ke penyambung (`SetTowLink(cab, true)`) dan ikut trak (pautan tunda GTA + sync 210),
   `GetVehicleTrailer` kekal semasa pandu, treler dilepas, Sultan NPC tembus trak (pintu #29-#32).
5. **S8a mod kenderaan + bengkel mod** (kod siap 15 Dis pagi): diuji sekali dengan langkah 0. Perkara yang hanya
   telefon boleh sahkan (CI tiada GTA / skrip carmod1): rupa komponen (roda Cutter, bampar) + paintjob (`SetRemap`),
   warna 128-255 betul dan tak berkelip (pintu #35), bunyi siren addsiren + butang hon (pintu #36 + masa dicipta),
   bengkel Loco Low Co buka sendiri bila pemandu berhenti di pintu, tak buka bila penumpang (pintu #34 09D3), menu
   bengkel (skrip SA-MP PC carmod1 jalan atas GTA mudah alih?), event bengkel sampai server (pintu #33 09C6), mod kekal
   lepas keluar, tiada crash. Kalau `mod shop check (script 09D3` tiada dalam log: `SAMP/script.img` bukan SA-MP (tanya
   saiz fail). S8b (gari penumpang, chat lain 15 Dis) + S8c (surfing, 16 Dis) siap.
6. **S8c surfing kenderaan** (kod siap 16 Dis malam): diuji sekali dengan langkah 0 (langkah 16). Perkara yang hanya
   telefon boleh sahkan (CI tiada GTA): garis turun jumpa Sultan bawah ped (`surfing: on vehicle 2`), kunci licin masa
   MC_Walker pecut / brek / undur (ped tak tergelincir, tak menggigil), boleh jalan atas bumbung bila kayu bedik ditekan,
   lompat lepas, MC_Walker (rakaman `mc_surf`, offset anggaran z 1.7) papar atas bumbung + ikut kereta kau tanpa anim
   jatuh (kolisi ped mati), tiada crash. S8d drive-by (16 Dis malam) + S8e keretapi (17 Dis pagi) siap.
7. **S8e keretapi** (kod siap 17 Dis pagi): diuji sekali dengan langkah 0 (langkah 16) dan di server besar (keretapi
   pemain lain). Perkara yang hanya telefon boleh sahkan (CI tiada GTA): keretapi muncul atas landasan Unity Station
   (CREATE_MISSION_TRAIN, nod terdekat) dengan 3 gerabak, tiada pemandu AI, pecut / brek gerakkan keretapi, kamera
   belakang keretapi (bukan kamera sinematik tepi landasan), keluar lompat 2.5 m + kamera kembali, gerabak 570 dari panel
   G duduk terus, keretapi pemain lain ikut laju landasan + letak semula > 10 m (server besar), DestroyVehicle buang
   semua tanpa crash (pemain dalam gerabak dikeluarkan dulu).
8. (Tak menghalang) GL 0x500 sekali-sekala, fon gtaweap3 dari data (S9), reaksi AI ped pemain lain bila dilanggar /
   dibidik (keputusan AI misi lalai; tutup di S5/S9 kalau nampak), ikon AFK nametag (S5), huruf bukan ASCII dalam
   gelembung chat + nametag (atlas cp1252), emoji MALAYCITY dalam chat (M1+).

Sejarah S1 (9-10 Dis, penuh dalam `docs/NOTA.txt`): server ujian open.mp dicuba lalu user pilih samp-server 0.3.7-R2;
uji 1 crash pool ColModel → pintu #23 (diuji 10 Dis 08:52, tiada crash); CI `Uji SA-MP` (open.mp Linux + client tanpa
GTA) lulus; notis dalam game ditukar ke pulau gaya launcher + semua English (user 11:03: "notification lain chat lain");
S2 demo → user pilih A2 gaya launcher (11:03), "Seterusnya" (11:19) → S2 dibina.

## Tunggu user
- (Ditangguh ke uji akhir) "Siap" untuk langkah 2 (amx + `npcmodes` + IPA kini baru untuk S8e: ulang langkah 1 + 3),
  lepas tu langkah satu-satu.
- Uji S1 hingga S8e sekali dengan server laptop (log telefon + konsol server + gambar / rakaman),
  `mc/samp/test/S3_PANDUAN.md` + `S4_PANDUAN.md` + `S5_PANDUAN.md` + `S6_PANDUAN.md` + `S7_PANDUAN.md` + `S8_PANDUAN.md`.
- **Fon kill feed (S9c)**: user upload `gtaweap3.ttf` (folder SA-MP PC, atau APK lama `assets/mcui/f/`) ke hosting
  `mobile/files/SAMP/fonts/gtaweap3.ttf` sebelum uji akhir (tanpa fail ni kill feed tunjuk nama senjata, bukan ikon).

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
| 10 Dis 2026 | chat lain (sambung) | S1: crash pool ColModel dibaiki (pintu #23, diuji 08:52 tanpa server), CI `Uji SA-MP` (open.mp Linux + client tanpa GTA) lulus, notis dalam game gaya pulau launcher + semua English. **S2 Spawn kod siap 14:10**: `pemain_saya.cpp` (RPC 128/129/52/68/74/53 asas/118, 12/13/19/153/156/15/14/66, kamera 157/158/162 dari S16) + `game.h` → `pemain_gta.cpp` (GTA ikut nama, tiada hook) + mcui skrin pilih kelas A2 gaya launcher; PAWN langkah 1-14; CI iOS 48484267691 + Uji SA-MP 48484267715 (bot Uji_C, semua semakan client + server) LULUS. Tunggu uji iPhone. |
| 10 Dis 2026 | chat lain (sambung) | 14:15 user minta semua kod English sebelum uji (komen + dokumen boleh Melayu; pilih: fail/folder tukar, log English, dokumen Melayu). 70 fail/folder dinamakan semula (mc/pintu→mc/doors, mc/samp/uji→mc/samp/test, platform/kongsi→platform/shared, mc_uji→mc_test, rangkaian→network, pemain_saya→local_player, ...), ~630 nama kod + ~700 rentetan (log, UI mcui + launcher, PAWN, CI, alat) ke English, protokol semakan CI ikut nama baru. Semak tempatan lulus (C++ teras, arm64 game_mobile + 18 unit bertampal, client ujian dibina + jalan, JS, Python, YAML). Peraturan "Kod semua English" dalam CLAUDE.md. CI a8db493 lulus: PAWN 48490665702, SA-MP test 48490665701 (Test_A/B/C 0 gagal, server 5/5), iOS 48490665163 (IPA 16375380156). |
| 13 Dis 2026 | chat lain (sambung) | 11:22 user: "nanti aku test, langkah seterusnya" → **S3 Jalan kaki + pemain lain kod siap**: teras `remote_players.cpp` (RPC 32/163/11/72/80/69 + 48 log sahaja, paket 207/208) + hantar 207 (68 bait, kadar client lama) + 205 dalam `local_player.cpp`; jambatan `remote_gta.cpp` (ped skrip CCivilianPed MISSION_CHAR kalis cedera, `CTaskSimpleGoToPoint` jalan/lari/pecut ikut laju, pindah > 4 m, blip radar; quaternion SA-MP), tiada hook/pintu baru. PAWN S3 (CLASS 01 = urutan 12 langkah), NPC `MC_Walker` (`npc/mc_walk.pwn` + rakaman `make_rec.py`, `pawn.yml` → amx/npcmodes), CI bot MC_Walker + Test_D (semakan `line:`/`count:`). Demo nametag A/B/C dihantar (tunggu pilihan). CI 128cc10: semua lulus kecuali log RPC 48 (server 0.3.7 tak hantar, 0.3.DL sahaja) → semakan dibuang. **CI 994a281 lulus**: PAWN 49064672798 (amx 16655297685), SA-MP test 49064672830 (Test_A/B/C, MC_Walker, Test_D 0 gagal; server 11/11), iOS 49064672770 (IPA 16655696090, unit gagal 0). |
| 13 Dis 2026 | chat lain (sambung) | 12:15 user pilih **nametag B** + tanya uji S1 + S2 + S3 sekali → jawapan boleh (NPC dari awal, S2 polis → gmx → CLASS 01 = S3), langkah 1 laptop diberi. **Nametag gaya B siap**: teras `font.cpp` (stb_truetype v1.19, atlas ASCII saiz piksel tepat, kerning) + fon Liberation Sans Bold (OFL, asal) dalam `mc/ui/mcui/f` lewat `mc_samp_platform_load_asset` baru (iOS + client ujian), `nametags.cpp` (CSS demo x tinggi skrin/390; kotak nama 11 px garis dasar 8 px diukur dalam Chrome pada 7 skala), `nametag_of` dalam `remote_players.cpp`; `game_mobile/nametags_gta.cpp` dalam pintu 2D sedia ada (tekstur RW 8888 macam plat nombor, CSprite2d, tulang 8 + z 0.25 + jarak x 0.0475, jarak + garis pandang InitGame). `tools/nametag_check` (kod teras atas latar demo `&tags=0`): 4 tag lulus lawan demo Chrome, gambar banding dihantar. CI c4a3c74 lulus: iOS 49067211430 (IPA 16656730593, unit gagal 0, fon dalam bundle), SA-MP test 49067211434 (semua 0 gagal). |
| 13 Dis 2026 | chat lain (sambung) | 20:20 user "nanti aku test, langkah seterusnya" → demo log chat A/B/C; 20:33 "aku nak A" → **S4 Chat kod siap**: teras `chat.cpp` (93, 101 dua arah, 50, 59, paket 201 /rcon, /q /quit /save /savepos /rs /interior, cp1252 ⇄ UTF-8, palet warna lalai SA-MP), mcui log chat gaya A `#ch` (sama demo: `check_chat.py` PASS) + bar chat dihubung + kawasan sentuh berbilang (`setHots`), iOS papan kekunci (`kbh`) + WebView tak skrol, gelembung chat `bubble_layout` (`check_bubble.py` PASS), `/save` ke `SAMP/` + `/q` tutup app. PAWN S4 (`/s4` 6 langkah), CI Test_D taip lewat bar chat + rcon CI. Panduan `S4_PANDUAN.md`. **CI a6d583a lulus**: PAWN 49111701564 (amx 16674864497, tiada amaran), SA-MP test 49111701599 (Test_A/B/C, MC_Walker, Test_D 0 gagal: chat dua arah, 3 warna, kod warna, 140 huruf, cp1252, chat + gelembung dari MC_Walker, /interior, /save + /rs fail betul, Unknown command, /rcon login success 1, /q; server 16/16), iOS 49111701516 (IPA 16675795019, unit gagal 0/1173, Swift tiada amaran). |
| 13 Dis 2026 | chat lain (sambung) | 20:59 user "nanti aku test, langkah seterusnya" → S5 dibahagi 3 batch; **S5a keadaan pemain kod siap**: teras `player_state.cpp` (RPC 18/20 wang, 133 wanted, 35 mabuk turun 1 setiap frame + kesan > 2000 + paket 205 nilai SA-MP, 146 + InitGame graviti, 90 laju, 34 skil + StreamIn 11 skil, 89 gaya lawan + StreamIn, 86/87 animasi pemain sendiri + pemain lain, pustaka diminta dulu had 5 s), jambatan `state_gta.cpp` (badan opcode 0109, 052C, 07FE, 04ED/04EE, 0812 dipanggil terus), task jalan pemain lain tunggu animasi, pintu #24 `DrawWanted` + #25/#26 graviti (`mc_gravity.h`). PAWN `/s5` 14 langkah, CI Test_D `/s5` + 30 semakan, panduan `S5_PANDUAN.md`. `MC_SAMP_PHASE` S5 (S4 IPA tunjuk "S3", terlepas). CI d0c4ad2: satu semakan gagal (kesan mabuk pertama 199: tahap turun dulu) → 46258ee ikut urutan client lama. **CI lulus**: PAWN 49114458155 (amx 16676596486, tiada amaran), SA-MP test 49115090782 (semua bot 0 gagal, server 20/20), iOS 49115090806 (IPA 16676229367, unit gagal 0/1175, pintu #24-#26 dibina). |
| 13 Dis 2026 | eeeykal46 | Malam, user "nanti aku test, langkah seterusnya" → demo 4 konsep S5b, user pilih gaya 4 panel kekunci + tema app lama ("kau tengok app lama aku guna yang tu" = butang C13 Armor Plate), demo C13 → "ok". **S5b special action kod siap**: teras `special_action.cpp` (RPC 88 ikut client lama + R5: jetpack, angkat tangan, telefon, tari 4 gaya + gerak kayu bedik, bir / rokok / wain / sprunk + butang tumbuk = teguk (mabuk +1250), kencing + kesan air, gari, angkat barang; F hentikan; lapor sync 207 susunan R5 + animasi u32 jadual 1811 `anim_names.cpp`; pemain lain ikut sync, forcesync tak dimula semula), `keys.cpp` (ALT F 2 + Y N H bait senjata), jambatan `special_gta.cpp`, pintu #27 tulang gari + #28 jetpack pemain lain (`Ped.cpp`), mcui panel `#kp` C13. PAWN `/s5b` 24 langkah + NPC `mc_show.rec`, samp_test pencetus `on:`, CI Test_D 53 semakan S5b + server 17. **Pertama kali CI SA-MP dijalan penuh dalam sesi** (pawncc + open.mp linux-x86 + i386): 2 log silap dibaiki sebelum push, 3 pepijat dijumpa (henti-dulu aksi pemain lain, kiraan jetpack, forcesync dimula semula). **CI c84f16b lulus**: PAWN 49122247375 (amx 16678878714), SA-MP test 49122247351 (semua bot 0 gagal, server 37/37), iOS 49122247325 (IPA 16679821805, unit gagal 0/1179). |
| 14 Dis 2026 | chat lain (sambung) | 01:20 user "nanti aku test, langkah seterusnya" (S5b dari chat lain ditarik dulu) → **S5c aim + senjata kod siap**: teras `weapons.cpp` (RPC 22/21/67/145 dipindah dari S9, paket 203 hantar ikut kadar R5 + terima, 204 slot berubah + sasaran kunci, bidik / tembak pemain lain dari kekunci 207 + mod kamera 203), jambatan `player_gta.cpp` (senjata, aim kamera aktif, slot, lock-on; SetPlayerArmedWeapon lewat m_nChosenWeapon macam SA-MP PC) + kekunci bidik / tembak dalam 207, `weapon_gta.cpp` baru (pemain lain: senjata 0 peluru di tangan, skil PRO berkembar, task CTaskSimpleUseGun macam AI GTA + titik bidik lewat instansiasi templat, strafe, kesan tembak ikut animasi tanpa peluru). Tiada pintu / UI baru. PAWN `/s5c` 10 langkah + NPC `mc_aim.rec`, CI pencetus aim / fire + 8 semakan server. Semak tempatan lulus (arm64, clang, client ujian). **CI ba202f0 lulus**: PAWN 49143778981 (amx 16688731383, tiada amaran, `mc_aim.rec` 190 blok), SA-MP test 49143778899 (Test_A/B/C, MC_Walker, Test_D 0 gagal; server 45/45: langkah 2 Desert Eagle 38 peluru lepas tembak + mod 53 + sasaran MC_Walker, langkah 8 MC_Walker mod 53), iOS 49143778871 (IPA 16688094514, unit gagal 0/1181). |
| 14 Dis 2026 | chat lain (sambung) | 11:37 user "nanti aku test, langkah seterusnya" → S6 dibahagi 2 batch; **S6a kenderaan + pemain sendiri kod siap**: teras `vehicles.cpp` (RPC 164/165/159/160/147/91/70/71, 26/154 terima log sahaja, RPC 26 bila task naik GTA bermula, 154 bila task keluar bermula kecuali lepas RPC 71 macam SA-MP PC, paket 200 63 bait + 211 24 bait ikut kadar client lama), jambatan `vehicle_gta.cpp` baru (kenderaan dicipta macam CREATE_CAR tanpa letak atas jalan, buang = keluarkan penghuni + DELETE_CAR, warp masuk pemandu / penumpang, TASK_LEAVE_ANY_CAR, data sync dari pedal + bendera GTA + butang sentuh bingkai 0), pemain sendiri keluar serta-merta bila SetPlayerPos / SpawnPlayer / ClearAnimations dalam kenderaan; baiki S5c butang tembak dipaksa nampak. Tiada pintu / UI baru. PAWN `/s6` 11 langkah + 3 kenderaan, game palsu kenderaan + pencetus enter / drive / exit, CI Test_D 27 + MC_Walker 4 + server 14 semakan S6. Semak tempatan lulus (arm64, clang teras, client ujian). **CI 12231ca lulus**: PAWN 49210283120 (amx 16716232582, tiada amaran), SA-MP test 49210283147 (Test_A/B/C, MC_Walker, Test_D 0 gagal; server 59/59: bot naik Sultan sendiri (RPC 26 → OnPlayerEnterVehicle), pandu 14.9 m, nyawa 500, 0.5 m dari mula, sudut z 180, RemovePlayerFromVehicle tanpa OnPlayerExitVehicle, PutPlayerInVehicle pemandu lalu penumpang (open.mp hantar SetPlayerPos dulu: bot keluar serta-merta), keluar sendiri → OnPlayerExitVehicle; MC_Walker nampak RPC 26 / 154 Test_D), iOS 49210283042 (IPA 16715708598, unit gagal 0/1183). |
| 14 Dis 2026 | eeeykal46 | 12:24 user "nanti aku test, langkah  seterusnya" (lepas S6a dari chat lain) → demo butang G 4 konsep (skill malaycity-ui, `tools/demo/demo_g.html`); sementara tunggu pilihan, **S6b pemain lain dalam kenderaan kod siap**: teras `vehicles.cpp` (terima 200 + 211 format open.mp `PlayerVehicleSync` / `PlayerPassengerSync::write`, ped mesti di kerusi sync macam R5 `StoreInCarFullSyncData`, kerusi lain = keluar dulu, animasi RPC 26 ditunggu 3 s / RPC 154 2.5 s, RPC 26 / 154 = task GTA naik / keluar, sync 207 dalam kenderaan = keluar terus kecuali aksi khas 3 / 4; nyawa nametag dari 200 / 211), jambatan baru `remote_vehicle_gta.cpp` (WARP_CHAR_INTO_CAR / FROM_CAR, TASK_ENTER_CAR_AS_DRIVER / PASSENGER, TASK_LEAVE_ANY_CAR; kenderaan pemandu pemain lain status `STATUS_PLAYER_PLAYBACKFROMBUFFER` + pedal / stereng dari kekunci macam `ProcessControlInputs`, pembetulan R5: laju + tolakan 0.06 / lompat > 8 m, putaran slerp 0.75 + laju pusing dihad, heli / kapal terbang / bot ikut ramalan, nyawa, hon, siren, condong). Tiada pintu / UI baru. PAWN `/s6b` 8 langkah + NPC `mc_drive.rec` (rakaman pemandu 67 bait, OnNPCEnterVehicle / OnNPCExitVehicle disahkan dari decomp samp-npc), CI MC_Walker dipandu server (drive / enter / exit) + Test_D nampak semua, timeout 20 min. **CI tempatan penuh lulus** (open.mp + bot: Test_A/B/C, MC_Walker, Test_D 0 gagal; server 67/67). 13:12 user pilih G no 2 sebagai butang bulat "G" (ikon ditukar kemudian), 13:16 minta demo no 3 gaya FiveM → demo pusingan 2 dihantar (`g_2b` bulat + `g_3a`-`g_3d` FiveM: teks 3D di pintu, interact titik + senarai, target mata, teks bantuan GTA V); 13:25 user pilih 3b tema launcher → pusingan 3 (`g_3b1`-`g_3b4`: tab, nav, PLAY, terminal) dihantar, tunggu pilihan. **CI e18d1bc lulus**: PAWN 49218405247 (amx 16719457609, tiada amaran, `mc_drive.rec`), SA-MP test 49218405203 (Test_A/B/C, MC_Walker, Test_D 0 gagal; server 67/67), iOS 49218405284 (IPA 16719178697, compile + link rc 0). |
| 14 Dis 2026 | eeeykal46 | S6c butang G: panel kerusi 3b1 hidup (user OK demo 16:50) — teras `seat_panel.cpp`, jambatan `seat_gta.cpp` (task naik R5 3 s), mcui `#gx` + ikon user, PAWN `/s6c`, pencetus samp_test `tap:`; CI 62c749c lulus (PAWN 49254696123, iOS 49254695932, SA-MP test 49254695979). Tunggu uji iPhone S1-S6c. |
| 14 Dis 2026 | eeeykal46 | 17:58 user "ok, nanti aku test, langkah seterusnya" -> S7 dibahagi 2 batch; 21:42 "sambung" -> **S7a keadaan kenderaan kod siap**: teras baru `vehicle_state.cpp` (RPC 24 / 161 params, 106 dua arah, 136 mati / tenggelam + bangkai 15 s, 123 plat, 65 interior, kebal R5, enjin / lampu setiap frame), jambatan baru `vehicle_state_gta.cpp` (CDamageManager + Fix / SetupDamageAfterLoad, OpenDoor, tingkap, kunci, penggera, blip objektif + ChangeBlipColour, proofs, bIsDrowning, plat, SetAreaCode), PAWN `/s7` 14 langkah, pencetus `crash`, `S7_PANDUAN.md`. CI tempatan lulus (Test_D 259, MC_Walker 56, server 85/85); CI 92ed7ec lulus (PAWN 49306476232, iOS 49306476195, SA-MP test 49306476480). Tunggu uji iPhone S1-S7a. |
| 14 Dis 2026 | eeeykal46 | 23:03 user "nanti aku test, langkah seterusnya" → **S7b sync kenderaan tambahan kod siap**: teras baru `vehicle_sync.cpp` (sync 209 hantar ikut R5: kenderaan kosong bergerak dalam 90 m, paling dekat / penumpang pertama, 100 ms, maks 3 sebingkai, paksi ortonormal untuk semakan open.mp; terima + langkau 100 ms; RPC 148 / 149 / 167; treler dalam sync 200 hantar 0 bila tiada + terima sambung / lepas; sync 210 hantar selepas 200 + terima), jambatan baru `vehicle_sync_gta.cpp` (SetTowLink / BreakTowLink, ikut sync macam R5, pintu `mc_samp_no_collision`), pintu #29-#32 dalam 4 `ProcessEntityCollision`, `matrix_from_quat` dikongsi (`remote_gta`), PAWN `/s7b` 11 langkah, pencetus `push`, `S7_PANDUAN.md` S7b. Semakan tempatan (build, aarch64, pawncc) lulus; CI tempatan penuh + CI GitHub tengah jalan. Tunggu uji iPhone S1-S7b. |
| 15 Dis 2026 | eeeykal46 | S7b CI: 1ea31b2 lulus semua (PAWN, iOS, SA-MP test). Log CI tunjuk game palsu tiada geseran (dua bot berbalas 209 motosikal tanpa henti) → c196731 geseran palsu + ped ikut kenderaan yang ditolak; 4f7654c log 209 ikut kenderaan (had 20 baris seluruh sesi sorok sync Sultan). 4f7654c: PAWN + SA-MP test lulus, iOS dibatalkan GitHub (tiada langkah dijalankan, bukan kod) → commit docs ni cetus build iOS semula. Link amx + IPA (1ea31b2) dalam langkah 0.1 / 0.3. |
| 15 Dis 2026 | eeeykal46 | Build iOS semula 030910b LULUS (49330780538, IPA 16775858983, kod sama 4f7654c) + PAWN 49330780626 (amx 16776277721). Link langkah 0.1 / 0.3 ditukar ke run ni. Tunggu user uji iPhone S1-S7b; seterusnya S8 Kenderaan 3. |
| 15 Dis 2026 | eeeykal46 | 08:22 user "sambung" → **S8a mod kenderaan + bengkel mod kod siap**: teras baru `vehicle_mods.cpp` (StreamIn warna 0-255 + komponen + paintjob + warna badan, RPC 96 terima jenis 1-4 + hantar dari skrip, RPC 57, warna server dikekalkan setiap frame kecuali dalam bengkel) + `vehicle_components.cpp` (jadual komponen sah open.mp SDK MIT), jambatan baru `vehicle_mods_gta.cpp` (REQUEST / ADD / REMOVE_VEHICLE_MOD, SetRemap, warna, siren addsiren), pintu #33-#36 (09C6 + 09D3 `script13.cpp`, warna 128-255 `VehicleModelInfo.cpp`, `UsesSiren` `Vehicle.cpp`), `vehicles.cpp` StreamIn warna badan + siren, `vehicle_gta.cpp` siren masa dicipta (warna kini oleh teras). Pencetus CI `modshop`, PAWN `/s8` 10 langkah (Savanna, Loco Low Co penumpang lalu pemandu), `S8_PANDUAN.md`. Tunggu CI + uji iPhone S1-S8a. |
| 15 Dis 2026 | eeeykal46 | S8a CI 2270a21 lulus semua: PAWN 49433201725 (amx 16828739833), iOS 49433201426 (IPA 16830440333, vehicle_mods_gta.cpp + script13 / VehicleModelInfo / Vehicle bertampal dibina), SA-MP test 49433201691. ci/run.sh tempatan STEP PASS: Test_D 297 + MC_Walker 78 + server 107/107, 0 gagal. Link langkah 0.1 / 0.3 ditukar ke S8a. Tunggu uji iPhone S1-S8a; seterusnya S8b. |
| 15 Dis 2026 | eeeykal46 | 09:52 user pilih uji S1-S8a dulu (kuota Claude mingguan 91 %, reset Rabu 5:59 PM); S8b ditangguh. Tunggu "siap" langkah 1 laptop. |
| 15 Dis 2026 | eeeykal46 | 09:58 user minta semak senarai uji. Jumpa + baiki (00ee80d): PVar kekal lepas gmx di samp-server 0.3.7 = urutan S3 tak mula (ResetTestState dalam OnPlayerConnect); S2 langkah 12 spawn dalam bonet Sultan S6a (kini y -1680); S8 NPC MC_Walker kerusi 1 = berhenti jalan + panduan salah (NPC dilangkau, bot kerusi belakang 2); SetVehicleAngularVelocity tak pernah diuji (S6 langkah 6 + semakan CI). Langkah 0 ditulis semula: 18 langkah (link IPA S7b lama dibuang, julat S4 / S5c, langkah baru latar belakang + sambung semula, petua Local Network / firewall). ci/run.sh tempatan STEP PASS 0 gagal; PAWN 49446961356 lulus (amx 16837165294); SA-MP test 49446961519 sedang jalan masa commit (semak bila user balas). IPA 2270a21 kekal (kod client tak berubah). |
| 15 Dis 2026 | chat lain (sambung) | 13:38 user "nanti aku test, langkah seterusnya, ikut bajet" (had mingguan 92%) → **S8b dikecilkan: penumpang bergari** (hantar: sync 211 bit 7 bila gari, log bila bit berubah; papar: bit 7 pemain lain → pose gari pintu #27 pada ped dalam kenderaan, gari sahaja disentuh), teras `special_action.cpp` + `vehicles.cpp`, tiada pintu / jambatan / UI baru. PAWN `/s8b` (kereta polis 596 di tempat Savanna S8, penumpang kerusi 1, CUFFED, NONE, keluar), CI Test_D 680 s + MC_Walker 690 s, semakan Test_D 3 + MC_Walker 2 + server 2. Semak tempatan: clang teras lulus. CI a64dd47: MC_Walker gagal 2 (bot tertinggal di Loco Low Co lepas /s8, luar strim) → 0123112 bawa MC_Walker balik di langkah 1. **CI 0123112 lulus**: PAWN 49476305188 (amx 16848652717), SA-MP test 49476305211 (semua bot 0 gagal, server 109/109, MC_Walker "passenger Test_D (id 1) cuffed (sync 211 bit 7)" + "no longer cuffed"), iOS 49476305191 (IPA 16849552385). S8c (keretapi, surfing, drive-by) seterusnya. |
| 16 Dis 2026 | eeeykal46 | 21:37 user "langkah seterusnya", pilih "Uji: langkah 2" (langkah 1 laptop dah buat). Beri langkah 2 (server); konsol `phase S8b` sahkan amx terbaru (`phase S8a` = amx pagi 15 Dis, ganti). Langkah 0.2 dibetulkan `phase S8a` -> `S8b`. Tunggu "siap" langkah 2. |
| 16 Dis 2026 | eeeykal46 | 21:41 user "nanti aku test, langkah seterusnya" → **S8c surfing kenderaan kod siap** (1 item, S8 baki dipecah: S8d drive-by penumpang, S8e keretapi): teras baru `surfing.cpp` (client lama ProcessSurfing / UpdateSurfing + R5 ProcessSurfing / ApplySurfingPhysics: kenderaan berpemandu / gerabak 569 570 di bawah ped dalam 30 m, offset ruang kenderaan dalam sync 207, kunci ped bila kayu bedik dilepas, henti bila lompat / naik / mati / SetPlayerPos / dibuang), log pemain lain dalam `remote_players.cpp`, jambatan baru `surf_gta.cpp` (garis turun, Invert x pos, kunci) + `remote_gta.cpp` surf_remote (ped di matriks x offset, kolisi mati). Tiada pintu / UI baru. PAWN `/s8c` 8 langkah (A kau atas bumbung + MC_Walker pandu, B kau pandu + MC_Walker atas bumbung), NPC `mc_surf.rec` + mesej `MC_S8C_SURF`, CI Test_D 755 s + MC_Walker 765 s. ci/run.sh tempatan STEP PASS 0 gagal (22/22 s + 30/30 s menumpang, 14.9 m). **CI ff252ed lulus**: PAWN 49817286972 (amx 17008102743), SA-MP test 49817286853, iOS 49817287049 (IPA 17010161599). Langkah 0.1 / 0.3 link ditukar ke S8c. |
| 16 Dis 2026 | eeeykal46 | 22:27-22:52 user: buat semua fasa ikut susunan dulu, uji telefon sekali bila semua siap (server besar), minta "fungsi kat mana crash" + tanya senarai fasa cukup. **Pengesan crash siap**: teras `crash_trace.cpp` (48 RPC / paket terakhir dengan nama, peringkat bingkai "running:", 12 baris log), RakNet `HandleRPCPacket` panggil `mc_samp_trace_rpc`, iOS `mc_ios_system.c` tulis setiap crash ke `Documents/crash.txt` (kekal, > 512 KB = crash_old.txt) + log.txt: isyarat, build, pc/lr, fungsi (dladdr atas jadual simbol), konteks SA-MP; log mula tulis `crash reports: function names exact` / `NOT exact`; CI iOS semak simbol tempatan > 1000 + `mc_samp_crash_report`; samp_test jana laporan 2 s lepas sambung (semakan `crash report: ... RPC 139 InitGame`). Panduan `mc/samp/test/CRASH_PANDUAN.md`. **CI 54871be: PAWN + SA-MP test lulus; iOS run 49826277653 + 49830210768 (c67e021) dibatal GitHub selepas 15 min tanpa satu langkah (runner macOS tak datang), jadi `platform/ios/platform/mc_ios_system.c` (kod Darwin, tak boleh disemak di Linux) BELUM dikompil: sahkan build iOS lulus pada push seterusnya (S8d), kalau gagal baiki dulu.** **Disahkan 17 Dis: iOS 49838634564 (a9ad755) kompil `mc_ios_system.c`, unit gagal 0/1198, simbol tempatan 5053.** Semakan senarai: 166 id RPC + paket open.mp (Shared/NetCode) semua ada baris dalam SENARAI_SAMP kecuali 181 / 182 / 184 muat turun model 0.3.DL (tak berkenaan, server 0.3.7). |
| 16 Dis 2026 | chat lain (sambung) | 23:33 user "sambung" (keputusan 16 Dis: fasa seterusnya terus) → **S8d drive-by penumpang kod siap**: kau (H panel + Micro Uzi / MP5 / Tec-9 sebagai penumpang = CTaskSimpleGangDriveBy macam TASK_DRIVE_BY client lama lewat CEventScriptCommand; H lagi / tangan kosong / bergari = henti; bit 6 sync 211 ikut task; aim 203 100 ms; butang tembak / tembak kenderaan = KEY_FIRE 211) + pemain lain (bit 6 bukan bergari → task drive-by AI ke titik aim 203 setiap bingkai lewat akses m_vecCoords, cuba semula 1 s; kesan tembakan tanpa peluru ikut FIRE 211 + kadar senjata). Teras `vehicles.cpp` + `weapons.cpp` + `keys.cpp` (kiraan tekanan), jambatan `vehicle_gta.cpp` + `weapon_gta.cpp` + `remote_gta.cpp`. Tiada pintu / UI baru. PAWN `/s8d` (Greenwood 492, penumpang 1, Uzi 28), CI pencetus key:h / fire / key:h, semakan Test_D 6 + MC_Walker 3 + server 3. Semak tempatan: clang teras, arm64 jambatan, game palsu lulus. CI 16f010f gagal (rentetan fasa "S"S8d" salah tulis) → a9ad755 dibetulkan. **CI a9ad755 lulus**: PAWN 49838634439 (amx 17020380019), SA-MP test 49838634207 (semua bot 0 gagal, server 115/115: langkah 3 penumpang Uzi, langkah 4 FIRE 1; MC_Walker "passenger Test_D (id 1) drive-by on (sync 211 bit 6, weapon 28)" + "FAKE remote_driveby id 1 on + fire (aim point)" + "drive-by off"), iOS 49838634564 (IPA 17019218637). |
| 17 Dis 2026 | eeeykal46 (sambung) | 06:32 user "sambung" (chat lain siap S8d malam tadi) → **S8e keretapi kod siap, S8 habis**: ikut client R5 (Android lama terlepas gerabak, keretapi pemain lain beku). Lokomotif 538 / 537 + trem 449 = CREATE_MISSION_TRAIN jenis 5 / 3 / 9 di landasan terdekat (pemandu AI dibuang); server strim lokomotif sahaja, **client cipta 3 gerabak id + 1..3** (macam SA-MP 0.3.7, open.mp "carriages are created/destroyed by client"), lokomotif dibuang = gerabak sekali (penumpang semua bahagian dikeluarkan dulu). Pandu: laju landasan dalam sync 200 + pecut / brek dari pad; kamera belakang keretapi (GTA asal kamera sinematik); keluar = lompat 2.5 m tanpa RPC 154; gerabak 570 dari panel G = duduk terus + RPC 26; pemain lain pandu = R5 UpdateTrain (laju landasan dikekal, > 10 m = SetNewTrainPosition); tiada sync 209 keretapi. Pembetulan S6b: kerusi penumpang pilihan GTA (bas, kerusi 4+) diterima, tiada pindah setiap paket. Tiada pintu / UI baru. PAWN `/s8e` 8 langkah (Unity Station), CI Test_D 836 s + MC_Walker 846 s. ci/run.sh tempatan STEP PASS dua kali (server 120/120, 0 gagal; kali kedua selepas pembetulan kerusi). Panduan `S8_PANDUAN.md` bahagian S8e. **CI GitHub 5482b91 lulus**: PAWN 49933506451 (amx 17062180001), SA-MP test 49933506412, iOS 49933506534 (IPA 17062100929). |
| 17 Dis 2026 | chat lain (sambung) | 08:12 user "sambung" (S8e dah siap sesi lain) → S9 dibahagi 3 batch; **S9a mati + letupan + stunt kod siap**: RPC 53 dengan pembunuh (client lama FindDeathReasonAndResponsiblePlayer penuh: ped pemain lain / pemandu kenderaan server; jambatan `death_cause`), RPC 166 pemain lain mati (TASK_DIE 1470 kerana 0x321 client lama = EXPLODE_CHAR_HEAD akan pecahkan kepala CCivilianPed; keluar kenderaan dulu; mayat sampai strim semula), RPC 79 CreateExplosion (AddExplosion, goncang kamera = 32 bit bawah double R5), RPC 104 log sahaja (client lama kosong). Teras baru `combat.cpp`, jambatan baru `combat_gta.cpp`. PAWN `/s9a`, pencetus bot `shotby`, CI Test_D 7 + MC_Walker 2 + server 2 semakan. Semak tempatan: clang teras, arm64 jambatan, game palsu lulus. **CI f93011c lulus kali pertama**: PAWN 49940445453 (amx 17065066100), SA-MP test 49940445408 (semua bot 0 gagal, server 122/122: "[TEST S9A] OnPlayerDeath: Test_D killed by MC_Walker, reason 24"; MC_Walker "WorldPlayerDeath: Test_D (id 1) died, death animation"; letupan jenis 12 goncang 0.000), iOS 49940445434 (IPA 17063738497). |
| 17 Dis 2026 | chat lain (sambung) | 08:42 user "sambung" → **S9b peluru + rosak + friendly fire kod siap**: 3 pintu satu baris baru (#37 `CWeapon::DoBulletImpact` = paket 206 setiap tembakan kita, senapang patah satu paket setiap das, pemandu tak hantar, pemain dalam kenderaan = jenis kenderaan macam SA-MP; #38 `ComputeDamageResponse` = RPC 115 GiveDamage / TakeDamage rosak mentah x 0.33, pasukan sama disekat, nyawa ped pemain lain tak diubah; #39 `CBulletInfo::Update` = sniper teropong). Peluru pemain lain: jejak + kesan hentaman dari garis `CWorld::ProcessLineOfSight` sendiri, rosak kita lewat `CWeapon::GenerateDamageEvent` (pelet senapang patah dikira ujian pelet GTA), kenderaan yang kita pandu = rosak / tayar pecah. Pasukan sendiri dari RPC 69 diri sendiri (macam client lama). PAWN `/s9b` + OnPlayerWeaponShot / GiveDamage / TakeDamage, pencetus bot `hit` / `miss` / `hurt`, semakan server bilangan tepat untuk friendly fire. **CI bae5098 lulus kali pertama**: PAWN 49948870190 (amx 17068985410), SA-MP test 49948870235 (semua bot 0 gagal, server 130/130), iOS 49948870123 (IPA 17069190751, unit gagal 0). |
| 17 Dis 2026 | chat lain (sambung) | 11:00-11:13 user tanya pintu #37-#39 (dijelaskan), hook lawan pintu (pintu lebih sesuai: iPhone tak benarkan ubah kod masa berjalan, satu kod semua platform, patch gagal awal), dan minta semak semula semua fasa lawan SA-MP ori + simpan senarai. **Semakan siap**: protokol S0-S9b lengkap; tertinggal = A1 tumbukan pemain lain (ped dia tak menyerang), A2 drive-by pemandu, A3 tembakan semula macam PC (percikan air, kereta kosong), A4 lagcomp mati, A5 projektil, A6 senjata kenderaan, A7 carjack, B1-B4 tetapan server dibaca tapi tak dipakai (EnableZoneNames, AllowInteriorWeapons, DisableInteriorEnterExits, bonus stunt), C1-C5 visual kecil (ikon AFK, kepala ikut kamera, chatlog.txt, payung terjun / Hydra / turet / nitro, pelayar server). Disimpan **`docs/SAMP_TERTINGGAL.md`** + 10 baris baru `SENARAI_SAMP.md` (S9 / S19 / S20), S19 RCON ditanda siap (S4), jumlah dikira semula 294, `SAMP_FASA.md` batch S9d / S9e / S9f. |
| 17 Dis 2026 | eeeykal46 (sambung) | 11:30 user "sambung" → S9c kill feed: gaya A lama dirender + 4 konsep baru B-E (`tools/demo/demo_killfeed.py`); 11:50 user pilih **gaya A, tanpa notifikasi pulau atas** ("notification aku tak mahu kat atas"). **S9c kod siap**: teras `kill_feed.cpp` (RPC 55 + ToPlayer ikut client lama + R5: mangsa 0xFFFF diabaikan, mangsa tak bersambung = baris kosong), fon `gtaweap3.ttf` dari folder data `SAMP/fonts/` base64 → mcui FontFace (tiada fon = nama senjata), PAWN `/s9c`, semakan `none:`. CI tempatan 5 bot 0 gagal, server 131/131; **GitHub CI 5850b98 lulus** (PAWN 49975371304, SA-MP test 49975371353, iOS 49975371325). User perlu upload fon ke hosting `mobile/files/SAMP/fonts/`. Seterusnya S9d |
| 17 Dis 2026 | eeeykal46 (sambung) | 13:14 user "sambung" → S9d dipecah dua (kerja separuh-separuh): **S9d tumbukan + drive-by pemandu pemain lain kod siap** (A1 + A2): KEY_FIRE baru dalam 207 = CTaskSimpleFight pada ped dia dikawal setiap frame, kena kita lewat pintu #38; drive-by pemandu hantar KEY_LOOK_LEFT / RIGHT + FIRE dalam 200, papar animasi + peluru GTA sebenar (FireInstantHitFromCar2 + auto aim drive-by); senjata dalam kenderaan kini dipakai (baiki S8d). PAWN `/s9d`, pencetus `swing` + `driveby:left`. CI tempatan 5 bot 0 gagal, server 140/140; **GitHub CI 1464d3b lulus** (PAWN 49986944949, SA-MP test 49986944896, iOS 49986944969). Batch baru: S9e = A3 + A4, S9f = A5 + A6 + C4, S9g = B1-B4 + A7 |
| 17 Dis 2026 | chat lain (sambung) | 14:16 user "sambung" (S9c + S9d siap sesi lain) → **S9e peluru pemain lain = peluru GTA sebenar kod siap** (`SAMP_TERTINGGAL.md` A3 + A4): pintu baru #40 dalam `CWeapon::FireInstantHit` (lepas garis tembakan, sebelum event tembakan + pelet; Weapon.cpp.patch kini 2 hunk #37 + #40) = `mc_samp_shot_line` buat semula garis macam hook lagcomp SA-MP PC / client lama: 206 dengan entiti = hujung titik x 2 - asal, 206 tanpa entiti tak boleh kena ped / kenderaan kita, belum spawn = tak kena kita, EnableVehicleFriendlyFire + pasukan sama = lalu kenderaan kita. Jambatan `combat_gta.cpp`: ped penembak tembak `FireInstantHit` (CWeapon sementara, tiada kesan senjata: S5c sudah buat), ganti lukisan sendiri S9b; GTA buat jejak, darah, kaca, tayar, rosak kenderaan, air, pelet; kena kita = pintu #38. Lag compensation 0 (InitGame, `game::lag_compensation`) = setiap tembakan S5c / drive-by penumpang S8d jadi peluru GTA ke titik bidik (`remote_free_shot`), 206 diabaikan (elak berganda). Penunggang motosikal tak kena diri sendiri (`bTestForShotInVehicle` dimatikan sekejap). Teras: `remote_bullet(allow_me, allow_vehicle)`, `combat_vehicle_blocked`. PAWN `/s9e` (MC_Walker 5 m utara tembak kau, kemudian Sultan kau; NPC laptop = rakaman mc_aim, peluru hanya bila `lagcompmode 0`), pencetus bot baru `hitcar`. Semak tempatan: arm64 16 fail jambatan + Weapon.cpp bertampal, clang teras, test client link, pawncc 3.10.10 0 amaran. **CI d859c66 lulus kali pertama**: PAWN 49993628772, SA-MP test 49993629039 (5 bot 0 gagal, server 146/146), iOS 49993628825 (IPA 17088855509, unit gagal 0). Seterusnya S9f |
| 17 Dis 2026 | chat lain (sambung) | 15:04 user "sambung" → S9f dipecah dua (kerja separuh-separuh): **S9f projektil + senjata kawasan pemain lain kod siap** (A5; A6 + C4 = S9g, B1-B4 + A7 = S9h). SA-MP tiada sync projektil (client PC: pemain lain CPlayerPed dengan pad, GTA buat sendiri), jadi teras `weapons.cpp` hantar KEY_FIRE tekan / lepas senjata baling (`remote_throw`), tekan detonator (`remote_detonate`), tahan senjata kawasan + titik aim 203 (`remote_spray`); jambatan baru `projectile_gta.cpp`: roket 35 / 36 dari `shots()` pada masa tembak animasi = `AddProjectile` laluan pemain (1 m depan muncung, terhalang = `RemoveNotAdd`), sela = kadar tembak + isi semula, pencari haba kunci kenderaan 1.5 s (`PickTargetForHeatSeekingMissile`); `CTaskSimpleThrowProjectile` + `FireProjectile` pada masa api animasi baling dengan daya lama tekan / 533 ms; `FireAreaEffect` setiap frame + keadaan senjata FIRING (kesan kekal); pintu baru **#41** `CWorld::UseDetonator` (GTA letupkan semua satchel, kini satchel pengguna sahaja: kita + pemain lain). PAWN `/s9f` 8 langkah + rakaman NPC baru `mc_arms.rec` (NPC laptop cukup untuk uji S9f), pencetus bot `hold:<s>`. Semak tempatan: arm64 17 fail jambatan + World.cpp / Weapon.cpp bertampal (ujian negatif), clang teras, test client link, pawncc 0 amaran (gamemode + NPC). **CI affe89e lulus kali pertama**: PAWN 50000135278 (amx 17091725135), SA-MP test 50000135312 (5 bot 0 gagal, server 154/154; lama tekan diukur 571 / 321 / 394 ms), iOS 50000135256 (IPA 17091077361, unit gagal 0). Seterusnya S9g |
| 17 Dis 2026 | eeeykal46 (sambung) | 16:32 user "sambung" (S9e + S9f siap sesi lain; 16:34 gambar mesej akhir chat lain: iOS docs 8065099 dibatalkan GitHub, runner macOS tiada, kod = affe89e yang lulus) → S9g dipecah dua (kerja separuh-separuh): **S9g senjata kenderaan udara pemain lain kod siap** (A6 separuh 1; turret Rhino / RC Tiger + pancutan air = S9h, C4 = S9i, B1-B4 + A7 = S9j). Teras baru `vehicle_weapons.cpp`: kekunci 200 pemandu macam pad PC (gta-reversed GetPlaneWeaponFiringStatus): Hunter KEY_ACTION ditahan = senapang, KEY_FIRE ditekan = roket; Seasparrow / RC Baron / Rustler senapang; Hydra KEY_FIRE = flare, KEY_ACTION = peluru berpandu, KEY_HANDBRAKE ditahan > 1.5 s = kunci. Jambatan baru `vehicle_weapon_gta.cpp`: kenderaan pemain lain PLAYBACKFROMBUFFER (GTA tak tembak sendiri), jadi FirePlaneGuns / FireUnguidedMissile / flare AddProjectile / FireHeatSeakingMissile (sasaran = kita / kenderaan kita dalam kon 30 darjah, 250 m) dipanggil terus dengan jam GTA; kena kita = pintu #38 TakeDamage id pemandu. Pemain sendiri: kekunci pad PC dari masa tembakan GTA kenderaan dalam sync 200 (KEY_HANDBRAKE dari m_FireMissilePressedTime Hydra). Tiada pintu baru, tiada GiveDamage kenderaan (macam R5). PAWN `/s9g` 9 langkah + kekunci pemandu dicetak OnPlayerKeyStateChange; pencetus bot baru `carkeys:<kekunci>:<saat>`. Semak tempatan: arm64 jambatan + teras, pawncc 0 amaran, CI tempatan 5 bot 0 gagal, server 162/162. **CI 355e86b lulus kali pertama**: PAWN 50018418248 (amx 17099147234), SA-MP test 50018418279 (semakan sama: 5 bot, server 162), iOS 50018418206 (IPA 17099058095, dSYM 17099431773). Seterusnya S9h |
| 17 Dis 2026 | eeeykal46 (sambung) | 17:39 user "sambung" → **S9h turret pemain lain kod siap** (A6 separuh 2). Rujukan: R5 (hook ProcessControl kenderaan pemain lain: pad = kekunci 200, kamera = aim 203 + mod; `HasTurret` 432 / 564 / 407 / 601 = aim setiap kitaran SendInCarFullSyncData) dan gta-reversed + source mobile `TankControl` / `FireTruckControl` (turret ikut depan kamera mod 18, CarGunJustDown = meriam 800 ms, GetCarGunFired = air). Teras `vehicle_weapons.cpp` (bahagian S9h): kekunci 200 KEY_FIRE / KEY_ACTION (Circle / L1) baru = meriam Rhino, ditahan = air bomba / SWAT, aim 203 pemandu turret (`remote_vehicle_weapons_aim` dari `packet_aim`); RC Tiger aim sahaja (GTA tembak hanya mod RC). Jambatan baru `turret_gta.cpp`: arah turret = depan kamera dia dalam ruang kenderaan dengan kadar + had GTA (pemalar disalin), meriam = DoTankDoomAiming + ProcessLineOfSight 60 m + letupan TANK_GRENADE pencipta ped dia + TriggerTankFire + hentakan, air = CWaterCannons::UpdateOne setiap frame; kekunci sendiri: Rhino dari LastTimeBigGunFired, bomba / SWAT dari GetCarGunFired(true, false). `vehicles.cpp`: aim 203 setiap kitaran sync 200 bila pandu kenderaan turret. S9g: had 1 s senapang dibuang (R5 tiada had masa). PAWN `/s9h` 10 langkah (Rhino, bomba, SWAT + Micro Uzi kerana GetCarGunFired mobile semak peluru untuk SWAT) + depan kamera server (GetPlayerCameraFrontVector) + kekunci pemandu; pencetus bot baru `turret:<darjah>:<saat>` (kamera mod 18 palsu). Semak tempatan: arm64 jambatan + teras, pawncc 0 amaran, CI tempatan 5 bot 0 gagal, server 169/169 (aim turret 31 ms: 20 perubahan dalam 0.7 s). **CI d784283 lulus kali pertama** (versi akhir dengan Micro Uzi): PAWN 50029864563 (amx 17104855322), SA-MP test 50029864707 (semakan sama: 5 bot, server 169), iOS 50029864564 (IPA 17105410359, dSYM 17105310180). Seterusnya S9i |
