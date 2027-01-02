// C++, source/samp/game_mobile/remote_gta.h, semua platform mobile (source GTA 2.10)
// Antara muka dalaman jambatan game: ped pemain lain (remote_gta.cpp) untuk lukisan nametag (nametags_gta.cpp).
#pragma once

#include <cstdint>

class CAnimBlendAssociation;
class CEntity;
class CMatrix;
class CObject;
class CPed;
class CPhysical;
class CPlayerPed;
class CPlayerPedData;
class CVector;
class CVehicle;
struct RwTexture;

namespace mcsamp
{
struct OnFoot;
struct TextDraw;
namespace game
{
struct InCar;
CPed *remote_ped_of(uint16_t id);  // ped pemain lain dalam strim, NULL kalau tiada / dibuang GTA
bool is_ped_skin(int model);
bool load_ped_model(int model);  // dimuat sekarang juga; false = bukan skin ped / tak dapat dimuat
// model_gta.cpp: model dimuat sekarang juga dan dikunci dalam memori (GTA tak boleh buang) sampai release_model. false = model
// tak wujud / tak dapat dimuat (tiada kunci). release_model = MARK_MODEL_AS_NO_LONGER_NEEDED skrip.
bool require_model(int model);
void release_model(int model);
void vehicle_model_limit();  // engine_limits_gta.cpp: frame pertama dunia SA-MP
bool ped_room();                 // kolam ped GTA belum penuh (new CPed bila penuh = crash)
// S18a (actor_gta.cpp)
CPed *actor_ped_of(uint16_t id);
int32_t actor_id_of(const CPed *ped);  // -1 = bukan aktor server
void actors_after_process();           // hujung CGame::Process: aktor kebal kembali ke tempatnya
void player_objects_after_process();   // S12c (player_object_gta.cpp): objek tulang dicipta / dibuang, sebelum GTA pilih apa
                                       // yang dilukis frame ni
// Tukar model ped (skin) dengan animasi dipindah ke klump baru, cara GTA CClothes::RebuildPlayer: task yang sedang
// main animasi (tari, tumbuk, bidik) kekal pegang animasi yang sah. remote_gta.cpp.
void swap_ped_model(CPed *ped, int model);
// player_gta.cpp: senjata di tangan pemain sendiri diingat di hujung frame GTA; kalau server menukarnya sebelum frame GTA seterusnya,
// bidikan senjata lama ditamatkan
void own_weapon_remember();
void own_weapon_check();
void own_aim_end(CPlayerPed *p);
void hud_again();                  // player_gta.cpp: HUD + radar semula ikut keadaan SA-MP (skrip GTA menyoroknya)
// player_gta.cpp: berapa kali server menyuruh kamera; bengkel mod yang ditamatkan tak menyentuh kamera server
unsigned camera_orders();
void camera_ordered();
void hold_stats();                 // state_gta.cpp: stat GTA pemain ditahan setiap frame (skil, stamina, nyawa penuh 100)
void reset_weapon_skills();        // state_gta.cpp: skil senjata balik ke lalai SA-MP (belum / tak tersambung)
// Audit S0-S14 (head_look_gta.cpp): kepala ikut arah kamera, berjalan kaki, setiap frame (kerja sebenar 200 ms sekali)
void head_look_local(uint32_t now);
void head_look_remote(uint16_t id, CPed *ped, uint32_t now);
void head_look_reset(uint16_t id);
void draw_labels();                // S15b: label 3D server (nametags_gta.cpp), pas 2D GTA sebelum nametag
void draw_nametags();              // pas 2D GTA (pintu mc_samp_draw_2d)
void draw_textdraws();             // S11b: textdraw fon 0-5, pas 2D GTA lepas nametag (textdraw_gta.cpp)
// S11d (model_preview_gta.cpp): textdraw fon 5 dilukis ke tekstur 256 x 256 RGBA (NULL = tiada lukisan, sebab dalam
// log; retry = gagal sementara: kolam ped / kenderaan penuh, memori grafik, dunia belum ada, cuba lagi nanti macam R5
// yang cuba setiap frame selagi slot -1). Luar kemas kini kamera utama sahaja (pintu #1).
RwTexture *model_preview_render(int index, const TextDraw &t, bool &retry);
bool special_local_restricted();  // special_gta.cpp: pemain sendiri bergari / angkat barang (tak boleh memandu)
// special_gta.cpp: animasi bernama pemain sendiri yang kita mainkan (ApplyAnimation, tari, minum). playing = yang sedang main
// memang yang tu, bukan animasi skrip GTA (payung terjun, kedai)
void local_animation_started(const char *name, const char *lib);
bool local_animation_ours();
// remote_gta.cpp: jari pada butang tembak GTA yang sedang nampak. Kunci sasaran: butang serang; bidik bebas: butang tembak sendiri
bool shoot_button();
// pad_keys_gta.cpp: kekunci SA-MP terus dari pad, macam client PC
struct PadKeys
{
    uint16_t lr = 0, ud = 0, keys = 0;
    uint8_t extra = 0;  // 1 Y, 2 N, 3 H: dua bit atas bait senjata
};
bool keyboard_keys(CPed *ped, PadKeys &k);           // papan kekunci PC: semua kekunci. false = telefon / gamepad
void gamepad_keys(uint16_t &keys, uint8_t &weapon);  // gamepad: 2, Y, N, H ditambah
template <class Sync>
bool keyboard_sync(CPed *ped, Sync &d)  // OnFoot, InCar, Passenger
{
    PadKeys k;
    if (!keyboard_keys(ped, k))
        return false;
    d.lr = k.lr;
    d.ud = k.ud;
    d.keys = k.keys;
    d.weapon |= (uint8_t)(k.extra << 6);
    return true;
}
// touch_buttons_gta.cpp: butang GTA kekal di skrin frame ni walau GTA menyoroknya. Diminta sebelum CTouchInterface::Clear, jadi
// jangan guna IsTouched / IsReleased dengan bingkai > 0 di situ (butang yang tak nampak akan mencuri sentuhan)
void keep_attack_button();
void keep_sprint_button();
void buttons_after_process();
// S5b (special_gta.cpp): objek di tangan, kesan kencing, gari, jetpack ped ni dibersihkan sebelum ped dibuang
void special_remote_cleanup(uint16_t id, CPed *ped);
bool special_keeps_in_air(const CPed *ped);  // telefon atau angkat tangan yang diperintah semasa dia di udara
// S5c: id pemain lain untuk ped ni (sasaran kunci paket 204), -1 = bukan ped pemain lain
int32_t remote_id_of(const CPed *ped);
// S5c (weapon_gta.cpp): selepas gerak ped setiap frame: task bidik + arah + tembakan visual; dibersihkan bila ped dibuang
void weapon_remote_apply(uint16_t id, CPed *ped, uint32_t now);
void weapon_remote_cleanup(uint16_t id, CPed *ped);
bool weapon_fight_new(uint16_t id);  // kuda-kuda tumbuknya baru bermula di sini
void weapon_end_fight(CPed *ped);
void weapon_remote_hands_free(CPed *ped);  // sebelum animasi server mengambil alih badannya
uint8_t weapon_remote_synced(uint16_t id);  // S9i: senjata dalam sync terakhir dia (payung terjun = 46), 0 = tiada
void weapon_remote_driveby(uint16_t id, CPed *ped, uint32_t now);  // S8d: drive-by penumpang (ped dalam kenderaan)
void weapon_remote_bullet(uint16_t id);  // pelurunya (206) baru sampai
void weapon_lean_in(CPed *ped);  // dia turun: badannya masuk semula dari tingkap dulu
// S5c: dipanggil move_remote sebelum task jalan. true = pemain ni sedang bidik: ped gerak ke goal dengan animasi strafe
// senjata (task jalan dibuang), muka ikut heading sync; move_remote berhenti di situ.
bool weapon_remote_strafe(uint16_t id, CPed *ped, const CVector &goal, float heading);
// S9d: laju mendatar sync 207 terakhir pemain ni (m/s; 0 = tiada sync): task tumbuk dilepas bila dia bergerak
float remote_sync_speed(uint16_t id);
const OnFoot *remote_sync(uint16_t id);  // sync 207 terakhir pemain lain dalam strim, NULL = tiada
// surf_gta.cpp: ped di atas kenderaan / objek yang bergerak: kedudukan = matriks x offset, laju ikut. false = data rosak
bool ride_on(CPed *ped, CPhysical *v, const CVector &offset);
void remote_surf_after_physics();  // remote_gta.cpp: hujung fizik GTA, semua pemain lain yang menumpang
bool passes_through(const CEntity *a, const CEntity *b);  // salah satu pemain hantu (ghost mode open.mp / sedang naik kenderaan)
bool passes_through(const void *ped);                     // ped ni pemain hantu
void remote_seated(uint16_t id);  // paket 200 / 211 dia sampai: 207 yang lama (tempat dia naik) tak dipakai lagi
bool remote_has_died(uint16_t id);  // sejak RPC 166 sampai dia spawn semula: task matinya (jatuh dari kerusi) tak boleh diganti di tengah jalan
void remote_enters(uint16_t id);  // RPC 26 yang baru: paket 207 dari sebelum itu ("tak naik") bukan tanda dia batal
// Audit bahagian 11 (remote_body_gta.cpp): ped pemain lain ikut peraturan GTA pemain. rules: bendera + statistik ped,
// selepas dicipta dan setiap kali skin ditukar; climb / swim_jump / stealth_kill: lihat fail tu
constexpr float PlayerHeadingRate = 15.0f;  // darjah setiap frame (pedstats PLAYER); ped biasa lebih perlahan
void remote_player_rules(CPed *ped, bool npc);
void remote_body_reset(uint16_t id);
void remote_hit_animation(uint16_t id, CPed *ped, const OnFoot &d);  // setiap frame di atas kaki
void body_leftovers(int32_t id, CPed *ped);                          // setiap frame; LocalPed = pemain sendiri
// remote_hurt_gta.cpp: terjatuh, terbaring, bangun, batuk, terbakar ikut apa yang dia sebut; setiap frame di atas kaki selagi paketnya baru
void remote_hurt(uint16_t id, CPed *ped, const OnFoot &d, uint32_t now);
bool remote_at_door(const OnFoot &d, const CVehicle *v);  // remote_door_gta.cpp: dia sudah memegang pintu atau pelana kenderaan ni
bool remote_lies_outside(const OnFoot &d);  // dia melompat atau jatuh keluar, dan masih terbaring
bool remote_near_door(CPed *ped, float metres);  // sedang berjalan ke pintu kenderaan, dan hampir sampai
void remote_waits_at_door(CPed *ped, const OnFoot &d);  // tak sampai ke pintu sebelum dia sendiri sampai
void remote_hurt_reset(uint16_t id);
void remote_goggles(uint16_t id, CPed *ped, const OnFoot &d);  // remote_goggles_gta.cpp, setiap frame di atas kaki
void remote_goggles_reset(uint16_t id);
bool remote_tells_cough(const CPed *ped);  // batuknya datang dari paketnya, bukan dari gas di sini
bool remote_climb(CPed *ped, uint16_t keys, float dist, float dz);
// remote_swim_gta.cpp: gaya renang, selam dan condong badan ikut skrin dia sendiri
void remote_swim_reset(uint16_t id);
void remote_swim_jump(uint16_t id);
void remote_swim_data(uint16_t id, CPlayerPedData &data);
bool remote_stealth_kill(uint16_t id, CPed *ped);
// remote_legs_gta.cpp: kaki pemain lain macam pemain GTA (jalan, lari, campuran, pecut, mula, henti, duduk), gaya memegang senjata dan
// jetpack. legs / crouch: setiap frame selagi dia mengawal kakinya sendiri; true = dia menolak kayu bediknya
bool remote_legs(uint16_t id, CPed *ped, const OnFoot &d, float speed);
bool remote_crouch(uint16_t id, CPed *ped, const OnFoot &d);
void remote_style(CPed *ped);
float remote_blend(uint16_t id);                 // m_moveBlendRatio terakhir (0 berdiri, 1 jalan, 2 lari)
void remote_landing(CPed *ped, uint16_t keys);  // setiap frame semasa dia mendarat
float ground_speed(CAnimBlendAssociation *a);  // laju yang animasi tu beri (m/s), 0 = tiada langkah dalam datanya
// body_animation_gta.cpp: animasi di skrinnya sendiri (paket 207). Kunci 0 = client dia tak menyebutnya
struct HisAnimation
{
    uint32_t key = 0;
    int partial = -1;    // AnimationId animasi separa seluruh badan (renang, jatuh, terkena ...), -1 = animasi utama
    bool swims = false;  // salah satu animasi renang, atau terapung
    bool ours = false;   // client kita: animasi yang sedang main sekarang. SA-MP PC: yang terakhir dimulakan, mungkin sudah habis
    uint8_t extra = 0;   // bait delta
    float angle = 0.0f;  // client kita di dalam air: sudut badan
    int jetpack = -1;    // client kita: jetpack_state dia
    bool left_open = false;  // client kita: pintu kereta yang baru dipegangnya terbuka di skrinnya
    bool burns = false;      // client kita: badannya terbakar di skrinnya
    bool goggles = false;    // client kita: kaca mata malam / haba di mukanya
    bool attacks = false;    // tumbukan, tendangan atau tetakan
    bool kicks = false;      // serangan sambil berlari
};
HisAnimation his_animation(const OnFoot &d);
// client kita dan SA-MP PC menyebut animasi separa (jatuh, mendarat, terkena); client telefon lama menyebut animasi utamanya sahaja
bool remote_names_partial(uint16_t id, const HisAnimation &his);
CAnimBlendAssociation *telling_animation(CPed *ped);  // pemain sendiri: animasi separa yang patut disebut, NULL = sebut yang utama
void steering_arms(CPed *ped, const CVehicle *v);  // setiap frame seseorang memandu, di setiap telefon
float extra_byte(CPed *ped);  // pemain sendiri: bait delta, lihat body_animation_gta.cpp
// remote_door_gta.cpp: pintu kereta yang ditinggalkan terbuka. Pemain sendiri: watch setiap frame, left_open = patut diberitahu.
// Pemain lain: watch setiap frame (d = 207 terakhirnya, NULL = lama atau dia duduk); cut = task naik / turun ped ni dihentikan dan
// pintunya jadi macam di skrinnya (d NULL = dia sudah duduk); drives_off = setiap frame dia memandu
void own_door_watch(uint32_t now);
bool own_door_left_open();
void remote_door_watch(uint16_t id, CPed *ped, const OnFoot *d, uint32_t now);
bool remote_left_door_open(uint16_t id, const OnFoot &d);
void remote_cut_vehicle_task(uint16_t id, CPed *ped, bool default_task, const OnFoot *d);
void remote_drives_off(uint16_t id, CVehicle *v, uint16_t keys, uint16_t steering);
void door_swings(CVehicle *v, int32_t part);
void remote_door_reset(uint16_t id);
// vehicle_state_gta.cpp: nyawa kenderaan dari paket (server, pemandu, penjaga kenderaan kosong). Api dan letupan bermula serentak di
// semua skrin
void vehicle_told_health(CVehicle *v, float health);
void vehicle_told_by_driver(uint16_t id, CVehicle *v, float health);  // juga: keretanya akan meletup sekejap lagi
float vehicle_reported_health(const CVehicle *v);
// remote_jetpack_gta.cpp: jetpack_state = tolakan (0 turun, 1 tiada, 2 naik) + 3 bila terapung di tempat, -1 tiada jetpack
int jetpack_state(CPed *ped);
void remote_jetpack(CPed *ped, const OnFoot &d, bool walks);
// animasi utama di skrinnya: melangkah, kuda-kuda tumbuk, lain (berdiri, membidik ...)
enum class Doing
{
    Unknown,
    Steps,
    Fights,
    Other
};
Doing remote_doing(const OnFoot &d, const CPed *ped);
void remote_fight_step(uint16_t id, float right, float back);  // remote_body_gta.cpp: langkah dalam kuda-kuda (m_vecFightMovement)
void remote_legs_reset(uint16_t id);
// S9e (combat_gta.cpp): server lag compensation mati (InitGame) = tembakan pemain lain (kesan S5c / S8d ikut animasi +
// kekunci) juga peluru GTA sebenar dari muncung ped ke titik bidik dia; mangsa kira kena macam SA-MP PC
bool remote_free_shots();
void remote_free_shot(uint16_t id, CPed *ped, bool left, const CVector &point);
// S9f (projectile_gta.cpp): projektil + senjata kawasan pemain lain, dari weapon_gta.cpp setiap frame
void projectile_rocket(uint16_t id, CPed *ped, const CVector &point);           // masa tembak animasi pelancar roket
void projectile_aim(uint16_t id, CPed *ped, const CVector &point, bool aiming);  // kunci roket pencari haba
void projectile_throw_control(uint16_t id, CPed *ped, bool ready);  // task baling ikut KEY_FIRE (ready = di tangan)
bool projectile_spraying(uint16_t id, bool &has_point, CVector &point);  // KEY_FIRE senjata kawasan ditahan
void projectile_area(uint16_t id, CPed *ped, const CVector &point);      // satu frame semburan (task senjata menembak)
void projectile_cleanup(uint16_t id, CPed *ped);  // ped dia masih ada (NULL = sudah tiada)
// S9g (vehicle_weapon_gta.cpp): senjata kenderaan udara pemain lain setiap frame (ped dalam kenderaan) + buang; pemain
// sendiri: kekunci pad PC (KEY_ACTION / KEY_FIRE / KEY_HANDBRAKE) dari masa tembakan GTA kenderaan yang dipandu
void vehicle_weapon_remote_apply(uint16_t id, CPed *ped);  // jam GTA (CTimer), bukan now_ms()
void vehicle_weapon_cleanup(uint16_t id);
// S9h (turret_gta.cpp): turret Rhino / bomba / SWAT pemain lain setiap frame + buang; pemain sendiri: KEY_FIRE dari
// LastTimeBigGunFired (Rhino) / GetCarGunFired (pancutan air)
void turret_remote_apply(uint16_t id, CPed *ped);
void turret_cleanup(uint16_t id);
uint16_t turret_local_keys(CVehicle *v);
float turret_lean(const CVehicle *v);          // sudut meriam kita untuk medan lean paket 200, 0 = kenderaan tanpa meriam
void turret_told(uint16_t id, float lean);     // medan lean paket 200 pemandu kenderaan bermeriam
uint16_t vehicle_weapon_local_keys(CVehicle *v);
// S9j (hydraulics_gta.cpp): hidraulik kereta pemain lain setiap frame (HydraulicControl GTA dengan kayu dari sync 200)
// + buang; pemain sendiri: KEY_ANALOG_* dari butang hidraulik GTA / kayu kanan joypad
void hydraulics_remote_frame(uint16_t id, CVehicle *v, uint16_t vehicle, bool stale);
void hydraulics_remote_cleanup(uint16_t id);
uint16_t hydraulics_local_keys(CVehicle *v);
int hydraulics_high(CVehicle *v);              // 1 = terangkat, 0 = rendah, -1 = kereta tanpa hidraulik
void hydraulics_told(uint16_t id, int high);
// Audit S0-S14 (engine_gta.cpp): enjin mati ikut server (setiap frame dari vehicle_engine_lights), kekunci sebenar masa
// enjin mati + suis asap, kipas / enjin / kemudi kapal terbang + bot pemain lain (speed = kelajuan kipas yang disimpan
// pemanggil), kekunci sync baru pemain lain
void engine_state(uint16_t id, CVehicle *v, bool off);
bool engine_off(uint16_t id);
uint16_t engine_local_keys(CVehicle *v);
void engine_remote(uint16_t id, CVehicle *v, const InCar &d, float &speed, bool stale);
void engine_remote_keys(CVehicle *v, uint16_t before, uint16_t now);
bool rc_driver(const CPed *ped);  // memandu kenderaan RC: ped tak dilukis (mod RC SA-MP)
// Audit pusingan kedua (remote_driver_gta.cpp): had sudut roda depan masa laju (0..1), bahagian bergerak (garpu forklift,
// bilah jentolak ...) ikut KEY_ANALOG_UP / DOWN (pintu mc_samp_moving_part) dan kekunci yang sama untuk pemain sendiri
float steer_limit(CVehicle *v, float angle);
bool remote_burnout(const CVehicle *v, uint16_t keys);  // dia memecut dan membrek serentak semasa berhenti: tayar berpusing di tempat
uint16_t moving_part_local_keys(CVehicle *v);
// Keadaan yang kekal selepas kekuncinya dilepas (hidraulik, lampu suluh, asap, garpu, bilah ...) dalam medan lean paket 200, 0 = tiada
float vehicle_state_lean(CVehicle *v);
// Rupa yang GTA pilih secara rawak semasa kenderaan dicipta, sama di semua telefon (vehicle_looks_gta.cpp)
void vehicle_looks_begin(uint16_t id, int32_t model);
void vehicle_looks_end(uint16_t id, CVehicle *v);
void vehicle_state_told(uint16_t id, CVehicle *v, float lean);
void searchlight_remote_keys(const CVehicle *v, uint16_t before, uint16_t now);  // Police Maverick: KEY_CROUCH baru
uint16_t remote_drive_keys(uint16_t id);  // remote_vehicle_gta.cpp: kekunci 200 terakhir pemandu, 0 = senyap
// Lompat BMX / basikal (bmx_gta.cpp): KEY_ACTION, macam butang L1 PC
// kayuh laju: telefon = butang kayuh ditahan semasa lurus, PC = W diketuk berulang kali
struct BikeSprint
{
    bool held = false, no_sprint = false;  // gas ditekan; dia menahannya tetapi lajunya bukan laju kayuhan kuat (PC)
    uint8_t taps = 0;
    uint32_t tap_ms = 0;
    float his = 0.0f, ours = 0.0f, push = 0.0f, frames = 0.0f;
};
void bmx_remote_frame(CVehicle *v, CPed *ped, uint16_t keys, BikeSprint &s);
void bmx_remote_measure(const CVehicle *v, BikeSprint &s, float his, float ours, float frames);  // laju yang didapat antara dua paket
uint16_t bmx_local_keys(CVehicle *v);
bool npc_driven(const CVehicle *v);  // seat_gta.cpp: pemandu = bot server (ConnectNPC): tak boleh dirampas (SA-MP PC)
// Audit S0-S14 (ground_gta.cpp): entiti ni dalam 200 m dan kolisi + bangunan di kedudukannya sudah dimuat. Ped = kawasan
// dalaman kita sekarang (server hanya tunjuk ped berdekatan; kawasan ped sendiri sentiasa 0)
bool ground_ready(CPhysical *e);
// S6a (vehicle_gta.cpp): kenderaan GTA untuk id SA-MP (NULL = tiada / dibuang GTA) dan sebaliknya (0xFFFF = bukan
// kenderaan server)
CVehicle *vehicle_of(uint16_t id);
uint16_t vehicle_id_of(const CVehicle *v);
// client lama CQuaternion::SetFromMatrix (sync on-foot 207 + pemandu 200) dan GetMatrix (songsang: kanan, hadapan, atas)
void quat_from_matrix(const CMatrix &m, float &qw, float &qx, float &qy, float &qz);
void matrix_from_quat(float w, float x, float y, float z, CVector &right, CVector &fwd, CVector &up);
// S6b (remote_vehicle_gta.cpp): ped pemain lain dalam kenderaan, setiap frame dari remote_process (pemandu: kenderaan
// ikut sync 200) dan bila ped dibuang
void vehicle_remote_apply(uint16_t id, CPed *ped, uint32_t now);
void vehicle_remote_cleanup(uint16_t id);
void vehicle_remote_moved(uint16_t vehicle, const CVector &to);
void vehicle_remote_turned(uint16_t vehicle, const CMatrix &m);
// number_guard_gta.cpp: setiap frame sebelum pemain lain digerakkan. Kenderaan / ped yang kedudukan, laju atau arahnya bukan
// nombor lagi kembali ke keadaan elok terakhir
void number_guard();
// S8a (vehicle_mods_gta.cpp): kenderaan addsiren. siren_creating(true) sepanjang kenderaan dibina (audio GTA tanya
// UsesSiren dalam constructor), siren_add lepas dibina, siren_remove sebelum dibuang.
void siren_creating(bool on);
void siren_add(const CVehicle *v);
void siren_remove(const CVehicle *v);
// S12b (object_gta.cpp): objek GTA untuk id objek server (NULL = tiada / belum dicipta) dan sebaliknya (0xFFFF = bukan
// objek server). Untuk surfing objek (surf_gta.cpp, remote_gta.cpp).
CObject *object_entity(uint16_t id);
uint16_t object_id_of(const CEntity *e);
// S12d (material_gta.cpp): bahan objek ikut entiti GTA (indeks 0..15, tekstur dipegang, warna ABGR; kedua-dua kosong
// = bahan asal), dipakai dalam pintu render #45. Dibuang sebelum objek dipadam.
void materials_set(const CEntity *e, int index, RwTexture *texture, uint32_t abgr);
void materials_clear(const CEntity *e);
// texture_gta.cpp: tekstur ikut nama TXD + nama tekstur macam PC; refCount + 1 (lepas = RwTextureDestroy), NULL = tiada, from = nama
// pangkalan. find_sprite = sprite TextDraw (models/txd), find_texture = bahan objek (TXD model yang server sebut).
RwTexture *find_sprite(const char *txd, const char *texture, const char **from);
RwTexture *find_texture(int model, const char *txd, const char *texture, const char **from);
// S12e (material_gta.cpp): tekstur teks bahan dikongsi ikut kunci teras. find: refCount + 1, NULL = belum ada.
// create: gambar RGBA (baris 0 atas) jadi tekstur 8888, disimpan dalam cache, refCount + 1 untuk pemanggil; NULL =
// gagal. Lepas = materials_set / materials_clear (cache dibuang bila slot terakhir dilepas).
RwTexture *text_texture_find(uint64_t key);
RwTexture *text_texture_create(uint64_t key, int width, int height, const uint8_t *rgba);
RwTexture *blank_texture();  // telus penuh (SetObjectMaterial model 0), refCount + 1 untuk pemanggil; NULL = gagal
// Atlas alfa 8-bit teras -> tekstur 8888 putih + alfa (nametags_gta.cpp; S13 gizmo editor objek guna juga). NULL = gagal.
RwTexture *alpha_texture(const uint8_t *alpha, int width, int height);
// S13 (object_edit_gta.cpp): pemegang editor objek + kurungan mod pilih, pas 2D GTA lepas textdraw; butang tindakan GTA
// disorok semula lepas kerja game frame ni (pintu #46).
void draw_object_edit();
void object_edit_after_process();
// S12f hujung CGame::Process (pintu #46): building_gta.cpp sorok entiti peta baru yang padan RemoveBuilding + tulis
// semula yang disorok; object_gta.cpp pasang semula salinan CObjectInfo kamera tembus.
void buildings_process();
void objects_after_process();
// S16b: HUD + radar GTA (player_gta.cpp, sama macam skrin muat / pilih kelas; spawn tunjuk semula). spectate_gta.cpp:
// hujung CGame::Process (pintu #46), badan penonton disorok lepas CCamera::CamControl menunjuknya semula.
void local_hud(bool show);
void spectate_after_process();
// S14 (remote_gta.cpp): radar GTA penuh = satu blip pemain di luar strim dibuang (dibuat semula oleh MarkersSync 208 bila
// ada tempat). false = tiada blip begitu.
bool remote_give_up_marker();
}  // namespace game
}  // namespace mcsamp
