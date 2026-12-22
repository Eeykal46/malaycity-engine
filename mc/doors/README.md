# mc/doors: tempat GTA panggil kod MALAYCITY

Pintu = fail `.patch` kecil untuk satu fail source GTA, dinamakan ikut laluannya dalam
`game/gtasa-android-matching/src/` (contoh `Code/Core/Game.cpp.patch`, sama dengan lajur `source` dalam
`config/units-arm64.csv`). Masa build, patch ditampal ke **SALINAN** fail tu dalam folder build
(`platform/ios/units.py`), dan salinan dapat `-include mc/doors/mc_doors.h` (fungsi yang pintu panggil). `game/` asal
tak berubah. Patch yang gagal tampal hentikan build (tak senyap).

Peraturan (arahan user 8 Dis 2026, `docs/PELAN_FASA.md` bahagian "Peraturan SA-MP"):
- **Satu baris panggilan sahaja setiap pintu** (contoh `mc_samp_every_frame();`). Logik duduk dalam `mc/samp/`.
- Tiada alamat memori, offset atau pustaka hook. GTA panggil kita lewat pintu; kita panggil GTA terus ikut nama
  (`mc/samp/game_mobile`).
- Bila suis SA-MP OFF (launcher), setiap fungsi pintu tak buat apa-apa: game jalan macam GTA asal. Itu cara asingkan
  bug SA-MP vs GTA.
- Setiap pintu disenaraikan dalam jadual di bawah: fail GTA, fungsi, baris yang ditambah, sebab.

Semak sebelum push (Linux, tanpa SDK iOS): tampal semua patch ke salinan, kemudian semak sintaks aarch64 setiap
salinan:

```
python3 -B platform/ios/units.py game/gtasa-android-matching /tmp/u mc/doors > /tmp/u/units.cmake
tools/compile_check/check_a64.sh /tmp/u/patched/Code/Core/Game.cpp \
  -iquote game/gtasa-android-matching/src/Code/Core -iquote mc/doors -include mc/doors/mc_doors.h
```

## Senarai pintu (53 pintu, 38 fail; S0–S1 9 Dis 2026, S5a + S5b 13 Dis 2026, S7b 14 Dis 2026, S8a 15 Dis 2026, S9b + S9e + S9f 17 Dis 2026, S11a + S12a + S12c + S12d 18 Dis 2026, S12f 19 Dis 2026, S13 + S14 22 Dis 2026)

Asas SA-MP:

| # | Fail GTA (patch) | Fungsi | Baris ditambah | Sebab |
|---|---|---|---|---|
| 1 | `Code/Core/Game.cpp` | `CGame::Process` (awal) | `mc_samp_every_frame();` | Kerja SA-MP setiap frame dalam game (client lama: `MainLoop` di awal `CGame::Process`); S11c: mod pilih TextDraw (HUD + kawalan GTA disorok, `textdraws_process`); S11d: gambar model fon 5 dilukis ke tekstur RGBA 256 x 256 di sini (kamera RW sendiri, sebelum kamera utama + cermin + bayang frame ni). |
| 2 | `Code/Core/Main.cpp` | `Render2dStuff` (sebelum `CFont::RenderFontBuffer`) | `mc_samp_draw_2d();` | Lukis 2D SA-MP: teks status S0, nametag S3 (gaya B, `game_mobile/nametags_gta.cpp`), textdraw S11b (`game_mobile/textdraw_gta.cpp`, lepas nametag; S11c warna hover). |
| 3 | `Code/FrontEnd/MobileMenu.cpp` | `MainMenuScreen::Update` (hujung) | `if (mc_samp_start_direct(isPauseScreen)) StartGameScreen::OnNewGameCheck();` | Terus mula game dari menu utama, macam client lama. |
| 4 | `Code/FrontEnd/MobileMenu.cpp` | `MainMenuScreen::OnStartGame` (awal) | `if (mc_samp_block_start_game()) return;` | Start Game (menu jeda) tak boleh mula semula dunia SA-MP sebagai single player. |
| 5 | `Code/win/GameState.cpp` | `SaveGameForPause` (awal) | `if (mc_samp_block_save()) return false;` | Dunia SA-MP tak disimpan jadi simpanan jeda single player (client lama: RET). |
| 6 | `Code/Core/Init_overlay.cpp` | `CGame::InitialiseRenderWare` (sebelum `"mobile"`) | `mc_samp_load_texdb();` | Pangkalan tekstur `samp` (objek SA-MP), macam client lama. |
| 7 | `Code/Renderer/streaming.cpp` | `CStreaming::InitImageList` (hujung) | `mc_samp_add_img();` | Arkib `TEXDB\SAMP.IMG` + `SAMPCOL.IMG` (model + kolisi objek 0.3.7). |

Matikan single player (client lama `patches.cpp` `ApplyPatches_level0`, RET ikut simbol). Baris:
`if (mc_samp_sp_disabled(MC_SP_...)) return;` (`return false;` untuk fungsi `bool8`).

| # | Fail GTA (patch) | Fungsi | Enum |
|---|---|---|---|
| 8 | `Code/Clothes/clothes.cpp` | `CClothes::Init` | `MC_SP_CLOTHES_INIT` |
| 9 | `Code/Clothes/clothes.cpp` | `CClothes::RebuildPlayer` | `MC_SP_CLOTHES_REBUILD` |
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

Setiap fungsi single player yang dimatikan masuk log sekali: `[SAMP] single player dimatikan: CGangs::Initialise`.

Pintu data (had): satu baris `#include` header dari `mc/doors` (`units.py` beri salinan bertampal `-iquote mc/doors`).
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

S5b special action (13 Dis 2026), kedua-dua dalam `Code/Peds/Ped.cpp` (`mc/samp/game_mobile/special_gta.cpp`):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 27 | `Code/Peds/Ped.cpp` | `CPed::PreRenderAfterTest`, sebelum `UpdateRpHAnim()` | `mc_samp_ped_bones(this);` | Gari (`SPECIAL_ACTION_CUFFED`): tangan ke belakang. Putaran tulang bahu / lengan / tangan (nilai x / z client SA-MP 0.3.7-R5) ditulis ke keyframe tulang sebelum GTA kira matriks tulang, jadi pose kekal walau ped berjalan. Hanya ped dalam senarai gari (maks 16); lain-lain terus keluar. Client Android lama ada kod yang sama dalam `ProcessCuffAndCarry` tapi dikomen (offset RW), jadi dulu tangan tak ke belakang. SA-MP OFF: tiada ubah. |
| 28 | `Code/Peds/Ped.cpp` | `CPed::Render`, lepas jetpack pemain dilukis | `mc_samp_ped_render(this);` | Jetpack pemain lain: GTA cuma lukis jetpack bila `GetTaskJetPack()` (khas `CPlayerPed`); pemain lain ialah ped skrip, jadi jetpack task mereka dilukis di sini (`RenderJetPack`). Terus keluar bila tiada pemain lain berjetpack. SA-MP OFF: tiada ubah. |

S7b DisableRemoteVehicleCollisions (RPC 167, 14 Dis 2026; `mc/samp/game_mobile/vehicle_sync_gta.cpp`). Baris sama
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

S8a mod kenderaan + bengkel mod (15 Dis 2026; `mc/samp/game_mobile/vehicle_mods_gta.cpp`). SA-MP OFF: setiap fungsi
terus keluar, GTA asal tak berubah.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 33 | `Code/Control/script13.cpp` | `CRunningScript::ProcessCommands2500To2599`, `case COMMAND_SET_ALL_CARS_IN_AREA_VISIBLE` (09C6) | `mc_samp_script_event(this);` | Skrip SA-MP (`SAMP/script.img`: carmod1, kasino, payung terjun) guna 09C6 dengan 4 parameter (jenis, kenderaan, arg1, arg2); GTA asal kosong tanpa baca parameter = skrip baca parameter sebagai opcode (rosak). Pintu baca 4 parameter (`CollectParameters(4)`) dan hantar event bengkel mod (jenis 1-4) sebagai RPC 96: `OnVehiclePaintjob` / `OnVehicleMod` / `OnVehicleRespray` / `OnEnterExitModShop`. SA-MP PC (R5 `GameSetEventOpcode`) dan client lama hook pengendali opcode yang sama. |
| 34 | `Code/Control/script13.cpp` | sama, `case COMMAND_IS_AMBIENT_CRIME_ENABLED` (09D3) | `mc_samp_script_not_driver(this);` | SA-MP `PlayerDriverCustomOpcode` (R5 `GamePlayerDriverOpcode`): keputusan syarat BENAR bila pemain sendiri bukan pemandu. carmod1 "if not 09D3" = hanya pemandu mula bengkel. GTA asal kosong (keputusan syarat sebelum kekal = penumpang pun boleh). |
| 35 | `Code/ModelInfo/VehicleModelInfo.cpp` | `SetEditableMaterialsCB`, sebelum warna jadual ditulis ke bahan badan | `if (mc_samp_vehicle_colour(index, RpMaterialGetColor(pMat))) return pMat;` | Warna kenderaan 128-255 (palet tambahan SA-MP): jadual GTA `ms_vehicleColourTable[128]` sahaja, indeks 128+ baca memori lain = warna berubah ikut kenderaan lain (client lama 23 Okt). Pintu tulis warna palet SA-MP. SA-MP PC ganti jadual (256 warna); client lama tukar penunjuk GOT jadual. |
| 36 | `Code/Vehicles/Vehicle.cpp` | `CVehicle::UsesSiren`, baris pertama | `if (mc_samp_vehicle_siren(this)) return true;` | `addsiren` (`CreateVehicle` / `AddStaticVehicleEx`): kenderaan server dengan siren = siren macam kenderaan polis (bunyi audio + butang hon hidup / matikan, sync siren). Juga benar semasa kenderaan addsiren dibina (audio GTA baca `UsesSiren` dalam constructor). R5 hook `UsesSiren` sama; client lama juga. |

S9b peluru + rosak (17 Dis 2026; `mc/samp/game_mobile/combat_gta.cpp`). SA-MP OFF: setiap fungsi terus keluar, GTA
asal tak berubah. SA-MP PC dan client lama hook `CWeapon::FireInstantHit` + `CWeapon::ProcessLineOfSight` (peluru, main
semula tembakan pemain lain) dan `CPedDamageResponseCalculator::ComputeDamageResponse` (rosak). Kita tiada hook: S9b
lukis peluru pemain lain sendiri (jejak + kesan hentaman); S9e ganti dengan peluru GTA sebenar lewat pintu #40 (bawah).
Rosak kita lalu pintu #38 yang hantar TakeDamage.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 37 | `Code/Weapons/Weapon.cpp` | `CWeapon::DoBulletImpact`, baris pertama | `mc_samp_bullet(pEntity, pHitEntity, pShotOrigin, pShotTarget, pColPoint, nIncrementalHit, m_eWeaponType);` | Paket 206 (bullet sync): setiap tembakan peluru pemain sendiri (pistol, SMG, senapang, senapang patah, minigun, drive-by penumpang) sampai sini dengan entiti kena + titik kena. Pemain lain = jenis 1 (dalam kenderaan = jenis 2 kenderaan dia, macam SA-MP), kenderaan server = 2, lain = 0. Senapang patah: satu paket setiap das (pelet perantaraan dilangkau). Pemandu tak hantar (SA-MP). |
| 38 | `Code/Event/Events.cpp` | `CPedDamageResponseCalculator::ComputeDamageResponse`, lepas respons dimulakan (sebelum nyawa dikira) | `if (mc_samp_damage(pVictim, m_pInflictor, m_fRawDamage, m_eWeaponUsed, m_eHitZone)) return;` | RPC 115: semua rosak ped (peluru, tumbukan, letupan, api, kenderaan, jatuh) lalu sini. Kita mangsa = TakeDamage (rosak mentah x 0.33, penyerang = ped / pemandu pemain lain); kita cederakan pemain lain = GiveDamage. Pasukan sama (`SetPlayerTeam`) = return tanpa rosak (friendly fire). Nyawa ped pemain lain tak pernah ditolak game kita (nyawa = sync dia, mati = RPC 166). |
| 39 | `Code/Weapons/BulletInfo.cpp` | `CBulletInfo::Update`, lepas `CheckForShootingVehicleOccupant` | `mc_samp_sniper_bullet(pBullet->m_pEntBulletOwner, pHitEntity, &colPoint, pBullet->m_eBulletType);` | Sniper dengan teropong (`CWeapon::FireSniper`) guna peluru bergerak, bukan `DoBulletImpact`: 206 bila peluru pemain sendiri kena sesuatu (client lama: sniper dihantar hanya bila kena entiti). |

S9e peluru pemain lain (17 Dis 2026; `mc/samp/game_mobile/combat_gta.cpp`, `docs/SAMP_TERTINGGAL.md` A3 + A4). SA-MP PC
main semula 206 dengan `CWeapon::FireInstantHit` dari ped penembak, dan hook `CWorld::ProcessLineOfSight` tukar hujung
garis (titik kena x 2 - asal) supaya peluru lalu titik kena penembak. Kita: ped pemain lain tembak `FireInstantHit`
(CWeapon sementara, tiada kesan senjata), pintu #40 buat semula garis yang sama sebelum GTA guna (event tembakan,
pelet senapang patah, `DoBulletImpact`). GTA buat jejak, darah, kaca, tayar, rosak kenderaan; kena kita = pintu #38.
Server lag compensation mati: tembakan pemain lain (ikut animasi + kekunci) juga peluru GTA, garis ke titik bidik dia.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 40 | `Code/Weapons/Weapon.cpp` (fail sama dengan pintu #37) | `CWeapon::FireInstantHit`, lepas semua cabang garis tembakan (sebelum `CEventGunShot`) | `mc_samp_shot_line(pEntity, &vecShotOrigin, &vecShotVector, &colPoint, &pHitEntity);` | Tembakan pemain lain yang dimain jambatan sahaja (penembak = ped yang jambatan sedang tembak; tembakan lain dan SA-MP OFF tiada ubah). 206 dengan entiti: hujung garis = titik kena x 2 - asal; 206 tanpa entiti: lalu titik kena dunia dan tak boleh kena ped / kenderaan kita (macam SA-MP); lag compensation mati: ke titik bidik sejauh jarak senjata. `CWorld::ProcessLineOfSight` sebenar (abai ped / kenderaan penembak, termasuk tayar + penunggang), hujung + titik kena + entiti ditulis semula. |

S9f projektil + senjata kawasan pemain lain (17 Dis 2026; `mc/samp/game_mobile/projectile_gta.cpp`,
`docs/SAMP_TERTINGGAL.md` A5). Roket, bom tangan, molotov, satchel, api dibuat jambatan dengan fungsi GTA sendiri (tiada
pintu). Satu pintu untuk detonator: GTA `CWorld::UseDetonator` letupkan semua satchel di dunia (permainan seorang); dalam
SA-MP setiap pemain ada satchel sendiri.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 41 | `Code/Core/World.cpp` (fail sama dengan pintu #26) | `CWorld::UseDetonator`, sebelum `CProjectileInfo::RemoveDetonatorProjectiles()` | `if (mc_samp_detonate(pUser)) return;` | Satchel milik pengguna detonator sahaja meletup (letupan bom tangan GTA, pemilik = dia), untuk kita dan pemain lain (detonator dia lewat `UseDetonator(ped dia)`). Bom kenderaan jauh (`BombOnBoard` 3) sudah ikut pemilik dalam kod GTA di atas pintu. SA-MP OFF: 0, GTA asal. |

S11a jam HUD (18 Dis 2026; `mc/samp/game_mobile/world_gta.cpp`, teras `mc/samp/core/world.cpp`). SA-MP sorok jam HUD
sampai server `TogglePlayerClock(playerid, 1)` (R5 `CGame::EnableClock` kosongkan rentetan format jam GTA PC). GTA
mudah alih tulis jam terus dengan `sprintf(TempString, "%02d:%02d", ...)` dalam `CWidgetPlayerInfo` (tiada rentetan
global untuk dikosongkan), jadi satu pintu kosongkan teks tu. GameText, masa, cuaca, skrin lebar: fungsi GTA sendiri
ikut nama (tiada pintu).

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 42 | `Code/FrontEnd/WidgetPlayerInfo.cpp` (fail sama dengan pintu #24) | `CWidgetPlayerInfo::Draw` (jam HUD), lepas `sprintf(TempString, "%02d:%02d", ...)` | `mc_samp_clock_text(TempString);` | Jam HUD tersorok bila tersambung SA-MP dan server belum `TogglePlayerClock(playerid, 1)` (teks kosong = tiada dilukis, macam SA-MP asal). Tak tersambung / SA-MP OFF: jam GTA biasa. |

S12a objek server (18 Dis 2026; `mc/samp/game_mobile/object_gta.cpp`, teras `mc/samp/core/objects.cpp`). Cipta / letak
/ putar / buang / gerak objek = fungsi GTA ikut nama (badan arahan skrip CREATE_OBJECT, SET_OBJECT_ROTATION,
DELETE_OBJECT; tiada pintu). Satu pintu untuk had matriks (R5 patch "CPlaceable matrix array"):

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 43 | `Code/Core/Init_overlay.cpp` (fail sama dengan pintu #6) | `CGame::Init1`, lepas `CPlaceable::InitMatrixArray();` | `mc_samp_enlarge_matrices();` | Matriks CPlaceable 900 → 6000 macam R5. Bila habis, `CPlaceable::AllocateMatrix` ambil matriks entiti paling lama (entiti tu tinggal arah sahaja): objek server berputar jadi rata. SA-MP OFF: 900. |

S12c objek pada tulang pemain (18 Dis 2026; `mc/samp/game_mobile/player_object_gta.cpp`, teras
`mc/samp/core/player_objects.cpp`). SA-MP PC + client lama letak objek SetPlayerAttachedObject lepas tulang ped dikemas
kini (client lama ganti CWorld::ProcessPedsAfterPreRender); GTA sendiri letak CHandObject masa yang sama.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 44 | `Code/Core/World.cpp` (fail sama dengan pintu #26 + #41) | `CWorld::ProcessPedsAfterPreRender` (hujung, lepas gelung ped) | `mc_samp_peds_after_prerender();` | Objek tulang pemain diletak di matriks tulang frame ni (CRenderer::PreRender dah kemas kini tulang): tiada ketinggalan satu frame. SA-MP OFF: pulang terus. |

S12d bahan objek (18 Dis 2026; `mc/samp/game_mobile/material_gta.cpp`, teras `mc/samp/core/objects.cpp`). Client
lama hook CObject::Render (tukar tekstur / warna bahan setiap atomik, lukis, pulih). Kita: dua baris dalam fungsi sama.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 45 | `Code/Objects/Object.cpp` | `CObject::Render`, sebelum + selepas `CEntity::Render();` | `mc_samp_object_render_begin(this);` + `mc_samp_object_render_end(this);` | SetObjectMaterial (tekstur / warna) + warna objek tulang untuk objek server sahaja, dipulihkan selepas dilukis (geometri dikongsi semua salinan model). SA-MP OFF / tiada bahan: pulang terus. |

S12f RemoveBuildingForPlayer + jarak lukis + kamera tembus (19 Dis 2026; `mc/samp/game_mobile/building_gta.cpp` +
`object_gta.cpp`, teras `mc/samp/core/buildings.cpp` + `objects.cpp`). Client lama hook CEntity::Render (sorok entiti
peta), CRenderer::SetupEntityVisibility + CVisibilityPlugins::RenderEntity (tukar jarak model sementara). Kita: bendera
GTA sendiri (bIsVisible, bUsesCollision) ditulis hujung CGame::Process, dan satu baris jaga skop jarak lukis
(`MC_SAMP_DRAW_DISTANCE`, `mc_doors.h`: ditukar dari baris tu, dipulihkan bila fungsi pulang di mana-mana `return`).

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 46 | `Code/Core/Game.cpp` (fail sama dengan pintu #1) | `CGame::Process`, baris terakhir (lepas `CWaterLevel::PreRenderWater();`) | `mc_samp_after_game_process();` | Lepas `CStreaming::Update` muat IPL + `CPopulation` tukar dummy jadi objek, sebelum dunia dilukis: entiti peta baru yang padan RemoveBuilding disorok frame yang sama (tiada kelip), entiti disorok ditulis semula (GTA set semula dummy), salinan CObjectInfo kamera tembus dipasang semula. SA-MP OFF: pulang terus. |
| 47 | `Code/Core/Renderer.cpp` | `CRenderer::SetupEntityVisibility`, baris pertama | `MC_SAMP_DRAW_DISTANCE(pEntity);` | Objek server dengan jarak lukis CreateObject: jarak model ditukar semasa visibility objek ni sahaja (model dikongsi). Tiada objek berjarak / SA-MP OFF: satu semakan nombor sahaja. |
| 48 | `Code/RwStuff/VisibilityPlugins.cpp` | `CVisibilityPlugins::RenderEntity`, lepas `CEntity *pEntity = (CEntity *)pObj;` | `MC_SAMP_DRAW_DISTANCE(pEntity);` | Sama untuk alfa pudar (`CalculateFadingAtomicAlpha` baca jarak model masa dilukis). |

S13 editor objek (22 Dis 2026; `mc/samp/game_mobile/object_edit_gta.cpp`, teras `mc/samp/core/object_edit.cpp` +
`gizmo.cpp`). Client lama hook `AND_TouchEvent` (telan sentuhan sebelum GTA nampak) dan lukis pemegang dengan ImGui.
Kita: pemegang X / Y / Z dilukis dalam pas 2D GTA (pintu #2), dan satu baris dalam gelung sentuhan GTA sendiri.

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 49 | `Code/FrontEnd/TouchInterface.cpp` | `CTouchInterface::Clear`, awal gelung jari baru ditekan (setiap frame, setiap jari) | `if (mc_samp_touch(ndxTouch)) continue;` | Jari pada pemegang editor objek jadi milik SA-MP sampai diangkat: tiada widget GTA dapat sentuhan tu (kamera / kayu bedik tak bergerak), jari lain macam biasa. Ketikan mod pilih objek dibaca di sini juga (tak ditelan: seret tetap pusing kamera). SA-MP OFF / editor tutup: 0. |

S14 pickup + peta (22 Dis 2026; `mc/samp/game_mobile/pickup_gta.cpp` + `map_marker_gta.cpp`, teras
`mc/samp/core/pickups.cpp` + `map_markers.cpp`). SA-MP PC hook `CPickup::Update` (0x4579C6) dan matikan pickup dalam
rumah berperabot; client lama ganti `CPickups::Update` + hook `CRadar::SetCoordBlip` ("CODEWAY"). Checkpoint, checkpoint
lumba dan ikon peta tak perlu pintu (fungsi skrip GTA dipanggil dari pintu #1).

| # | Fail GTA (patch) | Fungsi / tempat | Baris ditambah | Sebab |
|---|---|---|---|---|
| 50 | `Code/Control/pickups.cpp` | `CPickup::Update`, sebelum `if (bPickedUp)` yang pertama | `if (bPickedUp) mc_samp_pickup_touched((int)(this - CPickups::aPickUps));` | Pemain sedang menyentuh pickup, sebelum GTA semak senjata / nyawa penuh (tempat hook SA-MP PC): RPC 131 OnPlayerPickUpPickup. Pickup yang bukan dari server diabai. |
| 51 | `Code/FrontEnd/MobileMenuMap.cpp` | `PlaceRedMarker`, lepas ikon penanda dipasang | `mc_samp_map_click(gMobileMenu.MAP_AREA_X, gMobileMenu.MAP_AREA_Y);` | Penanda destinasi diletak atas peta jeda: RPC 119 OnPlayerClickMap. Buang penanda = tiada RPC (macam PC). |
| 52 | `Code/Interiors/Interior.cpp` | `Interior_c::AddPickups`, baris pertama | `if (mc_samp_sp_disabled(MC_SP_INTERIOR_PICKUPS)) return;` | GTA letak duit / pistol / shotgun rawak dalam rumah berperabot (rumah yang server RP selalu guna): senjata percuma yang server tak tahu. SA-MP PC matikan panggilan ni juga. |
| 53 | `Code/Interiors/Interior.cpp` | `Interior_c::Exit`, sebelum `CPickups::RemovePickUpsInArea` | `if (!mc_samp_sp_disabled(MC_SP_INTERIOR_PICKUPS))` | Keluar dari rumah berperabot = GTA buang semua pickup dalam 50 m, termasuk pickup server (contoh pintu keluar rumah). SA-MP PC matikan `Interior_c::Exit` terus; kita langkau buang pickup sahaja, perabot tetap dibersihkan. |

Tak diikut dari client lama (dengan sebab):
- `CLoadingScreen::DisplayPCScreen` (RET): app lama tunjuk skrin muat Java sendiri; kita tiada, jadi skrin muat GTA kekal
  (kalau dimatikan, skrin hitam masa muat).
- Langkau pangkalan tekstur `cutscene`: tukar baris GTA, bukan tambah. Kekal dimuat (memori lebih sikit, tiada kesan).
- RET lain dalam `ApplyGlobalPatches` + `hooks.cpp` app lama (ped/kereta rawak, kereta kecemasan, kapal terbang, cheat,
  cutscene, `CPopulation::Initialise` + `CPlayerInfo::LoadPlayerSkin` arm64 "wtf crash x64"): bukan punca crash dalam
  build source kita (GTA asal main 100 saat dengan data sama, log 9 Dis 10:33) dan tukar perangai dunia. Dinilai bila
  fasa perlukan (dunia SA-MP tanpa ped/kereta rawak). Jangan RET `CPopulation::Initialise` bulat-bulat: kumpulan ped
  (`pedgrp.dat`) tak dimuat tapi `CStreaming` masih baca `CPopulation::m_PedGroups`.
- `CWorld::Players[1004]`: **tak perlu untuk S3** (13 Dis): pemain lain = ped skrip CCivilianPed, bukan CPlayerPed
  (`mc/samp/game_mobile/remote_gta.cpp`). Kaji semula di S5/S9 kalau aim/senjata pemain lain perlukan slot pemain.
- Kenderaan/radar/radio/peta dalam game: ikut fasa masing-masing (S6, S14, S17, M5; `docs/SAMP_FASA.md`).
