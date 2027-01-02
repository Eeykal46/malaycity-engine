# SA-MP: yang tertinggal dari fasa S0-S9b (semakan 17 Dis 2026)

User minta (17 Dis 11:13): semak semua fasa dari awal lawan SA-MP ori, simpan senarai untuk sambung. Fail ni senarai
kerja tu. Bila satu item siap: tukar status di sini + baris dalam `docs/SENARAI_SAMP.md`, catat dalam `SAMBUNG.md`.

Disemak: `docs/SENARAI_SAMP.md` (semua 154 RPC + 12 paket ada baris), panduan `source/samp/test/S0-S9_PANDUAN.md`, kod
`source/samp/core` + `source/samp/game_mobile`, client lama (`MALAYCITY_FULL`, baca sahaja), sumber GTA.

## Ringkasan

- **Protokol S0-S9b lengkap**: semua RPC + paket fasa ni siap dan lulus CI (kecuali RPC 55 kill feed = S9c, memang
  batch seterusnya). Server nampak client kita macam client SA-MP biasa.
- **Yang tertinggal = sistem dalam game**: pemain lain menyerang kita (tumbuk, roket, senjata kenderaan), beberapa
  tetapan server dari InitGame, dan beberapa visual kecil. Senarai A-C.
- **S1-S9b belum diuji telefon** (keputusan user 16 Dis: uji sekali di hujung). Benda yang perlu disahkan: senarai D.

## A. Penting untuk main lawan orang (batch baru S9d / S9e / S9f / S9g / S9h / S9i / S9j / S9k)

| # | Item | Sekarang | SA-MP ori | Cadangan |
|---|---|---|---|---|
| A1 | Pemain lain tumbuk / pisau / kayu / katana kita | Ped dia tak menyerang (tiada task tumbuk GTA ikut KEY_FIRE; S5c buat senjata api sahaja). Kita tak cedera. | Ped dia tumbuk betul di skrin kita, rosak dikira di telefon mangsa (TakeDamage). | **Siap S9d (17 Dis)**: KEY_FIRE baru ditekan = CTaskSimpleFight pada ped dia (dikawal setiap frame), rosak lalu pintu #38. |
| A2 | Drive-by pemandu (SMG keluar tingkap masa memandu) | Belum hantar + belum papar (S8d = penumpang sahaja). | Ada (`OnPlayerWeaponShot` tak dipanggil untuk pemandu). | **Siap S9d (17 Dis)**: hantar LOOK_LEFT / RIGHT + FIRE dalam 200; papar animasi + peluru GTA sebenar. |
| A3 | Tembakan semula peluru orang lain macam PC | Kita lukis sendiri (jejak, darah, percikan, kaca, bunyi). Tiada: percikan air, kereta kosong yang ditembak orang tak rosak di skrin kita. | GTA tembak semula dari ped dia, titik kena dipaksa (hook). | **Siap S9e (17 Dis)**: pintu #40 dalam `CWeapon::FireInstantHit` buat garis macam hook PC (titik x 2 - asal), ped dia tembak peluru GTA sebenar (jejak, darah, tayar, rosak kenderaan, air, pelet). |
| A4 | Server lag compensation mati | Tembakan orang lain tak kena kita (server tak hantar 206). | Ped dia tembak sendiri, mangsa kira kena. | **Siap S9e (17 Dis)**: lag compensation 0 dari InitGame = setiap tembakan S5c / S8d jadi peluru GTA ke titik bidik dia, kena kita = TakeDamage. |
| A5 | Projektil pemain lain: roket, roket pencari haba, bom tangan, gas pemedih, molotov, satchel + detonator, flamethrower, spray, pemadam api | Tiada langsung (ped dia 0 peluru). | Ped dia tembak / baling betul, letupan + api kena kita. | **Siap S9f (17 Dis)**: `projectile_gta.cpp`, roket pada masa tembak animasi, task baling GTA ikut KEY_FIRE, satchel dia sahaja meletup (pintu #41), api / sembur `FireAreaEffect` setiap frame. |
| A6 | Senjata kenderaan pemain lain: Hunter, Hydra, Rustler, Seasparrow, Rhino, pancutan air bomba / SWAT | Tiada. | Ada (ikut kekunci dalam sync kenderaan). | **Udara siap S9g (17 Dis)**: Hunter / Seasparrow / RC Baron / Rustler / Hydra ikut kekunci 200 macam pad PC (FirePlaneGuns, FireUnguidedMissile, flare, FireHeatSeakingMissile), hantar kekunci dari masa tembakan GTA. **Turret siap S9h (17 Dis)**: Rhino meriam + bomba / SWAT air ikut kekunci 200 + arah turret ikut aim 203 (mod 18), macam TankControl / FireTruckControl; aim turret sendiri setiap kitaran sync 200 (R5 HasTurret). RC Tiger: GTA tembak hanya mod RC. |
| A7 | Carjack: pemain lain rampas kereta yang kita pandu | Belum dibuat / disahkan di telefon mangsa (nota S6). | Dia tarik kita keluar, dia pandu. | **Siap S9k (17 Dis)**: macam R5 CRemotePlayer::StateChange: dia dari atas kaki terus jadi pemandu kereta yang kita pandu = kita keluar serta-merta 1 m atas (tanpa RPC 154) + notis pulau "Car jacked!", baru ped dia duduk. |

## B. Tetapan server (InitGame / RPC) yang dibaca tapi belum dipakai

| # | Item | Sekarang | SA-MP ori | Cadangan |
|---|---|---|---|---|
| B1 | `EnableZoneNames` | Dibaca, log sahaja. Nama kawasan GTA ikut asal. | Nama kawasan sorok, keluar hanya bila server hidupkan (client lama: skrip `enable_zone_names` lepas spawn). | **Siap S9k (17 Dis)**: `CHud::bScriptDontDisplayAreaName` setiap frame: sorok masa sambung / mati / pilih kelas, 1 s lepas spawn ikut InitGame (SA-MP 0.3.7 sentiasa 0; open.mp `use_zone_names`). |
| B2 | `AllowInteriorWeapons(0)` | Dibaca, tak dipakai (client lama pun). | Senjata tak boleh guna dalam interior. | **Disemak S9k (17 Dis)**: tiada kesan dalam SA-MP 0.3.7 asli (wiki SA-MP / open.mp: "does not work in the current SA:MP version"): tiada kerja, senjata boleh guna dalam interior macam SA-MP. |
| B3 | `DisableInteriorEnterExits` | Dibaca, log sahaja (client lama pun). | Penanda kuning masuk / keluar bangunan GTA hilang. | **Siap S9k (17 Dis)**: bendera semua `CEntryExit` dikosongkan bila InitGame minta (R5 CGame::DisableEnterExits; client lama 32-bit sahaja). |
| B4 | `EnableStuntBonusForAll / ForPlayer` (InitGame + RPC 104) | Log sahaja (client lama pun). | Bonus stunt GTA (wang wheelie, dua roda, lompatan stunt) ikut server. Server awam selalu matikan: wang yang naik sendiri boleh dikesan anti-cheat wang. | **Siap S9k (17 Dis)**: global $709 skrip SA-MP (`SAMP/main.scm`, thread HJ) ditulis dari InitGame + RPC 104 macam R5 CGame::EnableStuntBonus (ScriptSpace + 0xB14), disemak dulu ruang global main.scm. |

Tak perlu buat: `LimitGlobalChatRadius` (server yang tapis chat), wang jatuh bila mati (`SetDeathDropAmount`) dan
instagib (tak berfungsi dalam 0.3.7).

## C. Kecil / visual

| # | Item | Sekarang | Cadangan |
|---|---|---|---|
| C1 | Ikon AFK (jeda) atas nametag pemain yang berhenti hantar sync | **Siap S19a (23 Dis)**: jubin launcher gaya B (pilihan user) di kiri nama, tiada sync 3 s / 1.5 s bila bergerak, `/nametagstatus`. | **S19** siap (CI 13cbd0c) |
| C2 | Kepala pemain lain ikut arah kamera dia (head move) | **Siap dalam semakan semula (22 Dis)**: kepala kita + pemain lain ikut kamera (`head_look_gta.cpp`), arahan `/headmove`, disimpan dalam sa-mp.cfg (S20). | siap |
| C3 | Fail `chatlog.txt` (log chat SA-MP) | **Siap S19b (23 Dis)**: `SAMP/chatlog.txt`, ditimpa setiap kali app dibuka, macam PC. | **S19** siap (CI 13cbd0c) |
| C4 | Payung terjun pemain lain (objek payung), muncung Hydra, nitro + hidraulik pemain lain (turet Rhino siap S9h) | **Payung terjun + muncung Hydra + nitro siap S9i (17 Dis)**: objek 3131 + animasi objek ikut animasi PARACHUTE dia (port R5 ProcessParachuteEvent / CheckParachuteWeapon), sudut muncung u32 dalam medan 200 (R5 Get / SetHydraThrusters), KEY_FIRE dipegang pemandu lain = nitro GTA (macam NitrousControl pad dia), butang nitro telefon = KEY_FIRE. **Hidraulik siap S9j (17 Dis)**: `HydraulicControl` GTA setiap frame lewat cabang STATUS_PHYSICS kereta misi dengan kekunci 200 dia (hon KEY_CROUCH = naik / turun, KEY_ANALOG_* = roda, macam pad R5), butang hidraulik telefon = KEY_ANALOG_*. | **S9i** + **S9j** siap |
| C5 | Pelayar server (senarai internet, kegemaran) | Launcher ada query server + medan IP:port. | Pilihan, tanya user. |

## D. Belum disahkan di telefon (masa uji akhir)

Semakan semula S0–S14 (22 Dis) ada panduan sendiri: `source/samp/test/S14D_SEMAKAN_PANDUAN.md` (apa nak tengok di telefon).

- S0: 4 daripada 14 fungsi single player yang dimatikan (kesan roda kenderaan).
- S3: reaksi AI ped pemain lain bila dilanggar.
- S5: pose gari, jetpack pemain lain, objek botol (model 1543 / 1486 / 1546 / 1485 mesti ada dalam data), pose bidik +
  kesan tembak pemain lain.
- S6-S8: kereta pemain lain licin + atas jalan, animasi naik / keluar, heli / kapal terbang / bot, keretapi.
- S9b + S9e: peluru orang lain = peluru GTA (jejak, darah, rosak kita + kenderaan; CI uji protokol sahaja, bukan
  grafik), lag compensation mati (perlu server `lagcompmode 0`).

Langkah uji penuh: `docs/SAMBUNG.md` langkah 0.

## E. Pembetulan senarai (dibuat 17 Dis)

- `SENARAI_SAMP.md` S19: baris paket 201 RCON + `/rcon` sebenarnya siap dalam S4 (lulus CI), kini ditanda.
- Item A-C ditambah sebagai baris baru dalam `SENARAI_SAMP.md` (S9, S19, S20).

## F. Dunia single player GTA dalam mod SA-MP (dijumpa 22 Dis masa S14): SIAP dalam S14d (22 Dis)

Semua F1–F9 siap dengan pintu #54–#68 (`source/doors/README.md`); F10 kekal macam PC. Kolum "Kesan sekarang" = sebelum S14d.

S0 matikan 14 fungsi sahaja (`ApplyPatches_level0` client lama). Baki RET client lama (`game/patches.cpp`
`ApplyGlobalPatches`) dan tampalan SA-MP PC (senarai penuh 384 baris: repo awam ghosty2004/sa-engine,
`samp-rs/docs/re/data/gta-patches-r4-annotated.csv`) belum dipindah. Disemak dalam source GTA 2.10 + skrip `main.scm`
SA-MP (md5 ab72a2f3), belum dilihat di telefon.

| # | Benda | Kesan sekarang | SA-MP PC | Client lama | Cadangan |
|---|---|---|---|---|---|
| F1 | `CPlane::DoPlaneGenerationAndRemoval` (kapal terbang + heli polis) dan `CCarCtrl::GenerateEmergencyServicesCar` (ambulans bila ada 2 mayat, bomba bila ada 3 api) | Muncul sekali-sekala, di skrin sendiri sahaja; ketumpatan 0 dan jalan tutup tak menghalang | mati | mati | **S14d** pintu |
| F2 | `CTheCarGenerators::Process`: kereta parkir peta | Kereta kosong yang server tak tahu (sampai 5 siang, 10 malam), boleh dinaiki | mati | mati | **S14d** pintu |
| F3 | Trafik jalan raya + orang jalan kaki (`CCarCtrl::GenerateOneRandomCar`, `CPopulation::AddToPopulation`) | **Dah tiada**: `main.scm` SA-MP set ketumpatan kereta (01EB) + orang (03DE) 0 dan tutup semua jalan (01E8, 022B). GTA mudah alih tulis ketumpatan kereta 1.0 pada frame pertama (tetapan trafik), skrip tulis 0 semula selepas tu | mati | mati | tak wajib; pintu `GenerateRandomCars` untuk jaga-jaga sahaja |
| F4 | `CEntryExit::GenerateAmbientPeds` + orang rumah / kedai `InteriorGroup` | Orang GTA dalam bangunan (contoh kelab Alhambra 8 orang) | mati | mati | **S14d** pintu (jaga `CTrain::CreateMissionTrain`: perlu `AddPedInCar`) |
| F5 | `CVehicle::SetDriver` + `RemoveDriver`: hadiah kereta | Ambulans +20 nyawa, Enforcer armor penuh, kereta polis shotgun, Caddy kayu golf, teksi $12: anti-cheat server boleh salah sangka | mati | senjata mati | **S14d** `bFreebies` dikosongkan masa kereta server dicipta + pintu |
| F6 | `CHud::SetHelpMessage`: kotak bantuan GTA | Berkelip sekejap sahaja: skrip SA-MP bersihkan (03E6) setiap 0.1 s | mati | mati | **S14d** pintu |
| F7 | Teks besar "Wasted" | Keluar masa mati | mati | mati | **S14d** pintu |
| F8 | `CPlayerInfo::WorkOutEnergyFromHunger`: lapar | Lepas 48 kali jam bertukar (`SetWorldTime` pun dikira) nyawa turun 1.6 setiap jam permainan | tiada dalam senarai tampalan, belum disahkan | mati | **S14d** pintu |
| F9 | `PlayIdleAnimations`, nama kenderaan HUD, tembakan rawak kawasan gang (bunyi), cheat papan kekunci | Kecil | mati | mati (nama kenderaan belum disahkan) | **S14d** |
| F10 | Bil hospital $100 setiap mati (`CGameLogic::Update`) | Sama macam PC | ada (bug asal; skrip `fixes.inc` pulangkan $100) | dimatikan | kekal macam PC untuk server awam; nilai semula masa M1-M5 |

Siap dalam S14: pickup rawak rumah berperabot (`Interior_c::AddPickups`) + buang pickup server masa keluar (pintu #52,
#53), senjata pemain lain yang mati jadi pickup percuma.

## Susunan cadangan

1. ~~**S9c** kill feed (RPC 55; UI baru: demo gambar dulu)~~ siap 17 Dis (gaya A, `S9_PANDUAN.md`)
2. ~~**S9d** senjata pemain lain 1: A1 tumbuk, A2 drive-by pemandu~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9d).
   S9d asal (A1-A4) dipecah dua ikut peraturan user (kerja separuh-separuh): A3 + A4 jadi S9e.
3. ~~**S9e** senjata pemain lain 2: A3 tembakan semula macam PC + A4 lagcomp mati~~ siap 17 Dis (`S9_PANDUAN.md`
   bahagian S9e, pintu #40)
4. ~~**S9f** senjata pemain lain 3: A5 projektil~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9f, pintu #41). S9f asal
   (A5 + A6 + C4) dipecah dua ikut peraturan kerja separuh-separuh: A6 + C4 jadi S9g.
5. ~~**S9g** senjata pemain lain 4: A6 senjata kenderaan udara~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9g). S9g asal
   (A6 + C4) dipecah dua ikut peraturan kerja separuh-separuh: turret darat = S9h, C4 = S9i.
6. ~~**S9h** senjata pemain lain 5: A6 turret Rhino (meriam) + pancutan air bomba / SWAT (+ aim 203 laju untuk
   turret)~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9h). Semakan status kenderaan pemain lain masa tembak
   **selesai 23 Dis** (semakan semula S0-S14): senapang udara dia guna status pemain (auto-aim + sebaran 0.3 macam di skrin
   dia). `or byte [kenderaan + 0x36], 0x20` dalam hook R5 = status ABANDONED untuk heli yang enjinnya mati, tiada kaitan
   dengan tembakan; enjin mati kita ikut `SetVehicleParamsEx` + pemandu.
7. ~~**S9i** visual pemain lain: C4 separuh 1 (payung terjun, muncung Hydra, nitro)~~ siap 17 Dis (`S9_PANDUAN.md`
   bahagian S9i). S9i asal (C4) dipecah dua ikut peraturan kerja separuh-separuh: hidraulik = S9j.
8. ~~**S9j** hidraulik pemain lain (C4 separuh 2)~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9j): `HydraulicControl`
   GTA lewat cabang STATUS_PHYSICS kereta misi (kereta server kita MISSION_VEHICLE) dengan kekunci 200 dia, status
   dipulihkan sejurus; jambatan baru `hydraulics_gta.cpp`.
9. ~~**S9k** kecil: B1-B4 tetapan server, A7 carjack~~ siap 17 Dis (`S9_PANDUAN.md` bahagian S9k; B2 tiada kesan dalam
   SA-MP 0.3.7, tiada kerja). **S9 habis.**
10. ~~**S10-S20** ikut `docs/SAMP_FASA.md` (C1 + C3 dalam S19, C2 dalam S20)~~ siap 23 Dis malam: SA-MP asli habis
11. ~~**S14d dunia SA-MP bersih**: F1, F2, F4-F9~~ siap 22 Dis bersama semakan semula S0–S14 (`docs/AUDIT_S0_S14.md`)

## G. Dijumpa masa semakan semula S0–S14 (22 Dis), tinggal untuk fasa kemudian

| # | Item | SA-MP ori | Cadangan |
|---|---|---|---|
| G1 | Kekunci F4: "Returning to class selection after next death" (minta pilih kelas semula lepas mati) | ada, client lama pun tiada | **Siap S20** (CI 479c082): arahan `/f4`, notis pulau (user pilih tiada panel baru dalam game) |
| G2 | Pilihan `/headmove` kekal lepas tutup app (`disableheadmove` dalam sa-mp.cfg) | ada | **Siap S20** (CI 479c082) |
| G3 | Ikon AFK atas nametag | ada | **S19** siap (C1, CI 13cbd0c) |
| G4 | RPC mentah yang hanya plugin boleh hantar (64, 92, 98, 102, 125, 150, 151) | ada pengendali | tak dibuat: tiada fungsi PAWN yang hantar |
| G5 | Pautan `https://` untuk PlayAudioStreamForPlayer (user 23 Dis 18:01: "aku guna http dn https") | app Android lama ikut BASS; bass.dll 0.3.7 belum disahkan | **Siap S19c** (CI 13cbd0c): bahagian H |
| G6 | Peluru kita kena **objek server** (206 jenis 3; server tukar jadi 4 untuk objek pemain) | ada | **Siap S19d** (CI 13cbd0c): `send_local_bullet()` dalam `combat_gta.cpp`. Tertinggal sejak S9 ("tunggu objek S12"), dijumpa 23 Dis masa kira semula senarai |

## I. Uji telefon 1 + layout semua skrin (23-24 Dis 2026)

| # | Item | Sekarang |
|---|---|---|
| I1 | Crash model keretapi, crash objek tulang, skrin hitam | Dibaiki (`9865765`), ujian `tools/gta_harness/entity_check.cpp`. **Sah di telefon** dengan build 162 (24 Dis): 15 daripada 15 titik terang, 60 FPS, tiada crash |
| I2 | Butang sentuh GTA di belakang takuk / pulau dinamik | Dibaiki: pintu #150, `touch_layout.h`. Kalau pemain simpan susun atur sendiri dalam GTA (`Adjustable.cfg`), kedudukan dia dipakai terus |
| I2b | Teks chat dibesarkan sendiri oleh iPhone (1.6 kali), butang launcher di bawah pulau dinamik | Dibaiki (`e4f971c`): dijumpa oleh `tools/ios_screen_check` (WebKit iOS sebenar), tak nampak dalam Chrome |
| I3 | TextDraw server di hujung kiri / kanan skrin | Kekal penuh skrin macam SA-MP PC (640 x 448 diregang). Teks dalam ~36 unit dari tepi boleh kena takuk di sisi takuk sahaja. **Tengok di server sebenar dulu**; kalau mengganggu: petakan x ke kawasan selamat dalam `textdraw_layout` + `textdraw_hit_rect` (kotak yang penuh skrin mesti kekal sampai ke tepi) |
| I4 | Menu jeda GTA asal ("Back" di bucu kanan bawah) | Ikut GTA asal, boleh ditekan; tak diubah |

## J. Uji telefon 2 + 3 dan semakan semula S0-S20 atas kod GTA sebenar (24 - 25 Dis 2026)

Semua siap (CI `66cdfdd`), tunggu user cuba (`source/samp/test/UJIAN_AKHIR.md` "Pusingan 3"). Angka = beza ped / kenderaan di skrin kita dengan tempat dia yang
sebenar, diukur oleh `tools/gta_harness/*_check` (kod GTA sebenar, 60 FPS, paket setiap 32-48 ms).

| # | Item | Sebelum | Sekarang |
|---|---|---|---|
| J1 | Titik pemain di radar + peta | kuning / merah GTA | warna SA-MP dia, saiz macam PC, juga di luar strim |
| J2 | App ditinggalkan sekejap (Home, panggilan) | kekal "bersambung" tapi server dah buang kita | semak dulu, sambung semula sendiri; pilihan kelas yang ditekan masa server menjawab disimpan |
| J3 | Rampa Packer, Andromada, garpu forklift, bilah jentolak, dumper pemain lain | diam, kereta di atasnya tak ikut | bergerak macam PC (KEY_ANALOG_UP / DOWN) dan mengangkat benda di atasnya |
| J4 | Asap Stuntplane + Cropduster, roda pendaratan (kekunci 2), lampu suluh Police Maverick (hon), kemudi pesawat | tiada untuk pemain lain; kita tiada butang | kedua-dua arah; Andromada + lori simen dapat butang rampa |
| J5 | Vortex pemain lain atas air, senapang tetap Predator, lompat BMX | tenggelam / tiada | macam PC |
| J6 | Pusingan pesawat, heli, bot antara paket | tersentak | guling 200°/s: 1.1° di belakang; bot 0.3° |
| J7 | Bot pemain lain yang belum pernah kita pandu | kekal bersauh, 160 m di belakang lepas 4 s | 0.45 m |
| J8 | Pesawat pemain lain yang dimusnahkan; orang yang keluar daripadanya | meletup masa mendarat; dia kekal ghaib | meletup terus; nampak semula |
| J9 | Pemain lain jalan kaki | 0.5-2.2 m, sampai 3.4 m; jalan lagi semeter lepas berhenti | 0.01-0.08 m, paling jauh 0.30 m |
| J10 | Masuk strim semasa sudah berenang | berlari atas air | berenang |
| J11 | Baru turun kenderaan, atau kenderaan dia dipadam | melompat balik ke tempat dia naik sampai paket pertama | berdiri di pintu |
| J12 | Batal naik kenderaan | ped dia kejar pintu sampai 30 s | berhenti dalam 0.3 s dan ikut dia |
| J13 | Turun dan terus berlari | 3.5 m di belakang (tutup pintu dulu) | 0.5 m |
| J14 | Naik semula kereta yang dipusing orang lain | kereta berpusing balik ke arah lama | kekal |
| J15 | Pemain lain berdiri atas kereta | 0.3 m di belakang pada 36 km/j, 0.8 m pada 90 km/j | 0.00 m (pintu #156) |
| J16 | Kita jatuh ke atas bumbung kereta / platform yang bergerak | tergantung sampai 1 m di atasnya | dikunci bila kaki sampai; platform mula bergerak = tak teranjak |
| J17 | Kenderaan musnah (136) dilapor semula; motosikal bawah air | sekali sahaja; jatuh berulang | macam PC |

**Semakan sync 25 Dis 2026** (user 10:56: "ni log , cuba check balik pasal kenderaan sync pastu pemain dan yang lain sekali sync"). Lima log tu semua **build 162**,
jadi J1-J17 pun belum dia rasa. Yang log tu tunjuk diulang dari hujung ke hujung (`tools/gta_harness/sync_check`): pemain sendiri memandu, paket dibundarkan macam server,
rangkaian bagus / telefon / teruk, dimainkan semula sebagai pemain lain. Semua di bawah siap (commit `29f650c`), belum disahkan di telefon.

| # | Item | Sebelum | Sekarang |
|---|---|---|---|
| J18 | Kenderaan yang masuk strim bersama pemandunya (log: 357 km/j) | beku sampai semakan pertama, lompat 5-10 m | jalan dari frame pertama: 0.03-0.06 m, 0 lompatan |
| J19 | Server pindahkan kenderaan orang (SetVehiclePos) | paket lamanya tarik balik ke tempat lama (log: 449 m, 486 m) | paket dari tempat lama diabaikan sampai dia sendiri di tempat baru (paling lama 1.5 s) |
| J20 | Server pusing kenderaan yang orang pandu 20 kali sesaat (log: 478 kali) | berpusing pergi balik | ikut paket pemandunya; dipindah + dipusing serentak (mula lumba) = terus |
| J21 | Pesawat, heli, bot masa rangkaian tersekat 0.5 s | 36 sentakan, paling jauh 10.4 m | 3, 7.5 m |
| J22 | Pemandu pesawat dipindah server 400 m | terbang ke situ menembusi semua benda | terus di situ |
| J23 | Kena langgar atau lompat keluar dari kereta, kemudian bangun dipotong (animasi, naik kereta lain) | tembus kereta tu selama-lamanya (20 daripada 120 permainan rawak) | kolisi biasa semula bila dia berdiri dan tak menyentuhnya (0 daripada 700) |
| J24 | Kedudukan "bukan nombor" (log: NRG-500 `nan m away`) | benda tu hilang | kembali ke tempat elok terakhir dalam satu frame; keadaan sebelum + selepas ditulis dalam log |
| J25 | Laju gila dalam paket (client rosak / curang) | GTA tambah sampai bukan nombor | dihadkan 3600 km/j, arah kekal |
| J26 | Kapal terbang kita meletup dan kita masih hidup (god mode, dikeluarkan server) | kita sendiri halimunan sampai mati | nampak semula |
| J27 | Paket 200, 209, 210 kita | saluran RakNet 0 | saluran 1 macam PC (satu turutan dengan 207 / 211 / 203) |

Kenderaan dekat atas tanah: kod sekarang sama tepat dengan kiraan PC 0.3.7 (`MC_PC=1`): purata 0.03-0.05 m. Jalan kaki: purata 0.13-0.15 m, paling jauh 0.8 m bila berpatah
balik masa pecut. Tembakan, bidikan, cangkung, penumpang, kenderaan kosong dan treler dalam log: tiada yang luar biasa.
**Punca `nan` tu sendiri belum tahu**: 600 permainan rawak dengan matematik telefon (`PHONE_MATH=1`) tak pernah hasilkan pada kenderaan. Kalau berlaku lagi, log akan tunjuk
`is broken: not numbers any more` + `now:` / `before:`.
**Log baru setiap 10 s:** `sync, last 10 s: on foot: 2 players, 0.12 m off on average, 0.61 m at most (id 38), 0 jumps; driving: nobody; received 207 x512, longest silence
240 ms; sent 200 x310`. Purata bawah 0.3 m dan 0-2 lompatan = sihat; senyap lama = rangkaian.

**Uji telefon 25 Dis 21:21, build 171** (user: "ada bug parachute tak boleh buka / pastu mark pemain click2 macam dalam video aku rasa samp ori tak ada cuba check pastu check
bug lain sama"). 12 minit di UIF, 60 FPS, tiada crash. Dibaiki dalam commit `8ae3987`, belum disahkan di telefon.

| # | Item | Sebelum | Sekarang |
|---|---|---|---|
| J28 | Payung terjun kita sendiri | butang payung nampak tapi tekan tak jadi apa-apa, jatuh sampai mati. Punca: kod kita 22 Dis (`65b39ec`) minta butang tumbuk sebelum GTA bagi jari kepada butang, jadi butang tumbuk yang tak nampak duduk tepat atas butang payung dan mengambil setiap sentuhan | satu tekan terbuka. Skrip payung telefon sebenar dari 300 m: jatuh 30 m/s, terbuka, turun 5.7 m/s, mendarat tanpa rosak (`parachute_check`) |
| J29 | Butang lari + tumbuk semasa animasi server ("tekan untuk berhenti"), butang tumbuk masa pegang minuman / rokok | tak nampak (punca sama) | nampak; butang GTA lain di tempat yang sama menang (`button_check`) |
| J30 | Bulatan merah mengembang keliling setiap titik di peta menu jeda | hiasan GTA mobile, SA-MP PC tiada | tiada (pintu #168). Ikon petunjuk di bawah peta yang bertukar segi tiga / petak = GTA asal, PC pun ada |
| J31 | Butang kedai + kasino GTA | tak dialih dari takuk; mesin air dan keluar kasino separuh di belakang pembuka panel kekunci kita | keluar dari takuk; dua butang tu turun ke bawah pembuka kekunci (31 saiz skrin, `layout_check`) |
| J32 | Baris log `sync, last 10 s` | kira juga masa menu / peta dibuka dan app di latar, nampak macam sync teruk | tak dikira; `moved to the sync position` tulis juga beza tinggi dan masa antara paket dia |

Disemak dan **bukan** pepijat: kamera senget lepas terhempas (kamera mati GTA), memori naik ke 920 MB kemudian rata (had 512 MB strim untuk telefon 6 GB), `ApplyAnimation ... not
streamed` masa masuk (server muat pustaka animasi awal), kenderaan "melompat" masa peta dibuka. Dua lompatan masa main betul (kenderaan 36 pemain 43, 1044 / 1045) ikut peraturan
PC; log tu tak cukup untuk tahu paket siapa yang tersekat, log baru cukup.

**Ghost mode + peluru, 26 Dis 11:16** (user: "ya ghost mode pastu kalau ada jumpa bug lain fix"). Commit `c071afa`, belum disahkan di telefon.

| # | Item | Sebelum | Sekarang |
|---|---|---|---|
| J33 | Ghost mode open.mp (`TogglePlayerGhostMode`, K9) | pemain hantu keras macam biasa | orang, kenderaan dan penumbuk menembusinya; dia tetap berdiri di tanah dan atas bumbung kereta yang diam (`ghost_check`) |
| J34 | Pemain hantu di skrin kita | tak nampak membidik, menembak, menumbuk; kekal duduk bila server keluarkan dia dari kenderaan; ped dia mengejar pintu bila dia batal naik (13 m) | macam pemain biasa (fasa `s9l` dengan server open.mp 1.6.7, `enter_check`, `vehicle_sync_check`) |
| J35 | **Peluru kita ke pemain yang sedang naik kenderaan** (semua server) | tembus dari dia berdiri di pintu sampai duduk: 25 daripada 32 tembakan. GTA mematikan kolisi dia masa tu; SA-MP PC menghidupkannya semula semasa peluru dikira | semua kena (pintu #171) |
| J36 | **Peluru kita ke pemain yang menumpang** kenderaan / objek bergerak (semua server) | tembus: kod kita mematikan kolisi dia | kena (pistol, drive-by, sniper) |
| J37 | Pemain mati semasa menumpang | mayat tergantung di udara, kenderaan terus pergi | mayat atas kenderaan / tanah |

**Dijumpa masa buat kawalan PC (P2), 31 Dis 2026**, dibaiki untuk semua platform. Belum disahkan di telefon.

| # | Item | Sebelum | Sekarang |
|---|---|---|---|
| J38 | **Skin 0 (CJ)** | halimunan: hanya senjata di udara dan satu segi tiga hijau. Model 0 GTA cuma tulang; rupa CJ dibina dari fail baju, dan client Android lama mematikan binaan tu | CJ dengan vest, jeans dan kasut macam SA-MP PC, untuk pemain sendiri, pemain lain dan aktor (`cj_gta.cpp`; gambar dari Windows sebenar) |
| J39 | Garpu forklift, cangkuk lori tunda / traktor | arah terbalik: KEY_ANALOG_UP pemain lain menurunkan garpu, dan butang kita dihantar terbalik | arah sama dengan SA-MP PC (`vehicle_check`) |
| J40 | Butang brek tangan pada kereta yang berhenti | server tak nampak KEY_HANDBRAKE | dihantar selagi ditekan |
| J41 | Gamepad (K6) | Y, N, H, 2 dan naik sebagai penumpang tiada; L2 / R2 (toleh) dihantar sebagai menembak | anak panah kanan = Y, kiri = N, bawah = H, atas = G, R3 = 2; L2 / R2 = toleh sahaja. Diuji dengan gamepad palsu (`pc_controls_check`) |
| J42 | Badan kereta (**PC sahaja**) | separuh hitam, lebih teruk bila dekat atau membelakangi matahari, di semua PC. GTA tulis `max(pow(dot(...), 10.0), 0.0)`; pengkompil shader Microsoft membuang `max`, nombor negatif jadi nilai rosak (NaN) | merah penuh macam di telefon (pintu #183). Kilat orang pun di belah yang betul. Dijumpa dalam gambar 1920 x 1080, disahkan dengan `d3dcompiler_47.dll` sebenar dan gambar sebelum / selepas (run 52871744749 / 52873932721) |
| J43 | Senarai pemain: ketik nama (`OnPlayerClickPlayer`) | kadang-kadang tak jadi apa-apa: senarai datang dari game setiap saat dan setiap baris dibina semula, jadi ketikan yang bertembung dengannya hilang (lebih kurang 1 dalam 10 ketikan) | baris kekal, hanya skor dan ping ditukar; kalau seorang keluar masa jari di bawah, nama yang ditekan juga yang dikira. Dijumpa masa buat UI PC (P3), disahkan dalam Chrome (`tools/demo/check_pc.py`) |
| J44 | **Tempat peluru kena** (paket 206, `OnPlayerWeaponShot` fX fY fZ) | beza kedudukan dalam paksi dunia. SA-MP PC guna paksi badan / kenderaan yang kena, jadi bila kereta dah berpusing di skrin orang lain, peluru jatuh di tempat salah atau tak kena langsung | paksi sasaran bila server guna lag compensation 1 (lalai open.mp + samp-server), beza dunia bila 2; hantar dan terima. Diuji atas GTA sebenar (`shot_check`): kereta dipusing 4 arah, peluru tetap kena bahagian sama |
| J45 | Tembak orang bawah 1 meter | dihantar sebagai senjata 0, server buang: tak kira | senjata sebenar, macam PC |
| J46 | Orang atas motosikal kena di badan / orang dalam kereta | dua-dua dilapor sebagai kena kenderaan | penunggang = kena pemain; dalam kereta = kena kereta, macam PC |
| J47 | Kena melebihi jarak senjata, asal peluru | tak dilapor; asal = muncung senjata | dilapor (rosak tidak), asal = garis kamera, macam PC |
| J48 | **Sniper** | peluru perlahan (setengah saat untuk 200 m) + kamera bergegar: sasaran berlari terlepas | kena serta-merta, tiada gegaran, macam PC (pintu #184, #185) |
| J49 | Server yang mematikan lag compensation | paket 206 tetap dihantar, kadar sync bidikan terbalik | tiada 206, bidikan ikut kadar senjata server |
| J50 | **Drive-by penumpang** | Micro Uzi, MP5, Tec-9 sahaja | semua senjata yang GTA boleh tembak (Desert Eagle, senapang patah, M4 ...), berhenti sendiri bila peluru habis |
| J51 | `GivePlayerWeapon` dengan peluru negatif (cara skrip menolak peluru) | jadi 99999 peluru | ditolak, paling kurang 0 |
| J52 | Dialog dengan tajuk atau teks kosong | dipapar, dan `ShowPlayerDialog(-1, "")` menutup dialog log masuk | diabaikan, dialog yang terbuka kekal, macam PC |
| J53 | `SetVehicleParamsEx` penggera 0 / 1 | siren tak berubah | siren ikut penggera, macam PC |
| J54 | Mati di server yang tak pernah jawab pilihan kelas | terus spawn semula | pilih kelas dulu (skrip server yang spawn), macam PC |
| J55 | `SetWorldTime`, `GameText` kosong | minit jadi 00; teks di skrin terpadam | minit kekal; diabaikan |
| J56 | **Naik sebagai penumpang** (iPhone, Android) | panel "Driver seat / Passenger seat" yang tiada dalam SA-MP | satu butang bulat ikon kerusi sebelah butang kereta GTA (pilihan user nombor 2, 31 Dis); PC kekunci G. Pemandu = butang kereta GTA / F |
| J57 | **Dialog: tab dan ruang berganda** (semua platform) | tab = jarak tetap, ruang berganda jadi satu: lajur yang skrip susun dengan `\t` atau ruang lari | tab = titik henti setiap 8 huruf dan ruang kekal, macam PC |
| J58 | Menu server (`ShowMenuForPlayer`) dengan gamepad | sentuhan sahaja | anak panah / kayu kiri, A = pilih, Y = keluar, dengan bunyi menu GTA; PC: W S / anak panah, SPACE, F / ENTER |
| J59 | **`TogglePlayerControllable(playerid, 0)`** (semua platform) | radar, wang dan nyawa hilang selagi pemain dibekukan | kekal nampak, macam PC. Mengetik radar masih membuka menu; pilih TextDraw masih menyorok semuanya, macam PC |

Kenderaan dan pemain sesama sync (24 Dis 2026 + 1 Jan 2027, dia minta 24 Dis 12:04 "cuba check balik pasal kenderaan sync pastu pemain"). Dua client penuh disambung dengan server palsu (`tools/gta_harness/two_phones`): apa yang
seorang buat dibanding setiap frame dengan apa yang seorang lagi nampak, babak yang ditulis + 2,400 permainan rawak. Semua kod kongsi: iPhone, Android 32 + 64-bit dan PC sekali.

| # | Perkara | Dulu | Sekarang |
|---|---|---|---|
| J60 | **Pemain lain membidik** | terus membidik 1.0 - 1.2 s selepas dia lepas | berhenti dalam 0.05 s |
| J61 | **Senjata panjang di tangan pemain lain** | rifle, sniper, pelancar roket, pelontar api dan minigun tak pernah diangkat; semua senjata ~4.5 darjah terlalu rendah; kilat muncung dua kali | diangkat, arah tepat, kilat sekali |
| J62 | Pemain PC yang tembak tanpa membidik; penumpang dengan bidikan bebas | tak nampak menembak | nampak |
| J63 | Satu paket hilang | satu balingan atau tekanan kekunci hilang; kekunci tembak kekal terlalu lama | tak hilang; masa yang sama dengan dia |
| J64 | **Keluar masuk kenderaan pemain lain** | lompat keluar dari kereta bergerak tak nampak; pemandu yang dirampas keretanya diletak balik; pemandu dan penumpang bertindih; orang yang turun diseret menembusi kereta; animasi turun tersangkut; ditolak masuk menolak kereta; 4 - 5 m dari tempat sebenar | macam di skrin dia |
| J65 | **Kereta orang yang keluar dari app** | berjalan sendiri sampai 77 m | berhenti |
| J66 | Keretapi; kereta di rangkaian yang tersekat | keretapi 1 - 10 m dari tempat sebenar; kereta 8.3 m | 0.4 m; 2.9 m |
| J67 | Kereta yang diletak; kereta di tanah tinggi | rupa berbeza di dua telefon; orang lain 1 - 3 m terlalu tinggi / rendah sampai bila-bila | sama |
| J68 | Tersilap pintu kereta yang bergerak | sampai 20 m dari tempat sebenar | betul |
| J69 | **Telefon, angkat tangan, tarian, botol, rokok** | hilang bila naik kenderaan, melompat, `SetPlayerPos`, dilanggar orang, atau bila bidikan bebas hidup di skrin sentuh; botol dan rokok tersangkut; berjalan sambil menelefon menggelongsor | ikut server dan pemainnya |
| J70 | **Angkat tangan di sebelah kereta** (telefon pemain sendiri) | turun selepas satu frame (pintu #204) | kekal sampai server hentikan |
| J71 | Animasi server pada orang yang sedang membidik | hilang | dimainkan |
| J72 | Kaki pemain lain | mula berjalan sampai 0.5 s lewat; gaya bergaduh tersangkut; arah orang berenang salah 69 darjah | serta-merta; betul; 1 darjah |
| J73 | App lama di belakang, kemudian dibuka | animasi naik / turun yang lama dimainkan semula | terus ke keadaan sekarang |
| J74 | Berdiri atas bumbung kenderaan | tenggelam ke dalam bumbung, atau pada paras yang salah | di atas bumbung |
| J75 | **Server mengeluarkan pemain dari kereta dalam bengkel mod** | skrin hitam, tiada kawalan sampai mati, dan kereta seterusnya membuka bengkel di jalan; penumpang beku | semuanya pulih (`modshop_check`) |
| J76 | Jari yang digerakkan di kayu jalan | satu paket setiap frame | kadar yang server minta |
| J77 | Hon, tembak atau nitro ditekan serentak dengan naik kenderaan | tak dikira | dikira |
| J78 | **Warna objek server** (`SetObjectMaterial` dengan warna, warna objek tulang) | dinding dan lantai (`19353`, `18762` ...) tak pernah berwarna; tekstur bertanda "camnormals" (banyak tekstur SA-MP) jadi **hitam**, dan objek di sebelahnya pun ikut hitam, selepas beberapa saat | warna betul pada setiap jenis model, lut sinar betul, objek sebelah tak berubah (pintu #205 - #207, `draw_check`) |
| J79 | Objek bertekstur server yang sedang pudar masuk / keluar | rupa asal modelnya nampak sekejap | rupa servernya dari awal |
| J80 | **Gambar TextDraw dan tekstur objek** (`LD_SPAC:white`, `SetObjectMaterial`) | nama yang sama ada dalam beberapa arkib; yang diambil bergantung kepada model apa yang GTA muat sesaat sebelum tu: kotak putih server dan dinding berwarna **hilang**, atau dapat gambar lain | TXD dan model yang server sebut, huruf besar / kecil tak dikira, macam PC (`texture_gta.cpp`, `texture_check`) |
| J81 | Tekstur model interior dan SA-MP | sekali-sekala tekstur `gta3` yang sama nama (ikon senjata dan radar menghidupkan arkib tu) | arkib model itu sendiri (pintu #208) |
| J82 | Memori bertambah selagi bermain | tekstur yang dipakai semula sebelum dipadam kekal sampai app ditutup | boleh dipadam (pintu #209) |
| J83 | **Bengkel mod di PC**: kekunci | selepas barang dicuba, F dan ENTER tak buat apa-apa (hanya ESC kembali), dan ENTER pula membeli: tersangkut dalam bengkel | macam GTA SA PC: SPACE memilih, mencuba dan membeli; F atau ENTER kembali, kemudian keluar (`pc_keys.cpp`) |
| J84 | **Bengkel mod selepas server menarik dia keluar** dari dalam (sambungan J75) | nombor langkah skrip GTA tertinggal: lawatan seterusnya bermula di tengah (kawalan tak dimatikan), dan dari 3 langkah tertentu bengkel **tak terbuka langsung** sampai game dibuka semula | langkahnya kembali ke 0 (`modshop_check` dengan skrip telefon sebenar: 9 tempat, kod lama 28 gagal) |
| J85 | Penumpang bila pemandunya baru duduk di pintu bengkel | tertinggal di luar, skrin kosong: event masuk sampai sebelum sync pertama pemandu | disimpan sampai 2 saat dan dipakai bila sync tu datang |
| J86 | **PC: butang server (TextDraw) di belakang baris chat** | klik membuka kotak chat, bukan butang tu; klik seterusnya melepaskan papan kekunci, jadi T, ENTER dan huruf tak buat apa-apa sampai ESC | tetikus menembusi baris chat; kotak taip (dan kotak kata laluan dialog) memegang papan kekunci selagi ia terbuka |
| J87 | **Telefon: butang server di belakang tulisan chat** | ketikan membuka kotak chat | butang server menang; latar yang lebih besar daripada suku skrin tak dikira, jadi chat masih boleh dibuka (event `td_boxes`) |
| J88 | TALK ketik dua kali di telefon perlahan | tak terkunci: masa diukur bila gelung game sempat membacanya, dan membuka mikrofon sahaja boleh lebih lama daripada satu ketikan | masa jari itu sendiri |

Semua orang nampak yang sama (1 Jan 2027, pesanan dia 17:44, 17:57, 18:01 dan 20:31: "kau check semua pasal sync yang other player tak nampak"). `two_phones`, 116 babak atas 9 jenis talian: animasi, kaki, kepala,
tangan, tayar, pedal, pintu dan bahagian kereta dibanding setiap frame. Senarai penuh apa yang boleh dibuat seorang pemain: **`docs/SYNC_SENARAI.md`**. Semua kod kongsi: iPhone, Android 32 + 64-bit dan PC sekali.

| # | Perkara | Dulu (di skrin orang lain) | Sekarang |
|---|---|---|---|
| J89 | **Cara berjalan** | kayu ditolak separuh = lari penuh; tiada langkah mula, gelongsor berhenti selepas pecut, tercungap-cungap; melangkah di tempat bila berpusing; laju ketukan pecut tak nampak | macam di skrin dia: jalan, campuran jalan dan lari, lari, pecut |
| J90 | **Duduk** (crouch) | jalan sambil duduk = lari biasa; guling ke sisi dan merangkak ke belakang sambil membidik tiada | nampak |
| J91 | **Jatuh, mendarat, memanjat** | cara mendarat dipilih telefon penonton: terbaring 3 saat sedangkan dia berdiri, mendarat dua kali selepas bangun, lambat berdiri selepas spawn | cara yang telefonnya pilih |
| J92 | Gaya berjalan dengan AK, shotgun, minigun, bazuka, bat, gergaji | gaya biasa di server yang memakai gaya jalan CJ | ikut senjata (belum boleh dibuktikan dalam ujian: model senjata tiada di situ) |
| J93 | **Berenang dan menyelam** | terjun selam, meluncur, condong badan, sudut kepala salah | sama, sudut dalam 1 - 3 darjah |
| J94 | **Jetpack** | berdiri biasa dengan jetpack di belakang, tiada api | terbang, terapung, api, muncung, kaki, tembak dari udara |
| J95 | **Tayar** | butang brek tayar pusing nampak terkunci; pandu biasa nampak tayar berpusing laju; tayar kapal terbang terseret | bergolek, berpusing, tergelincir, terkunci macam di skrin dia; kereta, motosikal, basikal |
| J96 | **Kepala** | kepala pemandu, penumpang dan penunggang motosikal tak ikut kamera; juga semasa naik dan turun kereta | ikut, 1 darjah |
| J97 | Basikal | kayuh tetap | kayuh ikut laju, berdiri bila mengayuh kuat |
| J98 | **Tembak dari tingkap** | badan duduk biasa | keluar tingkap, arah betul, kembali duduk |
| J99 | **Kerosakan kereta** | cermin depan tak pecah; pintu belakang tak penyok; bumper, bonet dan pintu yang tercabut terbang berulang kali; pintu yang terhayun tertutup "membaiki" kereta; kereta yang rosak dipandu orang baru nampak elok | sama di kedua-dua telefon |
| J100 | **Batal di tengah jalan** (contoh dia: buka pintu kereta kemudian tak jadi) | pintu kekal terbuka di satu skrin dan tertutup di skrin lain; badan masih memegang pintu | pintu dan badan sama: batal sebelum sampai, semasa membuka, selepas terbuka, semasa masuk, semasa menutup, semasa dan selepas menarik pemandu, sebagai penumpang, lori, helikopter, kapal terbang, motosikal |
| J101 | **Kereta yang terkunci untuk sesetengah orang** (`SetVehicleParamsForPlayer`) | pintu tuan kereta nampak tak boleh dibuka di telefon lain, dan sebaliknya | ikut telefon orang yang membuka |
| J102 | **Kereta terbakar** | meletup pada masa lain, roda lain yang tercabut; pintunya tertutup selepas dia lari keluar | masa dan roda yang sama; pintu kekal terbuka |
| J103 | Kereta dipandu pergi semasa pintunya dipegang | dia berlari di belakang | terseret di pintu, macam di skrin dia |
| J104 | **Senjata** | bidik sekejap tak nampak; senjata tak diturunkan; telefon 30 FPS: tembakan sniper dan rifle tak nampak, peluru terakhir magazin hilang; country rifle telefon tak mengenai sesiapa | nampak, dan kena |
| J105 | Animasi terkena tembakan dan tumbukan | setiap telefon memilih sendiri | yang main di telefon mangsa |
| J106 | **Dilanggar kereta, batuk dalam gas, badan terbakar** | terbaring di satu skrin, berdiri di skrin lain; batuk hanya di satu skrin; badan terbakar sampai 9 saat terlalu lama atau terlalu singkat | ikut orangnya sendiri |
| J107 | Kaca mata malam / haba; kamera | tiada di muka; kamera tak diangkat ke mata | nampak (warna skrin penonton tak berubah) |
| J108 | Bot | buih separuh panjang | sama panjang |
| J109 | **Angkat tangan atau telefon dari server semasa membidik** | tangan turun sekejap, kemudian naik semula; telefon 30 FPS: telefon tak nampak dikeluarkan | terus |
| J110 | Tangan pemandu selepas 72 km/j (pepijat GTA sendiri, di telefon pemandu juga) | tangan kekal terpusing walaupun stereng lurus | kembali lurus |
| J111 | Pemain SA-MP PC asal | pintu, jatuh dan kereta terbakar dikira macam telefon | ikut peraturan GTA PC |
| J112 | Motosikal yang tumbang | dia sampai ke motosikal 0.7 saat lewat | masa yang sama |
| J113 | Berdiri atas objek yang telefon lain tak terima, atau atas bumbung | separuh tenggelam, mendarat berulang kali | berdiri dan berjalan pada tinggi yang sama |
| J114 | **Selepas bertumbuk** (dijumpai oleh permainan rawak) | kaki pemain lain terus melangkah di tempat selama-lamanya, juga semasa dia berlari atau duduk; kuda-kudanya hilang pada tumbukan pertama; tumbukan tambahan yang tak pernah dia buat | kaki berhenti bersama tumbukannya; tumbukan hanya bila telefonnya sendiri menumbuk |
| J115 | **Ditarik keluar dari kereta, atau melompat keluar, kemudian dipindahkan server** | badannya tersangkut: terbaring atau membongkok di skrin orang lain, dan di **skrinnya sendiri** juga, sampai dia buat sesuatu yang lain | dilepaskan dalam 0.1 saat |
| J116 | Duduk (crouch) terus selepas melangkah | separuh berdiri separuh duduk | duduk |
| J117 | **Arahan server semasa bertumbuk** (angkat tangan, telefon, botol, animasi) | orang lain nampak serta-merta, tetapi di telefonnya sendiri arahan itu menunggu sampai 3 saat | serta-merta di semua skrin |
| J118 | Angkat tangan semasa berlari | dia terus bergerak (GTA memang begitu), tetapi kakinya lain | kaki yang sama |
| J119 | **Pintu kereta yang bergerak** terlepas dari tangannya | dia menggelongsor sambil berdiri tegak, kemudian tiba-tiba duduk dalam kereta | dia berlari mengejar, kemudian naik macam di skrinnya |
| J120 | Naik kereta dari atas bumbungnya | berjalan di tempat di atas bumbung | turun dan naik |
| J121 | Dia sudah duduk, ped di sini masih jauh dari pintu (app penonton baru dibuka semula) | terus berjalan sampai 3 saat | terus duduk; kalau dia baru sampai di pintu, ped di sini dipindahkan ke situ |
| J122 | Kepala semasa naik dan turun kereta | tak ikut kamera | ikut |
| J123 | **Dikeluarkan dari kereta oleh server** (`RemovePlayerFromVehicle`) | di skrin orang lain dia duduk 2 saat lagi, kemudian tiba-tiba berdiri di luar (SA-MP PC pun begitu) | animasi turun dan pintunya nampak di semua skrin. Client kita memberitahunya dalam 200 / 211 (kekunci bit 15, tiada butang SA-MP yang memakainya); `OnPlayerExitVehicle` tetap tak dipanggil, macam SA-MP PC |
| J124 | **Turun, kemudian terus naik semula** | arahan naik sampai semasa dia masih duduk di skrin orang lain, lalu hilang: dia berdiri di tepi kereta, kemudian tiba-tiba duduk | naik macam di skrinnya |
| J125 | **Langkah naik kereta** | setiap telefon mengira jalannya ke pintu sendiri: di satu skrin dia sudah membuka pintu, di skrin lain masih berjalan di tempat, kadang-kadang di pintu sebelah lain | langkah demi langkah ikut telefonnya: yang awal menunggu, yang lewat mempercepat, pintu yang sama |
| J126 | **Kereta tanpa pemandu yang ada penumpang** ditolak dengan badan | bergerak 6 cm sesaat di skrin orang yang menolak sahaja | tak bergerak, macam di skrin penumpangnya |
| J127 | Dikeluarkan server sebaik drive-by dimulakan | senjatanya kekal terangkat di semua skrin, juga di skrinnya sendiri, sampai dia buat sesuatu yang lain | diturunkan |
| J128 | **Turun semasa masih bersandar di tingkap** (penumpang, mod drive-by) | animasi turunnya hilang di skrin orang lain, dan badannya kekal bersandar semasa dia berdiri dan berlari | turun macam biasa |
| J129 | **Tumbukan, tendangan dan tetakan** | setiap telefon memilih sendiri: tangan lain, kadang-kadang sekali lebih, dan kombonya teranjak sesaat | pukulan yang sama pada masa yang sama, termasuk tendangan sambil berlari |
| J130 | **Turun dan terus naik semula**, kemudian batal | dia dikira "hantu": di skrin orang lain dia tetap masuk ke dalam kereta | batal macam di skrinnya |
| J131 | Orang berdiri menghalang pintu | dia berjalan di tempat di skrinnya; di skrin orang lain dia sudah di pintu, kadang-kadang di atas kepala orang yang menghalang | berjalan di tempat |
| J132 | Pecut, kemudian terus menekan butang naik | menggelongsor sesaat di skrin orang lain | terus berlari |
| J133 | Angkat tangan atau telefon dari server semasa melompat atau terjatuh | orang lain nampak serta-merta; di skrinnya sendiri selepas dia mendarat | masa yang sama |
| J134 | Melompat semasa membidik bebas (telefon) | tak nampak melompat | melompat |
| J135 | Senjata hilang bila naik kereta disambung semula dari pintu lain | dia duduk di tingkap tanpa menembak, sampai dia menukar senjata | menembak |
| J136 | **Payung terjun dan jatuh bebas** | orang lain nampak dia jatuh macam jatuh dari bangunan; payungnya tak ada gaya | gaya jatuh bebas, buka, terbang, mendarat macam di skrinnya |
| J137 | Arah badan di udara (payung, berpusing semasa melompat, tanah belum dimuat) | beku, sampai 180 darjah salah | ikut |
| J138 | **Animasi server** (tarian dan lain-lain) bila dia dipukul, jatuh atau kena air | terputus di skrin orang lain sahaja | sama |
| J139 | Orang yang terkena tembakan | berpusing sampai 132 darjah sekejap di skrin orang lain | tak berpusing |
| J140 | **Meriam Rhino, air lori bomba dan SWAT** | menghala ke arah lain sampai 7 saat; pelurunya meletup di tempat lain | arah yang sama di semua skrin (medan simpanan paket 200, client kita sahaja) |
| J141 | Air SWAT di telefon | tak keluar kalau tiada senjata di tangan; orang lain pula nampak air | keluar |
| J142 | Hydra di telefon | satu paket dan satu `OnPlayerKeyStateChange` setiap frame | sekali sahaja |
| J143 | Hidraulik, lampu cari Maverick, asap kapal terbang; garpu, rampa, bilah | terbalik untuk orang yang baru sampai atau bila satu paket hilang; bahagian bergerak hanyut | keadaannya dihantar, bukan butangnya |
| J144 | **Rupa kenderaan yang GTA pilih secara rawak**: kotak lori, bumbung, rak, papan teksi, badan motosikal, warna ketiga / keempat, lampu depan masa hujan, kabus, senja | setiap telefon memilih sendiri; satu daripada empat lowrider ada hidraulik di satu telefon sahaja | ikut nombor kenderaan |
| J145 | Terbaring di bawah keretanya sendiri selepas melompat; memegang pintu kereta yang lebih laju | berdiri di skrin orang lain | sama |
| J146 | **Mati dalam kereta, atas motosikal, sebagai penumpang** | dia muncul di luar dan mati di sebelah kereta | terkulai di kerusi atau jatuh keluar macam di skrinnya |
| J147 | **Kereta meletup dengan pemandunya di dalam**, dan kereta yang nyawanya dihabiskan oleh bom atau roket | meletup 3 sampai 6 saat lewat di skrin orang lain; pemandunya terbaring di luar | meletup pada masa yang sama |
| J148 | Mati oleh letupan | badannya terpelanting 2.9 m di skrinnya sahaja | terpelanting di semua skrin |
| J149 | Dilanggar sampai mati | badannya bangun dan jatuh sekali lagi di skrin pemandu | jatuh sekali |
| J150 | Badan yang jatuh dari kereta | 0.22 m dalam tanah | atas tanah |
| J151 | Menembak mayat | dilaporkan kepada server sebagai rosak | tidak |
| J152 | Kereta yang bergolek dengan mayat di dalam atau di sebelahnya | tiada siapa menghantarnya; server tak boleh letak orang di kerusi itu | dihantar oleh orang hidup yang paling dekat |
| J153 | **Jalan dan lari sambil membidik pistol, Uzi, Tec-9, sawn-off** | melangkah mengiring | berjalan dan berlari macam di skrinnya (M4, rifle: mengiring di kedua-dua skrin) |
| J154 | Ditarik dari motosikal | bangun dengan cara lain, 2.4 saat (pemain SA-MP PC: 2 saat) | sama |
| J155 | **Melompat dari motosikal, basikal atau kereta yang bergerak** | 0.37 saat lewat, sampai 3.7 m lebih jauh, kadang-kadang tanpa berguling | sama |
| J156 | Buka siren kereta polis / ambulans | orang lain dengar hon juga | siren sahaja |
| J157 | **Kereta di atas bumbungnya** | nyawanya turun naik di skrin orang lain; selepas meletup, roda yang tercabut berlainan | sama |
| J158 | Telefon 30 FPS menembak lebih perlahan daripada ped di skrin lain | klip di skrin lain habis dahulu: dia mengisi peluru 0.4 saat awal | klipnya ikut telefonnya |
| J159 | Dilanggar, dan kereta masih di atasnya di skrin pemandu | terus terbaring di skrin pemandu selepas dia bangun | bangun (pintu #226) |
| J160 | Lama sumbu kereta yang dihabiskan bom ikut kadar skrin; mayat keluar dari bangkai | 120 FPS meletup 0.3 saat lewat; bangkai meletup sekali lagi 5 saat kemudian di satu skrin | masa yang sama, sekali sahaja |
| J161 | Mati semasa masih jatuh (skrin 30 FPS) | badannya tergantung 0.9 m di udara | jatuh ke tanah |
| J162 | **Dua orang naik ke kerusi penumpang yang sama serentak** | di setiap telefon orang yang lain itu berdiri di luar, sampai salah seorang turun | yang nombornya lebih besar beralih ke kerusi kosong, atau turun kalau kereta penuh |
| J163 | Dipukul atau ditembak semasa membuka pintu, kemudian terus naik | berdiri di sebelah kereta di skrin orang lain sampai dia duduk | terus naik |
| J164 | Server menyuruhnya menelefon semula sebaik sahaja telefon disimpan | menyimpan telefon di skrin orang lain semasa dia bercakap | sama |
| J165 | Mati di atas bumbung kereta orang, dan kereta itu terus berjalan | mayatnya tergantung di udara | jatuh ke tanah |
| J166 | Dalam perjalanan ke kerusi penumpang dia menekan butang memandu | server tak diberitahu; orang lain nampak dia membuka pintu belakang, kemudian tiba-tiba di tempat pemandu | RPC 26 yang baru, macam SA-MP PC |
| J167 | Keluar app semasa berlari atau memandu, dan paket terakhir hilang (4G) | dia terus bergerak sampai 2 saat di skrin orang lain; penumpang tak menghantar apa-apa | paket terakhir dihantar tiga kali, penumpang pun |
| J168 | Telefon dalam game di tangan sambil menolak kayu dan menekan pecut | kakinya memecut di skrin orang lain; dia sendiri hanya berlari | berlari |
| J169 | Server menyuruhnya bertelefon atau angkat tangan semasa dia melompat | telefon dikeluarkan, disimpan, kemudian dikeluarkan semula, lain di setiap skrin | dikeluarkan sekali, sama |
| J170 | Duduk, dan dipukul di skrin orang lain sahaja | badannya berkedip antara duduk dan berdiri setiap 0.1 saat | tetap duduk |
| J171 | Peluru yang tak mengenai sesiapa di telefon penembak, tetapi lalu dekat kereta | kereta itu ditolak di skrin orang lain sahaja | melepasi kereta itu |
| J172 | **Kereta kosong yang ditolak di satu skrin sahaja** (pelet senapang patah, badan, kereta lain; kereta yang pemandunya melompat keluar semasa talian tersekat) | berdiri 0.4 sampai 1.8 m dan 20 darjah lain, sampai seseorang memandunya | dibawa balik ke tempat yang semua telefon tahu selepas setengah saat |
| J173 | Naik kereta: GTA di telefonnya memilih pintu sebelah sana, di skrin lain pintu yang dekat | dia berlari mengelilingi kereta, sedangkan orang lain nampak tangannya melekat di pintu yang salah 6 saat | ikut dia ke pintu yang lain |
| J174 | Turun dari kereta yang sudah berhenti, semasa talian orang lain tersekat | di skrin mereka dia melompat dan berguling keluar | turun macam biasa |
| J175 | **Penumpang menembak dari tingkap dengan shotgun atau rifle** | 9 tembakan nampak dan bunyi macam 33; rifle 1 jadi 18 | bilangan yang sama |
| J176 | **PC: butang X ditekan semasa game membaca mesej server** | kadang-kadang app crash semasa ditutup (`RakPeer::Disconnect`, dua thread pada sambungan yang sama) | thread game yang berpamitan; tetingkap menunggu paling lama 1.3 saat |
| J177 | PC: kekunci F4 - F10, kekunci bercakap dan tetikus editor objek dibaca dalam thread tetingkap | data SA-MP diubah semasa game membacanya: boleh crash | beratur, dikira dalam frame berikutnya (`hotkeys.cpp`) |
| J178 | Android 8+: papan kekunci Bluetooth atau gamepad dipakai | selaput putih 6 - 12% atas seluruh gambar: Android menandakan view yang memegang fokus. Dilihat dalam app ujian halaman, bukan dalam game sebenar | tiada selaput, tema app mematikannya (`values/styles.xml`) |

Dua orang yang menjadi pemandu kereta yang sama pada saat yang sama (permainan rawak 985): server tak memberitahu siapa yang menang; sejak 2 Jan 2027 yang nombornya lebih kecil kekal.

Nama tekstur dalam data telefon lawan dua senarai awam yang mapper guna (1 Jan 2027, carian `texture_gta.cpp` atas senarai nama di hosting):
- **`SetObjectMaterial`**: 9,061 daripada 9,064 (model, TXD, tekstur) dalam senarai Texture Studio dijumpai. 692 ada dalam lebih satu arkib: dulu gambarnya ikut nasib. 6 hanya dijumpai
  sebab huruf besar / kecil tak dikira lagi. Tiada: `Bow_dlct_plstr_cnrb` (comedhos1_la), `sw_metalgate1` (des_stownstrip1), `goldplate` (xmastree1).
- **Sprite TextDraw**: 417 daripada 449 dalam senarai open.mp. Tiada dalam data telefon: `LOADSCS` (19 gambar loading GTA), `intro1` - `intro4`, `outro`, `LD_OTB2:Ric1` - `Ric5`,
  `LD_DUAL:DUALITY` / `Health` / `thrustG`. Server yang guna gambar tu: kosong. Ubatnya data (tambah dalam texdb `samp`), bukan kod.

Disemak dan **betul**: 48 fungsi server yang `mc_test.pwn` tak panggil, dijalankan atas server open.mp sebenar (RPC sampai + kesan betul dalam log);
`DisableRemoteVehicleCollisions` atas fizik kereta GTA sebenar.

Yang masih tinggal dari SA-MP asli: **`docs/KAJIAN_LUAR.md` A (K1-K8, kajian 24 Dis 08:53; K9 ghost mode siap 26 Dis)**: kata laluan server awam, rangkaian IPv6 sahaja, numpad, sorok chat, huruf bukan
Barat, pengawal Bluetooth, 0.3.DL, pautan `samp://`. Juga C5 pelayar senarai server dalam app (pilihan, tanya user), dan data yang user perlu letak (`SCRIPT.osw`, `gtaweap3.ttf`: dah ada 27 Dis).

## K. Kajian bug luar + permainan rawak (24 Dis 2026)

Senarai penuh setiap laporan dan keadaan kita: **`docs/KAJIAN_BUG.md`**. Sembilan crash / game tersekat dibaiki (R1-R9), dua penjaga ditambah (R10, R11), semuanya dalam
CI (`crash_check`, `monkey_check`), belum disahkan di telefon. Tinggal: E dalam fail tu (main lama di telefon, kesan penyembur api, dua pepijat PC yang belum disemak)
dan D (beza kecil 60 FPS, bukan crash).

## H. Lagu `https://` (G5): SIAP dalam S19c (23 Dis 2026)

**Cara jalan.** `source/samp/core/http_stream.cpp`: `HttpUrl::tls`, port 443, redirect http ke https dan sebaliknya. Lepas TCP bersambung,
`TlsSource` buat jabat tangan (SNI, sijil disemak) dan hantar / baca lewat `source/samp/vendor/mbedtls/mc_tls.c`. Semua dalam thread audio stream,
soket tak menyekat, tanda henti disemak setiap 100 ms. Mbed TLS dibina tanpa kunci thread, jadi `TlsLock` (satu panggilan pada satu masa).

**Pustaka.** Mbed TLS **v4.1.2** (cabang 4.1 dijaga sampai Mac 2029), client TLS 1.2 + 1.3 sahaja, 340 KB kod. Kod tak diubah; disalin oleh
`tools/vendor/update_mbedtls.sh`. Akar sijil: 113 akar Mozilla dalam `source/ui/mcui/ca/cacert.pem` (172 KB), dibuat oleh `tools/vendor/update_roots.py`.

**Sijil.** Nama host, tarikh dan pihak yang keluarkan mesti betul, dan server mesti hantar rantai penuh (`fullchain.pem`). Kalau tidak: senyap,
sebab dalam log, radio GTA hidup semula. Tiada pilihan "abaikan sijil".

**Kena ingat.** Sebelum setiap keluaran app: kemas kini akar sijil + tag 4.1.x terbaru (dua skrip tu), kemudian CI "SA-MP test" + phase `s19radio`.

**Ujian.** `tools/stream_check` + `tls_server.py` (OpenSSL): TLS 1.2 / 1.3, ChaCha20, CBC, ECDSA, 6 MB, alamat IP, redirect, radio, fail putus, 7 jenis
sijil / server yang mesti ditolak; juga dengan pengesan memori + thread. `/s19` di CI, `/s19radio` = SomaFM + Radio Paradise sebenar lewat https.
