# source/doors: tempat GTA panggil kod MALAYCITY

Pintu = fail `.patch` kecil untuk satu fail source GTA, dinamakan ikut laluannya dalam
`game/gtasa-android-matching/src/` (contoh `Code/Core/Game.cpp.patch`, sama dengan lajur `source` dalam
`config/units-arm64.csv`). Masa build, patch ditampal ke **SALINAN** fail tu dalam folder build
(`platform/shared/cmake/units.py`), dan salinan dapat `-include source/doors/mc_doors.h` (fungsi yang pintu panggil). `game/` asal
tak berubah. Patch yang gagal tampal hentikan build (tak senyap).

Peraturan (arahan user 8 Dis 2026, `docs/PELAN_FASA.md` bahagian "Peraturan SA-MP"):
- **Satu baris panggilan sahaja setiap pintu** (contoh `mc_samp_every_frame();`). Logik duduk dalam `source/samp/`.
- Tiada alamat memori, offset atau pustaka hook. GTA panggil kita lewat pintu; kita panggil GTA terus ikut nama
  (`source/samp/game_mobile`).
- Bila suis SA-MP OFF (launcher), setiap fungsi pintu tak buat apa-apa: game jalan macam GTA asal. Itu cara asingkan
  bug SA-MP vs GTA.
- Setiap pintu disenaraikan dalam jadual di bawah: fail GTA, fungsi, baris yang ditambah, sebab.

Semak sebelum push (Linux, tanpa SDK iOS): tampal semua patch ke salinan, kemudian semak sintaks aarch64 setiap
salinan:

```
python3 -B platform/shared/cmake/units.py game/gtasa-android-matching game/gtasa-android-matching/src /tmp/u source/doors > /tmp/u/units.cmake
tools/compile_check/check_a64.sh /tmp/u/patched/Code/Core/Game.cpp \
  -iquote game/gtasa-android-matching/src/Code/Core -iquote source/doors -include source/doors/mc_doors.h
```

## Senarai pintu (236 pintu + 133 baris kawalan PC, 114 fail; S0–S1 9 Dis 2026, S5a + S5b 13 Dis 2026, S7b 14 Dis 2026, S8a 15 Dis 2026, S9b + S9e + S9f 17 Dis 2026, S11a + S12a + S12c + S12d 18 Dis 2026, S12f 19 Dis 2026, S13 + S14 + semakan semula S0–S14 22 + 23 Dis 2026, S15 sampai S20 + uji telefon 1 23 Dis 2026, layout ikut skrin + fungsi khas kenderaan + crash yang pemain lapor 24 Dis 2026, bulatan peta 25 Dis 2026, ghost mode + peluru kena pemain tanpa kolisi 26 Dis 2026, skrin muat 27 Dis 2026, kawalan PC + kilat kereta + PC 64-bit 31 Dis 2026, bengkel mod dengan skrip telefon + angkat tangan + warna dan tekstur server 1 Jan 2027, sync dua skrin 1 + 2 Jan 2027, bahagian HUD untuk halaman web server 2 Jan 2027)

Asas SA-MP:

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 1 | `Code/Core/Game.cpp` | `CGame::Process` (awal) | `mc_samp_every_frame();` | Kerja SA-MP setiap frame dalam game (client lama: `MainLoop` di awal `CGame::Process`); S11c: mod pilih TextDraw (HUD + kawalan GTA disorok, `textdraws_process`); S11d: gambar model fon 5 dilukis ke tekstur RGBA 256 x 256 di sini (kamera RW sendiri, sebelum kamera utama + cermin + bayang frame ni). |
| 2 | `Code/Core/Main.cpp` | `Render2dStuff` (sebelum `CFont::RenderFontBuffer`) | `mc_samp_draw_2d();` | Lukis 2D SA-MP: teks status S0, label 3D S15b lalu nametag S3 (gaya B, dua-dua `game_mobile/nametags_gta.cpp`), textdraw S11b (`game_mobile/textdraw_gta.cpp`, lepas nametag; S11c warna hover). |
| 3 | `Code/FrontEnd/MobileMenu.cpp` | `MainMenuScreen::Update` (hujung) | `if (mc_samp_start_direct(isPauseScreen)) StartGameScreen::OnNewGameCheck();` | Terus mula game dari menu utama, macam client lama. |
| 4 | `Code/FrontEnd/MobileMenu.cpp` | `MainMenuScreen::OnStartGame` (awal) | `if (mc_samp_block_start_game()) return;` | Start Game (menu jeda) tak boleh mula semula dunia SA-MP sebagai single player. |
| 5 | `Code/win/GameState.cpp` | `SaveGameForPause` (awal) | `if (mc_samp_block_save()) return false;` | Dunia SA-MP tak disimpan jadi simpanan jeda single player (client lama: RET). |
| 6 | `Code/Core/Init_overlay.cpp` | `CGame::InitialiseRenderWare` (sebelum `"mobile"`) | `mc_samp_load_texdb();` | Pangkalan tekstur `samp` (objek SA-MP), macam client lama. |
| 7 | `Code/Renderer/streaming.cpp` | `CStreaming::InitImageList` (hujung) | `mc_samp_add_img();` | Arkib `TEXDB\SAMP.IMG` + `SAMPCOL.IMG` (model + kolisi objek 0.3.7). |

Matikan single player (client lama `patches.cpp` `ApplyPatches_level0`, RET ikut simbol). Baris:
`if (mc_samp_sp_disabled(MC_SP_...)) return;` (`return false;` untuk fungsi `bool8`).

| # | Fail GTA (patch) | Fungsi | Enum |
|---|---|---|---|
| 10 | `Code/Peds/PedGroup.cpp` | `CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks` | `MC_SP_PEDGROUP_TASKS` |
| 11 | `Code/Renderer/glass.cpp` | `CGlass::Init` | `MC_SP_GLASS_INIT` |
| 12 | `Code/Control/garages.cpp` | `CGarages::Init_AfterRestart` | `MC_SP_GARAGES_RESTART` |
| 13 | `Code/Peds/Gangs.cpp` | `CGangs::Initialise` | `MC_SP_GANGS_INIT` |
| 14 | `Code/Vehicles/Heli.cpp` | `CHeli::InitHelis` | `MC_SP_HELI_INIT` |
| 15 | `Code/Core/FileLoader_overlay.cpp` | `CFileLoader::LoadPickup` | `MC_SP_IPL_PICKUP` |
| 16 | `Code/Renderer/skidmarks.cpp` | `CSkidmarks::Update` | `MC_SP_SKIDMARKS_UPDATE` |
| 17 | `Code/Renderer/skidmarks.cpp` | `CSkidmarks::Render` | `MC_SP_SKIDMARKS_RENDER` |
| 18 | `Code/Core/SurfaceTable.cpp` | `SurfaceInfos_c::CreatesWheelDust` | `MC_SP_WHEEL_DUST` |
| 19 | `Code/Core/SurfaceTable.cpp` | `SurfaceInfos_c::CreatesWheelSpray` | `MC_SP_WHEEL_SPRAY` |
| 20 | `Code/Effects/fx.cpp` | `Fx_c::AddWheelDust` | `MC_SP_FX_WHEEL_DUST` |
| 21 | `Code/Effects/fx.cpp` | `Fx_c::AddWheelSpray` | `MC_SP_FX_WHEEL_SPRAY` |

Skin 0 (CJ), dulu #8 dan #9 "dimatikan" macam client lama; diubah 31 Dis 2026 sebab CJ halimunan (logik `game_mobile/cj_gta.cpp`):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 8 | `Code/Clothes/clothes.cpp` | `CClothes::Init` | `if (!mc_samp_cj_init()) return;` | Arkib + peraturan baju dimuat bila failnya ada |
| 9 | fail sama | `CClothes::RebuildPlayer` | `if (!mc_samp_cj_build(pPlayer, ms_clothesImageId)) return;` | CJ dibina sekali masa game mula (`main.scm` SA-MP), tak pernah dibina semula: sama dengan SA-MP PC |

Setiap fungsi single player yang dimatikan masuk log sekali: `[SAMP] single player dimatikan: CGangs::Initialise`.

Pintu data (had): satu baris `#include` header dari `source/doors` (`units.py` beri salinan bertampal `-iquote source/doors`).
Hanya saiz tatasusunan berubah, logik GTA sama, jadi aktif untuk SA-MP ON dan OFF (OFF guna slot sama banyak macam
GTA asal).

| # | Fail GTA (patch) | Tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 22 | `Code/ModelInfo/ModelInfo.cpp` | sebelum stor model `static` | `#include "mc_model_limits.h"` | Had stor model (`mc_model_limits.h`): ped 278 → 1000, atomik 14000 → 20000, kenderaan 212 → 600, damage 70 → 300, tobj 169 → 500, senjata 51 → 300, clump 92 → 300. Data SA-MP lebih had asal (`SAMP/peds.ide` ~311 ped, `SAMP/SAMP.ide` ~1300 objek); `CStore` tiada semakan had → crash 0x38 dalam `CFileLoader::LoadPedObject` (uji iPhone 9 Dis 14:36, SA-MP ON). Client lama buang had stor yang sama. `NUM_2DEFFECTS` kekal (jenisnya keluar lewat `Get2dEffectStore`). |

Pintu had pool (SA-MP ON sahaja; OFF kekal saiz GTA asal, jadi cache CINFO mod OFF tak terjejas):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 23 | `Code/Core/Pools.cpp` | `CPools::Initialise` (hujung) | `mc_samp_enlarge_pool();` | Pool `ColModel` 10150 → 50000. Kolisi objek SA-MP (`TEXDB\SAMPCOL.IMG`) + GTA lebih had asal: `CPool::New` pulang NULL, `new CColModel` bina atas NULL → crash alamat 0x0 dalam `CBoundingBox::CBoundingBox` dari `CFileLoader::LoadCollisionFileFirstTime` (uji iPhone 9 Dis 23:15 + 23:16, SA-MP ON, cache CINFO SA-MP belum ada). Client lama (`SAMP/mc_limits.ini` `colmodels` lalai 50000) dan kuzia15 (50000) guna saiz sama. Pool baru dibina sebelum `CColAccel::startCache`, jadi cache CINFO SA-MP ikut saiz baru. S12a (18 Dis): had lain macam R5 `game/patches.cpp` ApplyGameLimitPatches: Objects 350 → 3000, PtrNode SingleLink 75000 → 100000, PtrNode DoubleLink 6000 → 8000, EntryInfoNode 500 → 5000, Buildings 14000 → 20000, Dummys 3500 → 4000, Vehicles 110 → 710, Peds + PedIntelligence 140 → 240, Task 500 → 1524, Event 200 → 456 (tak pernah kecilkan). |

S5a keadaan pemain (13 Dis 2026):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 24 | `Code/FrontEnd/WidgetPlayerInfo.cpp` | `CWidgetPlayerInfo::DrawWanted`, lepas baca tahap wanted + parol | `mc_samp_wanted_display(&nWantedLevel, &nWantedParole);` | Bintang HUD ikut `SetPlayerWantedLevel` server (RPC 133), paparan sahaja: tahap wanted GTA sebenar tak disentuh jadi polis GTA tak dipanggil. SA-MP PC tampal bacaan tahap wanted HUD; client lama hook `DrawWanted`. SA-MP OFF: tiada ubah. |
| 25 | `Code/Core/Physical.cpp` | hujung `#include` (pintu data) | `#include "mc_gravity.h"` | Graviti (`SetPlayerGravity` RPC 146 + InitGame): `GRAVITY` GTA asal pemalar `0.008f` dalam `Physical.h`; `mc_gravity.h` tukar makro jadi pembolehubah `mc_door_gravity` (lalai 0.008, `doors.cpp`). Dipakai `CPhysical::ApplyGravity` dan 6 tempat lain dalam fail ni. SA-MP PC tulis global GRAVITY GTA PC; client lama tampal kolam literal libGTASA. |
| 26 | `Code/Core/World.cpp` | hujung `#include` (pintu data) | `#include "mc_gravity.h"` | Sama dengan #25: satu-satunya fail lain yang pakai `GRAVITY` (`CWorld::TriggerExplosionSectorList`: tolakan letupan pada ped di udara). SA-MP OFF: nilai 0.008 = GTA asal. |

S5b special action (13 Dis 2026), kedua-dua dalam `Code/Peds/Ped.cpp` (`source/samp/game_mobile/special_gta.cpp`):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 27 | `Code/Peds/Ped.cpp` | `CPed::PreRenderAfterTest`, sebelum `UpdateRpHAnim()` | `mc_samp_ped_bones(this);` | Gari (`SPECIAL_ACTION_CUFFED`): tangan ke belakang. Putaran tulang bahu / lengan / tangan (nilai x / z client SA-MP 0.3.7-R5) ditulis ke keyframe tulang sebelum GTA kira matriks tulang, jadi pose kekal walau ped berjalan. Hanya ped dalam senarai gari (maks 16); lain-lain terus keluar. Client Android lama ada kod yang sama dalam `ProcessCuffAndCarry` tapi dikomen (offset RW), jadi dulu tangan tak ke belakang. SA-MP OFF: tiada ubah. |
| 28 | `Code/Peds/Ped.cpp` | `CPed::Render` | (dibuang 1 Jan 2027: diganti pintu #216) | Jetpack pemain lain dulu dilukis di sini tanpa badan GTA sendiri: kaki dan muncungnya tak bergerak |

S7b DisableRemoteVehicleCollisions (RPC 167, 14 Dis 2026; `source/samp/game_mobile/vehicle_sync_gta.cpp`). Baris sama
dalam 4 fungsi: `if (mc_samp_no_collision(this, pEntity)) return 0;` (baris pertama). SA-MP PC (samp.dll R5) dan
client Android lama (UJI81, `game/hooks.cpp`) hook keempat-empat `ProcessEntityCollision` yang sama: bila RPC 167 aktif
dan kedua-dua entiti kenderaan SA-MP (model 400-611) ada pemandu = pulang 0 (tiada titik perlanggaran). Fungsi pintu
terus pulang 0 bila RPC 167 tak aktif (lalai) atau SA-MP OFF, jadi perlanggaran GTA asal tak berubah.

| # | Fail GTA (patch) | Fungsi | Liputan |
|---|---|---|---|
| 29 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessEntityCollision` | kereta, quad, heli, kapal terbang, treler (`CTrailer` panggil versi `CAutomobile`) |
| 30 | `Code/Vehicles/Bike.cpp` | `CBike::ProcessEntityCollision` | motosikal, basikal |
| 31 | `Code/Vehicles/MonsterTruck.cpp` | `CMonsterTruck::ProcessEntityCollision` | trak raksasa |
| 32 | `Code/Core/Physical.cpp` | `CPhysical::ProcessEntityCollision` (fail sama dengan pintu #25) | bot, keretapi, objek (objek bukan kenderaan: terus 0) |

S8a mod kenderaan + bengkel mod (15 Dis 2026; `source/samp/game_mobile/vehicle_mods_gta.cpp`). SA-MP OFF: setiap fungsi
terus keluar, GTA asal tak berubah.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 33 | `Code/Control/script13.cpp` | `CRunningScript::ProcessCommands2500To2599`, `case COMMAND_SET_ALL_CARS_IN_AREA_VISIBLE` (09C6) | `mc_samp_script_event(this);` | Skrip SA-MP (`SAMP/script.img`: carmod1, kasino, payung terjun) guna 09C6 dengan 4 parameter (jenis, kenderaan, arg1, arg2); GTA asal kosong tanpa baca parameter = skrip baca parameter sebagai opcode (rosak). Pintu baca 4 parameter (`CollectParameters(4)`) dan hantar event bengkel mod (jenis 1-4) sebagai RPC 96: `OnVehiclePaintjob` / `OnVehicleMod` / `OnVehicleRespray` / `OnEnterExitModShop`. SA-MP PC (R5 `GameSetEventOpcode`) dan client lama hook pengendali opcode yang sama. |
| 34 | `Code/Control/script13.cpp` | sama, `case COMMAND_IS_AMBIENT_CRIME_ENABLED` (09D3) | `mc_samp_script_not_driver(this);` | SA-MP `PlayerDriverCustomOpcode` (R5 `GamePlayerDriverOpcode`): keputusan syarat BENAR bila pemain sendiri bukan pemandu. carmod1 "if not 09D3" = hanya pemandu mula bengkel. GTA asal kosong (keputusan syarat sebelum kekal = penumpang pun boleh). |
| 35 | `Code/ModelInfo/VehicleModelInfo.cpp` | `SetEditableMaterialsCB`, sebelum warna jadual ditulis ke bahan badan | `if (mc_samp_vehicle_colour(index, RpMaterialGetColor(pMat))) return pMat;` | Warna kenderaan 128-255 (palet tambahan SA-MP): jadual GTA `ms_vehicleColourTable[128]` sahaja, indeks 128+ baca memori lain = warna berubah ikut kenderaan lain (client lama 23 Okt). Pintu tulis warna palet SA-MP. SA-MP PC ganti jadual (256 warna); client lama tukar penunjuk GOT jadual. |
| 36 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::UsesSiren`, baris pertama | `if (mc_samp_vehicle_siren(this)) return true;` | `addsiren` (`CreateVehicle` / `AddStaticVehicleEx`): kenderaan server dengan siren = siren macam kenderaan polis (bunyi audio + butang hon hidup / matikan, sync siren). Juga benar semasa kenderaan addsiren dibina (audio GTA baca `UsesSiren` dalam constructor). R5 hook `UsesSiren` sama; client lama juga. |

Bengkel mod dengan skrip telefon (1 Jan 2027, dijumpai dalam game penuh di Windows; semua platform; `game_mobile/vehicle_mods_gta.cpp`).
`SAMP/script.img` di hosting berisi skrip GTA **telefon** (tiada 09C6 / 09D3), jadi pintu #33 dan #34 tak pernah dipanggil: penumpang boleh
membuka bengkel dan server tak tahu apa-apa. Lima arahan ni berada tepat di tempat SA-MP PC menyisip 09C6. Hanya skrip `carmod`; kalau skrip
tu menghantar 09C6 sendiri (script.img SA-MP PC), lima pintu ni diam.

| # | Fail GTA (patch) | Arahan skrip | Baris ditambah | Sebab |
|---|---|---|---|---|
| 199 | `Code/Control/script.cpp` | `IS_CHAR_IN_ANY_CAR` (00DF) | `LatestCmpFlagResult &= mc_samp_mod_shop(this, MC_SHOP_DRIVER, 0);` | Hanya pemandu mula bengkel (SA-MP: `if not 09D3`) |
| 200 | `Code/Control/script7.cpp` | `SET_AREA_VISIBLE` (04BB) | `mc_samp_mod_shop(this, MC_SHOP_INSIDE, ScriptParams[0]);` | Masuk bengkel 1 / 2 / 3, keluar 0: `OnEnterExitModShop` |
| 201 | `Code/Control/script9.cpp` | `GIVE_VEHICLE_PAINTJOB` (06ED) | `mc_samp_mod_shop(this, MC_SHOP_PAINTJOB, ScriptParams[1]);` | `OnVehiclePaintjob` |
| 202 | `Code/Control/script10.cpp` | `BUY_ITEM` (0790) | `mc_samp_mod_shop(this, MC_SHOP_BOUGHT, ItemID);` | Komponen 1000-1193 dibeli: `OnVehicleMod` |
| 203 | `Code/Control/script2.cpp` | `SET_PLAYER_CONTROL` (01B4) | `mc_samp_mod_shop(this, MC_SHOP_CONTROL, ScriptParams[1]);` | 0 dari `carmod*` = lawatan bengkel bermula (dari saat tu bengkel boleh ditutup kalau server tarik dia keluar), 1 = pemain memandu semula: warna akhir, `OnVehicleRespray` |

S9b peluru + rosak (17 Dis 2026; `source/samp/game_mobile/combat_gta.cpp`). SA-MP OFF: setiap fungsi terus keluar, GTA
asal tak berubah. SA-MP PC dan client lama hook `CWeapon::FireInstantHit` + `CWeapon::ProcessLineOfSight` (peluru, main
semula tembakan pemain lain) dan `CPedDamageResponseCalculator::ComputeDamageResponse` (rosak). Kita tiada hook: S9b
lukis peluru pemain lain sendiri (jejak + kesan hentaman); S9e ganti dengan peluru GTA sebenar lewat pintu #40 (bawah).
Rosak kita lalu pintu #38 yang hantar TakeDamage.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 37 | `Code/Weapons/Weapon.cpp` | `CWeapon::ProcessLineOfSight`, lepas garis peluru diuji | `mc_samp_shot_tested(pOwner, &vecShotOrigin, &vecShotVector, &colPoint, bHit ? pHitEntity : NULL, WeaponType);` | Hasil garis utama tembakan pemain sendiri (mula garis, titik kena, entiti) disimpan untuk paket 206, dihantar pintu #40. SA-MP PC melaporkan garis ni: sebelum GTA menukar kereta jadi orang di dalamnya, dan sebelum jarak senjata dikira. (Dulu di `DoBulletImpact`: mula peluru, jenis dan jarak salah, 31 Dis 2026.) |
| 38 | `Code/Event/Events.cpp` | `CPedDamageResponseCalculator::ComputeDamageResponse`, lepas respons dimulakan (sebelum nyawa dikira) | `if (mc_samp_damage(pVictim, m_pInflictor, m_fRawDamage, m_eWeaponUsed, m_eHitZone)) return;` | RPC 115: semua rosak ped (peluru, tumbukan, letupan, api, kenderaan, jatuh) lalu sini. Kita mangsa = TakeDamage (rosak mentah x 0.33, penyerang = ped / pemandu pemain lain); kita cederakan pemain lain = GiveDamage. Pasukan sama (`SetPlayerTeam`) = return tanpa rosak (friendly fire). Nyawa ped pemain lain tak pernah ditolak game kita (nyawa = sync dia, mati = RPC 166). |
| 39 | `Code/Weapons/BulletInfo.cpp` | `CBulletInfo::Update`, sebelum `CheckForShootingVehicleOccupant` | `mc_samp_sniper_bullet(pBullet->m_pEntBulletOwner, pHitEntity, &vecStartCoord, &colPoint, pBullet->m_eBulletType);` | Sniper dengan teropong (`CWeapon::FireSniper`) guna peluru bergerak: 206 bila peluru pemain sendiri kena sesuatu (SA-MP PC: tak kena apa-apa = tiada paket). Kereta dilaporkan sebagai kereta, bukan orang di dalamnya. |

S9e peluru pemain lain (17 Dis 2026; `source/samp/game_mobile/combat_gta.cpp`, `docs/SAMP_TERTINGGAL.md` A3 + A4). SA-MP PC
main semula 206 dengan `CWeapon::FireInstantHit` dari ped penembak, dan hook `CWorld::ProcessLineOfSight` tukar hujung
garis (titik kena x 2 - asal) supaya peluru lalu titik kena penembak. Kita: ped pemain lain tembak `FireInstantHit`
(CWeapon sementara, tiada kesan senjata), pintu #40 buat semula garis yang sama sebelum GTA guna (event tembakan,
pelet senapang patah, `DoBulletImpact`). GTA buat jejak, darah, kaca, tayar, rosak kenderaan; kena kita = pintu #38.
Server lag compensation mati: tembakan pemain lain (ikut animasi + kekunci) juga peluru GTA, garis ke titik bidik dia.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 40 | `Code/Weapons/Weapon.cpp` (fail sama dengan pintu #37) | `CWeapon::FireInstantHit`, lepas semua cabang garis tembakan (sebelum `CEventGunShot`) | `mc_samp_shot_line(pEntity, &vecShotOrigin, &vecShotVector, &colPoint, &pHitEntity);` | Tembakan pemain sendiri (bukan pemandu): paket 206 dihantar di sini, satu setiap das (senapang patah pun), tiada yang ditukar. Tembakan pemain lain yang dimain jambatan (penembak = ped yang jambatan sedang tembak; SA-MP OFF tiada ubah): 206 dengan entiti: hujung garis = titik kena x 2 - asal; 206 tanpa entiti: lalu titik kena dunia dan tak boleh kena ped / kenderaan kita (macam SA-MP); lag compensation mati: ke titik bidik sejauh jarak senjata. `CWorld::ProcessLineOfSight` sebenar (abai ped / kenderaan penembak, termasuk tayar + penunggang), hujung + titik kena + entiti ditulis semula. |

S9f projektil + senjata kawasan pemain lain (17 Dis 2026; `source/samp/game_mobile/projectile_gta.cpp`,
`docs/SAMP_TERTINGGAL.md` A5). Roket, bom tangan, molotov, satchel, api dibuat jambatan dengan fungsi GTA sendiri (tiada
pintu). Satu pintu untuk detonator: GTA `CWorld::UseDetonator` letupkan semua satchel di dunia (permainan seorang); dalam
SA-MP setiap pemain ada satchel sendiri.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 41 | `Code/Core/World.cpp` (fail sama dengan pintu #26) | `CWorld::UseDetonator`, sebelum `CProjectileInfo::RemoveDetonatorProjectiles()` | `if (mc_samp_detonate(pUser)) return;` | Satchel milik pengguna detonator sahaja meletup (letupan bom tangan GTA, pemilik = dia), untuk kita dan pemain lain (detonator dia lewat `UseDetonator(ped dia)`). Bom kenderaan jauh (`BombOnBoard` 3) sudah ikut pemilik dalam kod GTA di atas pintu. SA-MP OFF: 0, GTA asal. |

S11a jam HUD (18 Dis 2026; `source/samp/game_mobile/world_gta.cpp`, teras `source/samp/core/world.cpp`). SA-MP sorok jam HUD
sampai server `TogglePlayerClock(playerid, 1)` (R5 `CGame::EnableClock` kosongkan rentetan format jam GTA PC). GTA
mudah alih tulis jam terus dengan `sprintf(TempString, "%02d:%02d", ...)` dalam `CWidgetPlayerInfo` (tiada rentetan
global untuk dikosongkan), jadi satu pintu kosongkan teks tu. GameText, masa, cuaca, skrin lebar: fungsi GTA sendiri
ikut nama (tiada pintu).

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 42 | `Code/FrontEnd/WidgetPlayerInfo.cpp` (fail sama dengan pintu #24) | `CWidgetPlayerInfo::Draw` (jam HUD), lepas `sprintf(TempString, "%02d:%02d", ...)` | `mc_samp_clock_text(TempString);` | Jam HUD tersorok bila tersambung SA-MP dan server belum `TogglePlayerClock(playerid, 1)` (teks kosong = tiada dilukis, macam SA-MP asal). Tak tersambung / SA-MP OFF: jam GTA biasa. |

S12a objek server (18 Dis 2026; `source/samp/game_mobile/object_gta.cpp`, teras `source/samp/core/objects.cpp`). Cipta / letak
/ putar / buang / gerak objek = fungsi GTA ikut nama (badan arahan skrip CREATE_OBJECT, SET_OBJECT_ROTATION,
DELETE_OBJECT; tiada pintu). Satu pintu untuk had matriks (R5 patch "CPlaceable matrix array"):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 43 | `Code/Core/Init_overlay.cpp` (fail sama dengan pintu #6) | `CGame::Init1`, lepas `CPlaceable::InitMatrixArray();` | `mc_samp_enlarge_matrices();` | Matriks CPlaceable 900 → 6000 macam R5. Bila habis, `CPlaceable::AllocateMatrix` ambil matriks entiti paling lama (entiti tu tinggal arah sahaja): objek server berputar jadi rata. SA-MP OFF: 900. |

S12c objek pada tulang pemain (18 Dis 2026; `source/samp/game_mobile/player_object_gta.cpp`, teras
`source/samp/core/player_objects.cpp`). SA-MP PC + client lama letak objek SetPlayerAttachedObject lepas tulang ped dikemas
kini (client lama ganti CWorld::ProcessPedsAfterPreRender); GTA sendiri letak CHandObject masa yang sama.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 44 | `Code/Core/World.cpp` (fail sama dengan pintu #26 + #41) | `CWorld::ProcessPedsAfterPreRender` (hujung, lepas gelung ped) | `mc_samp_peds_after_prerender();` | Objek tulang pemain diletak di matriks tulang frame ni (CRenderer::PreRender dah kemas kini tulang): tiada ketinggalan satu frame. SA-MP OFF: pulang terus. **Letak / sorok sahaja**: GTA dah susun senarai benda yang nampak, jadi jangan cipta atau padam entiti di sini (crash telefon 23 Dis 2026); cipta + buang = pintu #46. |

S12d bahan objek (18 Dis 2026; `source/samp/game_mobile/material_gta.cpp`, teras `source/samp/core/objects.cpp`). Client
lama hook CObject::Render (tukar tekstur / warna bahan setiap atomik, lukis, pulih). Kita: dua baris dalam fungsi sama.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 45 | `Code/Objects/Object.cpp` | `CObject::Render`, sebelum + selepas `CEntity::Render();` | `mc_samp_object_render_begin(this);` + `mc_samp_object_render_end(this);` | SetObjectMaterial (tekstur / warna) + warna objek tulang untuk objek server sahaja, dipulihkan selepas dilukis (geometri dikongsi semua salinan model). Warna sampai ke skrin lewat #205 dan #206. SA-MP OFF / tiada bahan: pulang terus. |

S12f RemoveBuildingForPlayer + jarak lukis + kamera tembus (19 Dis 2026; `source/samp/game_mobile/building_gta.cpp` +
`object_gta.cpp`, teras `source/samp/core/buildings.cpp` + `objects.cpp`). Client lama hook CEntity::Render (sorok entiti
peta), CRenderer::SetupEntityVisibility + CVisibilityPlugins::RenderEntity (tukar jarak model sementara). Kita: bendera
GTA sendiri (bIsVisible, bUsesCollision) ditulis hujung CGame::Process, dan satu baris jaga skop jarak lukis
(`MC_SAMP_DRAW_DISTANCE`, `mc_doors.h`: ditukar dari baris tu, dipulihkan bila fungsi pulang di mana-mana `return`).

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 46 | `Code/Core/Game.cpp` (fail sama dengan pintu #1) | `CGame::Process`, baris terakhir (lepas `CWaterLevel::PreRenderWater();`) | `mc_samp_after_game_process();` | Lepas `CStreaming::Update` muat IPL + `CPopulation` tukar dummy jadi objek, sebelum dunia dilukis: entiti peta baru yang padan RemoveBuilding disorok frame yang sama (tiada kelip), entiti disorok ditulis semula (GTA set semula dummy), salinan CObjectInfo kamera tembus dipasang semula. Objek tulang pemain dicipta + dibuang di sini (tempat terakhir sebelum GTA susun senarai lukisan). Butang lari + tumbuk yang kita minta kekal nampak dihidupkan di sini (`touch_buttons_gta.cpp`; sebelum `CTouchInterface::Clear` = butang ghaib yang mencuri sentuhan). SA-MP OFF: pulang terus. |
| 47 | `Code/Core/Renderer.cpp` | `CRenderer::SetupEntityVisibility`, baris pertama | `MC_SAMP_DRAW_DISTANCE(pEntity);` | Objek server dengan jarak lukis CreateObject: jarak model ditukar semasa visibility objek ni sahaja (model dikongsi). Tiada objek berjarak / SA-MP OFF: satu semakan nombor sahaja. |
| 48 | `Code/RwStuff/VisibilityPlugins.cpp` | `CVisibilityPlugins::RenderEntity`, lepas `CEntity *pEntity = (CEntity *)pObj;` | `MC_SAMP_DRAW_DISTANCE(pEntity);` | Sama untuk alfa pudar (`CalculateFadingAtomicAlpha` baca jarak model masa dilukis). |

S13 editor objek (22 Dis 2026; `source/samp/game_mobile/object_edit_gta.cpp`, teras `source/samp/core/object_edit.cpp` +
`gizmo.cpp`). Client lama hook `AND_TouchEvent` (telan sentuhan sebelum GTA nampak) dan lukis pemegang dengan ImGui.
Kita: pemegang X / Y / Z dilukis dalam pas 2D GTA (pintu #2), dan satu baris dalam gelung sentuhan GTA sendiri.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 49 | `Code/FrontEnd/TouchInterface.cpp` | `CTouchInterface::Clear`, awal gelung jari baru ditekan (setiap frame, setiap jari) | `if (mc_samp_touch(ndxTouch)) continue;` | Jari pada pemegang editor objek jadi milik SA-MP sampai diangkat: tiada widget GTA dapat sentuhan tu (kamera / kayu bedik tak bergerak), jari lain macam biasa. Ketikan mod pilih objek dibaca di sini juga (tak ditelan: seret tetap pusing kamera). SA-MP OFF / editor tutup: 0. |

S14 pickup + peta (22 Dis 2026; `source/samp/game_mobile/pickup_gta.cpp` + `map_marker_gta.cpp`, teras
`source/samp/core/pickups.cpp` + `map_markers.cpp`). SA-MP PC hook `CPickup::Update` (0x4579C6) dan matikan pickup dalam
rumah berperabot; client lama ganti `CPickups::Update` + hook `CRadar::SetCoordBlip` ("CODEWAY"). Checkpoint, checkpoint
lumba dan ikon peta tak perlu pintu (fungsi skrip GTA dipanggil dari pintu #1).

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 50 | `Code/Control/pickups.cpp` | `CPickup::Update`, sebelum `if (bPickedUp)` yang pertama | `if (bPickedUp) mc_samp_pickup_touched((int)(this - CPickups::aPickUps));` | Pemain sedang menyentuh pickup, sebelum GTA semak senjata / nyawa penuh (tempat hook SA-MP PC): RPC 131 OnPlayerPickUpPickup. Pickup yang bukan dari server diabai. |
| 51 | `Code/FrontEnd/MobileMenuMap.cpp` | `PlaceRedMarker`, lepas ikon penanda dipasang | `mc_samp_map_click(gMobileMenu.MAP_AREA_X, gMobileMenu.MAP_AREA_Y);` | Penanda destinasi diletak atas peta jeda: RPC 119 OnPlayerClickMap. Buang penanda = tiada RPC (macam PC). |
| 52 | `Code/Interiors/Interior.cpp` | `Interior_c::AddPickups`, baris pertama | `if (mc_samp_sp_disabled(MC_SP_INTERIOR_PICKUPS)) return;` | GTA letak duit / pistol / shotgun rawak dalam rumah berperabot (rumah yang server RP selalu guna): senjata percuma yang server tak tahu. SA-MP PC matikan panggilan ni juga. |
| 53 | `Code/Interiors/Interior.cpp` | `Interior_c::Exit`, sebelum `CPickups::RemovePickUpsInArea` | `if (!mc_samp_sp_disabled(MC_SP_INTERIOR_PICKUPS))` | Keluar dari rumah berperabot = GTA buang semua pickup dalam 50 m, termasuk pickup server (contoh pintu keluar rumah). SA-MP PC matikan `Interior_c::Exit` terus; kita langkau buang pickup sahaja, perabot tetap dibersihkan. |

S14d sisa GTA seorang pemain (22 Dis 2026; `docs/AUDIT_S0_S14.md` bahagian akhir). SA-MP PC matikan perkara sama dengan
tampalan; client lama guna RET. Baris: `if (mc_samp_sp_disabled(MC_SP_...)) return;` (`return false;` / `return 0;`
ikut jenis fungsi), kecuali yang ditulis lain. Log sekali setiap satu macam jadual #8–#21.

| # | Fail GTA (patch) | Fungsi | Enum / baris | Apa yang hilang |
|---|---|---|---|---|
| 54 | `Code/Control/carctrl.cpp` | `CCarCtrl::GenerateRandomCars` | `MC_SP_TRAFFIC` | Trafik, keretapi rawak, kapal terbang, ambulans + bomba |
| 55 | `Code/Vehicles/cargen.cpp` | `CTheCarGenerators::Process` | `MC_SP_CAR_GENERATORS` | Kereta parkir peta GTA |
| 56 | `Code/Control/entryexits.cpp` | `CEntryExit::GenerateAmbientPeds` | `MC_SP_ENTRYEXIT_PEDS` | Orang dalam kedai |
| 57 | `Code/Interiors/InteriorGroup.cpp` | `InteriorGroup_c::SetupPeds` | `MC_SP_INTERIOR_PEDS` | Orang dalam rumah / pejabat |
| 58 | `Code/Peds/Population.cpp` | `CPopulation::AddToPopulation` | `MC_SP_PEDS` | Pejalan kaki |
| 59 | `Code/Peds/Population.cpp` | `CPopulation::GeneratePedsAtAttractors` | `MC_SP_ATTRACTOR_PEDS` | Orang duduk / beratur |
| 60 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::SetDriver` | `if (...(MC_SP_VEHICLE_FREEBIES)) m_nVehicleFlags.bFreebies = false;` | Hadiah naik kenderaan khas: duit teksi, nyawa ambulans, armor Enforcer |
| 61 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::RemoveDriver` | `if (!...(MC_SP_VEHICLE_FREEBIES))` sebelum `switch` | Senjata percuma bila keluar: shotgun (kereta polis), kayu golf (Caddy) |
| 62 | `Code/FrontEnd/hud.cpp` | `CHud::SetHelpMessage` | `MC_SP_HELP_TEXT` | Kotak bantuan GTA |
| 63 | `Code/FrontEnd/hud.cpp` | `CHud::SetHelpMessageStatUpdate` | `MC_SP_HELP_STATS` | Kotak stat naik / turun |
| 64 | `Code/Core/player.cpp` | `CPlayerInfo::KillPlayer` | `if (!...(MC_SP_WASTED_TEXT))` sebelum `AddBigMessage` | Tulisan "Wasted" |
| 65 | `Code/Core/player.cpp` | `CPlayerInfo::WorkOutEnergyFromHunger` | `MC_SP_HUNGER` | Lapar (nyawa / otot turun) |
| 66 | `Code/Task/TaskPlayer.cpp` | `CTaskSimplePlayerOnFoot::PlayIdleAnimations` | `MC_SP_IDLE_ANIMS` | Animasi bosan |
| 67 | `Code/Audio/AEGlobalWeaponAudioEntity.cpp` | bunyi tembakan jauh | `if (...(MC_SP_AMBIENT_GUNFIRE)) { State = 0; break; }` | Bunyi tembakan rawak di Los Santos |
| 68 | `Code/Control/cheat.cpp` | `CCheat::DoCheats` | `MC_SP_CHEATS` | Cheat papan kekunci |

Semakan semula S0 sampai S14 (22 Dis 2026; `docs/AUDIT_S0_S14.md`). Syarat ringkas dalam baris pintu: `mc_samp_on()`
(SA-MP ON). SA-MP OFF: nilai / jalan GTA asal.

Had enjin (`source/samp/game_mobile/engine_limits_gta.cpp` + header had dalam `source/doors`):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 69 | `Code/Core/Renderer.cpp` | lepas tatasusunan asal | `#include "mc_renderer_limits.h"` | Senarai entiti nampak + LOD 1000 → 20000 (ditulis tanpa semak had: crash rawak di peta server padat) |
| 70 | `Code/RwStuff/VisibilityPlugins.cpp` | lepas `#define` asal | `#include "mc_alpha_limits.h"` | Senarai lut sinar 200 → 1000 (kaca / pagar hilang), ped bersenjata 100 → 240 |
| 71 | `Code/Renderer/font.cpp` | lepas tatasusunan asal + dalam `CFont::ProcessCurrentString` | `#include "mc_font_limits.h"` + `#define NewTempChars McFontLine` | TextDraw sampai 799 aksara: penimbal GTA 512 / 400 rosak = crash panel server panjang |
| 72 | `Code/Weapons/BulletInfo.cpp` | lepas `#define` asal | `#include "mc_bullet_limits.h"` | Peluru sniper tak dibuang selepas 3000 m |
| 73 | `Code/Core/FileLoader_overlay.cpp` | `CStreaming::Init2` | `if (mc_samp_streaming_limits(&ms_memoryAvailable)) ms_rwObjectInstances.Init(12000); else` | Memori model 50 MB → 128–512 MB ikut RAM telefon, 1500 → 12000 entiti bermodel |
| 74 | `Code/Core/FileLoader_overlay.cpp` | `CVehicleModelInfo::SetupCommonData` | `delete ... m_pInfoPool, ... new CPool<...>(mc_samp_vehicle_structs(50), "VehicleStruct");` | Lebih 50 jenis kenderaan dimuat = crash; 512 |
| 75 | `RWMBR/SDK/rq/RenderQueue.cpp` | `RenderQueue::RenderQueue` | `mc_samp_render_queue(&queueStart, &queueEnd);` | Penimbal arahan lukis 1 MB → 16 MB (ditulis tanpa semak had) |
| 76 | `RWMBR/SDK/gl2toes2/ImplArrays.cpp` | `emu_ArraysGetID` | `if (!vertexRef) return 0;` | Geometri tanpa penimbal bucu (peta padat) = crash penunjuk NULL |

Pemain dan ped:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 77 | `Code/Renderer/streaming.cpp` | `CStreaming::DeleteRwObjectsAfterDeath` | `if (mc_samp_sp_disabled(MC_SP_RW_AFTER_DEATH)) return;` | Peta dimuat semula setiap kali mati (tersekat); PC matikan |
| 78 | `Code/Core/player.cpp` | `CPlayerInfo::FindObjectToSteal` | `if (mc_samp_sp_disabled(MC_SP_STEAL_OBJECTS)) return NULL;` | Angkat TV / perabot rumah |
| 79 | `Code/Core/Camera.cpp` | `CCamera::Fade` | `if (mc_samp_no_fade(OutOrIn)) return;` | Tiada pudar **keluar** (gelap) lepas spawn pertama (PC tampal RET). Pudar masuk sentiasa jalan, supaya skrin tak boleh kekal hitam (23 Dis 2026) |
| 80 | `Code/Core/player.cpp` | `CPlayerInfo::Process`, lepas nyawa penuh dikira | `mc_samp_max_health(&pPed->m_nMaxHealth, &MaxHealth);` | Nyawa penuh 100, bukan 125 |
| 81 | `Code/Peds/PlayerPed.cpp` | `CPlayerPed::ProcessAnimGroups` | `mc_samp_move_group(this, &requiredMotionGroup);` | Tanpa `UsePlayerPedAnims`: gaya jalan ikut skin |
| 82 | `Code/Event/EventGroup.cpp` | `CEventGroup::Add` | `if (mc_samp_block_event(m_pPed, rEvent.GetEventType(), &rEvent)) return NULL;` | Ped pemain lain tak ada akal GTA (lari dari tembakan, elak kereta). Pemain sendiri: hanya "dilanggar orang" (`EVENT_PLAYER_COLLISION_WITH_PED`) yang dibuang, macam SA-MP PC: dulu dia tersadung, dan angkat tangan / telefon / animasi server hilang. 1 Jan 2027: gas dan semburan di sini tak membuat pemain lain batuk kalau telefonnya sendiri sudah menyebut batuknya (`remote_tells_cough`) |
| 83 | `Code/FrontEnd/hud.cpp` | `CHud::DrawCrossHairs` | `mc_samp_crosshair(&f3rdPersonAimX, &f3rdPersonAimY);` | Crosshair skrin lebar tepat di tempat peluru kena |
| 84 | `Code/Task/TaskAttack.cpp` | `CTaskSimpleUseGun::FireGun` | `if (!mc_samp_on() \|\| !pPed->GetPlayerData())` sebelum semakan `WEAPONSTATE_FIRING` | Api muncung untuk peluru terakhir klip pemain sendiri. Pemain lain ikut semakan GTA: jambatan sudah menunjuk api setiap tembakannya, tanpa syarat ni nampak dua |
| 85 | `Code/Task/TaskAttack.cpp` | `CTaskSimpleUseGun::SetMoveAnim` | `if (mc_samp_on() && fMoveLength > 0.01f && fMoveLength < 0.1f) fMoveLength = 0.1f;` | Berjalan sambil bidik di 60 FPS (dulu tak bergerak langsung) |

Fizik 60 FPS (`source/samp/game_mobile/frame_rate_gta.cpp`; kod GTA mudah alih yang anggap 30 FPS):

| # | Fail GTA (patch) | Fungsi | Baris ditambah |
|---|---|---|---|
| 86 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::ProcessWheel` (geseran gelek) | `fDriveDeceleration *= mc_samp_fps();` |
| 87 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::ProcessBikeWheel` | `fDriveDeceleration *= mc_samp_fps();` |
| 88 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::ApplyBoatWaterResistance` (Skimmer) | `if (m_nModelIndex == MODEL_SKIMMER) fWaterResistance *= mc_samp_fps();` |
| 89 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::PreRender` (badan kereta longgar) | `orien[ChassisDoor.m_nAxis] *= mc_samp_fps();` |
| 90 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessCarWheelPair` (burnout) | `fBurnoutRotForce *= mc_samp_fps();` |
| 91 | `Code/Core/Physical.cpp` | `CPhysical::ApplyAirResistance` (redaman pusing) | `m_vecTurnSpeed *= CMaths::Pow(0.99f, mc_samp_fps() - 1.0f);` |
| 92 | `Code/Core/Camera.cpp` | `CCamera::Process` (kamera mabuk) | `DrunkRotation += 5.0f * (mc_samp_fps() - 1.0f);` |
| 93 | `Code/Renderer/watercannon.cpp` | `CWaterCannon::Update_OncePerFrame` | `aSpeed[i].z -= mc_samp_water_step(...) * 0.004f, aPoints[i] += ...;` |

Dunia dan lukisan:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 94 | `Code/Core/Physical.cpp` | `CPhysical::Add` | `if (!mc_samp_on())` sebelum semakan sektor | Objek / kenderaan / ped luar 3000 m kekal dalam dunia |
| 95 | `Code/Control/pickups.cpp` | `CPickup::IsPickUpCloseEnoughForObjects` | `if (mc_samp_on()) return true;` | Pickup server nampak dari jauh (PC sama) |
| 96 | `Code/Control/garages.cpp` | `CGarages::IsCarSprayable` | `if (mc_samp_on()) return true;` | Pay 'n' Spray terima semua kenderaan (PC sama) |
| 97 | `Code/Core/Fire.cpp` | `CFire::ProcessFire` | `if (mc_samp_on() && pVehicle->GetVehicleType() == VEHICLE_TYPE_BMX) continue;` | Basikal tak terbakar (PC sama) |
| 98 | `Code/Audio/AEFireAudioEntity.cpp` | `UpdateParameters` | `if (!mc_samp_fx_alive(m_pParentEffectSystem)) m_pParentEffectSystem = NULL;` | Kesan api yang sudah dibuang dibaca = crash |
| 99 | `RWMBR/SDK/tool/anim/rtanim.cpp` | `Set360UVAnimHack` | `if (mc_samp_on()) RunUVAnim = true;` | Tekstur bergerak objek SA-MP (papan tanda, air terjun) |
| 100 | `RWMBR/SDK/plugin/uvanim/param.cpp` | `RpUVAnimParamKeyFrameApply` | `if (mc_samp_on()) pVoidIFrame = ...;` | Sama: data kunci dibaca dari tempat salah |
| 101 | `RWMBR/SDK/plugin/uvanim/rpuvanim.cpp` | `RpMaterialUVAnimApplyUpdate` | `if (mc_samp_on()) param = ...;` | Sama |
| 102 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::DoVehicleLights` | `if (mc_samp_on() && pCar && !(nLightFlags & 4)) bUseRL = ...LEFT_TAIL_LIGHT...;` | Lampu belakang kiri ikut kerosakan dia sendiri (sync kerosakan lampu) |
| 103 | `Code/Core/Main.cpp` | `RenderEffects` | `if (mc_samp_on()) CBrightLights::Render();` | Cahaya mentol lampu isyarat: GTA mudah alih daftar tapi tak pernah lukis |
| 104 | `Code/Control/trafficlights.cpp` | `CTrafficLights::LightForCars1` | `Time = mc_samp_traffic_time(Time);` | Lampu isyarat ikut jam server (RPC 60): sama warna untuk semua |
| 105 | `Code/Control/trafficlights.cpp` | `CTrafficLights::LightForCars2` | sama | sama |
| 106 | `Code/Control/trafficlights.cpp` | `CTrafficLights::LightForPeds` | sama | sama |
| 107 | `Code/Objects/Object.cpp` | `CObject::PreRender` | `mc_samp_object_light(this, &m_lightingFromCollision);` | Peta objek server tiada tompok gelap |
| 108 | `Code/Core/World.cpp` | `CWorld::ProcessVerticalLine` | `if (bCheckBuildings && mc_samp_ground_objects()) bCheckObjects = true;` | Semakan tanah kira objek server (PC hook 0x5674E0): turun kenderaan, jatuh, bayang, `SetPlayerPosFindZ` |
| 109 | `Code/Objects/BreakObject.cpp` | `BreakObject_c::Init` | `mc_samp_ground_buildings_once();` | Pengecualian #108: serpihan objek pecah jatuh ke tanah, bukan atas objek tu sendiri |
| 110 | `Code/Renderer/CustomRoadsignMgr.cpp` | `RenderRoadsignAtomic` | `if (mc_samp_on() && !pAtomic) return NULL;` | Papan jalan yang dibuat / dibuang server = crash penunjuk NULL |
| 111 | `Code/Core/TimeCycle.cpp` | `CColourSet::CColourSet` | `if (mc_samp_weather_colours(this, Time, Weather)) return;` | `SetWeather` 23–255 (langit khas server) macam PC (`source/samp/game_mobile/weather_gta.cpp`) |
| 112 | `Code/Renderer/weather.cpp` | `CWeather::Update`, lepas jadual angin | `mc_samp_weather_wind(OldWeatherType, NewWeatherType, &OldWindyness, &NewWindyness);` | Sama: angin cuaca luar jadual 0 |

Kenderaan:

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 113 | `Code/Core/Pad.cpp` | `CPad::GetBrake` | `if (mc_samp_engine_off()) return mc_samp_engine_pad(1, GetBrake());` | Enjin mati (`SetVehicleParamsEx`): brek / undur tak gerakkan kenderaan (motosikal, bot, heli dulu masih boleh dipandu); nilai sebenar disimpan untuk sync |
| 114 | `Code/Core/Pad.cpp` | `CPad::GetAccelerate` | `if (mc_samp_engine_off()) return mc_samp_engine_pad(0, GetAccelerate());` | Sama untuk pecut |
| 115 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::BreakTowLink` | `if (mc_samp_keep_tow(this)) return false;` | Treler yang ditarik pemain lain hanya dilepas oleh dia / server |
| 116 | `Code/Vehicles/Trailer.cpp` | `CTrailer::BreakTowLink` | sama | sama |
| 117 | `Code/Vehicles/train.cpp` | `CTrain::ProcessControl` | `LinearSpeed = mc_samp_train_speed(LinearSpeed);` | Keretapi tak terkeluar landasan (PC had 1.0) |

Peraturan GTA "pemain sahaja" untuk pemain lain (23 Dis 2026; `source/samp/game_mobile/remote_driver_gta.cpp` +
`remote_body_gta.cpp`). SA-MP PC: ped pemain lain = `CPlayerPed` dengan pad sendiri, kenderaan dia `STATUS_PLAYER`. Ped kita
`CCivilianPed`, jadi GTA layan dia macam orang jalanan. `MC_SAMP_STATUS(kenderaan, mod)` dan `MC_SAMP_AS_PLAYER(ped)`
tukar status / jenis dari baris tu sampai fungsi pulang sahaja, kemudian dipulihkan. `MC_SAMP_AS_PLAYER` hanya untuk
fungsi yang **tak baca pad** (pad kedua GTA mudah alih = skrin sentuh kita).

Kenderaan yang dia pandu:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 118 | `Code/Audio/AEVehicleAudioEntity.cpp` | `CAEVehicleAudioEntity::Service` | `MC_SAMP_STATUS(m_pGameEntity, MC_STATUS_SOUND);` | Heli + kapal terbang pemain lain senyap |
| 119 | `Code/Audio/AEVehicleAudioEntity.cpp` | `ProcessVehicleSirenAlarmHorn` | `MC_SAMP_STATUS(VehicleParams.pVehicle, MC_STATUS_HORN);` | Hon pemain lain tak pernah berbunyi |
| 120 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessCarOnFireAndExplode` | `MC_SAMP_STATUS(this, MC_STATUS_FIRE); forceExplode = forceExplode \|\| mc_samp_aircraft_crashed(this, IsInAir());` | Heli yang terbakar melepas letupan roket rawak, dan tak meletup masa terhempas |
| 121 | `Code/Vehicles/Heli.cpp` | `CHeli::ProcessFlyingCarStuff` | `MC_SAMP_STATUS(this, MC_STATUS_ROTOR);` | Kipas tak mula perlahan, tiada habuk / angin, bilah tak kena orang |
| 122 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::ProcessDrivingAnims` | `if (!mc_samp_remote_ped(pPed))` sebelum pulang awal | Tangan pemandu tak ikut stereng |
| 123 | `Code/Peds/Ped.cpp` | `CPed::Render` | `if (!mc_samp_remote_ped(this))` sebelum pulang awal | Orang dalam kereta hilang lebih 16–25 m |
| 124 | `Code/Peds/PedFight.cpp` | `CPed::KillPedWithCar`, baris pertama | `if (mc_samp_run_over_skip(this, pVehicle)) return; const auto IsPlayer = ...;` | Kereta perlahan sentuh sikit = dia terpelanting, bonet tercabut |
| 125 | `Code/Event/Events.cpp` | `CEventDamage::ComputeDamageAnim` | `if (mc_samp_hit_anim_wait(pPed, m_eWeaponUsed)) { ...; return; }` | Setiap tembakan mula semula animasi sakit (pemain: selang 1.5 / 2.5 saat) |
| 126 | `Code/Task/TaskCar.cpp` | `CTaskSimpleCarDrive::ProcessArmBopping` | `if (mc_samp_remote_ped(pPed)) return;` | Lengan orang jalanan keluar tingkap ikut radio |

Badan pemain lain:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 127 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::InflictDamage` | `if (mc_samp_remote_ped(pInflictor)) nHitTyreChance = 0;` | Tembakan dia ke badan kereta pecahkan tayar rawak (Deagle 50%) |
| 128 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessHarvester` | `if (mc_samp_remote_ped(pPed)) continue;` | Combine Harvester buang ped pemain lain dari dunia |
| 129 | `Code/Task/TaskAttack.cpp` | `CTaskSimpleFight::ProcessPed` (baris kedua: sebelum bahagian arah sasaran) | `MC_SAMP_AS_PLAYER(pPed);` + `MC_SAMP_AS_PLAYER_END();` | Tumbukan: gerak, kombo dan kekuatan pemain, bukan AI rawak |
| 130 | `Code/Vehicles/Bike.cpp` | `CBike::ProcessRiderAnims` | `bIsPlayer = bIsPlayer \|\| mc_samp_remote_ped(pPed);` | Penunggang condong ke depan / belakang |
| 131 | `Code/Task/TaskBasic.cpp` | `CTaskComplexInWater::CreateFirstSubTask` | `if (mc_samp_remote_ped(pPed)) return new CTaskSimpleSwim(NULL, NULL);` | Dia berenang; dulu cuma terapung, dan mati lemas |
| 132 | `Code/Task/TaskPlayer.cpp` | `CTaskSimpleSwim::ProcessPed`, lepas kawalan AI | `McSampAsPlayer mc_samp_diver(mc_samp_swim(pPed, this) ? pPed : NULL);` | Menyelam (condong badan), lompat keluar dari air |
| 133 | `Code/Task/TaskJumpFall.cpp` | `CTaskSimpleInAir::ProcessPed` | `MC_SAMP_AS_PLAYER(pPed);` | Cari tepi dinding / pagar masa di udara |
| 134 | `Code/Task/TaskJumpFall.cpp` | `CTaskSimpleJump::ProcessPed` | `MC_SAMP_AS_PLAYER(pPed);` | Lompat terus panjat kalau ada tepi |
| 135 | `Code/Task/TaskJumpFall.cpp` | `CTaskComplexInAirAndLand::CreateNextSubTask` | `if (mc_samp_remote_running(pPed)) { ...ANIM_STD_JUMP_LAND... }` | Mendarat sambil lari, bukan jatuh berat. Pilihan di sini sementara sahaja: sebaik paketnya menyebut cara dia mendarat, yang itu dipakai (`follow_landing`, `remote_body_gta.cpp`) |
| 136 | `Code/Core/Physical.cpp` | `CPhysical::CheckCollision` | `if (...GetTaskClimb()... && mc_samp_remote_ped(this)) m_nPhysicalFlags.bSkipLineCol = true;` | Kaki tak tolak dia dari dinding yang dipanjat |
| 137 | `Code/Core/Fire.cpp` | `CFireManager::StartFire` | `if (... mc_samp_remote_ped(pBurningEntity)) pNewFire->m_nTimeToBurn = ... + FIRE_PLAYER_BURN_TIME;` | Terbakar 2.3 saat macam pemain, bukan 7–8 saat |

S15 zon geng:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 138 | `Code/FrontEnd/Radar.cpp` | `CRadar::DrawRadarGangOverlay` (awal; radar dalam game + peta menu jeda) | `if (mc_samp_gang_zones()) return;` | Zon geng server dilukis atas gambar peta (`game_mobile/gang_zone_gta.cpp`); kawasan perang geng GTA tak dilukis |

S16 kamera + spectate:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 139 | `Code/Core/Camera.cpp` | `CCamera::Process` (baris pertama, tempat hook SA-MP PC) | `mc_samp_camera_process();` | Kamera diletak di objek yang diikut (AttachCameraToObject); semasa menonton: butang GTA dibaca, seretan skrin pusing kamera (`game_mobile/spectate_gta.cpp`) |
| 140 | `Code/Core/Camera.cpp` | `CCam::Process_FollowPed_SA` (sebelum semakan `IsPlayer()`) | `MC_SAMP_FOLLOW_PED(CamTargetEntity)` | Kamera jalan kaki terima ped pemain lain yang ditonton (GTA hanya ikut ped jenis pemain); kenderaan yang dia duduki tak halang kamera |

S17 bunyi (semua lewat `game_mobile/sound_gta.cpp`):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 141 | `Code/Audio/AEWeatherAudioEntity.cpp` | `CAEWeatherAudioEntity::UpdateParameters` (baris pertama, tempat hook SA-MP PC) | `MC_SAMP_WEATHER_SOUND();` | PlayerPlaySound 1: kawasan GTA dianggap interior sampai fungsi pulang, jadi angin + bunyi bandar pudar |
| 142 | `Code/Audio/AEPoliceScannerAudioEntity.cpp` | `CAEPoliceScannerAudioEntity::AddAudioEvent` (sebelum `PlayPoliceScannerDialogue`) | `mc_samp_crime_suspect(LastSeenSlots, ...);` | PlayCrimeReportForPlayer: radio polis sebut kenderaan suspek dari server, bukan kenderaan pemain sendiri. Laporan GTA sendiri tak berubah |
| 143 | `Code/Audio/AEMP3TrackLoader.cpp` | `CAEMP3TrackLoader::GetDataStream` (lepas pek dibuka) | `if (!streamZip) return NULL;` | Server minta lagu dari pek yang tiada dalam telefon: GTA baca penunjuk kosong = crash. Hidup sentiasa (27 Dis): GTA offline tanpa satu fail bunyi pun tak crash |
| 144 | `Code/Audio/AEAmbienceTrackManager.cpp` | `CAEAmbienceTrackManager::Service` (`AMBIENCE_WAITING_TO_STOP`) | `if (TrackPlayTime == STREAM_STATUS_NO_TRACK && mc_samp_on()) m_nAmbienceStatus = AMBIENCE_STOPPED;` | Lepas lagu yang gagal dimuat, pengurus lagu tersekat menunggu berhenti: tiada lagu / radio lagi sampai app ditutup |

S18 aktor (menu server tiada pintu; rosak aktor lewat pintu #38, aktor kebal dipulihkan ke tempatnya lewat pintu #46):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 145 | `Code/Peds/Ped.cpp` | `CPed::IsPointerValid` (lepas indeks kolam ped dibaca) | `if (mc_samp_on() && Index < CPools::GetPedPool().GetSize()) Index = 0;` | GTA anggap ped di slot 140 ke atas "tak sah" (nombor 140 ditulis terus), sedangkan kolam ped SA-MP 240 slot (pintu #23): peluru / projektil yang ped tu lepaskan hilang pemilik. Berlaku bila pemain + aktor ramai |

S20 had FPS (`source/samp/core/frame_limit.cpp`, `source/samp/game_mobile/frame_rate_gta.cpp`):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 146 | `Code/win/GameState.cpp` | `DoGameState`, `GS_PLAYING_GAME`, lepas `RsGlobal.maxFPS` ditetapkan | `mc_samp_frame_wait(&RsGlobal.maxFPS);` | GTA mudah alih berhenti pada 30 FPS (20 bila "Frame Limiter" hidup). SA-MP ON: tunggu ikut `fpslimit` (lalai 60) |
| 147 | `Code/Core/Physical.cpp` | `CPhysical::ApplyCollision`, ped tolak kenderaan / objek | `vecForceB *= mc_samp_fps();` | Ped menolak setiap frame: pada 60 FPS tolakan dua kali (client lama: JPatch FixPhysicalPushForce) |
| 148 | `Code/Renderer/clouds.cpp` | `CClouds::Update` | `CloudRotation += (mc_samp_fps() - 1.0f) * ..., IndividualRotation += ...;` | Awan bergerak dua kali laju pada 60 FPS (client lama: Re3_CloudsRotationHighFPS) |

Uji telefon 1 (23 Dis 2026, server UIF; `source/samp/game_mobile/doors.cpp` + `model_gta.cpp`):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 149 | `Code/Renderer/streaming.cpp` | `CStreaming::Update`, sebelum blok `StreamVehiclesAndPeds` | `if (!mc_samp_sp_disabled(MC_SP_TRAFFIC_MODELS))` | GTA terus memuat model kereta trafik + orang jalanan walaupun trafik dimatikan (pintu #54–#68), dan setiap satu membuang model kenderaan server yang belum dipakai. Client Android lama matikan `StreamVehiclesAndPeds` juga |

Layout ikut skrin masing-masing (arahan user 23 Dis 2026; `source/samp/game_mobile/touch_layout_gta.cpp`, kiraan `source/samp/core/touch_layout.h`,
ujian `tools/gta_harness/touch_check.cpp` + `tools/layout_check`):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 150 | `Code/FrontEnd/TouchInterface.cpp` (fail sama dengan pintu #49) | `CTouchInterface::LoadFromFile`, setiap baris susun atur lalai (`data/TouchDefault*.cfg`) | `mc_samp_fit_button(szWidgetname, fFloats);` | GTA letak butang sampai ~10 unit dari tepi skrin 640 x 448: di telefon bertakuk / pulau dinamik / kamera lubang, butang masuk kereta, tumbuk, hon dan stereng separuh di belakang benda tu. Semua butang tepi masuk ke dalam sama jauh, ikut tepi selamat peranti (`mc_samp_platform_side_inset`). Radar, jam, kayu bedik dan kedudukan yang pemain simpan sendiri (`Adjustable.cfg`) kekal. 25 Dis: butang kedai + kasino sekali; butang mesin air + keluar kasino turun ke bawah pembuka panel kekunci kita (dulu separuh di belakangnya, juga di telefon tanpa takuk). SA-MP OFF: susun atur GTA asal |

Fungsi khas kenderaan, sama macam SA-MP PC (24 Dis 2026; `source/samp/game_mobile/remote_driver_gta.cpp` + `engine_gta.cpp`,
ujian `tools/gta_harness/vehicle_check.cpp`):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 151 | `Code/Core/Pad.cpp` (fail sama dengan pintu #113 + #114) | `CPad::GetCarGunUpDown` | `nModelIndex = mc_samp_part_button(nModelIndex);` | GTA mudah alih tak beri Andromada butang rampa: dikira macam Packer (butang WIDGET_AUTO_HYDRAULICS yang sama) |
| 152 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessControl`, sebelum `switch (GetModelIndex())` | `if (mc_samp_moving_part(this)) bSkipPhysics = false; else` | Rampa Packer / Andromada, garpu forklift, bilah jentolak, dumper pemain lain digerakkan di sini ikut kekunci dia. Dulu digerakkan sebelum ProcessControl, dan GTA kosongkan laju sentuhannya: kereta di atas rampa tak ikut naik |
| 153 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessBuoyancy`, baris pertama | `MC_SAMP_STATUS(this, MC_STATUS_WATER);` | Vortex pemain lain terapung; GTA hanya apungkan yang pemain pandu, kalau tidak dia tenggelam dan enjin mati |
| 154 | `Code/Vehicles/Heli.cpp` | `CHeli::ProcessControl` (lampu suluh) | `if (mc_samp_searchlight(this)) bDoSearchLight = true;` | Lampu suluh Police Maverick pemain lain (KEY_CROUCH dia) |
| 155 | `Code/Vehicles/Planes.cpp` | `CPlane::ProcessControlInputs` | `bToggleLandingGear = mc_samp_landing_gear(this, bToggleLandingGear) != 0;` | Roda pendaratan dengan kekunci 2 macam PC. GTA mudah alih naikkan sendiri 30 m atas tanah dan turunkan sendiri; sekali kekunci 2 ditekan, pemain kawal sampai dia keluar |

Berdiri atas kenderaan / objek yang bergerak, tepat di tempatnya macam SA-MP PC (24 Dis 2026; `source/samp/core/surfing.cpp` +
`source/samp/game_mobile/surf_gta.cpp`, ujian `tools/gta_harness/surf_check.cpp`):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 156 | `Code/Core/World.cpp` (fail sama dengan pintu #26 + #41 + #44 + #108) | `CWorld::Process`, selepas `ProcessAttachedEntities()` | `mc_samp_after_physics();` | Kenderaan dan objek sudah di tempat baru frame ni: kita dan pemain lain yang berdiri di atasnya diletak semula ikut offset (tempat hook PC A 0x100A4990). Tanpa ni pemain lain tertinggal 0.3 m pada 36 km/j dan 0.8 m pada 90 km/j. SA-MP OFF: pulang terus. |

Crash yang pemain SA-MP / GTA laporkan di luar dan juga ada dalam kod GTA kita (24 Dis 2026; `docs/KAJIAN_BUG.md`, ujian
`tools/gta_harness/crash_check.cpp` + `monkey_check.cpp`). Pintu tanpa `mc_samp_on()` hanya kena bila GTA asal akan crash, jadi SA-MP
OFF tak berubah:

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 157 | `Code/Peds/Ped.cpp` (fail sama dengan pintu ped lain) | `CPed::PlayFootSteps`, baris pertama | `if (!GetPedIntelligence()->GetTaskActiveSimplest() \|\| !RpAnimBlendClumpGetFirstAssociation((RpClump *)m_pRwObject)) return;` | Pemain mati selepas lompatannya dipotong (animasi server, naik kereta): GTA baca task mendarat yang sudah tiada. Bendera mendarat yang tertinggal pun dipadam (`remote_gta.cpp` `landing_done`) |
| 158 | `Code/Control/garages.cpp` | `CObject::ProcessGarageDoorBehaviour`, baris pertama | `if (!m_pRelatedDummy) return;` | Objek server dengan model pintu garaj berhampiran garaj GTA (0x0044A503): tiada dummy peta. Pintu server duduk diam di tempatnya |
| 159 | `Code/Objects/Object.cpp` | `CObject::~CObject` | `if (m_pRelatedDummy)` | Palang keretapi (`traincross1`) yang dibuat server: crash bila dibuang |
| 160 | `Code/Objects/Object.cpp` | `CObject::ProcessTrainCrossingBehaviour` | `if (m_pRelatedDummy)` | Palang yang sama: crash bila keretapi lalu |
| 161 | `Code/Control/tag.cpp` | `CTagManager::AddTag`, baris pertama | `if (mc_samp_on() && !pEntity->GetIsTypeBuilding()) return;` | Objek 1490, 1524 sampai 1531 (tag geng): senarai 150 tempat GTA tak pernah dikosongkan, jadi objek ke-51 server menulis ke ingatan lain (0x0049CD77). Cat hanya kena tag peta GTA, jadi objek server tak perlu masuk senarai |
| 162 | `Code/Control/tag.cpp` | `CTagManager::FindTagDesc`, sebelum `return NULL` | `{ static TagDesc none; none.m_alpha = 0; return &none; }` | Tag yang tak ada dalam senarai = belum dicat, bukan penunjuk kosong |
| 163 | `Code/Weapons/ProjectileInfo.cpp` | `CProjectileInfo::Update` | `if (pProjInfo->m_pEntProjectileOwner)` | Satchel yang tuannya keluar server atau jauh: crash 2 saat selepas dibaling. Satchel dia dibuang sekali dengan ped dia (`projectile_gta.cpp`) |
| 164 | `Code/Task/TaskCar.cpp` (fail sama dengan pintu bopping) | `CTaskComplexEnterBoatAsDriver::ControlSubTask` | `if (!m_pTargetVehicle) return NULL;` | Bot dipadam server masa seseorang berjalan ke stereng |
| 165 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessSuspension` | `if (mc_samp_on() && aWheelOffsets[i].Magnitude() > GetColModel().GetBoundRadius() + 5.0f) aWheelOffsets[i] = CVector(0.0f, 0.0f, 0.0f);` | Rhino yang mendarat hidung ke atas selepas server memindahkannya: daya roda tengah dikira dengan titik sentuh di tempat lama, kereta kebal terpelanting tanpa had dan game tersekat |
| 166 | `Code/FrontEnd/Radar.cpp` (fail sama dengan pintu radar lain) | `CRadar::CalculateCachedSinCos` | `if (TheCamera.GetLookDirection() != LOOKING_FORWARD && !TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity) return;` | Kereta dipadam server masa kita pandang ke sisi / belakang (0x0058370A) |
| 167 | `Code/Core/FileLoader_overlay.cpp` (fail sama dengan pintu had enjin) | `CStreaming::LoadCdDirectory` | `if (info.size > ms_streamingBufferSize) ms_streamingBufferSize = info.size;` | Penimbal baca model diukur dari saiz lain daripada yang dibaca: arkib mod boleh melimpah |

Uji telefon 25 Dis 2026 (build 171):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 168 | `Code/FrontEnd/Radar.cpp` (fail sama dengan pintu radar lain) | `CRadar::DrawBlips`, baris pertama | `if (mc_samp_on()) circleSize = -1.0f;` | Peta menu jeda GTA mobile lukis bulatan merah yang mengembang keliling setiap titik; peta SA-MP PC tiada. -1 = nilai yang radar dalam game sendiri guna |

Ghost mode open.mp + peluru, 26 Dis 2026:

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 169 | `Code/Peds/Ped.cpp` (fail sama dengan pintu ped lain) | `CPed::ProcessEntityCollision`, baris pertama | `if (mc_samp_no_collision(this, pEntity)) return 0;` | Pemain hantu (aksi khas 3 dalam 207: `TogglePlayerGhostMode`, atau sedang naik kenderaan) ditembusi orang dan kenderaan. Fungsi sama dengan #29-#32 (yang uruskan sisi kenderaan) |
| 170 | `Code/Vehicles/Trailer.cpp` (fail sama dengan pintu treler lain) | `CTrailer::ProcessEntityCollision`, baris pertama | `if (mc_samp_no_collision(this, pEntity)) return 0;` | Treler bersendi kira kolisinya sendiri, tak lalu #29 |
| 171 | `Code/Core/World.cpp` (fail sama dengan pintu dunia lain) | `CWorld::ProcessLineOfSightSectorList`, ped | `mc_samp_line_meets(pEntity8);` | GTA mematikan kolisi orang yang sedang naik kenderaan, dan kita mematikannya untuk yang menumpang: peluru kita menembusi mereka. SA-MP PC menghidupkan kolisi semasa peluru dikira. Orang dalam kenderaan: hanya penunggang motosikal, quad dan traktor boleh kena terus; penumpang yang bersandar keluar kereta masa drive-by tidak (kereta yang kena), macam PC |
| 172 | `Code/Task/TaskAttack.cpp` (fail sama dengan pintu bidik) | `CTaskSimpleFight::FightStrike`, setiap ped berhampiran | `if (mc_samp_no_melee(pHitPed)) continue;` | Pemain hantu tak kena tumbukan (PC: ped tanpa kolisi dilangkau GTA) |

Telefon 64-bit, 27 Dis 2026 (F5, emulator Android 14):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 173 | `RWMBR/SDK/src/pipe/p2/p2define.cpp` | `ReallocAndFixupSuperBlock` | `typedef ptrdiff_t RwInt32;` | Paip lukisan dipindah dengan `realloc`, dan alamat di dalamnya digerakkan dengan beza yang disimpan dalam 32 bit. Kalau memori baru lebih 2 GB dari yang lama (nasib, setiap kali app dibuka): GTA crash sejurus lepas PLAY. Kod asal GTA mobile 64-bit, jadi iPhone pun boleh kena. Jenis dalam blok tu sahaja dibesarkan; bukan pintu SA-MP (hidup sentiasa) |
| 174 | `Code/FrontEnd/HID.cpp` | `CHID::CheckForInputChange`, baris pertama | `if (... HID_INPUT_TYPE_KEYBOARD ... LIB_PointerGetButton(0, 0) == OSPS_ButtonPressed && OS_PointerGetType(0) == OSPD_TouchScreen) { ... }` | Satu huruf pada papan kekunci Bluetooth (atau emulator Android di PC) menukar GTA ke mod papan kekunci dan menyorok semua butang sentuh; asalnya hanya jari KEDUA memulangkannya. Sekarang satu sentuhan cukup. PC (tetikus) tak kena. Hidup sentiasa |

GTA offline tanpa fail cutscene, 27 Dis 2026 (hidup sentiasa, bukan SA-MP; data ringan atau fail yang hilang):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 175 | `Code/Core/Directory.cpp` | `CDirectory::ReadDirFile`, lepas fail dibuka | `if (!fid) return;` | `anim/cuts.img` tiada: GTA baca dari fail kosong = crash pada cutscene pertama cerita |
| 176 | `Code/Animation/CutsceneMgr_overlay.cpp` | `CCutsceneMgr::LoadCutsceneData_preload`, sebelum suara diminta | `if (!mc_cutscene_files()) TrackID = -1;` | Gambar atau suara cutscene tiada: GTA tunggu suara tu tanpa henti. Log sekali: fail mana yang tiada |
| 177 | fail sama | `CCutsceneMgr::LoadCutsceneData_postload` | `if (pStream)` | Tutup fail yang tak pernah terbuka = crash. Cutscene tanpa gambar tamat serta-merta dan misi diteruskan |

Skrin muat MALAYCITY, 27 Dis 2026 (pilihan user; hidup sentiasa, SA-MP ON dan OFF; logik dalam `platform/shared/loading/mc_loading.cpp`, rupa dalam `source/ui/mcui/loading.js`):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 178 | `Code/FrontEnd/loadingscreen.cpp` | `CLoadingScreen::DisplayPCScreen`, baris pertama | `if (mc_loading_progress(m_PercentLoaded, m_LoadingGxtMsg2)) return;` | Tanda GTA + nama langkah ke skrin muat kita. GTA tak melukis sepanjang muatan: `InitialiseGame` mula dengan `ProcessShaderCache` (~150 shader disusun di thread grafik), dan setiap bingkai menunggu semuanya siap. Tanpa bingkai, fail dimuat serentak dengan shader. Tanda terakhir melukis satu (menunggu grafik); muatan lebih 10 saat: satu bingkai sesaat |
| 179 | fail sama | `CLoadingScreen::RenderSplash`, lepas latar hitam | `if (mc_loading_own()) return;` | Gambar muat Rockstar tak dilukis |
| 180 | fail sama | `CLoadingScreen::RenderLoadingBar`, baris pertama | `if (mc_loading_own()) return;` | Bar putih GTA tak dilukis |
| 181 | fail sama | `CLoadingScreen::Shutdown`, baris pertama | `mc_loading_end();` | Dunia siap dimuat: SA-MP ON tunggu server menjawab, OFF terus ke game |

Pintu #3 (`mc_samp_start_direct`) juga memberitahu skrin muat bila menu utama GTA terbuka (SA-MP OFF).

Gamepad dalam SA-MP, 31 Dis 2026 (semua platform):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 182 | `Code/Core/Pad.cpp` | `CPad::GetDisplayVitalStats` | `if (mc_samp_on() && CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD) return 0;` | Anak panah kiri gamepad = N (KEY_NO) macam pad SA-MP PC, bukan statistik CJ |

Lukisan, 31 Dis 2026 (semua platform):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 183 | `RWMBR/SDK/rq/es2/RQES2ShaderBuilder.cpp` | `BuildVertexSource`, sebelum kilat kenderaan dan sebelum kilat orang (2 tempat) | `VTX("reflVector *= step(0.0, dot(reflVector, DirLightDirection));");` | GTA tulis `max(pow(dot(...), 10.0), 0.0)`. Pengkompil shader Direct3D anggap `pow` tak pernah negatif dan membuang `max`: titik yang membelakangi matahari jadi nilai rosak (NaN), dan segi tiganya hitam di semua PC. Pada orang (kuasa 4) kilat keluar di belah yang salah. Di telefon hasilnya sama seperti dulu |
| 184 | `Code/Weapons/Weapon.cpp` (fail sama dengan pintu #37) | `CWeapon::FireSniper`, `CBulletInfo::AddBullet` | `vecShotVelocity * mc_samp_sniper_speed(pEntity)`, lepas tu `if (mc_samp_sniper_speed(pEntity) > 1.0f) CBulletInfo::Update();` | SA-MP PC mendarab laju peluru sniper dengan 50 dan mengujinya terus: kena serta-merta. GTA asal 400 m sesaat (setengah saat untuk 200 m), jadi sasaran yang berlari terlepas |
| 185 | sama | `CWeapon::FireSniper`, `CamShakeNoPos` | `if (!mc_samp_on()) CamShakeNoPos(&TheCamera, 0.2f);` | SA-MP PC membuang gegaran kamera sniper. Tanpa server: gegaran GTA kekal |

30 / 60 / 90 / 120 FPS, 31 Dis 2026 (semua platform; `game_mobile/frame_rate_gta.cpp`; ukuran sebelum dan selepas: `docs/KAJIAN_BUG.md` D):

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 186 | `Code/Vehicles/Heli.cpp` | `CHeli::ProcessFlyingCarStuff` | `if (...) m_aWheelAngularVelocity[1] += mc_samp_rotor_step(GetModelIndex());` | Rotor naik 0.001 setiap frame: helikopter terbang selepas 5 s pada 30 FPS, 1.25 s pada 120. Sekarang macam 60 FPS di mana-mana |
| 187 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::ProcessBoatControl` | `fAquaplaneForce /= mc_samp_fps();` | Daya angkat bot didarab masa frame dua kali: pada 90 dan 120 FPS bot tenggelam ke dalam air dan separuh laju |
| 188 | sama | `CVehicle::FlyingControl` | `mc_samp_turn_resistance(&vecResistance.x, &pFlyingHandling->vecTurnRes.x, &pFlyingHandling->vecSpeedRes.x);` | Redaman pusingan pesawat dikuasakan masa frame dua kali: makin tinggi FPS makin longgar |
| 189 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessCarOnFireAndExplode` | `m_nHealth += 2.0f * (1.0f - mc_samp_fps());` | Enjin rosak teruk menolak 2 nyawa setiap frame |
| 190 | `Code/Renderer/glass.cpp` | `CFallingGlassPane::Update` | `const CVector Spin = this->Spin * mc_samp_fps();` | Serpihan kaca berpusing ikut frame |
| 191 | `Code/Objects/BreakObject.cpp` | `BreakObject_c::Update` | `m_groups[j].m_timer += mc_samp_extra_frame();` dan `m_age -= mc_samp_extra_frame();` | Umur serpihan barang pecah dikira dalam frame |
| 192 | `Code/Renderer/weather.cpp` | `CWeather::AddSandStormParticles`, `CWeather::AddRain` (2 tempat) | `if (mc_samp_extra_frame()) return;`, `break;`, `if (!mc_samp_extra_frame())` | Titik hujan, kabus dan ribut pasir ditambah setiap frame: 4 kali lebat pada 120 FPS, dan lebih berat |
| 193 | `Code/Vehicles/Bike.cpp`, `Code/Vehicles/Automobile.cpp` | `ProcessControl`, dalam syarat "laju bawah 0.005 = berhenti" | `!mc_samp_extra_frame() &&` | Minyak dilepas: GTA menghentikan kenderaan yang hampir diam setiap frame. Graviti satu frame pada 90 dan 120 FPS kurang daripada 0.005, jadi motor yang diletak di udara terapung selama-lamanya |
| 194 | `Code/Task/TaskJumpFall.cpp` (fail sama dengan pintu lain) | `CTaskSimpleInAir::ProcessPed`, jatuh sampai mati | `m_iNumStuckFrames -= mc_samp_extra_frame();` | GTA kira ped tersangkut selepas 10 frame yang perlahan: pada 90 dan 120 FPS jatuhan tamat di udara selepas 10 - 16 cm |

Lebih laju daripada 60 FPS sahaja (60 dan ke bawah = GTA asal, hampir dengan SA-MP PC yang lalainya 50): peraturan yang mengambil nyawa atau kenderaan. 90 dan 120 FPS jadi sama macam 60.

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 195 | `Code/Core/player.cpp` | `CPlayerInfo::Process` | `if (mc_samp_upside_down_long(...))` | Kereta terbalik diperiksa setiap 32 frame: terbakar selepas 0.9 s pada 120 FPS |
| 196 | `Code/Vehicles/Automobile.cpp`, `Code/Vehicles/boat.cpp` | `ProcessBuoyancy`, `CBoat::ProcessControl` | `if (!mc_samp_extra_frame60())` | Kereta (dan bangkai bot) dalam air hilang daya apung setiap frame: tenggelam 6 s, bukan 10 |
| 197 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessSuspension`, kereta terbaring di sisi | `fRollForce *= mc_samp_fps60();` | Tolakan balik ke atas roda setiap frame |
| 198 | `Code/Weapons/ProjectileInfo.cpp` | `CProjectileInfo::Update`, gas pemedih mata | `if (!mc_samp_extra_frame60())` | 10% setiap frame: nyawa hilang dua kali cepat pada 120 |
| 199 | `Code/Core/Fire.cpp` | `CFire::ProcessFire` (3 tempat) | `if (!mc_samp_extra_frame60())` | Api menyambar kereta (1 dalam 32) dan merebak (1 dalam 128) setiap frame |
| 200 | `Code/Weapons/Explosion.cpp` | `CExplosion::Update` | `if (mc_samp_on() && pExplosion->m_cExplosionActive == 255) pExplosion->m_cExplosionActive = 254;` | Umur letupan dikira dalam satu bait frame: selepas 255 ia jadi 0 dan molotov padam selepas 2.1 s pada 120 FPS, bukan 3 |

Source GTA yang menganggap mesinnya telefon Android (31 Dis 2026, PC 64-bit). Semua platform:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditukar | Sebab |
|---|---|---|---|---|
| 201 | `RWMBR/SDK/tool/png/rtpng.cpp` | salinan `png_struct` dan `png_longjmp_ptr` | `png_byte pad[sizeof(jmp_buf) + 8 * sizeof(void *)];`, `(*png_longjmp_ptr)(jmp_buf, int)` | Saiz tetap 0x140 / 0x120 betul untuk `jmp_buf` Android sahaja. iPhone dan PC: pembaca PNG mengambil penunjuk fail dari tempat yang salah, jadi memilih bahasa Russia dalam menu GTA (`Textures/fonts/RussianFont.png`) gagal atau crash. Ujian: `tools/png_check` |
| 202 | `Code/Audio/AEStreamingChannel.cpp` | 7 tempat yang meratakan penimbal bunyi | `(uintptr_t)pBuf` (asal `(unsigned long)pBuf`) | `long` 4 bait di Windows 64-bit: alamat penimbal terpotong dan game crash bila radio berbunyi. Platform lain: sama macam asal |

Angkat tangan (1 Jan 2027). Semua platform:

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 204 | `Code/Core/player.cpp` | `CPlayerInfo::Process`, kenderaan yang boleh dinaiki dalam 10 m | `MC_SAMP_MAY_LOWER_HANDS(pTaskActive, pPad->ExitVehicleJustDown(...)) &&` sebelum `MakeAbortable` | GTA mudah alih menghentikan tugas pemain setiap frame berdekatan kereta, sebelum membaca butangnya: `SetPlayerSpecialAction` 10 turun semula selepas satu frame |

Warna objek server (1 Jan 2027). Semua platform. Logik: `source/samp/game_mobile/material_gta.cpp`, ujian: `tools/gta_harness/draw_check.cpp` (pelukis dan shader GTA yang sebenar):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 205 | `RWMBR/SDK/world/pipe/p2/mbr/opengllights.cpp` | `_rwOpenGLLightsSetMaterialProperties`, sebelum `GL_DIFFUSE` dihantar | `mc_samp_material_light(material, flags, diffuse, ambient);` | Bahan berwarna server: cahaya penuh objek tu tanpa warnanya, dan warnanya sendiri dalam diffuse. Bahan lain: nilai GTA tak disentuh |
| 206 | `RWMBR/SDK/gl2toes2/ImplShader.cpp` | `EmuShader::AssignShader`, `EmuShader::Select` (4 baris) | `if (mc_samp_material_unlit()) ...`, `else if (mc_samp_on()) ...mc_samp_material_tint()...`, `if (mc_samp_on() && ...CAMERANORMALS) isNewSelection = true;`, `mc_samp_material_opacity(...)` | 1) GTA menghantar warna bahan hanya untuk objek yang disinari matahari: dinding dan lantai (cahaya dalam verteks) tak pernah berwarna. 2) Tekstur bertanda "camnormals" (pokok; banyak tekstur SA-MP) mendapat cahayanya hanya bila shader baru dipilih: sebaik sahaja bahan berubah, objek tu dan semua selepasnya jadi hitam. 3) Objek tanpa cahaya kekal dengan warna verteksnya. 4) Lut sinar shader tu didarab dua kali atau tak langsung |
| 207 | `Code/RwStuff/VisibilityPlugins.cpp` (fail sama dengan #48 dan #70) | `CVisibilityPlugins::RenderEntity`, sebelum + selepas `RenderFadingAtomic` / `RenderFadingClump` | `mc_samp_object_render_begin(pEntity);` + `mc_samp_object_render_end(pEntity);` | Objek yang sedang pudar masuk / keluar tak lalu `CObject::Render` (#45): rupa asal modelnya nampak sekejap |

Tekstur ikut nama (1 Jan 2027). Semua platform. Logik: `source/samp/game_mobile/texture_gta.cpp`, ujian: `tools/gta_harness/texture_check.cpp` (pangkalan tekstur GTA yang sebenar):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 208 | `Code/RwStuff/TxdStore.cpp` | `CTxdStore::SetCurrentTxd`, selepas pangkalan dipilih | `if (mc_samp_on() && db) TextureDatabaseRuntime::Unregister(db), TextureDatabaseRuntime::Register(db);` | GTA mencari tekstur dalam semua pangkalan yang hidup dan mengambil yang terakhir. Ikon senjata dan petak radar menghidupkan `gta3` tanpa mematikannya, jadi model interior dan SA-MP yang dimuat selepas tu mengambil tekstur `gta3` yang sama nama (ujian: 1 dalam 6 model yang nama teksturnya ada dalam beberapa arkib). Sekarang pangkalan model itu sendiri sentiasa yang terakhir |
| 209 | `RWMBR/SDK/src/texdb/batexdb_runtime.cpp` | `TextureDatabaseRuntime::GetRWTexture`, `S_LoadedCanDelete` | `CancelDeletion(entryNum), entry.status = mc_samp_on() ? S_FullyLoaded : S_LoadedCanDelete;` | Tekstur yang dipakai semula sementara menunggu dipadam tak pernah boleh dipadam lagi: memori bertambah selagi bermain |

Semua orang nampak yang sama (1 Jan 2027, video dan pesanan dia 17:44 - 20:31). Semua platform. Logik: fail yang disebut, ujian: `tools/gta_harness/two_phones.cpp` (dua client penuh, setiap frame dibanding):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 210 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessControl`, `nBrakesOn = 0` | `nBrakesOn = mc_samp_burnout(this);` | Butang gas + brek: tayar belakang berpusing di tempat untuk `STATUS_PLAYER` sahaja; di telefon lain ia nampak terkunci (`remote_tyres_gta.cpp`) |
| 211 | `Code/Vehicles/Automobile.cpp` | `CAutomobile::ProcessCarWheelPair` | `MC_SAMP_STATUS(this, MC_STATUS_TYRES);` | Kenderaan pemain lain dikira sebagai kenderaan pemain semasa GTA memilih keadaan tayar (bergolek, berpusing, tergelincir, terkunci) |
| 212 | `Code/Vehicles/Bike.cpp` | `CBike::ProcessControl` (2 tempat) | `nBrakesOn = mc_samp_burnout(this);`, `McSampStatus mc_samp_tyres(this, MC_STATUS_TYRES);` ... `mc_samp_tyres.end();` | Sama untuk motosikal |
| 213 | `Code/Vehicles/Bmx.cpp` | `CBmx::ProcessControl` | `MC_SAMP_STATUS(this, MC_STATUS_TYRES);` | Sama untuk basikal |
| 214 | `Code/Peds/Ped.cpp` | `CPed::SetMoveAnim` | `if (mc_samp_legs(this)) return;` | Kaki pemain lain: GTA hanya ada jalan / lari / pecut untuk ped biasa. Campuran jalan dan lari (kayu ditolak separuh), langkah mula, gelongsor berhenti, penat, duduk: `remote_legs_gta.cpp` |
| 215 | `Code/Peds/Ped.cpp` | `CPed::CalculateNewVelocity`, pusing di tempat | `!(bTurningAFAP && mc_samp_remote_ped(this)) &&` | Langkah pusing GTA untuk ped biasa main pada pemain lain, sedangkan di telefonnya dia tak melangkah |
| 216 | `Code/Peds/PedIntelligence.cpp` | `CPedIntelligence::GetTaskJetPack` | `if (mc_samp_remote_ped(m_pPed)) return (CTaskSimpleJetPack *)FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK);` | Task jetpack hanya dijumpai untuk `CPlayerPed`: pemain lain berdiri biasa dengan jetpack di belakang (ganti #28) |
| 217 | `Code/Task/TaskCar.cpp` | `CTaskComplexEnterCar::CreateNextSubTask`, `CreateNextSubTask_AfterSimpleCarAlign` | `mc_samp_drag_speed(pPed, had ped, had pemain)` menggantikan had laju ped biasa | Ped biasa melepaskan pintu kereta yang bergolek lebih awal daripada pemain: dia nampak berlari sahaja, dan di telefonnya dia menarik pemandu keluar. Selagi paketnya menyebut dia di pintu: tiada had, sebab ped di sini lewat sesaat dan kereta tu sudah lebih laju |
| 218 | `Code/Task/TaskCar.cpp` | `CTaskSimpleCarDrive::ProcessPed`, sebelum `ProcessDrivingAnims` | `if (!mc_samp_open_door_driver(pPed))` | Tangan yang sedang menutup pintu sambil memandu ditimpa animasi stereng |
| 219 | `Code/Task/TaskCar.cpp` | `CTaskSimpleCarDrive::ProcessPed`, penumpang | `if (mc_samp_on() && !m_bAddedPassengerAnim) m_bFirstTime = false;` | Penumpang motosikal yang diletak server tak mendapat gaya duduknya |
| 220 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::CanPedOpenLocks` | `if (mc_samp_remote_ped(pEnteringPed)) return mc_samp_door_opens(pEnteringPed, this);` | Kunci kereta boleh lain bagi setiap pemain: pintu tuan kereta terbuka di telefonnya sahaja. Paketnya sendiri menyebut pintu tu terbuka atau terkunci (`remote_door_gta.cpp`) |
| 221 | `Code/Vehicles/boat.cpp` | `CBoat::AddWakePoint` | `MC_SAMP_STATUS(this, MC_STATUS_WAKE);` | Buih di belakang bot pemain lain separuh panjangnya |
| 222 | `Code/Weapons/Weapon.cpp` | `CWeapon::FireM16_1stPerson` | `mc_samp_shot_line(pEntity, &vecShotOrigin, &vecShotTarget, &colPoint, &pHitEntity);` | Country rifle dan sniper di telefon: GTA tak memeriksa peluru dari kamera ke muncung sekali lagi, jadi tembakan yang kena di skrin sendiri tak sampai kepada orang lain |
| 223 | `Code/Task/TaskAttack.cpp` | `CTaskSimpleBeHit::ProcessPed` | `if (!mc_samp_remote_ped(pPed))` | Orang jalanan yang dipukul atau ditembak dari depan berpusing menghadap penyerangnya, pemain tidak: di skrin lain badannya berpusing sampai 130 darjah sekejap, kemudian balik. Paketnya sendiri membawa arahnya |
| 224 | `Code/Task/TaskAttack.cpp` | `CTaskSimpleChoking::ProcessPed` | `if (!mc_samp_remote_ped(pPed))` | Sama semasa batuk kena semburan cat atau pemadam api |
| 225 | `Code/Core/Pad.cpp` | `CPad::GetCarGunFired` | `if (bCanShootFwd && !bAir && mc_samp_swat_water()) return 1;` | Air SWAT di telefon perlukan senjata berpeluru di tangan (lori bomba tidak): pemain tanpa senjata tak dapat memancut, orang lain nampak dia memancut. SA-MP PC: sentiasa boleh |
| 226 | `Code/Task/TaskJumpFall.cpp` | `CTaskSimpleGetUp::StartAnim` | `if (mc_samp_remote_ped(pPed)) bStuckUnderCar = false;` | Orang yang dilanggar menunggu kereta beredar sebelum bangun. Di telefonnya sendiri kereta itu sudah tiada di atasnya, jadi dia bangun; di skrin pemandu dia terus terbaring. Bila dia bangun, ped di sini bangun |

Bahagian HUD yang halaman web server sorok (sistem CEF, `source/malaycity/cef/client_events.cpp`, event samp-cef `game:hud:setComponentVisible`). Setiap satu
satu soalan, `mc_samp_hud_hidden(bahagian)` (`hud_parts_gta.cpp`), sentiasa 0 tanpa halaman yang memintanya. Jam, bintang dan nama kawasan disorok lewat
pintu dan pembolehubah SA-MP yang sudah ada:

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 227 | `Code/FrontEnd/hud.cpp` | `CHud::DrawCrossHairs` | `if (mc_samp_hud_hidden(MC_HUD_CROSSHAIR)) return;` | `crosshair` |
| 228 | `Code/FrontEnd/hud.cpp` | `CHud::DrawVitalStats` | `if (mc_samp_hud_hidden(MC_HUD_VITAL_STATS)) return;` | `vital_stats` |
| 229 | `Code/FrontEnd/hud.cpp` | `CHud::DrawRadar` | `if (mc_samp_hud_hidden(MC_HUD_RADAR)) return;` | `radar` |
| 230 | `Code/FrontEnd/WidgetPlayerInfo.cpp` | wang, selepas `sprintf(TempString, "$%d", ...)` | `if (mc_samp_hud_hidden(MC_HUD_MONEY)) TempString[0] = 0;` | `money` |
| 231 | `Code/FrontEnd/WidgetPlayerInfo.cpp` | `DrawWeaponIcon` | `if (mc_samp_hud_hidden(MC_HUD_WEAPON)) return;` | `weapon` |
| 232 | `Code/FrontEnd/WidgetPlayerInfo.cpp` | `DrawAmmo` | `if (mc_samp_hud_hidden(MC_HUD_AMMO)) return;` | `ammo` |
| 233 | `Code/FrontEnd/WidgetPlayerInfo.cpp` | `RenderHealthBar` | `if (mc_samp_hud_hidden(MC_HUD_HEALTH)) return;` | `health` |
| 234 | `Code/FrontEnd/WidgetPlayerInfo.cpp` | `RenderBreathBar` | `if (mc_samp_hud_hidden(MC_HUD_BREATH)) return;` | `breath` |
| 235 | `Code/FrontEnd/WidgetPlayerInfo.cpp` | `RenderArmorBar` | `if (mc_samp_hud_hidden(MC_HUD_ARMOUR)) return;` | `armour` |
| 236 | `Code/Audio/AERadioTrackManager.cpp` | `CAERadioTrackManager::DisplayRadioStationName` | `if (mc_samp_hud_hidden(MC_HUD_RADIO)) return;` | `radio`, nama stesen |

Kawalan PC, 31 Dis 2026 (fasa P2; **PC sahaja, bukan SA-MP**). Setiap baris bermula `if (mc_keyboard_pad())`: di telefon makro tu `0`, jadi baris hilang masa kompil dan kod telefon tak berubah.
Logik dan sebab penuh: `source/controls/README.md`, `source/graphics/README.md`. 133 baris dalam 22 fail, dikumpul ikut fail:

| Fail GTA (patch) | Fungsi | Baris | Sebab |
|---|---|---|---|
| `Code/Core/Pad.cpp` | 74 fungsi `CPad::Get... / ...JustDown / ...JustUp`, `UpdatePads`, `UpdateMouse`, `GetMouseSetUp` | 77: `return McPcPad::<nama sama>(this ...)`, gerakan + roda tetikus frame ni | Jawapan GTA SA PC dari `NewState` (kekunci + tetikus), bukan skrin sentuh |
| `Code/Core/Camera.cpp` | `Process_AimWeapon`, `Process_FollowPed_SA`, `Process_FollowCar_SA`, `Process_M16_1stPerson`, `Process_Rocket`, `CamControl`, `GetCamDirectlyBehind` | 12 | Tetikus terus memusing kamera; V; bidikan dilepas; kamera pesawat boleh dipusing |
| `Code/Core/ControllerConfig.cpp` | `AffectPadFromMouse` | 1 | Tetikus kiri menembak walau GTA mudah alih tak minta |
| `Code/FrontEnd/HIDKeyboard.cpp` | `InternalReplaces` | 1 | Tiada butang sentuh untuk apa yang papan kekunci buat |
| `Code/FrontEnd/HIDKeyboardPC.cpp` | `DoDefaultMappings` | 1 | Jadual kekunci PC untuk menu, cutscene, skrip |
| `Code/FrontEnd/MobileSettings.cpp` | `IsFreeAimMode`, `IsLockOnMode` | 2 | Tetikus = bidikan bebas |
| `Code/FrontEnd/MobileMenuMap.cpp` (fail sama dengan pintu #51) | `Menu_MapUpdate` | 1 | Klik kanan pada peta menu jeda = penanda, macam GTA SA PC |
| `Code/FrontEnd/TouchInterface.cpp` | `DrawAll`, `IsTouched`, `IsReleased`, `IsPinchZooming`, `LoadFromFile` | 5 | Butang yang tak dilukis tak boleh ditekan; dalam SA-MP tiada kotak petunjuk kekunci; radar dan HUD muat pada monitor 21:9 dan 32:9 (`mc_pc_fit_widget`) |
| `Code/Core/Main.cpp` | `Idle`, `FrontendIdle`, baris pertama | 2: `mc_pc_follow_window();` | GTA baca saiz tetingkap sekali sahaja di permulaan: ikut tetingkap yang ditarik dan ALT+ENTER (`source/graphics/window_size.cpp`) |
| `Code/FrontEnd/hud.cpp`, `Code/Renderer/credits_overlay.cpp` | `CHud::DrawAfterFade`, `CCredits::RenderCredits` | 2: `if (!mc_keyboard_pad())` | Butang sentuh langkau cutscene dilukis terus oleh GTA: tiada di PC (SPACE / ENTER) |
| `Code/Task/TaskPlayer.cpp` | `ProcessPlayerWeapon`, `PlayerControlZeldaWeapon`, `PlayerControlZelda` | 7 | Tahan = bidik, tembak dari pinggang, tahan = baling jauh, berjalan sambil meneropong, tak memanjat sendiri |
| `Code/Task/TaskJumpFall.cpp` | `CTaskSimpleJetPack::ProcessControlInput` | 2 | Jetpack: naik, turun, F menanggalkan |
| `Code/Task/TaskSecondary.cpp` | `CTaskSimpleDuck::CanPedDuck` | 1 | Tak tunduk semasa berlari |
| `Code/Vehicles/Vehicle.cpp` | `GetPlaneWeaponFiringStatus`, `ProcessSirenAndHorn`, `GetNewSteeringAmt` | 3 | Kunci sasaran; ketuk H = siren; stereng dengan tetikus |
| `Code/FrontEnd/MobileMenuImpl.cpp` | `Menu_SwitchOffToGame`, `Menu_SaveSettings` | 2: `mc_pc_use_options();`, `mc_pc_keep_options();` | Tetapan launcher ke GTA dan balik |
| `Code/FrontEnd/MobileMenu.cpp` (fail sama dengan pintu #3) | `ControlsScreen` | 1: `if (!mc_keyboard_pad())` | Tiada skrin kekunci Rockstar: launcher yang menukarnya |
| `RWMBR/SDK/rq/es2/RQES2Texture.cpp` | `RQ_Command_rqTargetCreate`, `...Select`, `...Delete` | 3: `mc_target_made`, `mc_target_selected`, `mc_target_gone` | Anti-Aliasing (`source/graphics`) |
| `Code/Vehicles/Planes.cpp` | `ProcessControl`, `ProcessControlInputs` | 6 | Kayu, ekor, roda pendaratan, asap, muncung Hydra |
| `Code/Vehicles/Heli.cpp` | `ProcessControlInputs` | 2 | Condong dengan kekunci atau tetikus |
| `Code/Vehicles/Bmx.cpp` | `ProcessAI` | 1 | Ketuk W = kayuh laju |
| `Code/win/osw_input.cpp` | `RsKeyToOSWKey` | 1 | SPACE, garis miring, NUM LOCK yang GTA mudah alih tersalah petakan |

Tak diikut dari client lama (dengan sebab):
- Langkau pangkalan tekstur `cutscene`: tukar baris GTA, bukan tambah. Kekal dimuat (memori lebih sikit, tiada kesan).
- RET lain dalam `ApplyGlobalPatches` + `hooks.cpp` app lama (ped/kereta rawak, kereta kecemasan, kapal terbang, cheat,
  cutscene, `CPopulation::Initialise` + `CPlayerInfo::LoadPlayerSkin` arm64 "wtf crash x64"): bukan punca crash dalam
  build source kita (GTA asal main 100 saat dengan data sama, log 9 Dis 10:33). Dunia tanpa ped / kereta rawak: S14d,
  pintu #54–#68. Jangan RET `CPopulation::Initialise` bulat-bulat: kumpulan ped
  (`pedgrp.dat`) tak dimuat tapi `CStreaming` masih baca `CPopulation::m_PedGroups`.
- `CWorld::Players[1004]`: **tak perlu untuk S3** (13 Dis): pemain lain = ped skrip CCivilianPed, bukan CPlayerPed
  (`source/samp/game_mobile/remote_gta.cpp`). Kaji semula di S5/S9 kalau aim/senjata pemain lain perlukan slot pemain.
- Kenderaan/radar/radio/peta dalam game: ikut fasa masing-masing (S6, S14, S17, M5; `docs/SAMP_FASA.md`).
