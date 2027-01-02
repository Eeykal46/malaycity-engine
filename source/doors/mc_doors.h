// C/C++, source/doors/mc_doors.h, semua platform.
// Fungsi yang pintu GTA panggil. Header ni di-force-include (-include) ke SALINAN fail GTA yang bertampal sahaja
// (platform/shared/cmake/units.py), jadi setiap pintu kekal satu baris tanpa #include tambahan. Definisi:
// source/samp/game_mobile/doors.cpp. Senarai pintu: source/doors/README.md.
// Bila SA-MP OFF (suis launcher), setiap fungsi tak buat apa-apa dan pulang 0: game jalan macam GTA asal.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

// Fungsi single player yang client SA-MP lama matikan (patches.cpp ApplyPatches_level0, RET ikut simbol).
enum McSampSp
{
    MC_SP_PEDGROUP_TASKS,     // CPedGroupDefaultTaskAllocatorRandom::AllocateDefaultTasks
    MC_SP_GLASS_INIT,         // CGlass::Init
    MC_SP_GARAGES_RESTART,    // CGarages::Init_AfterRestart
    MC_SP_GANGS_INIT,         // CGangs::Initialise
    MC_SP_HELI_INIT,          // CHeli::InitHelis
    MC_SP_IPL_PICKUP,         // CFileLoader::LoadPickup
    MC_SP_SKIDMARKS_UPDATE,   // CSkidmarks::Update
    MC_SP_SKIDMARKS_RENDER,   // CSkidmarks::Render
    MC_SP_WHEEL_DUST,         // SurfaceInfos_c::CreatesWheelDust
    MC_SP_WHEEL_SPRAY,        // SurfaceInfos_c::CreatesWheelSpray
    MC_SP_FX_WHEEL_DUST,      // Fx_c::AddWheelDust
    MC_SP_FX_WHEEL_SPRAY,     // Fx_c::AddWheelSpray
    MC_SP_INTERIOR_PICKUPS,   // Interior_c::AddPickups + buang pickup dalam Interior_c::Exit
    MC_SP_TRAFFIC,            // S14d CCarCtrl::GenerateRandomCars (trafik, keretapi rawak, kapal terbang, ambulans)
    MC_SP_CAR_GENERATORS,     // S14d CTheCarGenerators::Process (kereta parkir peta)
    MC_SP_ENTRYEXIT_PEDS,     // S14d CEntryExit::GenerateAmbientPeds (orang dalam kedai)
    MC_SP_INTERIOR_PEDS,      // S14d InteriorGroup_c::SetupPeds (orang dalam rumah / pejabat)
    MC_SP_PEDS,               // S14d CPopulation::AddToPopulation (pejalan kaki)
    MC_SP_ATTRACTOR_PEDS,     // S14d CPopulation::GeneratePedsAtAttractors (orang duduk / beratur)
    MC_SP_VEHICLE_FREEBIES,   // S14d CVehicle::SetDriver / RemoveDriver (shotgun polis, duit teksi, armor, kayu golf)
    MC_SP_HELP_TEXT,          // S14d CHud::SetHelpMessage (kotak bantuan GTA)
    MC_SP_HELP_STATS,         // S14d CHud::SetHelpMessageStatUpdate (stat naik / turun)
    MC_SP_WASTED_TEXT,        // S14d CPlayerInfo::KillPlayer (tulisan "Wasted")
    MC_SP_HUNGER,             // S14d CPlayerInfo::WorkOutEnergyFromHunger
    MC_SP_IDLE_ANIMS,         // S14d CTaskSimplePlayerOnFoot::PlayIdleAnimations
    MC_SP_AMBIENT_GUNFIRE,    // S14d CAEGlobalWeaponAudioEntity (bunyi tembakan jauh di Los Santos)
    MC_SP_CHEATS,             // S14d CCheat::DoCheats (cheat papan kekunci)
    MC_SP_RW_AFTER_DEATH,     // audit: CStreaming::DeleteRwObjectsAfterDeath (muat semula peta setiap kali mati)
    MC_SP_STEAL_OBJECTS,      // audit: CPlayerInfo::FindObjectToSteal (angkat TV / perabot dalam rumah)
    MC_SP_TRAFFIC_MODELS,     // CStreaming::Update (model kereta trafik, polis, geng dan orang jalan dimuat sendiri)
    MC_SP_COUNT
};

// CGame::Process, baris pertama: kerja SA-MP setiap frame dalam game.
void mc_samp_every_frame(void);

// Render2dStuff, sebelum CFont::RenderFontBuffer: lukis 2D SA-MP (teks status, nanti textdraw).
void mc_samp_draw_2d(void);

// MainMenuScreen::Update, hujung: 1 sekali sahaja bila SA-MP ON dan menu utama (bukan menu jeda) dibuka; pintu
// panggil StartGameScreen::OnNewGameCheck (terus mula game, macam client lama).
int mc_samp_start_direct(int pause_screen);

// MainMenuScreen::OnStartGame, baris pertama: 1 = halang (SA-MP ON dan game SA-MP dah mula).
int mc_samp_block_start_game(void);

// SaveGameForPause, baris pertama: 1 = jangan simpan dunia SA-MP sebagai simpanan single player.
int mc_samp_block_save(void);

// CGame::InitialiseRenderWare, sebelum pangkalan tekstur "mobile": muat pangkalan tekstur "samp".
void mc_samp_load_texdb(void);

// CStreaming::InitImageList, hujung: tambah TEXDB\SAMP.IMG dan TEXDB\SAMPCOL.IMG.
void mc_samp_add_img(void);

// CClothes::Init, CClothes::RebuildPlayer: skin 0 (CJ) dibina sekali dari fail baju (cj_gta.cpp). 0 = langkau; SA-MP OFF: 1
int mc_samp_cj_init(void);
int mc_samp_cj_build(void *player, int archive);

// Audit S0-S14 (22 Dis 2026):
int mc_samp_on(void);  // SA-MP ON: 1 (syarat ringkas dalam baris pintu)
// DoGameState, semasa bermain, lepas GTA tetapkan had 30 / 20 FPS: tunggu masa frame seterusnya ikut fpslimit (S20).
void mc_samp_frame_wait(int *max_fps);
// Pembetulan 60 FPS (game_mobile/frame_rate_gta.cpp): sebahagian fizik GTA mudah alih ditulis untuk 30 FPS dan tak didarab
// masa frame. Pulang masa frame / masa frame 30 FPS (60 FPS = 0.5, 30 FPS = 1); SA-MP OFF: 1.
float mc_samp_fps(void);
// 1 = frame ni tak memulakan satu perenggan 1/30 saat yang baru: perkara yang GTA kira ikut frame (umur serpihan, titik hujan) dilangkau, jadi
// kiraannya 30 sesaat pada semua FPS. SA-MP OFF: 0.
int mc_samp_extra_frame(void);
// Yang sama untuk peraturan yang mengambil nyawa atau kenderaan (tenggelam, terbakar, gas): 60 FPS dan ke bawah = GTA asal (0 sentiasa);
// lebih laju daripada 60 = 1 pada frame lebihan, jadi 90 dan 120 FPS sama macam 60.
int mc_samp_extra_frame60(void);
// Tolakan yang GTA beri setiap frame: masa frame / masa frame 60 FPS, paling banyak 1.
float mc_samp_fps60(void);
// CPlayerInfo::Process, kereta terbalik: 1 = dah cukup lama terbalik untuk terbakar (GTA mengira pemeriksaan setiap 32 frame). up = z atas kereta.
int mc_samp_upside_down_long(float up);
// Tambahan kepada laju rotor helikopter yang GTA naikkan setiap frame, supaya masa untuk terbang sama pada semua FPS (macam 60).
float mc_samp_rotor_step(int model);
// Rintangan pusingan pesawat dan helikopter: GTA kuasakan masa frame dua kali. resistance, turn dan speed = tiga paksi x, y, z.
void mc_samp_turn_resistance(float *resistance, const float *turn, const float *speed);
// Pancutan air: tambahan langkah masa supaya setiap titik bergerak sejauh 30 FPS (cincin tambah satu titik setiap frame).
float mc_samp_water_step(float time_step);
// 1 = kesan FX masih wujud (CAEFireAudioEntity::UpdateParameters pegang penunjuk FX yang mungkin sudah dibuang).
int mc_samp_fx_alive(void *fx_system);
// CCamera::Fade, baris pertama: 1 = jangan gelapkan skrin selepas spawn pertama (SA-MP PC tampal Fade jadi RET masa spawn).
// direction = FADE_OUT (0) / FADE_IN (1). Pudar masuk (skrin jadi terang) sentiasa dibenarkan: kalau tak, skrin yang gelap masa
// spawn pertama (server spawn pemain sebelum main.scm buka skrin, 0.5 saat) kekal hitam selama-lamanya.
int mc_samp_no_fade(int direction);
// CPlayerPed::ProcessAnimGroups, sebelum kumpulan gerak dibanding: tanpa UsePlayerPedAnims, pemain sendiri jalan ikut
// gaya skin dia (GTA asal: sentiasa gaya CJ). group = AssocGroupId * (game_mobile/player_gta.cpp).
void mc_samp_move_group(void *ped, void *group);
// CPlayerInfo::Process, lepas nyawa penuh dikira dari stat: mudah alih x 220 = 125, SA-MP (PC) 100 (bar HUD penuh pada
// 100, pickup hati + hidup semula beri 100). ped_max = float CPed::m_nMaxHealth, info_max = UInt8 CPlayerInfo.
void mc_samp_max_health(float *ped_max, unsigned char *info_max);
// CTrafficLights::LightForCars1 / LightForCars2 / LightForPeds, lepas masa kitaran dikira (0..16383): SA-MP ON = jam
// server (RPC 60), jadi semua pemain nampak lampu isyarat yang sama warna (game_mobile/world_gta.cpp).
unsigned int mc_samp_traffic_time(unsigned int cycle_time);
// CObject::PreRender, lepas kecerahan dari permukaan di bawah objek dikira: objek server guna kecerahan tempat pemain
// berdiri (peta server = banyak objek bertindih, setiap satu lain cerah = tompok gelap; game_mobile/object_gta.cpp).
void mc_samp_object_light(const void *object, float *light);
// CHud::DrawCrossHairs, lepas titik bidik orang ketiga dikira: skrin lebar buka sudut pandangan tapi titik bidik kekal
// kiraan 4:3 (crosshair lebih tinggi dari tempat peluru kena). game_mobile/combat_gta.cpp.
void mc_samp_crosshair(float *x, float *y);
// CEventGroup::Add, baris pertama: 1 = ped pemain lain tak ambil event AI ni (langgar, tembakan, bidik, api: gerak dia
// ikut sync client dia sahaja). Rosak, udara, air, skrip dibiar (game_mobile/remote_gta.cpp). Pemain sendiri: hanya "dilanggar orang"
// (dia tak tersadung bila pemain lain melanggarnya, macam SA-MP PC).
int mc_samp_block_event(const void *ped, int type, const void *event);

// Baris pertama fungsi single player (enum McSampSp): 1 = pulang terus (SA-MP ON).
int mc_samp_sp_disabled(int func_id);

// CPools::Initialise, hujung: SA-MP ON besarkan pool ColModel (10150 -> 50000) untuk kolisi objek SA-MP, dan (S12a)
// had lain macam R5: objek 3000, nod sektor, bangunan, dummy, kenderaan 710, ped 240, task, event.
void mc_samp_enlarge_pool(void);

// Audit S0-S14, had enjin (game_mobile/engine_limits_gta.cpp). SA-MP OFF: nilai GTA asal.
// CStreaming::Init2: memori streaming ikut RAM telefon (asal 50 MB); 1 = senarai entiti bermodel dibesarkan juga.
int mc_samp_streaming_limits(unsigned int *memory);
// CVehicleModelInfo::SetupCommonData: saiz pool VehicleStruct (asal 50; habis = crash masa model kenderaan ke-51).
int mc_samp_vehicle_structs(int gta_size);
// RenderQueue::RenderQueue: penimbal arahan lukis 1 MB -> 16 MB (ditulis tanpa semak had).
void mc_samp_render_queue(char **start, char **end);

// S12a CGame::Init1, lepas CPlaceable::InitMatrixArray: SA-MP ON matriks 900 -> 6000 (R5), objek server berputar.
void mc_samp_enlarge_matrices(void);

// S12c hujung CWorld::ProcessPedsAfterPreRender (lepas CRenderer::PreRender, tulang ped frame ni dah dikemas kini):
// objek SetPlayerAttachedObject diletak di tulang ped (client lama ProcessAttachedObjects).
void mc_samp_peds_after_prerender(void);

// CWorld::Process, selepas ProcessAttachedEntities (semua kenderaan + objek sudah di tempat baru frame ni, sebelum kamera):
// pemain yang berdiri atas kenderaan / objek yang bergerak diletak tepat di atasnya. Tempat yang sama dengan SA-MP PC.
void mc_samp_after_physics(void);

// S12d CObject::Render, sebelum + selepas CEntity::Render: bahan objek server (tekstur / warna) ditukar untuk objek
// ni sahaja lalu dipulihkan (geometri dikongsi model). object = CObject * (this).
void mc_samp_object_render_begin(void *object);
void mc_samp_object_render_end(void *object);
// Warna bahan objek server, semua jenis objek (material_gta.cpp). _rwOpenGLLightsSetMaterialProperties: cahaya bahan yang baru dikira (diffuse,
// ambient: RGBA). EmuShader: warna untuk shader tanpa cahaya berarah, geometri tanpa cahaya, lut sinar shader "camnormals".
void mc_samp_material_light(const void *material, unsigned flags, float *diffuse, float *ambient);
const float *mc_samp_material_tint(void);
int mc_samp_material_unlit(void);
void mc_samp_material_opacity(float *opacity, const float *ambient);

// S5 CWidgetPlayerInfo::DrawWanted, lepas baca tahap wanted GTA: SA-MP ON = bintang ikut SetPlayerWantedLevel server
// (paparan sahaja, polis GTA tak dipanggil, macam SA-MP PC), tiada bintang parol.
void mc_samp_wanted_display(int *level, int *parole);

// S11a CWidgetPlayerInfo, lepas sprintf jam HUD "%02d:%02d": SA-MP ON + jam SA-MP tersorok (lalai; TogglePlayerClock 0)
// = teks dikosongkan, jam tak dilukis (R5 CGame::EnableClock kosongkan rentetan format jam). Definisi:
// game_mobile/world_gta.cpp.
void mc_samp_clock_text(char *text);

// Bahagian HUD yang halaman web server sorok (source/malaycity/cef, setComponentVisible samp-cef). 1 = jangan lukis. Susunan sama dengan
// mcsamp::game::HudPart. Jam, bintang dan nama kawasan disorok lewat pintu dan pembolehubah yang sudah ada. Definisi: game_mobile/hud_parts_gta.cpp.
enum McHudPart
{
    MC_HUD_AMMO,
    MC_HUD_WEAPON,
    MC_HUD_HEALTH,
    MC_HUD_BREATH,
    MC_HUD_ARMOUR,
    MC_HUD_MONEY,
    MC_HUD_CLOCK,
    MC_HUD_WANTED,
    MC_HUD_VITAL_STATS,
    MC_HUD_RADAR,
    MC_HUD_RADIO,
    MC_HUD_CROSSHAIR,
    MC_HUD_AREA_NAME
};
int mc_samp_hud_hidden(int part);

// S5 pintu data graviti (mc_gravity.h): GRAVITY GTA dalam Physical.cpp + World.cpp. 0.008 = GTA asal; SA-MP ON tukar
// ikut InitGame / SetPlayerGravity (game_mobile/state_gta.cpp). Definisi: game_mobile/doors.cpp.
extern float mc_door_gravity;

// S5b CPed::PreRenderAfterTest, sebelum UpdateRpHAnim: ped bergari (SetPlayerSpecialAction CUFFED, pemain sendiri atau
// pemain lain) = tulang lengan diputar ke belakang sebelum matriks tulang dikira (game_mobile/special_gta.cpp).
void mc_samp_ped_bones(void *ped);

// CWorld::ProcessVerticalLine, baris pertama: 1 = semakan tanah yang kira bangunan kira objek juga (SA-MP PC, hook
// 0x5674E0): turun kenderaan, jatuh, bayang, lampu dan SetPlayerPosFindZ betul atas peta objek server. Kecuali panggilan
// BreakObject_c::Init (cari tanah di bawah objek pecah: akan jumpa objek tu sendiri) = mc_samp_ground_buildings_once
// sebelumnya. game_mobile/ground_gta.cpp.
int mc_samp_ground_objects(void);
void mc_samp_ground_buildings_once(void);
// CAutomobile / CTrailer::BreakTowLink, baris pertama: 1 = jangan putuskan. Treler yang ditarik kenderaan pemain lain cuma
// dilepas oleh pemandu dia / server (SA-MP PC); game kita sendiri tak boleh putuskan sebab sync lambat
// (game_mobile/vehicle_sync_gta.cpp).
int mc_samp_keep_tow(const void *trailer);

// CPad::GetAccelerate / CPad::GetBrake, baris pertama: 1 = kita memandu kenderaan server yang enjinnya mati, GTA dapat 0
// (SA-MP PC). Fungsi asal dipanggil sekali lagi dalam baris yang sama (butang skrin kekal) dan nilai sebenarnya disimpan
// oleh mc_samp_engine_pad (0 pecut, 1 brek) untuk sync (game_mobile/engine_gta.cpp).
int mc_samp_engine_off(void);
short mc_samp_engine_pad(int button, short value);
// CTrain::ProcessControl, sebelum semakan terkeluar landasan: laju landasan dihad 1.0 (SA-MP PC 0x6F8CF8).
float mc_samp_train_speed(float speed);

// S7b baris pertama ProcessEntityCollision CAutomobile / CBike / CMonsterTruck / CPhysical / CPed / CTrailer: 1 = tiada
// perlanggaran (DisableRemoteVehicleCollisions RPC 167 aktif dan kedua-dua kenderaan SA-MP ada pemandu, atau salah satu pemain
// hantu TogglePlayerGhostMode open.mp; game_mobile/vehicle_sync_gta.cpp).
int mc_samp_no_collision(void *entity, void *other);
// CWorld::ProcessLineOfSightSectorList, ped yang garis tu mungkin lalui: pemain lain yang sedang naik kenderaan atau menumpang
// kenderaan / objek tiada kolisi, tapi peluru mesti jumpa dia (macam penunggang motosikal GTA; game_mobile/combat_gta.cpp).
void mc_samp_line_meets(void *ped);
// CTaskSimpleFight, setiap ped yang mungkin kena tumbukan: 1 = pemain hantu, langkau (SA-MP PC: ped dia tiada kolisi, jadi GTA
// pun melangkaunya; game_mobile/combat_gta.cpp).
int mc_samp_no_melee(const void *ped);

// S8a CRunningScript::ProcessCommands2500To2599 opcode 09C6 (GTA kosong): event skrip SA-MP, 4 parameter dibaca (jenis,
// kenderaan, arg1, arg2); bengkel mod (jenis 1..4) -> RPC 96 (game_mobile/vehicle_mods_gta.cpp). SA-MP OFF: tiada ubah.
void mc_samp_script_event(void *script);

// S8a opcode 09D3 (GTA kosong): keputusan syarat = pemain sendiri BUKAN pemandu (carmod1: hanya pemandu mula bengkel).
void mc_samp_script_not_driver(void *script);

// S8a bengkel mod dengan skrip telefon: SAMP/script.img di hosting ialah skrip GTA telefon (tiada 09C6 / 09D3), jadi arahan GTA
// yang carmod1 buat di tempat SA-MP menyisip 09C6 memberitahu perkara yang sama. Skrip lain, SA-MP OFF: tiada kesan, pulangkan 1.
enum
{
    MC_SHOP_DRIVER,    // IS_CHAR_IN_ANY_CAR: 0 = pemain bukan pemandu, bengkel tak bermula
    MC_SHOP_INSIDE,    // SET_AREA_VISIBLE: 1 Transfender, 2 Loco Low Co, 3 Wheel Arch Angels, 0 keluar
    MC_SHOP_PAINTJOB,  // GIVE_VEHICLE_PAINTJOB
    MC_SHOP_BOUGHT,    // BUY_ITEM
    MC_SHOP_CONTROL,   // SET_PLAYER_CONTROL: 0 = lawatan bermula, 1 = pemain memandu semula, warna akhir kereta dihantar
};
int mc_samp_mod_shop(void *script, int what, int value);

// S8a SetEditableMaterialsCB: warna kenderaan 128-255 (palet SA-MP) ditulis ke rgba (RwRGBA); 1 = sudah ditulis.
int mc_samp_vehicle_colour(int index, void *rgba);

// S8a CVehicle::UsesSiren, baris pertama: 1 = kenderaan server addsiren (siren macam kenderaan polis).
int mc_samp_vehicle_siren(const void *vehicle);

// S9b CWeapon::ProcessLineOfSight, lepas garis peluru diuji: penembak, mula + hujung garis, titik kena, entiti kena (NULL =
// tiada), jenis senjata. Garis utama tembakan pemain sendiri disimpan untuk paket 206 (game_mobile/combat_gta.cpp): SA-MP PC
// melaporkan hasil garis ni, sebelum GTA menukar kereta jadi orang di dalamnya dan sebelum jarak senjata. SA-MP OFF: tiada ubah.
void mc_samp_shot_tested(const void *shooter, const void *start, const void *end, const void *colpoint, void *hit, int weapon);

// CWeapon::FireSniper: berapa kali ganda laju peluru sniper. SA-MP PC (lag compensation hidup) 50 dan peluru diuji terus,
// jadi sniper kena serta-merta; GTA asal 400 m sesaat. SA-MP OFF / bukan pemain sendiri: 1.
float mc_samp_sniper_speed(const void *shooter);

// S9b CPedDamageResponseCalculator::ComputeDamageResponse, lepas respons dimulakan (belum kira nyawa): mangsa,
// penyerang, rosak mentah, senjata, bahagian ped -> RPC 115 Give / TakeDamage + friendly fire. 1 = return (tiada rosak:
// pasukan sama, atau ped pemain lain yang nyawanya milik client dia).
int mc_samp_damage(void *victim, const void *inflictor, float raw, int weapon, int piece);

// S9b CBulletInfo::Update, peluru kena sesuatu (sebelum CheckForShootingVehicleOccupant): peluru sniper teropong pemain
// sendiri (pemilik, entiti kena, mula garis, titik kena, jenis senjata) -> paket 206.
void mc_samp_sniper_bullet(void *owner, void *hit, const void *start, void *colpoint, int weapon);

// S9e CWeapon::FireInstantHit, lepas garis tembakan utama (sebelum event tembakan + pelet): penembak, asal garis,
// hujung garis (CVector, boleh ditukar), titik kena, entiti kena (CEntity *, boleh ditukar). Tembakan pemain sendiri: paket 206
// dihantar di sini (satu setiap tembakan, senapang patah pun; tiada yang ditukar). Peluru pemain lain yang dimain semula
// (206 / lag compensation mati): garis dibuat semula macam hook lagcomp SA-MP PC. SA-MP OFF: tiada ubah.
void mc_samp_shot_line(void *shooter, void *origin, void *end, void *colpoint, void *hit);

// S9f CWorld::UseDetonator, sebelum CProjectileInfo::RemoveDetonatorProjectiles (pengguna detonator). GTA letupkan SEMUA
// satchel (pemain seorang); SA-MP ON: satchel pengguna ni sahaja meletup, 1 = GTA tak letupkan yang lain. SA-MP OFF: 0.
int mc_samp_detonate(void *user);

// S12f CGame::Process, baris terakhir (lepas CStreaming::Update muat IPL + CPopulation tukar dummy, sebelum dunia
// dilukis): RemoveBuildingForPlayer sorok entiti peta baru + tulis semula yang disorok; kamera tembus objek server
// dipasang semula (game_mobile/building_gta.cpp + object_gta.cpp). SA-MP OFF: pulang terus.
void mc_samp_after_game_process(void);

// S13 CTouchInterface::Clear, awal gelung jari baru ditekan (setiap frame, setiap jari): 1 = jari ni milik editor objek
// SA-MP (pemegang X / Y / Z), GTA langkau: tiada widget dapat sentuhan tu sampai jari diangkat (kamera / kayu bedik tak
// bergerak). game_mobile/object_edit_gta.cpp. SA-MP OFF / editor tutup: 0.
int mc_samp_touch(int finger);

// Layout ikut skrin (23 Dis 2026) CTouchInterface::LoadFromFile, setiap baris susun atur lalai GTA (data/TouchDefault*.cfg):
// position = nama "WIDGET_POSITION_...", place = x, y, separuh lebar, separuh tinggi (skrin maya 640 x 448). Butang tindakan di
// tepi kiri / kanan digerakkan keluar dari takuk / pulau dinamik / kamera lubang (game_mobile/touch_layout_gta.cpp). Skrin tanpa
// takuk (tablet, PC, telefon lama) dan SA-MP OFF: tiada ubah.
void mc_samp_fit_button(const char *position, float *place);

// S14a CPickup::Update, sebaik GTA dapati pemain menyentuh pickup (sebelum semakan senjata / nyawa penuh, tempat hook
// SA-MP PC): index = slot CPickups::aPickUps -> RPC 131 OnPlayerPickUpPickup (game_mobile/pickup_gta.cpp).
void mc_samp_pickup_touched(int index);

// Audit CColourSet::CColourSet(Time, Weather), baris pertama: cuaca server 23..255 (luar jadual GTA) = 1, set warna diisi
// macam memori SA-MP PC (game_mobile/weather_gta.cpp). Cuaca GTA 0..22 / SA-MP OFF: 0. CWeather::Update, lepas jadual
// angin dibaca: angin cuaca luar jadual = 0.
int mc_samp_weather_colours(void *set, int time, int weather);
void mc_samp_weather_wind(int old_type, int new_type, float *old_wind, float *new_wind);

// Audit kenderaan + badan pemain lain (23 Dis 2026). SA-MP PC: ped pemain lain = CPlayerPed, kenderaan dia STATUS_PLAYER.
// Ped kita CCivilianPed dan kenderaan dia STATUS_PLAYER_PLAYBACKFROMBUFFER, jadi peraturan GTA "pemain sahaja" dibetulkan
// di sini.
// MC_SAMP_STATUS(kenderaan, mod): status ditukar dari baris ni sampai fungsi pulang (game_mobile/remote_driver_gta.cpp).
enum
{
    MC_STATUS_SOUND,  // CAEVehicleAudioEntity::Service: STATUS_PHYSICS (PC sama), bunyi enjin heli / kapal terbang dia
    MC_STATUS_HORN,   // ProcessVehicleSirenAlarmHorn: ada pemandu = STATUS_PLAYER, tiada = STATUS_ABANDONED (PC sama)
    MC_STATUS_FIRE,   // CAutomobile::ProcessCarOnFireAndExplode: STATUS_PLAYER, tiada letupan rawak heli yang terbakar
    MC_STATUS_ROTOR,  // CHeli::ProcessFlyingCarStuff: STATUS_PLAYER, kipas + bilah + angin + habuk heli dia
    MC_STATUS_WATER,  // CAutomobile::ProcessBuoyancy: STATUS_PLAYER, Vortex dia terapung (GTA: status pemain sahaja)
    MC_STATUS_TYRES,  // CAutomobile::ProcessCarWheelPair + bahagian tayar CBike::ProcessControl: STATUS_PLAYER, cengkaman tayar dia sama macam di skrinnya
    MC_STATUS_WAKE    // CBoat::AddWakePoint: STATUS_PLAYER, buih di belakang bot dia sepanjang di skrinnya (31 titik; bot lain 15)
};
int mc_samp_status_begin(void *vehicle, int mode, int *set);  // pulang status lama, -1 = tak ditukar
void mc_samp_status_end(void *vehicle, int set, int old);
// CAutomobile / CBike::ProcessControl, lepas nBrakesOn dikosongkan: 1 = pemandu lain memecut dan membrek serentak semasa berhenti (butang
// tayar telefon, W + S di PC), tayar pemacunya berpusing di tempat. Pemain sendiri: ProcessControlInputs GTA menetapkannya selepas ni.
int mc_samp_burnout(const void *vehicle);
// Fungsi khas kenderaan (24 Dis 2026; game_mobile/remote_driver_gta.cpp + engine_gta.cpp).
// CAutomobile::ProcessControl, sebelum "switch (GetModelIndex())": 1 = bahagian bergerak kenderaan pemain lain (rampa
// Packer, garpu forklift ...) baru digerakkan ikut kekunci sync dia; GTA jangan sentuh, laju sentuhannya kekal.
int mc_samp_moving_part(void *vehicle);
// CPad::GetCarGunUpDown: model yang ada butang bahagian bergerak. Andromada = Packer (GTA mudah alih tak beri dia butang).
unsigned int mc_samp_part_button(unsigned int model);
// CHeli::ProcessControl: 1 = lampu suluh Police Maverick pemain lain hidup (KEY_CROUCH dia).
int mc_samp_searchlight(void *heli);
// CPlane::ProcessControlInputs: roda pendaratan ditukar sekarang? automatic = jawapan GTA (naik sendiri 30 m atas tanah).
// Kekunci 2 macam PC; sekali ditekan, pemain kawal sendiri sampai dia keluar.
int mc_samp_landing_gear(void *plane, int automatic);
// Dalam baris pintu MC_STATUS_FIRE: 1 = heli / kapal terbang dia yang terbakar baru terhempas (GTA: status pemain sahaja).
int mc_samp_aircraft_crashed(void *vehicle, int in_air);
// 1 = ped pemain lain (game_mobile/remote_gta.cpp): animasi stereng, dilukis dalam kereta dari jauh, tiada goyang ikut radio.
int mc_samp_remote_ped(const void *ped);
// S9h (turret_gta.cpp): butang tembak SWAT ditekan, dengan atau tanpa senjata di tangan
int mc_samp_swat_water(void);
int mc_samp_is_player(const void *ped);  // CPed::IsPlayer atau ped pemain lain (CPed::KillPedWithCar)
// CPed::SetMoveAnim (game_mobile/remote_legs_gta.cpp): 1 = kaki ped pemain lain sudah diuruskan, macam pemain GTA (campuran jalan dan
// lari, langkah mula, menggelongsor berhenti, pecut); 0 = ped biasa
int mc_samp_legs(void *ped);
// CPed::KillPedWithCar, baris pertama: 1 = kenderaan tu perlahan (<= 0.1 ke arah dia): pemain tak terjatuh (GTA pemain).
int mc_samp_run_over_skip(const void *ped, const void *vehicle);
// CTaskComplexEnterCar: laju kereta yang masih boleh dirampas. Ped biasa 18 km/h, pemain GTA 36 km/h: pemain lain = pemain. Dulu ped dia
// terlepas pintu dan jatuh di sini sedangkan dia menarik pemandunya keluar di telefon dia. Selagi paketnya berkata dia memegang pintu tu:
// tiada had (ped di sini lewat sesaat, dan kereta tu sudah lebih laju; remote_door_gta.cpp).
float mc_samp_drag_speed(const void *ped, float anybody, float player);
// CVehicle::CanPedOpenLocks, baris pertama: pemain lain di pintu kereta. Kunci di telefon dia yang menentukan, bukan di sini: server boleh
// mengunci kereta bagi sesetengah pemain sahaja (SetVehicleParamsForPlayer, remote_door_gta.cpp).
int mc_samp_door_opens(const void *ped, const void *vehicle);
// CTaskSimpleCarDrive::ProcessPed: 1 = pemain lain memandu dengan pintunya terbuka: tangannya tak di stereng (pemain GTA; remote_door_gta.cpp).
int mc_samp_open_door_driver(const void *ped);
// CEventDamage::ComputeDamageAnim: 1 = animasi kena tembak pemain lain masih dalam selang 1.5 s / 2.5 s (GTA pemain).
int mc_samp_hit_anim_wait(const void *ped, int weapon);

// Audit bahagian 11 (game_mobile/remote_body_gta.cpp). MC_SAMP_AS_PLAYER(ped): dari baris ni sampai fungsi pulang (atau
// MC_SAMP_AS_PLAYER_END) ped pemain lain = pemain bagi GTA: CPed::IsPlayer benar, CPlayerPedData sementara. Hanya dalam
// fungsi yang tak baca pad (GetPadFromPlayer = skrin sentuh KITA). begin pulang jenis ped lama, -1 = bukan ped pemain lain.
int mc_samp_as_player_begin(void *ped);
void mc_samp_as_player_end(void *ped, int old_type);
// CTaskComplexInAirAndLand: 1 = pemain lain yang mendarat sambil berlari (pemain: ANIM_STD_JUMP_LAND).
int mc_samp_remote_running(const void *ped);
// CTaskSimpleSwim::ProcessPed, lepas kawalan AI: gaya renang pemain lain ikut kedudukan sync (menyelam, condong, panjat
// keluar). 1 = dia di dalam air.
int mc_samp_swim(void *ped, void *task);

// S14c PlaceRedMarker, lepas penanda destinasi peta GTA dicipta: titik peta -> RPC 119 OnPlayerClickMap
// (game_mobile/map_marker_gta.cpp).
void mc_samp_map_click(float x, float y);

// S15a CRadar::DrawRadarGangOverlay (radar dalam game + peta menu jeda), baris pertama: zon geng server dilukis di sini.
// 1 = SA-MP ON, kawasan perang geng GTA tak dilukis. Definisi: game_mobile/gang_zone_gta.cpp.
int mc_samp_gang_zones(void);

// S16 kamera (game_mobile/spectate_gta.cpp). CCamera::Process, baris pertama (tempat hook SA-MP PC): kamera diletak di
// objek yang diikut (AttachCameraToObject); penonton: butang GTA dibaca, seretan skrin boleh pusing kamera.
void mc_samp_camera_process(void);
// CCam::Process_FollowPed_SA lewat MC_SAMP_FOLLOW_PED(ped): 1 = ped pemain lain yang ditonton (GTA hanya ikut ped jenis
// pemain), kenderaan yang dia duduki tak menghalang kamera sampai fungsi pulang.
int mc_samp_follow_ped_begin(void *entity);
void mc_samp_follow_ped_end(void);

// S17a bunyi (game_mobile/sound_gta.cpp). CAEWeatherAudioEntity::UpdateParameters, baris pertama lewat
// MC_SAMP_WEATHER_SOUND(): PlayerPlaySound 1 = kawasan GTA jadi interior sampai fungsi pulang (angin + bunyi bandar pudar).
int mc_samp_weather_sound_begin(void);
void mc_samp_weather_sound_end(int area);
// CAEPoliceScannerAudioEntity::AddAudioEvent, sebelum dialog dimainkan: PlayCrimeReport server = 5 perkataan "suspect last
// seen" (tScannerSlot) ikut kenderaan suspek, bukan pemain sendiri. Laporan GTA sendiri: tiada apa-apa.
void mc_samp_crime_suspect(void *last_seen, const short *type_sounds, const short *colour_sounds,
                           const unsigned char *coloured_types);

// S12f jarak lukis objek server (CreateObject DrawDistance, client lama UJI42): baris pertama
// CRenderer::SetupEntityVisibility + CVisibilityPlugins::RenderEntity lewat MC_SAMP_DRAW_DISTANCE(entiti) di bawah.
// begin: objek server berjarak = jarak model disimpan dalam *saved + ditukar, pulang model (lain NULL); end: dipulihkan.
// mc_samp_draw_distance_objects = bilangan objek berjarak (0 = pintu tak panggil langsung). Definisi:
// game_mobile/object_gta.cpp.
extern int mc_samp_draw_distance_objects;
void *mc_samp_draw_distance_begin(void *entity, float *saved);
void mc_samp_draw_distance_end(void *model, float saved);

// CCutsceneMgr::LoadCutsceneData_preload, GTA offline: 1 = fail cutscene cerita (gambar + suara) ada dalam data. 0 = jangan minta suara
// (kod asal tunggu tanpa henti atau crash). Bukan SA-MP: hidup sentiasa. Definisi: platform/shared/files/mc_files.cpp.
int mc_cutscene_files(void);

// CLoadingScreen: skrin muat MALAYCITY ganti gambar muat GTA. Bukan SA-MP: hidup sentiasa. Definisi: platform/shared/loading/mc_loading.cpp
// (platform/shared/include/mc_loading.h). progress 1 = GTA tak perlu lukis; own 1 = GTA lukis hitam sahaja; end = dunia siap dimuat.
int mc_loading_progress(float percent, const unsigned short *step);
int mc_loading_own(void);
void mc_loading_end(void);

// 1 = pemain guna papan kekunci + tetikus PC (bukan gamepad): kawalan macam GTA SA PC, source/controls. Bukan SA-MP: hidup sentiasa.
// Telefon: 0 semasa kompil, jadi setiap pintu "if (mc_keyboard_pad()) ..." hilang.
#ifdef MC_PC_CONTROLS
int mc_keyboard_pad(void);
#else
#define mc_keyboard_pad() 0
#endif

#ifdef __cplusplus
}

#include "../controls/pc_controls.h"
#include "../graphics/smooth_edges.h"
#include "../graphics/window_size.h"

struct McSampWeatherSound
{
    int area;
    McSampWeatherSound() : area(mc_samp_weather_sound_begin()) {}
    ~McSampWeatherSound() { mc_samp_weather_sound_end(area); }
};
#define MC_SAMP_WEATHER_SOUND() McSampWeatherSound mc_samp_weather_sound

// Satu baris pintu #47 / #48: jarak model ditukar dari baris ni sampai fungsi pulang (semua laluan return).
struct McSampDrawDistance
{
    void *model;
    float saved;
    explicit McSampDrawDistance(void *entity) : model(0), saved(0.0f)
    {
        if (mc_samp_draw_distance_objects)
            model = mc_samp_draw_distance_begin(entity, &saved);
    }
    ~McSampDrawDistance()
    {
        if (model)
            mc_samp_draw_distance_end(model, saved);
    }
};
#define MC_SAMP_DRAW_DISTANCE(entity) McSampDrawDistance mc_samp_draw_distance_guard(entity)

struct McSampStatus
{
    void *vehicle;
    int set, old;
    McSampStatus(void *v, int mode) : vehicle(v), set(0), old(mc_samp_status_begin(v, mode, &set)) {}
    void end()
    {
        if (old >= 0)
            mc_samp_status_end(vehicle, set, old);
        old = -1;
    }
    ~McSampStatus() { end(); }
};
#define MC_SAMP_STATUS(vehicle, mode) McSampStatus mc_samp_status_guard(vehicle, mode)

struct McSampFollowPed
{
    int ok;
    explicit McSampFollowPed(void *entity) : ok(mc_samp_follow_ped_begin(entity)) {}
    ~McSampFollowPed()
    {
        if (ok)
            mc_samp_follow_ped_end();
    }
};
// Satu baris sebelum "if (!IsPlayer()) return;": ped pemain lain yang ditonton melangkau baris tu
#define MC_SAMP_FOLLOW_PED(entity) McSampFollowPed mc_samp_follow_guard(entity); if (!mc_samp_follow_guard.ok)

struct McSampAsPlayer
{
    void *ped;
    int old;
    explicit McSampAsPlayer(void *p) : ped(p), old(p ? mc_samp_as_player_begin(p) : -1) {}
    void end()
    {
        if (old >= 0)
            mc_samp_as_player_end(ped, old);
        old = -1;
    }
    ~McSampAsPlayer() { end(); }
};
#define MC_SAMP_AS_PLAYER(ped) McSampAsPlayer mc_samp_as_player_guard(ped)
#define MC_SAMP_AS_PLAYER_END() mc_samp_as_player_guard.end()

// CPlayerInfo::Process, ada kenderaan yang boleh dinaiki dalam 10 m: GTA mudah alih menghentikan tugas pemain SETIAP frame, sebelum membaca
// butang naiknya (GTA PC membaca kekuncinya dahulu). Jadi tangan yang server angkat (SetPlayerSpecialAction 10) turun semula selepas satu frame
// berdekatan kereta. Sekarang ia turun hanya bila butang naik betul-betul ditekan.
#define MC_SAMP_MAY_LOWER_HANDS(task, pressed) (!mc_samp_on() || (task)->GetTaskType() != CTaskTypes::TASK_SIMPLE_HANDS_UP || (pressed))
#endif
