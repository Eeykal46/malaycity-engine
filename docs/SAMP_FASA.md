# SA-MP: Pelan Fasa (MALAYCITY Engine)

Ditulis 9 Dis 2026 atas permintaan user: "fikir lebih dalam, check app lama kita dan kuzia15/SAMP-Mobile GTA-2.10,
bandingkan, buat list fasa, pastu nanti baru buat ikut fasa". User setuju 9 Dis 11:45 ("teruskan"). **S0 diuji
iPhone 9 Dis 16:11, lulus** (`source/samp/test/S0_PANDUAN.md`); seterusnya S1. Senarai item + status: `docs/SENARAI_SAMP.md`.
Peraturan asas: `docs/PELAN_FASA.md` ("Peraturan SA-MP", "Peraturan semua platform",
"Cara asingkan bug").

## 1. Perbandingan

| | App lama MALAYCITY (Android) | kuzia15/SAMP-Mobile, cawangan GTA-2.10 | MALAYCITY Engine (projek ni) |
|---|---|---|---|
| Sumber | `MALAYCITY_FULL/mobile/app/src/main/cpp/samp` (baca sahaja) | github.com/kuzia15/SAMP-Mobile (awam) | `source/samp` (belum ada) |
| Asal kod | fork keturunan yang sama dengan kuzia15 (x1y2z NewLauncher), ditambah MALAYCITY | x1y2z NewLauncher 2_10 (Nov 2024) → v0.8.2 (Jan 2025) → fail SA-MP 2.10 (Jul 2026) → textdraw, render target (Sep 2026) | source GTA 2.10 sendiri (Almamu), SA-MP ditulis semula |
| Fail C++ (tanpa vendor) | 587 fail, ±70 000 baris | 557 fail, ±47 000 baris | - |
| Sama antara dua | 555 fail sama nama: 423 sama tepat, 132 diubah MALAYCITY; 32 fail MALAYCITY sahaja (`malaycity/*`) | 2 fail tiada dalam app lama (`Quaternion.cpp`, `opengl.cpp`) | - |
| Sambung ke GTA | **hook** `libGTASA.so`: 544 tempat (147 inline, 59 redirect, 35 PLT, 81 RET, 22 NOP, 200 tulis memori), 349 panggilan ikut alamat, 177 `ScriptCommand` | 379 tempat (ShadowHook/ARMHook) | **tiada hook**: panggil fungsi GTA ikut nama + pintu (`source/doors/*.patch`, satu baris) |
| RPC | 153: SA-MP 0.3.7 + MALAYCITY (CEF 240-248, ikon nametag 227, IFP 232-234, clothes, `Mc*`) | 122 (SA-MP 0.3.7) | sama dengan app lama (protokol server sama) |
| UI dalam game | HTML `assets/mcui/index.html` dalam WebView lutsinar (chat, dialog, senarai pemain, kill feed, menu ESC, peta, tetapan, Edit HUD, suara) + imgui sedikit | imgui (chat, dialog) + dialog Android | HTML mcui yang SAMA: WKWebView (iOS), WebView (Android), WebView2 (PC) |
| Bunyi luar game | BASS (pustaka tertutup) untuk audio stream + suara | BASS | OpenAL Soft game (`platform/shared/openal`) + dekoder sendiri |
| Platform | Android armv7 + arm64 | Android armv7 + arm64 | iOS dulu, kemudian Android armv7 + arm64 dan PC, kod SA-MP sama |
| Lesen | tiada (fork kod tanpa lesen) | tiada ("educational purposes only") | GPL-3: kod ditulis semula. RakNet: header beri pilihan GPL v2 "or later" → boleh dalam GPL-3 |

**Kesimpulan:**
- App lama = kod keturunan yang sama dengan kuzia15 (423 fail sama tepat) + pembaikan sync (audit Okt 2026: banding
  R5, saco, open.mp) + sistem MALAYCITY. App lama **rujukan utama** (lebih lengkap, dah diuji di server MALAYCITY).
  kuzia15 untuk semak pembaikan upstream baru (textdraw tekstur, render target, snapshot).
- Hampir semua "hook" app lama wujud sebab mereka tak ada source GTA. Kita ada, jadi setiap satu jadi:
  1. **panggilan biasa ikut nama** (349 alamat + 107 `getSym` + 177 `ScriptCommand` lewat `CRunningScript` dalam
     source): tiada pintu;
  2. **lapisan platform kita** (alih fail ke `SAMP/`, sentuhan, GL, bunyi, papan kekunci): tiada pintu;
  3. **pintu** (satu baris dalam salinan fungsi GTA) di tempat perangai GTA mesti berubah masa SA-MP. Anggaran
     **80-150 pintu**, ditambah sedikit demi sedikit ikut fasa, semua tersenarai dalam `source/doors/README.md`;
  4. **baiki crash binari asal**: semak satu-satu, banyak tak perlu.
- Data SA-MP dah ada dalam data launcher: `SAMP/` (main.scm, script.img, gta.dat, peds.ide, vehicles.ide,
  handling.cfg, WEAPON.dat, SAMP.ide, Text, fonts), `texdb/samp.img`, `texdb/SAMPCOL.img`, `texdb/samp/`.

## 2. Cara setiap fasa dibuat
1. Kod SA-MP dalam `source/samp/core` (rangkaian, RakNet, RPC, pool; tiada kod GTA) dan `source/samp/game_mobile`
   (jambatan: panggil GTA ikut nama). Kod platform (WebView, papan kekunci, mikrofon) lewat antara muka kecil dalam
   `platform/shared`, supaya Android armv7/arm64 dan PC guna kod SA-MP yang sama tepat.
2. Rujuk fail app lama yang sama fungsi, tulis semula tanpa hook. Semak kuzia15 kalau ada pembaikan lebih baru.
3. Pintu baru: satu baris, dalam `source/doors/README.md` (fail GTA, fungsi, sebab, fasa).
4. Log bertanda `[SAMP]`. Suis SA-MP ON/OFF untuk asingkan bug.
5. Setiap fasa: build iOS di CI, **panduan uji** satu langkah demi satu (`source/samp/test/<fasa>_PANDUAN.md`), dan
   **skrip PAWN uji** (satu gamemode `source/samp/test/mc_test.pwn`, setiap fasa tambah bahagian sendiri; CI
   `.github/workflows/pawn.yml` compile jadi `.amx` supaya user tak perlu PC).
6. Tick dalam fail ni dan `PELAN_FASA.md` hanya selepas diuji di iPhone. Android dan PC diuji bila F5/F6 siap, guna
   fasa yang sama.

## 3. Fasa (v2, disetuju user 9 Dis 11:45)

Permintaan user: **semua fungsi SA-MP asli dulu (senarai open.mp), fungsi MALAYCITY kemudian.** Item = senarai lama
`MALAYCITY_FULL/SENARAI_SAMP.md` bahagian A (RPC server→client, 136), B (RPC client→server, 32 ID), C (paket sync,
12 + 2 surfing), D (sistem, 19), F (MALAYCITY RPC 220-254), dan arahan client + `sa-mp.cfg` dari `OPENMP_DOCS.md`.
Bahagian E (alamat) tak dipakai. Nombor dalam kurungan = ID RPC/paket. Setiap item masuk tepat satu fasa (disemak
dengan skrip). Setiap fasa ≤16 item. UI (chat, dialog, senarai pemain) guna HTML mcui dari awal, supaya UI tak dibuat
dua kali.

**Uji:** semua fasa S diuji di **server ujian** dengan skrip PAWN kita, sebab server MALAYCITY kick pemain tanpa CEF
(M1). Kalau nak main di server MALAYCITY lebih awal, M1 boleh dibawa naik selepas S4.

### Asas (connect, spawn, jalan kaki, chat, sync pemain)
- **S0 Asas, tiada server lagi (DIUJI iPhone 9 Dis 16:11, lulus).** `source/samp/{core,game_mobile}` + CMake; suis SA-MP
  ON/OFF dalam tetapan launcher (tab Game Files, lalai ON; skrip kongsi `platform/shared/launcher/samp_settings.js`);
  fail `SAMP/` (main.scm, script.img, gta.dat, peds.ide, vehicles.ide, handling.cfg, weapon.dat) lewat lapisan fail
  kita + fail data dulu sebelum APK (macam client lama); `TEXDB\SAMP.IMG`, `SAMPCOL.IMG`, pangkalan tekstur `samp`;
  22 pintu (`source/doors/README.md`): proses setiap frame, lukis 2D, `MainMenuScreen::Update` terus mula game, halang
  Start Game, halang simpanan jeda, 14 fungsi single player dimatikan (ikut `patches.cpp` app lama), had stor model
  (pintu data `mc_model_limits.h`: ped 1000, atomik 20000, kenderaan 600; uji 9 Dis 14:36 crash muat
  `SAMP/peds.ide`); peta terbuka penuh; `ScriptCommand` lewat `CRunningScript`; log `[SAMP]`; WKWebView lutsinar
  mcui (kad menyambung, sentuhan lalu ke game); CI compile PAWN (`.amx`). Uji: SA-MP ON terus masuk dunia SA-MP,
  OFF = GTA.
  Dipindah ke S1: medan **server ujian** (host:port) dalam mod pembangun, sebab S0 tak sambung ke mana-mana.
- **S1 Sambung (12):** ClientJoin (25), InitGame (139), ConnectionRejected (130), pemain lain masuk/keluar (137, 138),
  GameModeRestart (40), TimerUpdate (60), WorldTime (94), ClientCheck + jawapan (103 dua arah), skor & ping (155 dua
  arah). Sambung semula bila app kembali dari latar belakang. Medan server ujian (host:port) dalam mod pembangun
  (dari S0). **Kod siap 9 Dis (tunggu uji):** `source/samp/core/network.cpp` + RakNet vendor; server ujian = laptop
  user dalam WiFi yang sama (9 Dis 18:50), jadi medan host:port diganti cari server WiFi automatik (`lan_search.cpp`,
  query SA-MP unicast port 7777). Panduan: `source/samp/test/S1_PANDUAN.md`. **Protokol lulus CI 10 Dis** (workflow
  `SA-MP test`: open.mp 1.6.7 Linux + 2 client `samp_test`); uji iPhone dengan laptop belum.
- **S2 Spawn + pemain sendiri (16 + 4 dibawa naik):** RequestClass (128 dua arah), RequestSpawn (129 dua arah), Spawn
  (52), SetSpawnInfo (68), ForcePlayerClassSelection (74), SetPlayerPos (12), PosFindZ (13), FacingAngle (19), Skin
  (153), Interior (156) + OnPlayerInteriorChange (118), TogglePlayerControllable (15), Health (14), Armour (66).
  **Dibawa naik 10 Dis:** CameraPos (157), LookAt (158), Behind (162) dari S16 (pilih kelas tanpa kamera = watak tak
  nampak) dan OnPlayerDeath (53) asas dari S9 (open.mp tak jawab RequestClass / RequestSpawn bila pemain spawn dan belum
  mati, jadi ForceClassSelection + spawn semula perlu mati dilapor; pembunuh + kill feed kekal S9). Juga skrin muat
  (client lama ProcessLoadingScreen) dan UsePlayerPedAnims (InitGame "jalan CJ") semasa tukar skin. Pintu data
  `CWorld::Players[2]` → 1004 **dipindah ke S3** (slot ped pemain lain; S2 cuma pemain sendiri, slot 0).
  **Kod siap 10 Dis (tunggu uji):** `source/samp/core/local_player.cpp` (tanpa kod GTA) + jambatan `game.h` →
  `source/samp/game_mobile/player_gta.cpp` (panggil GTA ikut nama), skrin pilih kelas mcui A2 gaya launcher. Panduan:
  `source/samp/test/S2_PANDUAN.md`; CI `SA-MP test` client bot Test_C.
- **S3 Jalan kaki + pemain lain (10):** sync on-foot hantar + terima (207), StreamIn/Out pemain (32, 163), SetPlayerName
  (11), Color (72), ShowNameTag (80), Team (69), VirtualWorld (48), Markers (208), Stats (205); nametag + bar health.
  Risiko terbesar: input pemain lain (`CPad`).
  **Kod siap 13 Dis (tunggu uji):** risiko `CPad` dielak: client lama guna CPlayerPed + ~60 hook CPad (pad setiap
  pemain lain); CPad mobile baca butang sentuh global, jadi tanpa hook pemain lain = **ped skrip** (CCivilianPed
  MISSION_CHAR macam COMMAND_CREATE_CHAR, kalis cedera) yang digerak `CTaskSimpleGoToPoint` ke kedudukan sync (laju
  pilih jalan / lari / pecut, ketinggalan > 2 m = laju satu tingkat, > 4 m = pindah terus), arah dari quaternion.
  Lompat / tunduk / senjata / bidik pemain lain = task di S5 + S9. Pintu `CWorld::Players` → 1004 tak perlu. RPC 48
  tak dihantar server 0.3.7 (0.3.DL sahaja). Ujian telefon: NPC `MC_Walker` (samp-npc + rakaman `.rec` dijana
  `source/samp/test/npc/make_rec.py`); CI: bot `MC_Walker` + `Test_D`. **Nametag gaya B** (user pilih 13 Dis): teks
  sendiri (fon Liberation Sans Bold + stb_truetype, atlas tekstur RW macam plat nombor GTA) dalam pintu 2D sedia ada,
  susun atur teras disemak lawan demo Chrome (`tools/nametag_check`).
- **S4 Chat (10):** SendClientMessage (93), chat pemain (101 dua arah), arahan (50 dua arah), chat bubble (59), arahan
  client /q /quit, /save, /rs, /interior. Bar chat mcui + papan kekunci telefon.
  **Kod siap 13 Dis, CI lulus (tunggu uji):** 50 sebenarnya client → server sahaja; ditambah /rcon (paket 201). Log chat
  **gaya A** (user pilih 20:33 dari demo A/B/C `tools/demo/demo_chat.html`): mcui `#ch` atas WebView, bukan CChat GTA
  (tiada pintu baru, teks dilukis WebKit macam notis). Gelembung chat dilukis dengan nametag (fon + atlas sama,
  `bubble_layout`). Teras `source/samp/core/chat.cpp`; panduan `source/samp/test/S4_PANDUAN.md`; CI bot `Test_D` taip lewat
  bar chat.
- **S5 Sync pemain penuh (15 + 4 dari S9):** Aim (203), Weapons update (204), SpecialAction (88) + semua special
  action, Animation (86), ClearTasks (87), FightingStyle (89), SkillLevel (34) + skil pemain lain, Velocity (90), Drunk
  (35), Gravity (146), WantedLevel (133), wang (18, 20); S5c tambah GiveWeapon (22), ResetWeapons (21), ArmedWeapon
  (67), Ammo (145) dari S9.
  **Dibahagi 3 batch (13 Dis):** S5a keadaan pemain (18, 20, 133, 35, 146, 90, 34, 89, 86, 87) **kod siap 13 Dis**:
  teras `player_state.cpp`, jambatan `state_gta.cpp`, pintu #24 bintang HUD (paparan sahaja macam SA-MP PC) dan #25 +
  #26 graviti (pintu data: makro `GRAVITY` GTA jadi pembolehubah). Animasi pemain lain: task animasi utama, task jalan
  menunggu sampai animasi habis / ClearAnimations. Panduan `source/samp/test/S5_PANDUAN.md`. **S5b kod siap 13 Dis
  (malam)**: special action (88: jetpack, angkat tangan, telefon, tari 4 gaya + gerak ikut kayu bedik, bir / rokok /
  wain / sprunk + butang tumbuk = teguk, kencing + kesan air, gari, angkat barang), dilapor dalam sync 207 ikut susunan
  client R5 + animasi u32 (jadual ID 1811 animasi `anim_names.cpp`, sama dengan open.mp), pemain lain ikut sync
  (aksi + animasi). Teras `special_action.cpp` + `keys.cpp`, jambatan `special_gta.cpp`, pintu #27 (tulang gari,
  `CPed::PreRenderAfterTest`) + #28 (jetpack ped pemain lain, `CPed::Render`). **Panel kekunci** gaya C13 app lama
  (user pilih gaya 4 "panel kekunci SA-MP" + tema cyberpunk app lama, 13 Dis): mcui `#kp` `< TAB ALT H F Y N 2`
  (ESC + G bila S11 / S6). **S5c kod siap 14 Dis (pagi)**: aim (203 hantar + terima), senarai senjata (204), kekunci
  bidik + tembak dalam 207, senjata dari server (22, 21, 67, 145: dipindah dari S9 supaya aim boleh diuji), pemain lain
  pegang senjata (skil PRO = berkembar), bidik macam AI GTA (task `CTaskSimpleUseGun` dikawal setiap frame, titik
  bidik dari aim 203, strafe bila bergerak) dan tembak = animasi + kilat + asap + bunyi + kelongsong. Senjata pemain
  lain diberi 0 peluru dalam game kita: GTA main animasi tembak tapi tiada peluru (peluru + damage = S9 bullet sync).
  Teras `weapons.cpp`, jambatan `player_gta.cpp` + `weapon_gta.cpp`; tiada pintu / UI baru.

### SA-MP asli penuh (ikut senarai open.mp)
- **S6 Kenderaan 1 (15):** StreamIn/Out kenderaan (164, 165), Enter/ExitVehicle (26, 154 dua arah), sync pemandu (200),
  penumpang (211), PutPlayerInVehicle (70), RemovePlayerFromVehicle (71), VehiclePos (159), ZAngle (160), Velocity (91),
  Health (147), animasi masuk/keluar pemain lain.
  **Dibahagi 2 batch (14 Dis 11:37):** **S6a kenderaan + pemain sendiri kod siap 14 Dis, CI 12231ca lulus**: 164 / 165 (kenderaan
  dicipta macam badan CREATE_CAR tanpa letak atas jalan + ClearSpace: kedudukan tepat, kenderaan server lain tak
  dibuang; z + 0.25 kecuali motosikal macam client lama), 159 / 160 / 147 / 91 / 70 / 71, naik / keluar sendiri =
  task GTA dikesan lalu RPC 26 / 154 dihantar (RemovePlayerFromVehicle tiada 154, macam SA-MP PC), sync 200 (kekunci
  dari pedal + bendera GTA dan butang sentuh dibaca tanpa paksa nampak) + 211. Pemain sendiri keluar serta-merta bila
  SetPlayerPos / SpawnPlayer / ClearAnimations dalam kenderaan (a_samp). Teras `vehicles.cpp`, jambatan
  `vehicle_gta.cpp`; tiada pintu / UI baru; panduan `source/samp/test/S6_PANDUAN.md`. **S6b pemain lain dalam kenderaan
  kod siap 14 Dis (petang), CI e18d1bc lulus** (ikut client R5 / client Android lama `CRemotePlayer`): sync 200 = ped duduk pemandu terus,
  kenderaan ikut sync (laju sync + tolakan 0.06 ke kedudukan bila paket sampai, lompat bila > 8 m / z > 0.5 m, putaran
  25% ke kuaternion sync setiap frame + laju pusing dihad 0.02, pedal + stereng dari kekunci macam
  `ProcessControlInputs` dengan status `STATUS_PLAYER_PLAYBACKFROMBUFFER` supaya AI GTA tak ambil alih; nyawa
  kenderaan, hon, siren, condong motosikal; heli / kapal terbang / bot ikut kedudukan ramalan sebab GTA tiada tujahan
  untuk ped skrip), sync 211 = kerusi penumpang (kerusi mesti wujud + kosong), sync 207 semasa dalam kenderaan = keluar
  terus (kecuali aksi khas 3 / 4), RPC 26 / 154 dari server = task GTA naik (lari ke pintu) / keluar dengan animasi;
  sync kenderaan ditunggu 3 s / 2.5 s supaya animasi habis. Teras `vehicles.cpp`, jambatan baru
  `remote_vehicle_gta.cpp`; tiada pintu / UI baru. NPC laptop: rakaman pemandu `mc_drive.rec` (NPC tiada sync
  penumpang / RPC 26 / 154). **S6c butang G kod siap 14 Dis 17:30, CI 62c749c lulus**: user pilih demo 3b1 hidup (panel tab gaya
  launcher + ikon stereng / kerusi user, 16:50). Kenderaan server terdekat yang boleh dinaiki (syarat butang kereta
  GTA: tak meletup / terbalik, bukan RC, kawasan dalaman sama): titik pintu merah 8-15 m, panel kerusi < 8 m (jarak G
  client lama) dengan nama GXT, kerusi penumpang kosong, Driver seat + Passenger seat. Ketik = task naik client R5
  `CPlayerPed::EnterVehicle` (TASK_ENTER_CAR_AS_PASSENGER kerusi mana-mana / AS_DRIVER, 3 s lalu duduk terus) lewat
  `CEventScriptCommand`; RPC 26 dihantar laluan S6a bila task bermula. **31 Dis 2026: panel dibuang** (user: "macam original samp"):
  pemandu = butang kereta GTA (PC F / ENTER), penumpang = satu butang bulat gaya GTA dengan ikon kerusi di kirinya (pilihan nombor 2,
  `tools/demo/demo_g2.html`; PC kekunci G). Teras `passenger_button.cpp`, jambatan `seat_gta.cpp`, mcui `#pb` (mesej "pb" / "pseat").
- **S7 Kenderaan 2 (13):** tak berpemandu (209), trailer (210, 148, 149), DamageStatus (106 dua arah), OnVehicleDeath
  (136), VehicleParams (24) + pintu/tingkap/bonet/but + alarm, Plate (123), LinkToInterior (65), DisableRemoteVehicle
  Collisions (167). **Dibahagi 2 batch** (14 Dis). **S7a keadaan kenderaan kod siap 14 Dis (malam), CI 92ed7ec lulus** (ikut client R5 /
  client Android lama `CVehiclePool::Process`, `VehicleParamsEx`, `DamageVehicle`, `UpdateVehicleDamage`): RPC 24 (+ 161
  versi lama) enjin / lampu / penggera / kunci / bonet / but / objektif / siren / 4 pintu / 4 tingkap (255 = tak diubah),
  enjin + lampu setiap frame (mod biasa: enjin hidup bila ada pemandu; manual: ikut server sahaja); kerosakan 106 dua
  arah + StreamIn 164 terus pada `CDamageManager` lalu `CAutomobile::SetupDamageAfterLoad` (kurang rosak = `Fix` dulu,
  tayar disimpan), pemandu hantar 106 bila berubah (status server = garis dasar, tak dipantul); kenderaan bukan dipandu
  kita kebal (SET_CAR_PROOFS + tayar tak pecah, R5 `SetInvulnerable`); 136 sekali bila musnah / tenggelam (`bIsDrowning`,
  bukan bot, 200 m) + bangkai dibuang 15 s; 123 plat (`CustomCarPlate_TextureCreate`, tanpa kod warna, huruf besar); 65
  `SetAreaCode`. Teras baru `vehicle_state.cpp`, jambatan baru `vehicle_state_gta.cpp`; tiada pintu / UI baru; panduan
  `source/samp/test/S7_PANDUAN.md`. **S7b sync kenderaan tambahan kod siap 14 Dis (malam), CI lulus (SA-MP test 4f7654c)** (ikut client R5 / client
  Android lama `ProcessUnoccupiedSync`, `StoreUnoccupiedSyncData`, `SendTrailerData`, `StoreTrailerFullSyncData`, UJI81):
  sync 209 hantar bila kenderaan kosong bergerak dalam 90 m dan kita pemain paling dekat (atau penumpang pertama kereta
  tanpa pemandu), 100 ms setiap kenderaan, maks 3 sebingkai, paksi kanan / hadapan dibetulkan ortonormal (open.mp tolak
  lari > 0.000001); terima = ikut (lompat > 6 / 3 m, tolakan 0.06) + langkau 100 ms; RPC 148 / 149 = `SetTowLink` /
  `BreakTowLink` (ATTACH / DETACH_TRAILER_FROM_CAB); id treler dalam sync 200 (hantar 0 bila tiada, bukan 65535 macam
  app lama, supaya open.mp lepas treler di server; terima = sambung / lepas); sync 210 selepas 200 (hantar) dan treler
  pemain lain ikut (tolakan 0.025); RPC 167 + pintu #29-#32 `mc_samp_no_collision` baris pertama
  `ProcessEntityCollision` CAutomobile / CBike / CMonsterTruck / CPhysical (SA-MP PC + app lama hook 4 fungsi sama).
  Teras baru `vehicle_sync.cpp`, jambatan baru `vehicle_sync_gta.cpp`; tiada UI baru. Di luar senarai (siap dalam semakan 22 Dis): blip pudar
  kenderaan kosong dalam 200 m (app lama "car scanner", warna 1004), sebab slot blip radar 175 boleh penuh.
- **S8 Kenderaan 3 (11):** RemoveComponent (57), komponen + paintjob, bengkel mod (96) + event bengkel + pemandu sahaja,
  keretapi, surfing kenderaan, drive-by penumpang, penumpang bergari (hantar + papar), addsiren. Dibahagi 2 batch (15 Dis,
  user "sambung"). **S8a mod kenderaan + bengkel mod kod siap 15 Dis, CI 2270a21 lulus** (ikut client R5 events.cpp
  GameProcessIncomingEvent / GameProcessOutgoingEvent / GameSetEventOpcode / GamePlayerDriverOpcode, CVehicle::
  AddComponent / SetPaintjob / SetColor / UpdateColor, ScrWorldVehicleAdd + client Android lama ScmEvent,
  ProcessIncommingEvent, patches.cpp 256 warna, hooks.cpp 09C6 / 09D3 / UsesSiren; format open.mp SCMEvent,
  StreamInVehicle, RemoveVehicleComponent): StreamIn warna 0-255 + warna badan + 14 komponen + paintjob + addsiren; RPC 96
  dari server jenis 1-4 (pemain lain masuk bengkel dengan kita penumpang = interior bengkel + kawalan mati); RPC 57;
  warna server dikekalkan setiap frame kecuali dalam bengkel; komponen tak sah untuk model diabaikan (jadual open.mp SDK,
  GTA crash kalau dipasang). Bengkel mod: skrip SA-MP carmod1 (`SAMP/script.img`) 09C6 = RPC 96 keluar (event jenis lain
  dari kasino / payung terjun dibaca tapi tak dihantar, dulu parameter jadi opcode = skrip rosak), 09D3 = hanya pemandu.
  Pintu #33-#36 (`script13.cpp` 09C6 + 09D3, `VehicleModelInfo.cpp` warna 128-255, `Vehicle.cpp` UsesSiren). Tak diikut
  dari app lama: kesan event bengkel dari opcode GTA asal (01B4 / 06ED / 0790, untuk `script.img` GTA asal tanpa 09C6),
  sebab data SA-MP kita bawa `SAMP/main.scm` + `script.img` SA-MP (berpasangan: indeks skrip luar mesti sama). S8b
  (penumpang bergari: sync 211 bit 7 hantar + papar) kod siap 15 Dis petang. S8c (surfing kenderaan, 16 Dis malam, client
  lama ProcessSurfing / UpdateSurfing + R5 ProcessSurfing / ApplySurfingPhysics: hantar id + offset dalam 207, kunci ped,
  papar pemain lain di matriks kenderaan x offset; NPC `mc_surf.rec`) kod siap. S8d drive-by penumpang (16 Dis malam,
  chat lain) kod siap. **S8e keretapi (17 Dis pagi) kod siap, CI 5482b91 lulus**: ikut client R5 (lokomotif 538 / 537 =
  CREATE_MISSION_TRAIN jenis 5 / 3 + trem 449 jenis 9 di landasan terdekat, client cipta 3 gerabak id + 1..3 sebab
  server strim lokomotif sahaja, laju landasan dalam sync 200, UpdateTrain pemain lain, kamera belakang keretapi,
  keluar lompat 2.5 m tanpa RPC 154, gerabak 570 penumpang duduk terus). Client Android lama terlepas gerabak (dikomen)
  dan keretapi pemain lain beku. **S8 habis.**
- **S9 Senjata + mati (9):** Bullet (206; GiveWeapon 22, ResetWeapons 21, ArmedWeapon 67, Ammo 145 dipindah ke
  S5c), Give/TakeDamage (115) + kita mangsa, friendly fire, PlayerDeath (166), OnPlayerDeath (53: asas sudah S2; di sini
  pembunuh + senjata pemain lain), kill feed (55), Explosion (79), StuntBonus (104).
  **Dibahagi 3 batch (17 Dis):** S9a mati + letupan + stunt kod siap 17 Dis pagi (RPC 166 TASK_DIE, 53 pembunuh penuh,
  79, 104 log sahaja); **S9b peluru + rosak kod siap 17 Dis pagi, CI bae5098 lulus** (206 hantar lewat pintu #37
  DoBulletImpact + #39 sniper, 115 lewat pintu #38 ComputeDamageResponse, peluru pemain lain dilukis + rosak kita lewat
  GenerateDamageEvent, friendly fire RPC 69); **S9c kill feed 55 kod siap 17 Dis, CI 5850b98 lulus** (gaya A pilihan user,
  tanpa notifikasi pulau atas; ToPlayer; mangsa tak bersambung = baris kosong macam R5 CDeathWindow; fon gtaweap3.ttf
  dari folder data). Batch baru dari semakan semula
  17 Dis (`docs/SAMP_TERTINGGAL.md`): **S9d tumbukan pemain lain + drive-by pemandu kod siap 17 Dis petang, CI 1464d3b lulus**
  (task tumbuk GTA ikut KEY_FIRE, LOOK_LEFT / RIGHT + FIRE dalam 200, animasi + peluru GTA sebenar pemandu); **S9e
  tembakan semula macam PC + lagcomp mati kod siap 17 Dis petang, CI d859c66 lulus** (pintu #40 FireInstantHit: 206 dimain
  semula dengan peluru GTA, lag compensation 0 = tembakan S5c / S8d jadi peluru GTA); **S9f projektil + senjata
  kawasan pemain lain kod siap 17 Dis petang, CI affe89e lulus** (roket, bom tangan, molotov, satchel + detonator,
  flamethrower / spray / pemadam api dibuat setiap game ikut KEY_FIRE + bidik dia; pintu #41 satchel dia sahaja); **S9g
  senjata kenderaan udara pemain lain kod siap 17 Dis petang, lulus CI** (Hunter / Seasparrow / RC Baron / Rustler /
  Hydra ikut kekunci 200 macam pad PC, hantar kekunci dari masa tembakan GTA; S9g asal dipecah dua); **S9h turret
  Rhino + pancutan air bomba / SWAT kod siap 17 Dis petang, lulus CI** (arah turret ikut aim 203 mod 18, aim turret
  sendiri setiap kitaran sync 200); **S9i payung terjun + muncung Hydra + nitro pemain lain kod siap 17 Dis malam, CI
  e0a80c7 lulus** (objek payung 3131 + animasi objek ikut animasi PARACHUTE dia, sudut muncung u32 dalam 200, nitro GTA
  ikut KEY_FIRE dia; C4 dipecah dua); **S9j hidraulik pemain lain kod siap 17 Dis malam, CI ed20d46 lulus**
  (`HydraulicControl` GTA lewat cabang kereta misi dengan kekunci 200 dia: hon = naik / turun, KEY_ANALOG_* = roda;
  butang hidraulik sendiri = KEY_ANALOG_*); **S9k tetapan server + carjack kod siap 17 Dis malam, CI 883c1c5 lulus**
  (nama kawasan ikut InitGame 1 s lepas spawn, penanda masuk / keluar dimatikan, bonus stunt = global $709 skrip
  SA-MP, AllowInteriorWeapons tiada kesan dalam 0.3.7, kita dirampas = keluar 1 m atas + "Car jacked!"). **S9 habis.**
- **S10 Dialog + senarai pemain (3):** ShowDialog 6 jenis (61) + OnDialogResponse (62), senarai pemain + OnPlayerClick
  Player (23). **Kod siap 17 Dis malam, CI 11c71b8** (`source/samp/test/S10_PANDUAN.md`): UI gaya B "bingkai launcher"
  (pilihan user dari demo A-E), jawapan ikut open.mp docs Dialog Styles, senarai pemain tanpa NPC macam R5; user buang
  butang tetapan game / HUD / suara dari senarai pemain dan bilangan pemain dari pulau notifikasi.
- **S11 TextDraw + teks skrin (10):** Show/Hide (134, 135), SetString (105), pilih + klik (83 dua arah) + model preview,
  GameText (73), Widescreen (111), jam (30), masa (29), cuaca (152). Dipecah tiga (18 Dis): **S11a GameText + masa +
  jam + cuaca + skrin lebar kod siap 18 Dis pagi, CI 5ed44d8 lulus** (`source/samp/test/S11_PANDUAN.md`; jam HUD tersorok
  bila tersambung sampai TogglePlayerClock 1 macam R5, pintu #42; GameText dibersih macam client lama); **S11b
  TextDraw papar / sorok / tukar teks kod siap 18 Dis, lulus CI** (fon 0-3 CFont macam R5, kotak, sprite fon 4 dari
  pangkalan tekstur mudah alih, dilukis dalam pintu 2D #2; teras `textdraws.cpp`, jambatan `textdraw_gta.cpp`); **S11c** pilih +
  klik TextDraw **kod siap 18 Dis petang, CI f36e234 lulus** (UI gaya C2 pilihan user: tiada notis, ESC dalam panel kekunci; RPC 83 dua arah
  macam R5, kotak boleh pilih R5, HUD + kawalan GTA disorok); **S11d** model preview fon 5 **kod siap 18 Dis
  petang, CI 51ac8d2 lulus** (pemetaan R5, tekstur RGBA 256 x 256 dalam pintu #1, `model_preview_gta.cpp`). **S11 habis**, seterusnya S12.
- **S12 Objek 1 (11):** Create/Pos/Rot/Destroy (44-47), Move/Stop (99, 122), Material + material text (84), objek
  0.3.7 (`SAMP.ide`, `samp.img`, `SAMPCOL.img`), RemoveBuilding (43), AttachObjectToPlayer (75), AttachedObject
  (113), surfing objek. Dipecah (18 Dis): **S12a cipta / letak / putar / buang / gerak / henti + model 0.3.7 + had
  game macam R5 kod siap 18 Dis petang, CI dfad9de lulus** (`source/samp/test/S12_PANDUAN.md`; teras `objects.cpp`, jambatan
  `object_gta.cpp`, pintu #43 matriks 6000); **S12b objek dilekat ke kenderaan / objek / pemain (CreateObject, 75) +
  surfing objek kod siap 18 Dis malam, CI 9dbd55e lulus**; **S12c objek pada tulang pemain (113) kod siap 18 Dis malam,
  CI f4bd2a7 lulus** (pintu #44); **S12d bahan objek tekstur + warna (84 jenis 1 + dalam CreateObject, warna objek
  tulang) kod siap 18 Dis malam, CI 458754f lulus** (pintu #45 CObject::Render, `material_gta.cpp`); **S12e teks bahan
  (84 jenis 2 + dalam CreateObject) kod siap 18 Dis malam, CI 001dd04 lulus** (`material_text.cpp`, fon Liberation dalam
  app, tekstur teks dikongsi); **S12f RemoveBuilding (43) + jarak lukis + NoCameraCol (169) kod siap 19 Dis pagi, CI
  37d406c lulus** (`buildings.cpp`, `building_gta.cpp`, pintu #46-#48). **S12 habis.**
- **S13 Objek 2, edit (7):** pilih objek (27 dua arah), edit objek (117 dua arah), edit objek dilekat (116 dua arah),
  batal edit (28). **Kod siap 22 Dis petang, CI 506f63c lulus** (`source/samp/test/S13_PANDUAN.md`; UI gaya A pilihan user,
  `object_edit.cpp`, `gizmo.cpp`, `object_edit_gta.cpp`, pintu #49).
- **S14 Pickup + checkpoint + peta (10):** Pickup cipta/buang/ambil (95, 63, 131), Checkpoint (107, 37), Race (38, 39),
  MapIcon (56, 144), OnPlayerClickMap (119). **Kod siap 22 Dis petang, CI 5912654 lulus** (`source/samp/test/S14_PANDUAN.md`;
  `pickups.cpp`, `map_markers.cpp`, `pickup_gta.cpp`, `map_marker_gta.cpp`, pintu #50-#53).
- **S14d Dunia SA-MP bersih + semakan semula S0-S14:** hadiah kereta, kereta parkir, orang dalam bangunan, kapal terbang /
  ambulans, "Wasted", lapar, kotak bantuan, animasi bosan, cheat dimatikan (pintu #54-#68); lebih 100 masalah dari S0 sampai
  S14 dibaiki (pintu #69-#137). **Kod siap 23 Dis pagi, CI 8c87988 lulus** (`docs/AUDIT_S0_S14.md`,
  `source/samp/test/S14D_SEMAKAN_PANDUAN.md`).
- **S15 Gang zone + label 3D (7):** GangZone show/hide/flash/stop (108, 120, 121, 85), label 3D (36, 58), WorldBounds
  (17). **Kod siap 23 Dis pagi, CI b662f9e lulus** (`source/samp/test/S15_PANDUAN.md`; `gang_zones.cpp`, `labels.cpp`,
  `world_bounds.cpp`, `gang_zone_gta.cpp`, `world_bounds_gta.cpp`, pintu #138).
- **S16 Kamera + spectate (8):** Interpolate (82), AttachToObject (81), Spectating (124, 126, 127), sync spectator
  (212), CameraTarget (170 + 168). (CameraPos 157, LookAt 158, Behind 162 dibawa naik ke S2, 10 Dis.) **Kod siap 23 Dis
  pagi, CI f3ec07b lulus** (`source/samp/test/S16_PANDUAN.md`; `camera.cpp`, `spectate.cpp`, `camera_target.cpp`, `camera_gta.cpp`,
  `spectate_gta.cpp`, pintu #139 + #140).
- **S17 Bunyi + lain (8):** PlaySound (16), audio stream (41, 42; dekoder sendiri atas OpenAL), crime report (112),
  nama kedai (33), ScmEvent (96). **Kod siap 23 Dis petang, CI 3707056 lulus** (`source/samp/test/S17_PANDUAN.md`; `sounds.cpp`,
  `audio_stream.cpp`, `http_stream.cpp`, `audio_decoder.cpp`, `sound_gta.cpp`, `audio_out.cpp`, pintu #141 sampai #144).
- **S18 Menu GTA + actor (13):** menu (76, 77, 78, 132, 140), actor (171-176, 178), OnPlayerGiveDamageActor (177). **Kod siap
  23 Dis petang, CI 88a4f9b lulus** (`source/samp/test/S18_PANDUAN.md`; `actors.cpp`, `menus.cpp`, `actor_gta.cpp`, mcui `#mn` gaya B, pintu #145).
- **S19 Arahan client (11):** /timestamp, /dl, /nametagstatus, /mem, /audiomsg, /fontsize, /ctd, /rcon + RCON (201),
  /hudscalefix, RPC berganda dalam satu frame. Ditambah kemudian: ikon AFK (C1), `chatlog.txt` (C3), lagu `https://` (G5, user guna `http` dan
  `https`), peluru kena objek server (G6): `docs/SAMP_TERTINGGAL.md`. **Kod siap 23 Dis malam, CI 13cbd0c lulus**
  (`source/samp/test/S19_PANDUAN.md`; `client_commands.cpp`, `client_settings.cpp`, `chat_log.cpp`, `debug_text.cpp`, `source/samp/vendor/mbedtls`).
- **S20 Tetapan `sa-mp.cfg` (16):** pagesize, fpslimit, disableheadmove, timestamp, ime, audiomsgoff, multicore,
  directmode, audioproxyoff, nonametagstatus, fontface, fontweight, nohudscale, /fpslimit, /pagesize, /headmove. Ditambah: kekunci F4 =
  `/f4` (G1), alamat server awam dalam launcher, had 30 FPS GTA dibuang. Kunci yang telefon tak guna dikekalkan dalam fail. **Kod siap 23 Dis
  malam, CI 479c082 lulus** (`source/samp/test/S20_PANDUAN.md`; `config_file.cpp`, `client_settings.cpp`, `frame_limit.cpp`, `samp_settings.js`, pintu
  #146 sampai #148). **SA-MP asli habis: seterusnya ujian telefon `source/samp/test/UJIAN_AKHIR.md`.**
- **Tak berkenaan (7 baris, 9 ID):** muat turun model 0.3.DL (179, 183, 185, 181/182/184, model kustom 0.3.DL):
  server MALAYCITY 0.3.7. NPCConnect (54): server sahaja. /vw: arahan gamemode, bukan client.

- **Uji telefon** (`source/samp/test/UJIAN_AKHIR.md`): mula 23 Dis 2026 di `play.uifserver.net:7776`. Pusingan 1: 2 crash + skrin hitam dibaiki, layout
  semua skrin (pintu #149 + #150). Pusingan 2 = build 162: gambar keluar, 60 FPS, tiada crash; warna radar, latar belakang, fungsi khas kenderaan dan tempat
  pemain lain dibaiki (pintu #151-#156, `docs/SAMP_TERTINGGAL.md` J). Pusingan 3 = build 169, tunggu jawapan user.

### MALAYCITY (lepas semua SA-MP asli siap)
Folder berasingan `source/malaycity/<sistem>` + suis setiap sistem: `docs/PELAN_MALAYCITY.md` (disimpan, tunggu voice siap).
- **M1 CEF + log masuk server MALAYCITY:** RPC 240-248 (WKWebView ikut id browser), McClientCheck.
- **M2 Nametag + animasi:** ikon nametag (227-231), IFP ganti/pulih/muat (232-234), anim group (235-236).
- **M3 Baju + kustom:** baju + tattoo (249-254), kenderaan/senjata kustom (220, 222, 223).
- **M4 Voice chat:** paket 222 + UDP sendiri, SampVoice (teras SampVoice Plus + opus), mikrofon (`KAJIAN_VOICE.md`; 237-239 = suara ped `SetPlayerVoice`, benda lain). **M4a dengar orang lain + M4b mikrofon
  dan butang TALK siap 28 Dis** (`source/samp/test/M4_PANDUAN.md`); M4c tetapan, M4d kesan belum.
- **M5 UI MALAYCITY penuh + lain:** menu ESC, peta, Tetapan Game, Edit HUD, gaya radar, cinema, emoji, first person,
  had/LOD/modloader.

## 4. Senarai item
`docs/SENARAI_SAMP.md` (9 Dis): setiap item di atas satu baris, dikumpul ikut fasa, lajur Jenis (RPC server → client,
RPC client → server, paket sync, sistem, arahan client, sa-mp.cfg, MALAYCITY) + iOS / Android 32 / Android 64 / PC:
belum / siap / diuji / tak berkenaan, "SAMBUNG DI SINI" di atas. "diuji" hanya selepas user uji dan kata OK. Kiraan
sebenar dalam senarai: S12 = 12 baris (objek 0.3.7 + surfing objek dikira).
