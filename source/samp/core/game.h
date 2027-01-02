// C++, source/samp/core/game.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Jambatan teras SA-MP -> game untuk pemain sendiri dan kamera (fasa S2). Teras (source/samp/core, tiada kod GTA) panggil
// fungsi di sini; source/samp/game_mobile/player_gta.cpp tulis untuk GTA mudah alih (panggil GTA ikut nama, tiada hook),
// tools/net_test/fake_game.cpp untuk ujian CI tanpa GTA. Thread game sahaja. Semua fungsi selamat bila ped
// pemain belum wujud (tiada apa-apa / nilai neutral).
#pragma once

#include <cstdint>

namespace mcsamp
{
// PLAYER_SPAWN_INFO 0.3.7 (RPC 128 jawapan, RPC 68): pasukan, skin, kedudukan + sudut (darjah), 3 senjata + peluru.
struct SpawnInfo
{
    uint8_t team = 255;
    int32_t skin = 0;
    uint8_t unknown = 0;  // bait tak diketahui dalam protokol (open.mp Unknown1)
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float angle = 0.0f;
    int32_t weapons[3] = {-1, -1, -1};
    int32_t ammo[3] = {0, 0, 0};
};

// S3: data on-foot (paket 207) satu pemain. Format sama ONFOOT_SYNC_DATA 0.3.7 (client lama localplayer.h):
// quaternion w x y z, health/armour bait, senjata 6 bit + 2 bit kekunci tambahan.
struct OnFoot
{
    uint16_t lr = 0, ud = 0, keys = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float qw = 1.0f, qx = 0.0f, qy = 0.0f, qz = 0.0f;
    uint8_t health = 0, armour = 0;
    uint8_t weapon = 0;
    uint8_t special_action = 0;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    float sx = 0.0f, sy = 0.0f, sz = 0.0f;
    uint16_t surf_id = 0;
    uint32_t animation = 0;
    // pemain sendiri sahaja, tak masuk paket: sedang cangkung / sedang naik kenderaan (keys.cpp: KEY_CROUCH), kekunci
    // terus dari papan kekunci PC (KEY_CROUCH = kekunci C sebenar)
    bool ducking = false, entering = false, keyboard = false;
};

// S3: pemain lain masuk strim (RPC 32 PlayerStreamIn)
struct RemoteInfo
{
    uint16_t id = 0;
    int32_t skin = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float angle = 0.0f;
    uint32_t color = 0;  // RGBA
    uint8_t team = 255;
    uint8_t fighting_style = 4;
};

// S9b: peluru (paket 206 BULLET_SYNC 0.3.7, 40 bait selepas ID). Jenis kena 0 tiada / 1 pemain / 2 kenderaan / 3 objek /
// 4 objek pemain, id 0xFFFF bila tiada. Asal = mula garis peluru (sinar kamera bila membidik), kena = titik kena dunia.
// Offset pemain + kenderaan + objek: lag compensation 1 = titik kena dalam paksi entiti tu (pusingannya dikira), 2 = titik
// kena - kedudukan entiti (paksi dunia); jenis 0 = titik kena dunia, atau 0 kalau peluru tak kena apa-apa.
struct Bullet
{
    uint8_t type = 0;
    uint16_t id = 0xFFFF;
    float origin[3] = {0.0f, 0.0f, 0.0f};
    float hit[3] = {0.0f, 0.0f, 0.0f};
    float offset[3] = {0.0f, 0.0f, 0.0f};
    uint8_t weapon = 0;
};

namespace game
{
// --- keadaan ---
bool ped_exists();           // ped pemain sudah dicipta (main.scm SA-MP)
bool ped_dead();          // health <= 0 atau sedang mati / dah mati (client lama CPlayerPed::IsDead)
bool ped_dying();   // GTA masih jalankan aliran mati (animasi mati, "wasted", pudar): belum hidup semula
float ped_health();
uint8_t interior();       // kawasan dalaman sekarang (0 = dunia luar)
// S9a: sebab mati + pembunuh (client lama FindDeathReasonAndResponsiblePlayer penuh: ped pemain lain, atau pemandu
// kenderaan server pemain lain); killer 0xFFFF = tiada
uint8_t death_cause(uint16_t &killer);

// --- skrin muat (client lama CNetGame::ProcessLoadingScreen, bila tak tersambung) ---
bool loading_screen_begin();   // sekali: HUD sorok, interior 0, ped disimpan + dibekukan. false = ped belum ada
void loading_screen();        // setiap frame: kamera tetap atas Los Santos

// --- pemain sendiri ---
void class_selection();       // client lama HandleClassSelection: keadaan awal, health 100, tak boleh kawal, HUD sorok
bool spawn(const SpawnInfo &s, bool first);  // client lama CLocalPlayer::Spawn bahagian game
void set_position(float x, float y, float z);      // RPC 12
void set_position_find_z(float x, float y, float z);  // RPC 13: tanah di bawah (x, y, z) + 1.5
void angle(float degrees);                       // RPC 19
void skin(int32_t model);                       // RPC 153 + kelas + spawn (ditangguh bila dalam kenderaan / mati)
void interior(uint8_t id);                      // RPC 156
unsigned interior_orders();                     // berapa kali interior() di atas dipanggil
void set_controllable(bool enabled);                         // RPC 15
void health(float h);                           // RPC 14
void armour(float a);                           // RPC 66
void clear_weapons();                          // pilih kelas (client lama HandleClassSelectionOutcome)
void kill();                                   // health 0: GTA jalankan aliran mati
void play_sound(int id);                             // bunyi sekali di ped (pilih kelas: 1052 / 1053)

// --- kamera (RPC 157, 158, 162) ---
void camera_position(float x, float y, float z);
void camera_look_at(float x, float y, float z, uint8_t type);  // jenis 1 gerak, 2 potong
void camera_behind();

// Setiap frame bila tersambung: kerja tertangguh (skin selepas keluar kenderaan / hidup semula).
void process();

// ---- S3 jalan kaki + pemain lain
bool local_onfoot(OnFoot &d, bool dying = false);  // false = pemain tak berjalan kaki (dalam kenderaan, mati, belum ada). dying: juga semasa dia baru mati
// S4 /save /rs: kedudukan pemain sendiri atau kenderaan yang dinaiki, sudut darjah GTA (0 = utara, lawan jam)
struct Place
{
    float x = 0, y = 0, z = 0, heading = 0;
    int32_t model = 0;  // skin, atau model kenderaan
    bool vehicle = false;
    int32_t color1 = 0, color2 = 0;
};
bool local_place(Place &p);  // false = ped belum ada
int32_t money();
bool remote_create(const RemoteInfo &r);          // ped pemain lain (boneka, tanpa CPad)
void remote_destroy(uint16_t id);
void remote_onfoot(uint16_t id, const OnFoot &d);  // sync terbaru; gerak dibuat dalam remote_process
void remote_skin(uint16_t id, int32_t skin);
void remote_color(uint16_t id, uint32_t rgba);     // warna blip radar
void remote_marker(uint16_t id, bool show, float x, float y, float z, uint32_t rgba);  // blip pemain luar strim
void remote_process();                             // setiap frame: gerak ped pemain lain ke kedudukan sync

// ---- S5a keadaan pemain dari server. who: LocalPed = pemain sendiri, 0..1003 = pemain lain dalam strim.
constexpr int32_t LocalPed = -1;
void give_money(int32_t amount);                // RPC 18 / 20: wang pemain sendiri (COMMAND_ADD_SCORE)
void drunk_visuals(int32_t amount);            // RPC 35: kesan mabuk GTA 0..250 (SET_PLAYER_DRUNKENNESS)
void drunk_hud(bool hidden);                   // tahap mabuk > 5000: HUD + radar GTA disorok (bila bertukar)
void hud_off(bool off);                        // F7 (chat tersembunyi) dan F10 SA-MP PC: sama, di atas keadaan lain
void gravity(float g);                          // RPC 146 + InitGame: graviti dunia (GTA asal 0.008)
void velocity(float x, float y, float z);       // RPC 90: laju pemain sendiri (unit GTA setiap frame 50 fps)
// Audit: memandu mabuk, dipanggil setiap 200 ms bila tahap > 2000: kenderaan yang dipandu dapat pusingan kecil rawak
// (PC 0.012, strong = tahap >= 5000: 0.015).
void drunk_steering(bool strong);
void weapon_skill(int32_t type, uint16_t level);  // RPC 34: skil senjata pemain sendiri (jenis 0..10, 0..1000)
void fighting_style(int32_t who, uint8_t style);  // RPC 89 + StreamIn: 4 5 6 7 15 16
// RPC 86 ApplyAnimation: pustaka + nama (GTA simpan 16 + 24 aksara), delta, loop, lock x/y, freeze, masa ms
struct Animation
{
    char lib[16] = {};
    char name[24] = {};
    float delta = 4.1f;
    bool loop = false, lock_x = false, lock_y = false, freeze = false;
    int32_t time = 0;
};
enum class AnimResult
{
    Played,   // task animasi diberi
    Loading,  // pustaka sedang dimuat (diminta): cuba lagi frame seterusnya
    Invalid,  // pustaka / nama tiada dalam GTA, atau ped tiada
};
AnimResult animation(int32_t who, const Animation &a);
void clear_animation(int32_t who);             // RPC 87: hentikan animasi + task (pemain sendiri: macam CPed::Teleport)

// ---- S5b special action (RPC 88 + bait aksi khas sync 207) dan animasi ikut sync. Nombor = SA-MP 0.3.7
// (open.mp SpecialAction_*). Logik (bila mula / henti, susunan lapor, tari, minum) dalam teras special_action.cpp;
// jambatan buat kerja GTA sahaja.
namespace special
{
constexpr uint8_t None = 0, Duck = 1, Jetpack = 2, EnterVehicle = 3, ExitVehicle = 4, Dance1 = 5, Dance4 = 8,
                  HandsUp = 10, Cellphone = 11, Sitting = 12, StopCellphone = 13, Beer = 20, Cigar = 21, Wine = 22,
                  Sprunk = 23, Cuffed = 24, Carry = 25, Pissing = 68;
}
// Keadaan GTA sebenar ped (pemain sendiri atau pemain lain): Duck, Jetpack, HandsUp (task GTA), Cellphone, Pissing,
// Beer/Cigar/Wine/Sprunk (objek jenis tu di tangan), Cuffed, Carry (tanda jambatan), EnterVehicle/ExitVehicle (task
// GTA masuk/keluar kenderaan; kenderaan SA-MP = S6).
bool special_has(int32_t who, uint8_t action);
// Mula / henti satu aksi pada ped. Jetpack, HandsUp, Cellphone, Pissing, Beer..Sprunk (objek di tangan, ganti objek
// lain), Cuffed, Carry; Duck untuk pemain lain sahaja (pemain sendiri tunduk sendiri). false = tak boleh sekarang (ped
// tiada, dalam kenderaan, model belum dimuat).
bool special_start(int32_t who, uint8_t action);
void special_stop(int32_t who, uint8_t action);
bool special_waits(uint16_t id);  // telefonnya sendiri menangguhkan angkat tangan dan telefon: dia di udara, mendarat, memanjat atau terbaring
// Setiap frame bila tersambung: had pemain sendiri bila bergari / angkat barang (tak boleh pecut, lompat, tumbuk,
// pegang senjata), objek yang dibuang dipadam selepas 3 s.
void special_process();
bool ped_female(int32_t who);                // stat ped perempuan (tari + minum guna animasi perempuan)
bool ped_in_vehicle(int32_t who);
bool animation_playing(int32_t who);         // task animasi bernama (ApplyAnimation / tari / minum) sedang jalan
bool animation_held(int32_t who, const char *name);  // animasi nama ni masih pada ped (task dah habis pun, freeze)
void animation_stop(int32_t who);            // hentikan task animasi bernama sahaja (aksi lain kekal)
// Kayu bedik + kekunci pecut pemain sendiri (gerak tari). lr/ud: -128..128 (kiri / depan negatif).
void local_stick(int16_t &lr, int16_t &ud, bool &sprint);
// Butang tumbuk GTA baru ditekan (KEY_FIRE SA-MP PC): minum / hisap bila pegang botol / rokok.
bool local_attack_pressed();
// Papan kekunci PC dan gamepad: butang yang baru ditekan, kerja yang sama dengan butang skrin mcui. Sekali setiap frame
struct KeyEdges
{
    bool stop = false;       // F / ENTER: henti aksi khas
    bool passenger = false;  // G berjalan kaki: naik kenderaan terdekat sebagai penumpang
    bool drive_by = false;   // H / CAPS LOCK dalam kenderaan: penumpang mula / henti menembak
};
void key_edges(KeyEdges &p);
// "~k~~PED_FIREWEAPON~" dalam teks server: nama kekunci pemain, macam SA-MP PC. NULL = telefon, gamepad, atau kawalan tanpa kekunci
const char *control_key(const char *control);
// Menu server (S18b) dengan papan kekunci PC dan gamepad, macam menu skrip GTA PC: sekali setiap frame selagi menu nampak. Kekunci
// yang sudah ditekan sebelum menu keluar tak dikira.
struct MenuKeys
{
    int move = 0;       // -1 atas, 1 bawah (W / S, anak panah, kayu kiri, D-pad), diulang setiap 0.15 saat selagi ditahan
    bool pick = false;  // SPACE (dalam kenderaan W), A
    bool exit = false;  // F / ENTER, Y
};
void menu_keys(MenuKeys &k);
enum class MenuSound
{
    Move,
    Pick,
    Exit,
};
void menu_sound(MenuSound s);
// Animasi pemain sendiri untuk sync 207 (u16 ID + u16 bendera, diisi teras dari jadual anim_names).
struct NetAnim
{
    bool named = false;  // task animasi bernama: lib + name + parameter
    char lib[16] = {}, name[24] = {};
    float delta = 4.0f;
    bool loop = false, lock_x = false, lock_y = false, freeze = false;
    int32_t time = 0;
    uint32_t native_key = 0;  // bukan task bernama: kunci nama animasi utama GTA (CKeyGen), 0 = tiada
};
bool local_animation(NetAnim &a);         // false = ped tiada / tiada animasi
uint32_t anim_key(const char *name);       // kunci nama animasi GTA (CKeyGen::GetUppercaseKey) untuk jadual ID

// ---- S5c aim + senjata. Nombor senjata SA-MP 0..46 = eWeaponType GTA. RPC 21 ResetPlayerWeapons = clear_weapons().
// RPC 22: model dimuat, senjata ditambah + dipegang. Peluru negatif: ditolak daripada senjata yang dah ada (paling kurang 0)
void give_weapon(int32_t type, int32_t ammo);
void armed_weapon(int32_t type);               // RPC 67: pegang senjata yang sudah ada (0 = tangan kosong)
void weapon_ammo(int32_t type, int32_t ammo);  // RPC 145: jumlah peluru senjata tu (CPed::SetAmmo)
// Aim pemain sendiri untuk paket 203 (client lama SendAimSyncData: kamera aktif, m_fLookPitch, FOV, aspek).
struct Aim
{
    uint8_t cam_mode = 0;            // mod kamera GTA aktif: 53 bidik, 7 sniper, 8 roket, 46 kamera, 4 ikut ped...
    float fx = 0.0f, fy = 0.0f, fz = 0.0f;  // arah depan kamera
    float px = 0.0f, py = 0.0f, pz = 0.0f;  // kedudukan kamera
    float aim_z = 0.0f;              // pitch pandangan (CPlayerPedData::m_fLookPitch)
    float zoom = 0.0f;               // (FOV - 35) / 35, dihad 0..1 oleh teras
    float aspect = 0.0f;             // nisbah aspek skrin (lebar / tinggi)
    uint8_t weapon_state = 0;        // SA-MP WEAPONSTATE: 0 tiada peluru, 1 peluru terakhir, 2 lebih, 3 isi semula
};
bool local_aim(Aim &a);              // false = ped tiada
bool local_aiming();                 // bidik (kunci sasaran / bebas / kamera orang pertama) atau sedang tembak
struct WeaponSlots
{
    uint8_t type[13] = {};
    uint32_t ammo[13] = {};
};
bool local_weapons(WeaponSlots &w);  // 13 slot senjata GTA = slot SA-MP
int32_t local_target();              // id pemain lain yang dikunci sasaran (lock-on), -1 tiada
// Pemain lain: senjata di tangan (model dimuat; skil 0..1000 jadi POOR / STD / PRO GTA, dual pistol bila PRO)
void remote_weapon(uint16_t id, uint8_t type, uint16_t skill);
// keadaan senjata dia dari aim 203 (2 bit atas zum, client PC / lama): 3 = baru mula isi semula, 2 = lebih sebutir dalam
// klip, 1 / 0 = tinggal itu. Ped dia berhenti menembak dan main animasi + bunyi isi semula; klip dikira setiap tembakan
void remote_weapon_state(uint16_t id, uint8_t state);
// Pemain lain setiap frame: bidik ke titik (has_point false = arah hadapan ped), firing = kilat + bunyi + asap +
// kelongsong (tiada peluru / damage: S9 bullet sync)
void remote_aim(uint16_t id, bool aiming, bool has_point, float x, float y, float z, bool firing);

// ---- S6a kenderaan: wujud (StreamIn 164 / Out 165), RPC kenderaan, pemain sendiri dalam kenderaan
// RPC 164 (open.mp StreamInVehicle = client lama NEW_VEHICLE). id = id kenderaan SA-MP (1..1999).
struct VehicleSpawn
{
    uint16_t id = 0;
    int32_t model = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f, angle = 0.0f;  // sudut darjah
    uint8_t color1 = 0xFF, color2 = 0xFF;              // 0xFF = warna asal GTA (rawak carcols)
    float health = 1000.0f;
    uint8_t interior = 0;
    bool siren = false;  // S8a addsiren: siren macam kenderaan polis (pintu #36 CVehicle::UsesSiren)
};
// Cipta kenderaan GTA (macam client lama CREATE_CAR + sudut + tangki / hidraulik / tayar + pintu tak berkunci).
// Warna dipasang teras selepas dicipta (S8a vehicle_mods.cpp). false = model tak boleh dimuat / bukan kenderaan.
// Lokomotif 537 / 538 + trem 449 = keretapi (S8e, bahagian S8e di bawah); gerabak tak dicipta di sini.
bool vehicle_create(const VehicleSpawn &v);
// Buang kenderaan (penumpang + pemandu dikeluarkan dulu macam RemoveEveryoneFromVehicle client lama)
void vehicle_destroy(uint16_t id);
void vehicle_position(uint16_t id, float x, float y, float z);  // RPC 159
void vehicle_zangle(uint16_t id, float angle);                  // RPC 160, darjah
void vehicle_health(uint16_t id, float health);                 // RPC 147
// RPC 91 SetVehicleVelocity: kenderaan yang pemain sendiri naiki; type 0 = laju gerak, 1 = laju pusing
void local_vehicle_velocity(uint8_t type, float x, float y, float z);
// RPC 70: masuk terus (tiada animasi) ke kerusi; 0 = pemandu, 1.. = penumpang. false = tak boleh (kerusi penuh / tiada)
bool put_in_vehicle(uint16_t id, uint8_t seat);
void remove_from_vehicle();  // RPC 71: keluar dengan animasi (TASK_LEAVE_ANY_CAR)

struct LocalVehicle
{
    bool in_vehicle = false;       // ped duduk dalam kenderaan
    bool driver = false;
    uint16_t id = 0xFFFF;          // kenderaan SA-MP (0xFFFF = bukan kenderaan server)
    uint8_t seat = 0;              // 0 pemandu, 1.. penumpang (kerusi SA-MP)
    bool entering = false;         // task masuk kenderaan aktif
    uint16_t enter_id = 0xFFFF;
    bool enter_passenger = false;
    bool exiting = false;          // task keluar kenderaan aktif
};
bool local_vehicle(LocalVehicle &v);

// Sync pemandu 200 (client lama INCAR_SYNC_DATA tanpa id kenderaan)
struct InCar
{
    uint16_t lr = 0, ud = 0, keys = 0;
    float qw = 1.0f, qx = 0.0f, qy = 0.0f, qz = 0.0f;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    float car_health = 1000.0f;
    uint8_t health = 0, armour = 0, weapon = 0;
    uint8_t siren = 0, landing_gear = 0;   // gear: 1 = naik (pesawat)
    float lean = 0.0f;  // condong motosikal / basikal, laju landasan keretapi S8e (medan "train speed" R5), atau
                        // S9i Hydra: bit u32 sudut muncung (bukan nombor float; disalin dengan memcpy), atau sudut meriam Rhino,
                        // lori bomba dan SWAT (turret_gta.cpp; client kita sahaja)
};
bool local_incar(InCar &d);

// Sync penumpang 211 (client lama PASSENGER_SYNC_DATA tanpa id kenderaan + kerusi)
struct Passenger
{
    uint8_t weapon = 0, health = 0, armour = 0;
    uint16_t lr = 0, ud = 0, keys = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
bool local_passenger(Passenger &d);

// ---- S6b pemain lain dalam kenderaan. Logik (bila masuk / keluar, ikut client R5 CRemotePlayer) dalam teras
// vehicles.cpp; jambatan buat kerja GTA sahaja.
struct RemoteSeat
{
    bool in_vehicle = false;       // ped duduk dalam kenderaan
    uint16_t vehicle = 0xFFFF;     // kenderaan SA-MP (0xFFFF = bukan kenderaan server)
    uint8_t seat = 0;              // 0 pemandu, 1.. penumpang
    bool entering = false;         // task masuk kenderaan aktif (RPC 26)
    uint16_t enter_vehicle = 0xFFFF;
    bool far_away = false;         // masih berjalan ke pintunya, beberapa meter lagi
    bool exiting = false;          // task keluar kenderaan aktif (RPC 154)
};
bool remote_seat(uint16_t id, RemoteSeat &s);  // false = ped pemain ni tiada
// Masuk terus tanpa animasi (client lama put_actor_in_car / put_actor_in_car2): keluar kenderaan / kerusi lama dulu.
// false = tak boleh (kerusi tiada / diduduki orang lain, kenderaan tiada).
bool remote_put_in_vehicle(uint16_t id, uint16_t vehicle, uint8_t seat);
// Keluar terus (R5 RemoveFromVehicleAndPutAt): di tempat dia sekarang (sync 207), nullptr = di sebelah kiri kenderaan
void remote_remove_from_vehicle(uint16_t id, const OnFoot *at = nullptr);
// RPC 26: task masuk (jalan ke pintu + animasi buka pintu, duduk). false = tak boleh (dalam kenderaan, tiada)
bool remote_enter_vehicle(uint16_t id, uint16_t vehicle, bool passenger);
void remote_exit_vehicle(uint16_t id);  // RPC 154: task keluar dengan animasi (TASK_LEAVE_ANY_CAR)
bool remote_jump_out(uint16_t id, bool fast = false);  // kenderaan masih bergerak: ped dia melompat keluar sekarang. false = tak perlu / sudah melompat. fast: hanya bila lajunya membuat GTA melompat (bukan membrek dahulu)
// Sync 200 pemain lain (pemandu): kenderaan ikut sync dalam remote_process (client R5: laju + pembetulan kedudukan bila
// paket sampai, putaran dilicinkan setiap frame, pedal / stereng dari kekunci), nyawa kenderaan + ped, siren, hon.
void remote_incar(uint16_t id, uint16_t vehicle, const InCar &d);
void remote_passenger(uint16_t id, const Passenger &d);  // sync 211: nyawa + perisai ped penumpang

// S8d drive-by penumpang (client lama 22 Okt: TASK_DRIVE_BY lewat GivePedScriptedTask, task TASK_SIMPLE_GANG_DRIVEBY,
// henti = MakeAbortable segera)
bool local_driveby();        // pemain sendiri dalam drive-by (task aktif)
bool local_driveby_armed();  // senjata di tangan boleh drive-by: peluru terus (task GTA menolak yang lain) dan masih ada peluru
bool local_driveby_start();  // penumpang: mula drive-by (sasaran ikut kamera + butang tembak GTA)
void local_driveby_stop();
void local_driveby_ended();  // task drive-by baru tamat, apa-apa sebab: keluar dari mod bidik
// pemain lain: drive-by (sync 211 bit 6) ke titik aim 203 (has_point), kesan tembakan bila firing (kekunci FIRE 211)
void remote_driveby(uint16_t id, bool want, bool has_point, float x, float y, float z, bool firing);

// ---- S6c naik sebagai penumpang (kekunci G SA-MP PC; butang sentuh pilihan user nombor 2, 31 Dis 2026). Logik (kenderaan mana,
// bila butang nampak) dalam teras passenger_button.cpp; jambatan baca GTA + beri task naik sahaja.
// Jarak ped sendiri ke kenderaan yang boleh dinaiki sekarang (m). < 0 = kenderaan / ped tiada, atau tak boleh dinaiki:
// meletup, terbalik (kecuali motosikal), kawasan dalaman lain, kenderaan kawalan jauh (RC), tiada kerusi langsung.
float vehicle_enter_distance(uint16_t id);
bool vehicle_passenger_seats(uint16_t id, uint8_t &seats, uint8_t &free_seats);  // false = macam vehicle_enter_distance < 0
// Tempat butang penumpang: [0] x / lebar skrin, [1] y / tinggi skrin, [2] jejari / lebar skrin. Sebelah butang kereta GTA dan sama
// besar, ikut ke mana pun butang tu dialih. false = tiada butang sentuh sekarang (PC, papan kekunci, gamepad).
bool passenger_button_place(float place[3]);
// Client R5 CPlayerPed::EnterVehicle penumpang: TASK_ENTER_CAR_AS_PASSENGER 3000 ms kerusi mana-mana, lari ke pintu (masa tamat =
// duduk terus macam SA-MP); payung terjun = tangan kosong. RPC 26 dihantar teras bila task bermula (vehicles_local_process).
// false = tak boleh (kenderaan / ped tiada, ped dalam kenderaan, tiada kerusi penumpang).
bool local_enter_as_passenger(uint16_t id);

// ---- S7a keadaan kenderaan dari server (RPC 24 / 161 / 106 / 123 / 65), kerosakan, kebal, mati. Logik (bila, mod
// enjin manual, hantar RPC 106 / 136) dalam teras vehicle_state.cpp; jambatan ubah kenderaan GTA sahaja.
// Kerosakan format SA-MP (open.mp SetVehicleDamageStatus): panels = 7 panel x 4 bit (CDamageManager m_Panels),
// doors = 4 pintu x 8 bit (bonet, but, depan kiri, depan kanan: 0 elok, 1 terbuka berayun, 2 kemek, 3 kemek +
// berayun, 4 tercabut), lights = 4 lampu x 2 bit, tyres = bit 3 depan kiri, 2 belakang kiri, 1 depan kanan,
// 0 belakang kanan (motosikal: bit 1 depan, 0 belakang). Panel / pintu / lampu: kereta biasa sahaja (macam SA-MP).
// Panel 2 dan 3 (belakang kiri / kanan, tak dipakai GTA) membawa status pintu belakang kiri / kanan (0..4 macam doors).
struct VehicleDamage
{
    uint32_t panels = 0, doors = 0;
    uint8_t lights = 0, tyres = 0;
};
bool vehicle_damage(uint16_t id, VehicleDamage &d);            // false = tiada / bukan kereta atau motosikal
void vehicle_set_damage(uint16_t id, const VehicleDamage &d, bool arrives);  // kurang rosak = Fix dulu (client lama UpdateDamageStatus); arrives: baru masuk strim, serpihan tak terbang
void vehicle_lock(uint16_t id, bool locked);                   // pintu berkunci (CARLOCK_LOCKED) / tak
// 0 bonet, 1 but, 2 depan kiri, 3 depan kanan, 4 belakang kiri, 5 belakang kanan (OPEN_CAR_DOOR_A_BIT 0 / 100 %)
void vehicle_door(uint16_t id, uint8_t door, bool open);
void vehicle_window(uint16_t id, uint8_t window, bool open);  // 0 depan kiri, 1 depan kanan, 2 belakang kiri, 3 belakang kanan
void vehicle_alarm(uint16_t id, bool on);                     // penggera berbunyi 20 s (client lama SetAlarmState 20000)
void vehicle_siren(uint16_t id, bool on);
void vehicle_objective(uint16_t id, bool on);  // anak panah + blip radar objektif (warna SA-MP 1006)
// Audit S0-S14: titik kecil di radar untuk kenderaan kosong berdekatan (R5 CVehicle::ProcessMarkers, warna SA-MP 1004)
bool vehicle_empty_near(uint16_t id);     // tiada pemandu / penumpang, tak ditarik, dalam 200 m dari pemain
bool vehicle_dot(uint16_t id, bool on);   // false = radar hampir penuh, cuba lagi nanti
// Setiap frame (client R5 CVehiclePool::Process): enjin / lampu ikut params server. engine / lights: -1 belum ditetap,
// 0 mati, 1 hidup. manual = InitGame ManualVehicleEngineAndLights.
void vehicle_engine_lights(uint16_t id, int8_t engine, int8_t lights, bool manual);
void vehicle_proofs(uint16_t id, bool invulnerable);  // R5 SetInvulnerable: tak dipandu kita = kebal + tayar tak pecah
// Kenderaan tanpa pemandu dibekukan selagi tanah di bawahnya belum dimuat / lebih 200 m (SA-MP PC), kalau tidak jatuh
// tembus peta (ground_gta.cpp)
void vehicle_ground(uint16_t id);
int vehicle_dead(uint16_t id);  // 0 elok, 1 musnah (nyawa 0 / meletup), 2 tenggelam (bukan bot, dalam 200 m pemain)
void vehicle_plate(uint16_t id, const char *text);     // nombor plat (teras: huruf besar, tanpa kod warna, 8 aksara)
void vehicle_interior(uint16_t id, uint8_t interior);  // LinkVehicleToInterior (SetAreaCode)

// ---- S7b kenderaan tanpa pemandu (sync 209), treler (RPC 148 / 149, sync 210, treler dalam sync 200),
// DisableRemoteVehicleCollisions (RPC 167). Logik (siapa hantar, bila, had kadar) dalam teras vehicle_sync.cpp.
// Laju = unit GTA setiap frame 50 fps (macam sync 200).
struct Unoccupied
{
    float rx = 1.0f, ry = 0.0f, rz = 0.0f;  // paksi kanan matriks (SA-MP "roll")
    float fx = 0.0f, fy = 1.0f, fz = 0.0f;  // paksi hadapan (SA-MP "direction")
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;  // laju pusing
    float health = 1000.0f;
};
struct UnoccupiedState
{
    bool driver = false;     // ada pemandu (sesiapa)
    bool towed = false;      // sedang ditarik kenderaan lain (treler / kereta ditunda)
    bool tow_driven = false; // ... dan penariknya ada pemandu
    bool moving = false;     // laju bukan sifar (GTA: kenderaan pegun = laju tepat 0)
    float distance = -1.0f;  // jarak ped pemain sendiri ke kenderaan (-1 = ped tiada)
    Unoccupied d;
};
bool vehicle_unoccupied(uint16_t id, UnoccupiedState &s);  // false = kenderaan tiada
// Sync 209 pemain lain (client R5 StoreUnoccupiedSyncData): putaran dari paksi, kedudukan lompat bila > 6 m mendatar /
// 3 m menegak, kalau tak laju sync + tolakan 0.06 ke kedudukan sync, laju pusing sync. Paksi sudah unit + ortogonal.
void vehicle_unoccupied_apply(uint16_t id, const Unoccupied &d);
// Setiap frame: kenderaan yang sudah berhenti di telefon penghantarnya dibawa ke tempat tu. true = sudah sampai / tak perlu
bool vehicle_settle(uint16_t id, float x, float y, float z, float heading);
float remote_distance(uint16_t player, float x, float y, float z);  // ped pemain lain ke titik, -1 = ped tiada

struct TrailerSync
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float qw = 1.0f, qx = 0.0f, qy = 0.0f, qz = 0.0f;
    float vx = 0.0f, vy = 0.0f, vz = 0.0f;
    float tx = 0.0f, ty = 0.0f, tz = 0.0f;
};
uint16_t vehicle_trailer(uint16_t cab);  // treler kenderaan server yang ditarik kenderaan ni, 0xFFFF = tiada
// ATTACH_TRAILER_TO_CAB (CVehicle::SetTowLink, treler dialih ke penyambung). false = GTA tolak (contoh treler sedang
// dipandu / jenis tak boleh ditarik). Treler yang sedang ditarik kenderaan lain dilepas dulu.
bool vehicle_attach_trailer(uint16_t cab, uint16_t trailer);
void vehicle_detach_trailer(uint16_t cab);  // DETACH_TRAILER_FROM_CAB (BreakTowLink)
bool vehicle_trailer_sync(uint16_t trailer, TrailerSync &d);  // data treler untuk sync 210 (false = tiada)
// Sync 210 pemain lain (client R5 StoreTrailerFullSyncData): putaran sync, kedudukan lompat bila > 6 m / 3 m, kalau tak
// laju sync + tolakan 0.025, laju pusing sync.
void vehicle_trailer_apply(uint16_t trailer, const TrailerSync &d);
// RPC 167: true = kenderaan yang sama-sama ada pemandu tak berlanggar (SA-MP PC: ProcessEntityCollision pulang 0;
// di sini pintu mc_samp_no_collision dalam ProcessEntityCollision kereta / motosikal / trak raksasa / CPhysical)
void vehicle_collisions(bool remote_off);

// ---- S8a mod kenderaan: komponen, paintjob, warna 0-255, siren (addsiren), bengkel mod. Logik (bila, komponen sah,
// RPC 96 / 57, warna dikekalkan) dalam teras vehicle_mods.cpp; jambatan ubah kenderaan GTA sahaja. Komponen + paintjob:
// kereta (CAutomobile) sahaja macam R5, bukan motosikal / trak raksasa / quad / treler / heli / kapal terbang / bot.
// Warna 128-255 (palet tambahan SA-MP) dilukis lewat pintu #35 (jadual GTA 128 warna sahaja).
bool vehicle_add_component(uint16_t id, uint16_t component);  // model komponen dimuat dulu; false = bukan kereta / gagal
void vehicle_remove_component(uint16_t id, uint16_t component);
void vehicle_paintjob(uint16_t id, uint8_t paintjob);          // 0..2 paintjob, 3 = buang (kereta sahaja)
void vehicle_colours(uint16_t id, uint8_t c1, uint8_t c2);     // warna utama + kedua (ditulis bila lain sahaja)
bool vehicle_get_colours(uint16_t id, uint8_t &c1, uint8_t &c2);
// Setiap frame: kalau server mengeluarkan dia dari kereta semasa di dalam bengkel mod, skrip bengkel ditamatkan dan kawalan,
// kamera, peta, kereta dipulangkan. frozen = TogglePlayerControllable(0) sedang berkuat kuasa. Kembali: kenderaan lawatan yang
// baru ditamatkan, 0xFFFF = tiada.
uint16_t mod_shop_process(bool frozen);

// ---- S8c surfing: pemain sendiri berdiri atas kenderaan SA-MP yang bergerak (client lama CLocalPlayer::ProcessSurfing +
// UpdateSurfing, client R5 ProcessSurfing / ApplySurfingPhysics). Logik (bila mula / henti, syarat pemandu, offset
// dikekal) dalam teras surfing.cpp; jambatan buat kerja GTA sahaja. Offset = kedudukan ped dalam ruang kenderaan (x
// kanan, y hadapan, z atas). Pemain lain menumpang: remote_onfoot bawa surf_id + sx sy sz, jambatan letak ped di
// matriks kenderaan x offset (client lama CRemotePlayer::ProcessSurfing).
struct SurfProbe
{
    uint16_t vehicle = 0;  // kenderaan SA-MP di bawah ped (garis turun 2 m), 0 = tiada / bukan kenderaan SA-MP
    bool has_driver = false;
    int32_t model = 0;
    float distance = 0.0f;  // m, tengah kenderaan ke ped
    uint16_t object = 0xFFFF;  // S12b: objek server di bawah ped (bila bukan kenderaan), 0xFFFF = tiada
    bool standing = false;     // kaki ped memijak sesuatu (GTA bIsStanding), bukan sedang jatuh / melompat
};
// false = ped tiada / tak berjalan kaki / sedang naik atau keluar kenderaan (R5: task naik / keluar = henti surfing)
bool local_surf_probe(SurfProbe &s);
// S12b: id = id surf sync (1..1999 kenderaan, 2000 + id objek server untuk objek)
bool local_surf_offset(uint16_t vehicle, float &x, float &y, float &z);  // false = kenderaan / objek / ped tiada
// kunci ped pada kenderaan: kedudukan = matriks kenderaan x offset, laju + pusing z ikut kenderaan (SA-MP PC). false =
// kenderaan / ped tiada atau task naik / keluar kenderaan
bool local_surf_lock(uint16_t vehicle, float x, float y, float z);

// ---- S8e keretapi (client R5: CVehicle::CVehicle cabang keretapi + gerabak, CVehiclePool::ProcessWaitingList /
// ScrWorldVehicleAdd / ScrWorldVehicleRemove, CRemotePlayer::UpdateTrain, CLocalPlayer::EnterVehicle kamera keretapi,
// hook task keluar keretapi). Logik (id gerabak, bila kamera, keluar tanpa RPC 154) dalam teras vehicles.cpp; jambatan
// buat kerja GTA sahaja. Keretapi GTA tak boleh diletak macam kereta: kedudukan + putaran dikira setiap frame dari jarak
// atas landasan (CTrain::ProcessControl).
// vehicle_create() juga cipta keretapi: 538 (Brown Streak, jenis keretapi GTA 5 = 3 gerabak 570), 537 (Freight, jenis 3
// = 3 gerabak 569), 449 (trem, jenis 9, tiada gerabak) = arahan skrip CREATE_MISSION_TRAIN di nod landasan terdekat,
// arah = sudut > 180, pemandu AI yang GTA letak dibuang. vehicle_destroy() lokomotif / trem = seluruh keretapi dibuang
// (DELETE_MISSION_TRAIN, penumpang semua bahagian dikeluarkan dulu), gerabak seorang = DELETE_CAR.
// vehicle_position() lokomotif = letak atas landasan (SET_MISSION_TRAIN_COORDINATES); gerabak / sudut diabaikan.
// local_incar(): laju landasan (CTrain::LinearSpeed) dalam medan lean untuk 537 / 538 / 449 + pecut / brek dari pad.
// remote_incar() keretapi: laju landasan sync dikekal, > 10 m = letak semula atas landasan (R5 UpdateTrain).
// Gerabak di belakang bahagian keretapi `ahead` (CTrain pLinkedToBackward) diberi id SA-MP `carriage` (client R5
// g_vehicleTrainCursor + 0x5d4). false = `ahead` bukan keretapi / tiada gerabak di belakangnya.
bool train_carriage(uint16_t ahead, uint16_t carriage);
// Kamera pemain sendiri di belakang keretapi (POINT_CAMERA_AT_CAR mod 3 MODE_BEHINDCAR, potong; R5 0x158 3 2). Tanpa
// ni GTA guna kamera sinematik tepi landasan bila pemain dalam keretapi. camera_behind() = pulih.
void train_camera(uint16_t id);
// Keluar keretapi pemain sendiri (client R5 hook task keluar: CPed::WarpFromVehicle(x + 2.5, y + 2.5, z) =
// WARP_CHAR_FROM_CAR_TO_COORD, tiada animasi). false = ped bukan dalam keretapi.
bool local_train_exit();
// ---- S9a mati + letupan
bool remote_die(uint16_t id);  // RPC 166: ped pemain lain mati (TASK_DIE), di tempat duduknya kalau dia dalam kenderaan; false = tiada ped (luar strim)
void remote_body(uint16_t id, const OnFoot &d);  // sync 207 terakhirnya tiba selepas RPC 166: tempat dan laju badannya semasa dia mati
// RPC 79: CExplosion::AddExplosion (skrip ADD_EXPLOSION_VARIABLE_SHAKE), goncang kamera ikut client lama
void explosion(float x, float y, float z, uint32_t type, float camera_shake);
// ---- S9b peluru + rosak. Tembakan + rosak pemain sendiri lalu pintu GTA (source/doors #37 CWeapon::ProcessLineOfSight + #40
// CWeapon::FireInstantHit, #38 CPedDamageResponseCalculator::ComputeDamageResponse, #39 CBulletInfo::Update) terus ke teras
// combat.h; di sini peluru pemain lain sahaja.
// S9e (docs/SAMP_TERTINGGAL.md A3): 206 dari server dimain semula macam client SA-MP PC: ped penembak tembak peluru GTA
// sebenar (CWeapon::FireInstantHit), garis dipaksa lalu titik kena dia (pintu #40, macam hook lagcomp SA-MP: hujung =
// titik x 2 - asal; 206 tanpa entiti tak boleh kena kita / kenderaan kita). GTA buat jejak, darah, kaca, tayar, rosak
// kenderaan, pelet senapang patah; kena kita = rosak GTA biasa (pintu #38 hantar TakeDamage, pasukan sama disekat di
// situ). allow_me = kita sudah spawn; allow_vehicle = bukan EnableVehicleFriendlyFire + pasukan sama. false = penembak
// tiada ped (luar strim).
bool remote_bullet(uint16_t shooter, const Bullet &b, bool allow_me, bool allow_vehicle);
// S9e (A4): mod lag compensation server dari InitGame. 1 dan 2 = peluru lewat 206 (1: titik kena ikut paksi yang kena, 2: paksi
// dunia). Lain = mati: tiada 206 dihantar atau diterima, tembakan pemain lain (ikut animasi + kekunci, S5c / S8d) jadi peluru
// GTA dari titik bidik dia, mangsa kira kena (macam SA-MP PC).
void lag_compensation(int32_t mode);
// ---- S9d senjata pemain lain 1 (docs/SAMP_TERTINGGAL.md A1 + A2). Client SA-MP PC: ped pemain lain ialah CPlayerPed
// dengan pad sendiri, jadi GTA buat tumbukan + drive-by dia. Ped pemain lain kita ped skrip: task GTA diberi terus.
// Tumbukan / senjata jarak dekat (0..15): satu serangan (KEY_FIRE baru ditekan dalam sync 207; style = gaya khas
// SetPlayerFightingStyle, KEY_SECONDARY_ATTACK; aim = KEY_HANDBRAKE ditahan). Task tumbuk GTA (CTaskSimpleFight) pada ped
// dia; kena kita = rosak GTA biasa lewat pintu #38 (TakeDamage dengan id dia).
void remote_melee(uint16_t id, uint8_t weapon, bool style, bool aim);
// Keadaan yang ditahan: gergaji memotong (KEY_FIRE), tangkis (KEY_HANDBRAKE + KEY_JUMP). Dipanggil bila bertukar.
void remote_melee_hold(uint16_t id, bool cutting, bool block);
// Drive-by pemandu (sync 200, SMG): sisi kiri / kanan (KEY_LOOK_LEFT / KEY_LOOK_RIGHT), tembak = KEY_FIRE; motosikal
// tembak tanpa sisi = ke depan. Animasi + peluru GTA sebenar macam CVehicle::DoDriveByShootings (pemandu tak hantar 206,
// macam SA-MP): kena kita = TakeDamage lewat pintu #38. Semua false = tamat.
void remote_driver_driveby(uint16_t id, bool left, bool right, bool firing);
// ---- S9f projektil + senjata kawasan pemain lain (docs/SAMP_TERTINGGAL.md A5). SA-MP tiada sync projektil: client PC
// baling / tembak / sembur untuk setiap pemain lain ikut kekunci + bidik dia, letupan + api dikira di setiap skrin.
// Roket (35 / 36) ikut laluan bidik + tembak S5c (remote_aim); di sini senjata baling, detonator, senjata kawasan.
// Baling (bom tangan 16, gas 17, molotov 18, satchel 39): held = KEY_FIRE ditekan (task baling GTA, tangan diangkat),
// false = dilepas (projektil GTA, daya ikut lama tekan macam pemain GTA).
void remote_throw(uint16_t id, uint8_t weapon, bool held);
// Detonator (40): KEY_FIRE baru ditekan = satchel dia (sahaja) meletup.
void remote_detonate(uint16_t id);
// Senjata kawasan (flamethrower 37, spray 41, pemadam api 42): on = KEY_FIRE ditahan (setiap sync), false = berhenti;
// titik = aim 203 baru (tiada = depan ped).
void remote_spray(uint16_t id, uint8_t weapon, bool on, bool has_point, float x, float y, float z);
// ---- S9i payung terjun, muncung Hydra, nitro pemain lain (docs/SAMP_TERTINGGAL.md C4 separuh 1; hidraulik = S9j).
// Muncung Hydra = medan lean InCar (u32 bit sama: 16 bit bawah sudut sekarang, 16 bit atas sebelum), dipakai jambatan
// dalam remote_incar / dihantar local_incar. Payung terjun: animasi PARACHUTE dari sync on-foot dia (R5
// ProcessParachuteEvent): PARA_OPEN = objek payung 3131 dilekat pada ped dia, PARA_DECEL / FLOAT / STEERL / STEERR /
// LAND_WATER = animasi objek; senjata dia bukan 46 / naik kenderaan = payung dibuang.
void remote_parachute(uint16_t id, const char *anim);
// Nitro: pemandu pemain lain pegang KEY_FIRE (bukan kenderaan bersenjata / turret, bukan pandang sisi) = nitro GTA
// kereta tu kalau komponen nitro ada (macam NitrousControl pad dia: dipanggil setiap sync 200 semasa ditekan, nitro
// jalan bila tabung penuh semula). pressed = baru ditekan (log).
void remote_nitro(uint16_t id, uint16_t vehicle, bool pressed);
// ---- S9j hidraulik pemain lain (docs/SAMP_TERTINGGAL.md C4 separuh 2). R5: pad dia = kekunci 200, GTA HydraulicControl
// baca hon (KEY_CROUCH baru = kereta naik / turun) dan kayu kanan (KEY_ANALOG_*, numpad PC) = roda dia.
bool vehicle_hydraulics(uint16_t vehicle);  // kereta ni ada hidraulik dipasang (komponen 1087: HF_HYDRAULICS_INSTALLED)
// Setiap sync 200 pemandu kereta berhidraulik: toggle = hon baru ditekan; lr -1 kiri / 1 kanan, ud -1 depan / 1 belakang
// (macam GetCarGunLeftRight / GetCarGunUpDown -128 / 128). Jambatan jalankan HydraulicControl setiap frame (kayu
// terakhir, kosong bila sync senyap) supaya kereta rendah bila berhenti / naik bila jalan macam GTA.
void remote_hydraulics(uint16_t id, uint16_t vehicle, bool toggle, int8_t lr, int8_t ud);
// ---- S9k tetapan server (docs/SAMP_TERTINGGAL.md B1, B3, B4) + carjack (A7). B2 AllowInteriorWeapons tak berkesan dalam
// SA-MP 0.3.7 asli (wiki SA-MP / open.mp: "does not work in the current SA:MP version"): tiada fungsi.
// B1 nama kawasan GTA (arahan skrip 09BA DISPLAY_ZONE_NAMES = CHud::bScriptDontDisplayAreaName). Setiap frame: R5 /
// client lama CLocalPlayer::Process sorok masa sambung, mati, pilih kelas; 1 s lepas spawn ikut InitGame (SA-MP 0.3.7
// sentiasa 0, open.mp config "use_zone_names").
void zone_names(bool show);
// B3 InitGame DisableInteriorEnterExits: bendera semua penanda masuk / keluar bangunan GTA (CEntryExit) dikosongkan
// macam R5 CGame::DisableEnterExits (penanda kuning hilang, tak boleh masuk). Pulang bilangan.
int disable_enter_exits();
// B4 InitGame + RPC 104: bonus stunt SA-MP = global $709 skrip SA-MP sendiri (SAMP/main.scm, thread HJ semak sebelum
// beri wang; R5 CGame::EnableStuntBonus tulis ScriptSpace + 0xB14). false = main.scm tiada global tu (bukan skrip SA-MP).
bool stunt_bonus(bool enable);
// A7 R5 CRemotePlayer::StateChange "Car Jacked": pemain lain dari atas kaki terus memandu kenderaan yang kita pandu = kita
// keluar serta-merta 1 m atas kedudukan sendiri (RemoveFromVehicleAndPutAt). false = tak dalam kenderaan.
bool local_jacked();
// ---- S9g senjata kenderaan udara pemain lain (docs/SAMP_TERTINGGAL.md A6 separuh 1). Client SA-MP PC: kekunci 200 jadi
// pad ped pemain lain, GTA tembak senjata kenderaan dia (CVehicle::ProcessWeapons). Teras (vehicle_weapons.cpp) tukar
// kekunci jadi niat tembak ikut model; jambatan tembak dengan fungsi GTA (pemilik = kenderaan dia: kena kita = rosak GTA
// biasa lewat pintu #38, TakeDamage dengan id pemandu). vehicle 0xFFFF = berhenti / tiada.
struct VehicleFire
{
    bool guns = false;     // senapang ditahan (Hunter, Seasparrow, RC Baron, Rustler, Predator; kadar tembak GTA)
    bool rocket = false;   // satu roket Hunter (kadar tembak GTA)
    bool flare = false;    // satu flare Hydra (2 s sekali)
    bool missile = false;  // satu peluru berpandu Hydra
    bool locked = false;   // missile pencari haba (R1 ditahan > 1.5 s); tidak = roket biasa
};
void remote_vehicle_fire(uint16_t id, uint16_t vehicle, const VehicleFire &f);
// ---- S9h turret pemain lain (docs/SAMP_TERTINGGAL.md A6 separuh 2). Client R5: dalam ProcessControl kenderaan pemain
// lain, pad = kekunci 200 dan kamera = aim 203 dia, jadi CAutomobile::TankControl (Rhino) / FireTruckControl (bomba,
// SWAT) GTA pusing turret ikut depan kamera dia (mod 18 MODE_CAM_ON_A_STRING) dan tembak ikut pad. Teras
// (vehicle_weapons.cpp) beri aim + niat; jambatan buat kerja yang sama dengan fungsi GTA. vehicle 0xFFFF = berhenti.
struct VehicleTurret
{
    bool aim = false;         // ada aim 203 dari pemain ni (aim terakhir kekal, macam R5)
    uint8_t cam_mode = 0;     // 18 = arah turret ikut depan kamera; mod lain = turret tak bergerak (pad turret tak disync)
    float fx = 0.0f, fy = 0.0f, fz = 0.0f;  // depan kamera (vektor unit, dunia)
    bool shoot = false;       // Rhino: KEY_FIRE / KEY_ACTION baru ditekan (CarGunJustDown) = satu peluru meriam (800 ms)
    bool water = false;       // bomba / SWAT: KEY_FIRE / KEY_ACTION ditahan (GetCarGunFired) = pancutan air
};
void remote_vehicle_turret(uint16_t id, uint16_t vehicle, const VehicleTurret &t);

// ---- S11a dunia + teks skrin (teras world.cpp). Jam ditahan setiap frame dalam game_mobile/doors.cpp (jam server).
// SetPlayerTime: jam GTA sekarang (CClock::SetGameClock, macam R5 SetWorldTime).
void world_time(uint8_t hour, uint8_t minute);
// TogglePlayerClock 0: jam GTA sekarang (masa ditahan dari sini, client lama ToggleClock).
void world_time_now(uint8_t *hour, uint8_t *minute);
// InitGame + SetPlayerWeather: now = terus (CWeather::ForceWeatherNow), false = beransur (CWeather::ForceWeather; R5 bila
// jam hidup). Id 0..255 macam SA-MP (lebih 22 = langit pelik yang server guna).
void world_weather(uint8_t id, bool now);
// ToggleWidescreen: jalur hitam + HUD GTA tersorok (TheCamera.SetWideScreenOn / Off, opcode SWITCH_WIDESCREEN R5).
void widescreen(bool on);
// GameText: teks dah dibersihkan (gta_text.cpp), gaya 0..7 = baris mesej besar GTA. R5: CLEAR_PRINTS dulu, kemudian
// CMessages::AddBigMessage (simpan penunjuk: penimbal statik dalam jambatan).
void game_text(const char *text, int32_t time_ms, int style);
// ---- S11b TextDraw (teras textdraws.cpp simpan + kira susun atur; jambatan textdraw_gta.cpp lukis setiap frame dalam
// pintu 2D #2). Dipanggil bila textdraw(index) dipapar / teks berubah (fon 4: muat tekstur sprite semula) / disorok
// (textdraw(index) = NULL: lepaskan tekstur).
void textdraw_changed(uint16_t index);
// ---- S11c pilih TextDraw. Saiz skrin game dalam piksel (kotak boleh pilih R5 + sentuhan mcui pecahan skrin).
void screen_size(float &w, float &h);
// Setiap frame (teras textdraws_process): mod pilih hidup = HUD GTA disorok (R5 CTextDrawSelection::Process
// EnableHUD(FALSE)) + kawalan pemain + butang sentuh GTA disorok (client lama SetSelectState); mati = pulih. Tidak
// sentuh keadaan TogglePlayerControllable server.
void textdraw_select_frame(bool selecting);
// ---- S11d model preview fon 5: setiap frame, luar kemas kini kamera utama (pintu #1): textdraw fon 5 baru / bertukar
// (textdraw_changed) dilukis ke tekstur (beberapa setiap frame), dilukis dalam pintu 2D #2 macam sprite fon 4.
void textdraw_render_previews();
// ---- S12a objek server (teras objects.cpp simpan keadaan + kira gerakan; jambatan object_gta.cpp). Id SA-MP
// 0..1999. Kedudukan + paksi matriks GTA (CMatrix: right, forward, up) dikira teras dari darjah SA-MP.
struct ObjectPose
{
    float pos[3];
    float right[3], forward[3], up[3];
    float speed[3];  // m/s semasa MoveObject (pemain berdiri atas objek dibawa), 0 = diam
};
// Model untuk objek + pickup: 0 = tiada maklumat model atau kolisi, 1 = boleh, 2 = model ped / kenderaan (bukan objek).
int object_model_kind(int32_t model);
// Cipta macam arahan skrip CREATE_OBJECT + kedudukan tepat (tanpa jarak ke tapak, tanpa ClearSpaceForMissionEntity);
// model dimuat oleh streaming GTA bila dekat. false = kolam objek GTA penuh.
bool object_create(uint16_t id, int32_t model, const ObjectPose &pose);
void object_destroy(uint16_t id);
// SetObjectPosition / Rotation / StopObject / sampai sasaran: moving false. Setiap frame semasa MoveObject: true.
void object_place(uint16_t id, const ObjectPose &pose, bool moving);
// ---- S12b objek dilekat (CreateObject ke kenderaan / objek, AttachObjectToPlayer 75): arahan skrip
// ATTACH_OBJECT_TO_CAR / _OBJECT / _CHAR (CPhysical::AttachEntityToEntity, darjah -> radian); GTA letak objek setiap
// frame (CWorld::ProcessAttachedEntities). Dipanggil setiap frame oleh teras: true = melekat (dah, atau baru dilekat);
// false = sasaran belum ada dalam GTA (kenderaan / ped belum stream masuk), cuba lagi frame seterusnya (R5).
enum ObjectAttachKind
{
    AttachNone = 0,
    AttachVehicle = 1,
    AttachObject = 2,
    AttachPlayer = 3,
};
bool object_attach(uint16_t id, int kind, uint16_t target, bool local_player, const float offset[3],
                   const float rot[3]);
// AttachObjectToObject SyncRotation 0: putaran objek ni kekal pose (kedudukan tetap ikut induk). Dilupakan bila objek
// dibuang.
void object_own_rotation(uint16_t id, const ObjectPose &pose);
// ---- S12d bahan objek (SetObjectMaterial jenis 1, CreateObject): indeks bahan 0..15 = bahan ke-n dalam geometri setiap
// atomik model (client lama MC_ObjMatApplyCB). Tekstur dicari ikut txd + nama dalam pangkalan tekstur mudah alih
// (macam sprite S11b); "none" / kosong / tiada = tekstur asal kekal. Warna ABGR (bait rendah = merah), 0 = warna asal.
// Dilukis dalam pintu render objek (#45). Model -1 = mana-mana. Teks + warna kosong = bahan asal semula.
void object_material(uint16_t id, int index, int32_t model, const char *txd, const char *texture, uint32_t color);
// ---- S12e teks bahan objek (teras material_text.cpp lukis gambar RGBA, objects.cpp hantar paling banyak 2 sebingkai
// macam client lama). key = gambar sama (teks, fon, saiz, warna, jajar): jambatan kongsi satu tekstur untuk semua objek
// dengan kunci sama. reuse: true = tekstur dah ada, dipasang pada bahan index objek id (teras tak perlu lukis).
// image: gambar (bait R, G, B, A, alfa lurus, baris 0 = atas tekstur) jadi tekstur bahan index; false = objek tiada /
// tekstur tak dapat dicipta. Tekstur dilepas bila bahan diganti / objek dibuang (cache dibuang bila tiada pengguna).
bool object_material_text_reuse(uint16_t id, int index, uint64_t key);
bool object_material_image(uint16_t id, int index, uint64_t key, int width, int height, const uint8_t *rgba);
// ---- S12f jarak lukis + kamera tembus objek server, RemoveBuildingForPlayer (buildings.cpp)
// Jarak lukis sendiri (client lama UJI42: jarak model ditukar sementara masa objek NI diproses visibility + render,
// dipulihkan serta-merta; model dikongsi). Dipanggil lepas objek GTA dicipta, distance > 0.
void object_draw_distance(uint16_t id, float distance);
// Kamera tembus objek (client lama SetNoCameraCol UJI43: salinan CObjectInfo objek ni dengan m_CamAvoidThis =
// CAMERA_DISALLOW_COLLISION, dipasang semula kalau GTA set semula). Dipanggil lepas objek GTA dicipta.
void object_no_camera_collision(uint16_t id);
// Sorok bangunan / dummy / objek peta (bukan objek server) model (-1 = semua model) dalam jejari 3D dari pos: tak
// dilukis + tiada perlanggaran, yang distream / dicipta kemudian pun disorok (jambatan semak setiap frame). Occluder
// dalam 500 m dibuang (client lama UJI35). Pulang bilangan entiti disorok sekarang (untuk log).
int building_remove(int32_t model, const float pos[3], float radius);
// Putus sambungan: semua entiti + occluder dipulihkan, senarai jambatan dikosongkan.
void buildings_restore();
// ---- S12c objek pada tulang pemain (teras player_objects.cpp simpan slot). Dipanggil bila slot dicipta / ditukar /
// dibuang; jambatan cipta / buang objek GTA dan letak setiap frame di matriks tulang dalam pintu #44 (lepas
// CRenderer::PreRender, macam client lama CWorld::ProcessPedsAfterPreRender).
void player_object_changed(uint16_t player, int slot);
// ---- S13 pilih + edit objek (teras object_edit.cpp: keadaan, sentuhan, RPC; gizmo.cpp: susun atur + atlas; jambatan
// object_edit_gta.cpp: unjuran, tulang, garis pandang, lukis dalam pintu 2D #2, sentuhan lewat pintu #49).
// Titik dunia -> piksel skrin dengan matriks kamera frame ni (CSprite::CalcScreenCoors). false = belakang / rapat kamera.
bool world_to_screen(const float world[3], float &x, float &y);
struct CameraPose
{
    float pos[3];
    float right[3], forward[3], up[3];
};
void camera_pose(CameraPose &c);
// Matriks objek GTA sebenar (juga objek dilekat yang GTA letak setiap frame). false = objek belum dicipta.
bool object_pose(uint16_t id, ObjectPose &pose);
bool object_corners(uint16_t id, float corner[8][3]);  // kotak sempadan kolisi model di dunia, false = tiada objek
float model_radius(int32_t model);                     // jejari sfera sempadan kolisi model (m), 0 = tak tahu
// Tulang ped pemain sendiri (tag tulang GTA) macam jambatan objek tulang S12c: kedudukan + paksi right / up / at.
struct BonePose
{
    float pos[3];
    float axis[3][3];
};
bool local_bone(int gta_bone, BonePose &b);
// Benda pertama di garis from -> to (bangunan + objek, kolisi GTA): id objek server, 0xFFFF = bukan objek server / tiada.
uint16_t object_on_line(const float from[3], const float to[3]);
bool line_clear(const float from[3], const float to[3]);  // tiada bangunan di antara (objek diabaikan)
// Setiap frame: on = butang tindakan GTA (tembak, lompat, lari, naik kenderaan, ...) disorok + tak boleh disentuh; kayu
// bedik, seret kamera, radar dan HUD kekal (SA-MP PC: masa edit pemain boleh berjalan + pandang keliling dengan SPACE).
void object_edit_controls(bool on);
// ---- S14a pickup (teras pickups.cpp; jambatan pickup_gta.cpp guna CPickups GTA macam arahan 0213 CREATE_PICKUP yang
// SA-MP PC panggil). Sentuhan pemain sampai lewat pintu #50 -> mcsamp::pickup_touched(handle).
int pickup_create(int32_t model, int32_t type, const float pos[3]);  // pickup GTA, -1 = tiada slot kosong (620)
void pickup_destroy(int handle);
bool pickup_collected(int handle);  // sekali: GTA dah ambil pickup ni (jenis 14: disentuh kenderaan pemain, 0214)
// ---- S14b checkpoint (teras map_markers.cpp; jambatan map_marker_gta.cpp)
// Setiap frame selagi dibuka: silinder merah misi GTA (LOCATE_CHAR_ANY_MEANS_3D dengan penanda, macam SA-MP).
void checkpoint_draw(const float pos[3], float size);
// Checkpoint lumba GTA (06D5 CREATE_CHECKPOINT, jenis 0-8), pulang pemegang; destroy = 06D6.
int race_checkpoint_create(int type, const float pos[3], const float next[3], float size);
void race_checkpoint_destroy(int handle);
// ---- S14b + S14c penanda radar + peta (04CE / 02A8 / 0570 / 02A7, 0165, 0168). sprite 0 = petak warna rgba dengan saiz
// scale; contact = juga silinder merah di dunia. Pulang pemegang, -1 = semua 250 slot radar dipakai.
int radar_icon_create(const float pos[3], int sprite, uint32_t rgba, int scale, bool short_range, bool contact);
void radar_icon_destroy(int icon);
float ground_height(float x, float y);  // CWorld::FindGroundZForCoord: 20.0 bila kolisi di situ belum dimuat (jauh)

// ---- S16a gerakan kamera (teras camera.cpp; jambatan camera_gta.cpp)
// InterpolateCameraPos / objek diikut: 0925 + 0930 1 + 0936 (kedudukan kamera bergerak licin, kekal di hujung).
void camera_move(const float from[3], const float to[3], uint32_t ms);
// InterpolateCameraLookAt: 092F 1 + 0920 (titik pandang bergerak licin, kekal di hujung).
void camera_track(const float from[3], const float to[3], uint32_t ms);
// ---- S16b spectate (teras spectate.cpp; jambatan spectate_gta.cpp + pintu #139 + #140)
// Setiap frame: HUD sorok; body = badan sendiri disimpan: keluar dari kenderaan, 20 m atas kamera, nyawa 100, tak
// bergerak, tak dilukis, tak dengar butang. Butang + seretan kamera dibaca untuk spectator_input.
void spectate_frame(bool body);
void spectate_end();  // badan + butang pulih (spawn / pilih kelas / skrin muat menyusul)
struct SpectatorInput
{
    int16_t lr = 0, ud = 0;  // -128 / 0 / 128 (kekunci anak panah PC): skrip kamera terbang bandingkan nilai tepat
    uint16_t keys = 0;       // butang tembak, bidik (KEY_HANDBRAKE), lari, lompat (ketik lari dua kali)
    float pos[3] = {0.0f, 0.0f, 0.0f};  // kedudukan kamera
};
bool spectator_input(SpectatorInput &in);  // sekali setiap frame; false = game belum sedia
// Kamera ikut pemain lain / kenderaan (0159 / 0158, potong). mode SA-MP: 1 biasa, 2 tetap (kedudukan
// SetPlayerCameraPos terakhir), 3 sisi. false = tiada dalam GTA.
bool camera_on_player(uint16_t id, uint8_t mode);
bool camera_on_vehicle(uint16_t id, uint8_t mode);
// ---- S16c sasaran kamera (teras camera_target.cpp; jambatan camera_gta.cpp)
struct CameraRay
{
    float source[3], front[3];  // kamera aktif GTA (sebelum goncangan)
    float pos[3];               // matriks kamera
};
bool camera_ray(CameraRay &r);
// Titik pertama garis from -> to terhalang (bangunan, + kenderaan, + objek), atau to.
void line_end(const float from[3], const float to[3], bool vehicles, bool objects, float end[3]);
enum class CameraBody
{
    Object,
    Vehicle,
    Player,
    Actor,
};
struct BodyBounds
{
    float pos[3], centre[3];  // kedudukan entiti, tengah sfera sempadan
    float radius = 0.0f;
    bool visible = false;  // sfera sempadan di dalam skrin
};
bool camera_body(CameraBody kind, uint16_t id, BodyBounds &b);  // false = tiada dalam GTA / model tanpa kolisi
// Garis setebal radius menyentuh kolisi model objek: 1 ya, 0 tidak, -1 = objek tiada data kolisi.
int object_line_cast(uint16_t id, const float from[3], const float to[3], float radius);

// ---- S15b label 3D (teras labels.cpp; jambatan nametags_gta.cpp + vehicle_gta.cpp)
bool remote_head(uint16_t id, float pos[3]);  // kepala (tulang 8, titik nametag) pemain lain dalam strim, false = tiada
bool vehicle_point(uint16_t id, const float offset[3], float pos[3]);  // offset ikut paksi kenderaan -> dunia
bool sight_clear(const float from[3], const float to[3]);  // tiada bangunan / objek di antara (arahan 06BD SA-MP PC)
// ---- S19b arahan client (teras debug_text.cpp + client_commands.cpp)
struct VehicleInfo
{
    float pos[3];
    float health = 0.0f;
    unsigned passenger_seats = 0;
    int subtype = 0;  // nombor SA-MP PC: 1 kereta, 2 motosikal, 3 helikopter, 4 bot, 5 kapal terbang, 6 basikal, 7 keretapi
};
bool vehicle_info(uint16_t id, VehicleInfo &v);  // false = belum dicipta
bool camera_body_pose(CameraBody kind, uint16_t id, ObjectPose &pose);  // matriks entiti; speed = 0
uint32_t streaming_memory();  // had memori model GTA (bait), nilai /mem SA-MP PC
struct MemoryUse  // MB, statistik F5 (net_stats.h)
{
    uint32_t models = 0, models_limit = 0;  // memori strim GTA yang dipakai, dan hadnya
    uint32_t game = 0;                      // semua yang program ni pakai
};
MemoryUse memory_use();
// ---- S15c SetPlayerWorldBounds (teras world_bounds.cpp; jambatan world_bounds_gta.cpp)
struct BoundsBody
{
    float pos[3];
    float speed[3];  // laju GTA (m setiap 1/50 s)
    bool vehicle;    // kenderaan yang pemain pandu, bukan ped
};
bool local_bounds_body(BoundsBody &b);  // false = tiada ped, penumpang, atau game dijeda
// Setiap frame di luar sempadan: laju baru + naik sedikit. Ped yang berdiri melompat dulu (animasi jalan GTA tulis semula
// laju ped di tanah), macam SA-MP PC yang tekan butang lompat; senjata jadi tangan kosong.
void local_bounds_push(const float speed[3]);

// ---- S17a bunyi server + nama kedai (teras sounds.cpp + player_state.cpp; jambatan sound_gta.cpp)
void sound_at(int32_t id, float x, float y, float z);  // RPC 16 1000..1999: 018C, (0, 0, 0) = bunyi depan (bukan 3D)
void mission_track(int32_t id);  // 2..999: lagu / suasana GTA (menggantikan radio kenderaan); 0 = henti
// 2000 ke atas (040D + 03CF + 03D7 slot 1). false = ID luar jadual, atau audio/SFX/SCRIPT.osw tiada dalam data GTA
bool mission_sound_load(int32_t id, float x, float y, float z);
bool mission_sound_ready();  // 03D0
void mission_sound_play();   // 03D1
void mission_sound_clear();  // 040D
struct CrimeReport
{
    int32_t crime = 0;                   // eCrimeType GTA 2..22 = nombor crime SA-MP
    float x = 0.0f, y = 0.0f, z = 0.0f;  // tempat kejadian (nama kawasan disebut)
    int32_t vehicle_model = 0;           // 400..611 = suspek dalam kenderaan ni, 0 = kenderaan tak disebut
    uint8_t vehicle_colour = 0;
};
bool crime_report(const CrimeReport &r);  // RPC 112 radio polis. false = tiada ped / SCRIPT.osw tiada
// RPC 33: nama pintu masuk terakhir pemain (CPed::m_pLastEntryExit, dibaca skrip kedai SA-MP) + CShopping::LoadShop.
// "" = buang. false = ped tiada, atau nama yang tak mungkin nama kedai GTA (lebih 7 aksara)
bool shop_name(const char *name);

// ---- S17b audio stream RPC 41 / 42 (teras audio_stream.cpp; jambatan audio_out.cpp + sound_gta.cpp)
float radio_volume();    // faktor kuat radio dalam tetapan GTA: 0..1.56 (slider 0..100, lalai 80 = 1.25)
bool menu_open();        // menu GTA (jeda, peta, tetapan) terbuka
bool ped_position(float pos[3]);  // matriks ped sendiri (stream berkedudukan), false = ped tiada
void radio_silence();    // setiap frame semasa stream: radio kenderaan GTA dihentikan
void radio_restore();    // stream habis: radio kenderaan hidup semula kalau radio_silence yang hentikan
// Satu sumber OpenAL dalam peranti bunyi game. write: satu penimbal (<= 200 ms), false = giliran penuh / tiada peranti
bool audio_out_write(int rate, int channels, const int16_t *pcm, int frames);
int audio_out_queued_ms();  // belum dimainkan, dibundarkan ke atas (0 = kosong)
bool audio_out_playing();   // false = belum mula, atau kering (giliran habis dimainkan)
void audio_out_play();
void audio_out_volume(float gain);
void audio_out_close();     // senyap terus, sumber + penimbal dibuang

// ---- M4 voice chat (teras voice.cpp + voice_sound.cpp; jambatan voice_gta.cpp)
typedef void (*SoundMixer)(int16_t *stereo, int frames, int rate);
void voice_output(SoundMixer mix);  // thread bunyi panggil mix selepas bunyi game dicampur, sebelum dihantar ke peranti
bool voice_player(uint16_t id, float pos[3]);  // ped pemain lain (tengah badan, juga dalam kenderaan), false = luar strim
// Mikrofon, 48000 Hz mono 16-bit. Empat fungsi ni dari satu thread (thread bunyi teras voice), bukan thread game, dan tak tersekat.
bool microphone_present();  // telefon ada mikrofon. false = dengar sahaja
bool microphone_start();
int microphone_read(int16_t *samples, int most);  // berapa sampel dibaca, 0 = belum ada, -1 = tak dapat dibuka / terputus
void microphone_stop();
// Kebenaran telefon (thread game). Pemain ditanya kali pertama butang TALK ditekan.
enum class MicrophonePermission
{
    NotAsked,
    Denied,
    Allowed
};
MicrophonePermission microphone_permission();
void microphone_ask();  // jawapannya nampak dalam microphone_permission

// ---- S18a aktor server (teras actors.cpp; jambatan actor_gta.cpp): ped GTA biasa tanpa akal, macam SA-MP PC
struct ActorInfo
{
    uint16_t id = 0xFFFF;
    int32_t skin = 0;
    float pos[3] = {0.0f, 0.0f, 0.0f};
    float angle = 0.0f;     // darjah
    float health = 100.0f;  // <= 0 = terus mati
    bool invulnerable = false;
};
enum class ActorResult
{
    Created,
    NoSkin,  // bukan model ped
    Later,   // kolam ped GTA penuh, atau skin tak dapat dimuat sekarang
};
constexpr int32_t ActorPeds = 0x10000;  // who untuk animation() + clear_animation(): ActorPeds + id aktor
ActorResult actor_create(const ActorInfo &a);
void actor_destroy(uint16_t id);
bool actor_exists(uint16_t id);
void actor_position(uint16_t id, const float pos[3]);
void actor_angle(uint16_t id, float degrees);  // pusing sendiri ke arah ni
void actor_health(uint16_t id, float health);
void actors_frame();                           // setiap frame: tanah di bawah setiap aktor
int32_t local_target_actor();                  // aktor yang dikunci sasaran (paket 204), -1 = tiada

// ---- HUD GTA untuk halaman web server (source/malaycity/cef; jambatan hud_parts_gta.cpp)
// Bahagian yang boleh disorok satu-satu, susunan sama dengan McHudPart (source/doors/mc_doors.h)
enum class HudPart : uint8_t
{
    Ammo,
    Weapon,
    Health,
    Breath,
    Armour,
    Money,
    Clock,
    Wanted,
    VitalStats,
    Radar,
    Radio,  // nama stesen
    Crosshair,
    AreaName
};
void hud_hide_parts(uint32_t parts);  // bit 1 << HudPart, menggantikan yang sebelumnya; 0 = semua nampak
bool hud_shown();                     // false = HUD dan radar tersorok semuanya: pilih kelas, F7, F10, pilih TextDraw ...
struct HudNumbers
{
    float health, max_health, armour;
    float breath;  // 0..1
    int32_t wanted, weapon, clip, ammo, money;
    float speed;   // dia, atau kenderaan yang dia naiki; unit velocity()
};
bool hud_numbers(HudNumbers &n);  // false = ped tiada
float effects_volume();           // faktor kuat bunyi kesan dalam tetapan GTA, macam radio_volume
}  // namespace game
}  // namespace mcsamp
