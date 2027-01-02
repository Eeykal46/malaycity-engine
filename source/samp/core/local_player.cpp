// C++, source/samp/core/local_player.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Pemain sendiri SA-MP 0.3.7, fasa S2 (docs/SAMP_FASA.md). Ditulis semula dari client Android lama
// (net/localplayer.cpp: Process, ProcessClassSelection, HandleClassSelection, Spawn, SendNext/PrevClass, SendSpawn,
// SendWastedNotification, UpdateRemoteInterior; net/netrpc.cpp: RequestClass, RequestSpawn; net/scriptrpc.cpp:
// ScrSetSpawnInfo, ScrSetPlayerPos/PosFindZ/FacingAngle/Skin/Interior/Health/Armour, ScrTogglePlayerControllable,
// ScrSetCameraPos/LookAt/BehindPlayer, ScrForceSpawnSelection), tanpa kod GTA: kerja dalam game lewat game.h.
// Format paket disemak dengan open.mp (Shared/NetCode/class.hpp + core.hpp) dan pengendali server (player_pool.hpp,
// Components/Classes): RequestClass dan RequestSpawn tak dijawab server bila pemain dah spawn dan belum mati, jadi
// mati asas (RPC 53) masuk S2 supaya ForceClassSelection dan spawn semula boleh jalan. Pembunuh + kill feed: S9.
#include "local_player.h"

#include "actors.h"
#include "camera.h"
#include "camera_target.h"
#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "dialogs.h"
#include "keys.h"
#include "numbers.h"
#include "player_state.h"
#include "vehicles.h"
#include "weapons.h"
#include "remote_players.h"
#include "passenger_button.h"
#include "special_action.h"
#include "spectate.h"
#include "surfing.h"
#include "sync_rate.h"
#include "crash_trace.h"
#include "vehicle_mods.h"
#include "vehicle_state.h"
#include "vehicle_sync.h"

#include "PacketEnumerations.h"

#include <chrono>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace
{
using namespace mcsamp;

constexpr uint16_t InvalidPlayer = 0xFFFF;         // INVALID_PLAYER_ID
constexpr uint32_t WaitAfterDeath = 1000;       // ms: animasi mati mesti bermula dulu sebelum semak "dah hidup"
constexpr uint32_t DeathFlowLimit = 6000;         // ms: aliran mati GTA tak bermula langsung -> hidupkan terus
constexpr int SoundNext = 1052, SoundPrev = 1053;  // client lama SendNextClass / SendPrevClass
constexpr uint32_t KeepAlive = 500;              // ms: sync dihantar walau tak berubah (client lama R5 NeedsToUpdate)
constexpr uint32_t StatsInterval = 1000;         // ms: paket 205 bila wang / mabuk berubah
constexpr uint32_t StatsRepeat = 5000;           // ms: paket 205 dihantar semula walau tak berubah

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

SpawnInfo Info;
bool HasInfo;          // m_bHasSpawnInfo
int SelectedClass;             // m_iSelectedClass
int ShownSkin = -1;    // skin kelas terpilih (jawapan RequestClass), -1 = belum ada: info pulau skrin pilih kelas
bool ClearedToSpawn;       // m_bClearedToSpawn: jawapan RequestClass "boleh"
bool WaitingClassReply;    // RequestClass dihantar, jawapan belum sampai: ketikan disimpan, bukan dibuang (ping tinggi)
int KeptSteps;             // anak panah yang diketik semasa menunggu (+1 seterusnya, -1 sebelum)
bool KeptSpawn;            // SPAWN diketik semasa menunggu
bool WaitingSpawnReply;      // m_bWaitingForSpawnRequestReply
bool ScreenOpen;            // m_bSpawnDialogShowed: skrin pilih kelas mcui terbuka
uint32_t ClassTime;         // pilih kelas bermula
constexpr uint32_t ClassKeyWait = 2000;  // ms: kekunci yang masih ditekan sejak bermain bukan pilihan
bool Active;            // m_bIsActive: dah spawn dan hidup
bool Wasted;             // m_bIsWasted
bool Frozen;             // TogglePlayerControllable(0) sejak spawn
bool WantsAnotherClass;    // m_bWantsAnotherClass (ForceClassSelection)
bool FirstSpawn = true;   // bFirstSpawn: spawn pertama tak panggil SetInitialState (client lama: sekali setiap app)
bool LoadingScreenReady;        // skrin muat (kamera atas LS) sudah disedia untuk tempoh tak tersambung ni
bool ForcedRevive;       // aliran mati GTA tak bermula: health dipulihkan terus (sekali setiap kematian)
uint8_t Interior;      // m_byteCurInterior: interior terakhir dilapor ke server (RPC 118)
uint32_t DeathTime;
uint32_t SpawnAskTime;  // RequestSpawn terakhir dihantar
constexpr uint32_t SpawnAskLimit = 3000;  // ms: lepas ni butang SPAWN boleh minta semula walau tiada jawapan
uint32_t SpawnTime;  // S9k B1: nama kawasan ikut server 1 s lepas spawn (client lama m_iDisplayZoneTick)
unsigned SpawnCount, DeathCount, ScreenCount;
std::string LastUi;  // JSON "spawn" terakhir ke mcui (elak hantar berulang)
char Status[48];

// had log RPC skrip: sesetengah gamemode panggil SetPlayerPos / SetPlayerHealth kerap
unsigned ScriptLogCount;
bool log_script()
{
    ++ScriptLogCount;
    return ScriptLogCount <= 80 || ScriptLogCount % 100 == 0;
}

bool valid(float a)
{
    return std::isfinite(a) && std::fabs(a) < 100000.0f;
}

int class_count()
{
    const int n = settings().spawns_available;
    return n > 0 ? n : 1;
}

int class_after(int steps)
{
    const int n = class_count();
    return ((SelectedClass + steps) % n + n) % n;
}

// ---------------------------------------------------------------- UI mcui

// "spawn": {"v":1,"c":<kelas 1..n>,"n":<bilangan kelas server>,"s":<skin, -1 belum tahu>} atau {"v":0}
void ui_spawn()
{
    char j[96];
    if (ScreenOpen)
        snprintf(j, sizeof(j), "{\"v\":1,\"c\":%d,\"n\":%d,\"s\":%d}", class_after(KeptSteps) + 1,
                 (int)settings().spawns_available, KeptSteps ? -1 : ShownSkin);
    else
        snprintf(j, sizeof(j), "{\"v\":0}");
    if (LastUi == j)
        return;
    LastUi = j;
    mc_ui_send("spawn", j);
}

// Notis pulau sekejap (gaya launcher, English; notis lain, chat lain): note_srv mcui terima rentetan JSON.
void note(const char *kind, const char *text)
{
    char j[160];
    snprintf(j, sizeof(j), "\"{\\\"k\\\":\\\"%s\\\",\\\"t\\\":\\\"%s\\\",\\\"ms\\\":3000}\"", kind, text);
    mc_ui_send("note_srv", j);
}

void error_notice(const char *text)
{
    note("err", text);
}

// S9k B1 (R5 / client lama CLocalPlayer::Process): nama kawasan GTA tersorok masa sambung, mati dan pilih kelas; 1 s lepas
// spawn ikut InitGame EnableZoneNames. Dipanggil setiap frame (skrip tak boleh hidupkan semula), log bila berubah.
int ZoneNamesShown = -1;
void zone_names_update(bool show)
{
    game::zone_names(show);
    if (ZoneNamesShown == (int)show)
        return;
    ZoneNamesShown = show;
    mc_samp_log("zone names (GTA area names): %s (server EnableZoneNames %d)", show ? "shown" : "hidden",
                (int)settings().zone_names);
}

void open_screen()
{
    if (ScreenOpen)
        return;
    ScreenOpen = true;
    ScreenCount++;
    mc_samp_log("class selection screen opened #%u (class %d/%d)", ScreenCount, SelectedClass + 1, class_count());
    ui_spawn();
}

void close_screen()
{
    if (!ScreenOpen)
        return;
    ScreenOpen = false;
    ui_spawn();
}

// ---------------------------------------------------------------- client -> server

void request_class(int k)
{
    RakNet::BitStream bs;
    bs.Write((int32_t)k);  // int32 macam client lama (open.mp baca uint16: bait rendah sama)
    send_rpc(&RPC_RequestClass, bs, RELIABLE);
    WaitingClassReply = true;
    mc_samp_log("RequestClass class %d sent", k);
}

void request_spawn()
{
    RakNet::BitStream bs;
    send_rpc(&RPC_RequestSpawn, bs, RELIABLE);
    SpawnAskTime = now_ms();
    WaitingSpawnReply = true;
    mc_samp_log("RequestSpawn sent (class %d)", SelectedClass);
}

void step_class(int steps)
{
    ClearedToSpawn = false;
    SelectedClass = class_after(steps);
    ShownSkin = -1;
    request_class(SelectedClass);
}

void forget_taps()
{
    KeptSteps = 0;
    KeptSpawn = false;
}

// Jawapan RequestClass sampai: buat apa yang diketik semasa menunggu
void kept_taps()
{
    const int steps = KeptSteps;
    if (!ClearedToSpawn || !ScreenOpen)
    {
        forget_taps();
        return;
    }
    KeptSteps = 0;
    if (class_after(steps) != SelectedClass)
        step_class(steps);  // SPAWN (kalau ada) tunggu jawapan kelas ni
    else if (KeptSpawn)
    {
        KeptSpawn = false;
        request_spawn();
    }
}

// client lama HandleClassSelection
void class_selection()
{
    ClearedToSpawn = false;
    ClassTime = now_ms();
    forget_taps();
    game::class_selection();
}

// client lama CLocalPlayer::Spawn
bool spawn()
{
    if (!HasInfo)
    {
        mc_samp_log("spawn ignored: no spawn info (RequestClass reply / SetSpawnInfo not received yet)");
        return false;
    }
    if (!game::ped_exists())
    {
        mc_samp_log("spawn ignored: player ped does not exist yet");
        return false;
    }
    close_screen();
    const bool first = FirstSpawn;
    FirstSpawn = false;
    surf_local_reset("spawn");  // S8c
    special_action_stop("spawn");  // PC Spawn: special action 0, gari dibuka
    camera_detach("spawn");        // S16a
    game::spawn(Info, first);
    spectate_view_lost();  // S16b: spawn tak hentikan mod tonton (PC); kamera dia dipasang semula
    Wasted = false;
    Active = true;
    Frozen = false;
    SpawnTime = now_ms();
    WaitingSpawnReply = false;
    ForcedRevive = false;

    RakNet::BitStream bs;
    send_rpc(&RPC_Spawn, bs, RELIABLE_ORDERED);
    SpawnCount++;
    mc_samp_log("Spawn #%u: skin %d at (%.2f, %.2f, %.2f) angle %.1f, team %u, weapons %d/%d/%d%s; RPC 52 sent",
                SpawnCount, (int)Info.skin, Info.x, Info.y, Info.z, Info.angle, (unsigned)Info.team,
                (int)Info.weapons[0], (int)Info.weapons[1], (int)Info.weapons[2], first ? " (first)" : "");
    return true;
}

void send_onfoot(uint32_t now, bool stopped = false, bool dying = false);

// client lama: kesan mati dalam CLocalPlayer::Process + SendWastedNotification
void on_death(uint32_t now)
{
    if (spectating())
    {
        // SetPlayerHealth 0 semasa menonton: PC spawn dulu (RPC 52), kemudian mati macam biasa
        spectate_stop("death");
        spawn();
    }
    uint16_t killer = InvalidPlayer;
    const uint8_t reason = game::death_cause(killer);  // S9a: pembunuh pemain lain (client lama penuh)
    vehicles_local_last_sync(now);
    send_onfoot(now, false, true);  // tempat dan laju badannya: di skrin orang lain ia terpelanting ke tempat yang sama
    RakNet::BitStream bs;
    bs.Write(reason);
    bs.Write(killer);
    send_rpc(&RPC_Death, bs, RELIABLE_ORDERED);
    Active = false;
    Wasted = true;
    DeathTime = now;
    ForcedRevive = false;
    DeathCount++;
    surf_local_reset("death");  // S8c
    special_action_stop("death");  // PC: jetpack, telefon, angkat barang dihentikan bila mati
    drunk_reset();                 // PC: tahap mabuk 0 bila mati
    game::set_controllable(true);  // client lama: TogglePlayerControllable(true) sebelum aliran mati GTA
    game::kill();
    char who[80] = "no killer";
    if (killer != InvalidPlayer)
    {
        char name[64];
        remote_name(killer, name, sizeof(name));
        std::snprintf(who, sizeof(who), "killer %s (id %u)", name, (unsigned)killer);
    }
    mc_samp_log("death #%u: RPC 53 sent (reason %u, %s), %s", DeathCount, (unsigned)reason, who,
                WantsAnotherClass ? "after respawn: class selection (ForceClassSelection)"
                              : (ClearedToSpawn ? "after respawn: spawn again" : "after respawn: class selection"));
}

// ---------------------------------------------------------------- RPC server -> client

// PLAYER_SPAWN_INFO 0.3.7 (open.mp SetSpawnInfo / PlayerRequestClassResponse tanpa DL)
bool read_info(RakNet::BitStream &bs, SpawnInfo &s)
{
    bs.Read(s.team);
    bs.Read(s.skin);
    bs.Read(s.unknown);
    bs.Read(s.x);
    bs.Read(s.y);
    bs.Read(s.z);
    bs.Read(s.angle);
    for (int i = 0; i < 3; i++)
        bs.Read(s.weapons[i]);
    bool ok = true;
    for (int i = 0; i < 3; i++)
        ok = bs.Read(s.ammo[i]) && ok;
    return ok && valid(s.x) && valid(s.y) && valid(s.z) && angle_value(s.angle);
}

// RPC 128 jawapan: u8 boleh + PLAYER_SPAWN_INFO (client lama RequestClass + HandleClassSelectionOutcome)
void rpc_request_class(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t allowed = 0;
    SpawnInfo s;
    bs.Read(allowed);
    const bool enough = read_info(bs, s);
    if (allowed && enough)
    {
        Info = s;
        HasInfo = true;
        ClearedToSpawn = true;
        ShownSkin = s.skin;
        game::clear_weapons();
        game::skin(s.skin);
    }
    mc_samp_log("RequestClass class %d: allowed %u, skin %d, pos (%.2f, %.2f, %.2f) angle %.1f, weapons %d/%d/%d%s", SelectedClass,
                (unsigned)allowed, (int)s.skin, s.x, s.y, s.z, s.angle, (int)s.weapons[0], (int)s.weapons[1],
                (int)s.weapons[2], enough ? "" : " (SHORT / invalid, ignored)");
    WaitingClassReply = false;
    kept_taps();
    ui_spawn();
}

// RPC 129: jawapan RequestSpawn (0 tolak, 1 boleh) atau SpawnPlayer server (2). open.mp tulis uint32: bait pertama
// sama dengan uint8 client lama.
void rpc_request_spawn(RPCParameters *r)
{
    READ_RPC(r);
    uint8_t reply = 0;
    bs.Read(reply);
    if (reply == 2 || (reply && WaitingSpawnReply))
    {
        mc_samp_log("RequestSpawn: reply %u (%s), spawn", (unsigned)reply, reply == 2 ? "SpawnPlayer server" : "allowed");
        spawn();
        return;
    }
    const bool was_waiting = WaitingSpawnReply;
    WaitingSpawnReply = false;
    mc_samp_log("RequestSpawn denied: reply %u%s", (unsigned)reply, was_waiting ? "" : " (not waiting)");
    if (ScreenOpen && reply == 0)
        error_notice("Spawn denied");
}

// RPC 68
void rpc_set_spawn_info(RPCParameters *r)
{
    READ_RPC(r);
    SpawnInfo s;
    if (!read_info(bs, s))
    {
        mc_samp_log("SetSpawnInfo short / invalid, ignored");
        return;
    }
    Info = s;
    HasInfo = true;
    mc_samp_log("SetSpawnInfo: skin %d, pos (%.2f, %.2f, %.2f) angle %.1f, team %u, weapons %d/%d/%d", (int)s.skin,
                s.x, s.y, s.z, s.angle, (unsigned)s.team, (int)s.weapons[0], (int)s.weapons[1], (int)s.weapons[2]);
}

// RPC 74: tiada data. Berkesan bila pemain hidup semula lepas mati (SA-MP: "sehingga spawn seterusnya").
void rpc_force_class(RPCParameters *r)
{
    (void)r;
    WantsAnotherClass = true;
    mc_samp_log("ForceClassSelection: class selection after death / next spawn");
}

bool read_vec(RPCParameters *r, float &x, float &y, float &z)
{
    READ_RPC(r);
    return bs.Read(x) && bs.Read(y) && bs.Read(z) && valid(x) && valid(y) && valid(z);
}

void rpc_pos(RPCParameters *r)  // 12
{
    float x, y, z;
    if (!read_vec(r, x, y, z))
        return;
    if (log_script())
        mc_samp_log("SetPlayerPos (%.2f, %.2f, %.2f)", x, y, z);
    surf_local_reset("SetPlayerPos");  // S8c: R5 ScrSetPlayerPosition (kalau tak, kunci tarik ped balik ke kenderaan)
    game::set_position(x, y, z);
}

void rpc_pos_find_z(RPCParameters *r)  // 13
{
    float x, y, z;
    if (!read_vec(r, x, y, z))
        return;
    if (log_script())
        mc_samp_log("SetPlayerPosFindZ (%.2f, %.2f, %.2f)", x, y, z);
    surf_local_reset("SetPlayerPosFindZ");  // S8c
    game::set_position_find_z(x, y, z);
}

void rpc_facing_angle(RPCParameters *r)  // 19
{
    READ_RPC(r);
    float a = 0.0f;
    if (!bs.Read(a) || !angle_value(a))
        return;
    if (log_script())
        mc_samp_log("SetPlayerFacingAngle %.1f", a);
    game::angle(a);
}

void rpc_skin(RPCParameters *r)  // 153: u32 id pemain + u32 skin (0.3.7)
{
    READ_RPC(r);
    uint32_t id = 0, skin = 0;
    if (!bs.Read(id) || !bs.Read(skin))
        return;
    if (id != settings().my_id)
    {
        if (log_script())
            mc_samp_log("SetPlayerSkin id %u skin %u: other player%s", (unsigned)id, (unsigned)skin,
                        remote_streamed((uint16_t)id) ? "" : " (not streamed)");
        remote_skin_rpc((uint16_t)id, (int32_t)skin);  // S3
        return;
    }
    if (log_script())
        mc_samp_log("SetPlayerSkin (self) %u", (unsigned)skin);
    game::skin((int32_t)skin);
}

void rpc_interior(RPCParameters *r)  // 156
{
    READ_RPC(r);
    uint8_t i = 0;
    if (!bs.Read(i))
        return;
    if (log_script())
        mc_samp_log("SetPlayerInterior %u", (unsigned)i);
    game::interior(i);
}

void rpc_controllable(RPCParameters *r)  // 15
{
    READ_RPC(r);
    uint8_t allowed = 1;
    if (!bs.Read(allowed))
        return;
    if (log_script())
        mc_samp_log("TogglePlayerControllable %u", (unsigned)allowed);
    Frozen = !allowed;
    game::set_controllable(allowed != 0);
}

void rpc_health(RPCParameters *r)  // 14
{
    READ_RPC(r);
    float h = 0.0f;
    if (!bs.Read(h) || !health_value(h))
        return;
    if (log_script())
        mc_samp_log("SetPlayerHealth %.1f", h);
    game::health(h);
}

void rpc_armour(RPCParameters *r)  // 66
{
    READ_RPC(r);
    float a = 0.0f;
    if (!bs.Read(a) || !health_value(a))
        return;
    if (log_script())
        mc_samp_log("SetPlayerArmour %.1f", a);
    game::armour(a);
}

void rpc_camera_pos(RPCParameters *r)  // 157
{
    float x, y, z;
    if (!read_vec(r, x, y, z))
        return;
    if (log_script())
        mc_samp_log("SetPlayerCameraPos (%.2f, %.2f, %.2f)", x, y, z);
    camera_detach("SetPlayerCameraPos");  // S16a
    game::camera_position(x, y, z);
}

void rpc_camera_look_at(RPCParameters *r)  // 158: vec3 + u8 jenis (1 gerak, 2 potong)
{
    READ_RPC(r);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    uint8_t type = 2;
    if (!bs.Read(x) || !bs.Read(y) || !bs.Read(z) || !valid(x) || !valid(y) || !valid(z))
        return;
    bs.Read(type);
    if (type < 1 || type > 2)
        type = 2;  // client lama
    if (log_script())
        mc_samp_log("SetPlayerCameraLookAt (%.2f, %.2f, %.2f) type %u", x, y, z, (unsigned)type);
    camera_detach("SetPlayerCameraLookAt");  // S16a
    game::camera_look_at(x, y, z, type);
    spectate_view_placed();  // S16b
}

void rpc_camera_behind(RPCParameters *r)  // 162
{
    (void)r;
    if (log_script())
        mc_samp_log("SetCameraBehindPlayer%s", spectating() ? " while spectating: spectator view kept" : "");
    camera_detach("SetCameraBehindPlayer");  // S16a
    if (spectating())
        spectate_view_lost();  // badan sendiri disimpan atas kamera: kamera yang ikut dia akan memanjat tanpa henti
    else
        game::camera_behind();
}

// ---------------------------------------------------------------- S3 sync on-foot + statistik

OnFoot LastSent;
bool HasSent;
uint32_t LastSendTime, SyncSent, LastStatsTime, LastStatsSent;
SyncClock OnFootClock;
Repeat OnFootRepeat;
int32_t LastMoney = -1, LastDrunk = -1;

bool close_to(float a, float b)
{
    return std::fabs(a - b) < 0.00001f;
}

bool same_sync(const OnFoot &a, const OnFoot &b)
{
    return a.lr == b.lr && a.ud == b.ud && a.keys == b.keys && close_to(a.x, b.x) && close_to(a.y, b.y) && close_to(a.z, b.z) &&
           close_to(a.qw, b.qw) && close_to(a.qx, b.qx) && close_to(a.qy, b.qy) && close_to(a.qz, b.qz) && a.health == b.health &&
           a.armour == b.armour && a.weapon == b.weapon && a.special_action == b.special_action &&
           close_to(a.vx, b.vx) && close_to(a.vy, b.vy) && close_to(a.vz, b.vz) && a.surf_id == b.surf_id &&
           a.animation == b.animation;
}

// client lama CLocalPlayer::SendOnFootFullSyncData + GetOptimumOnFootSendRate: kadar InitGame (LAN 15 ms) + bilangan
// pemain dalam strim; kekunci berubah = hantar terus (sync_rate.h). Paket 207 = 68 bait ONFOOT_SYNC_DATA.
void send_onfoot(uint32_t now, bool stopped, bool dying)
{
    OnFoot d;
    if (!game::local_onfoot(d, dying))
    {
        surf_local_reset("not on foot");  // S8c
        keys_not_on_foot();
        return;
    }
    // S8c surfing: kunci ped pada kenderaan yang ditumpang dulu (client lama UpdateSurfing), lepas tu sync dibaca semula
    // dan kenderaan di bawah + offset diisi (ProcessSurfing)
    if (!dying && surf_local_lock(d) && !game::local_onfoot(d))
        return;
    if (!dying)
        surf_local_fill(d);
    special_fill_onfoot(d);  // S5b: bait aksi khas (susunan client R5) + animasi u32 (jadual ID)
    keys_fill_onfoot(d);     // S5b: panel kekunci (ALT F 2 + YES / NO / CTRL_BACK)
    if (stopped || dying)
    {
        d.lr = d.ud = d.keys = 0;
        d.weapon &= 0x3F;
        HasSent = false;  // dihantar walaupun belum masanya
    }
    if (stopped)
        d.vx = d.vy = d.vz = 0.0f;
    if (dying && !d.health)
        d.health = 1;  // SA-MP PC tak pernah menghantar 0: matinya diberitahu oleh RPC 53
    const uint32_t rate = local_player_send_rate();
    // S5b: kekunci tambahan YES / NO / CTRL_BACK duduk dalam 2 bit atas bait senjata, jadi bait tu dikira sekali
    const bool keys = !HasSent || d.keys != LastSent.keys || d.weapon != LastSent.weapon ||
                      stick_jumped(LastSent.lr, LastSent.ud, d.lr, d.ud);
    if (!keys && !OnFootClock.due(now))
        return;
    const bool changed = !HasSent || !same_sync(d, LastSent);
    if (!changed && !OnFootRepeat.wanted() && now - LastSendTime < KeepAlive)
        return;
    OnFootRepeat.sent(changed);
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_PLAYER_SYNC);
    bs.Write(d.lr);
    bs.Write(d.ud);
    bs.Write(d.keys);
    bs.Write(d.x);
    bs.Write(d.y);
    bs.Write(d.z);
    bs.Write(d.qw);
    bs.Write(d.qx);
    bs.Write(d.qy);
    bs.Write(d.qz);
    bs.Write(d.health);
    bs.Write(d.armour);
    bs.Write(d.weapon);
    bs.Write(d.special_action);
    bs.Write(d.vx);
    bs.Write(d.vy);
    bs.Write(d.vz);
    bs.Write(d.sx);
    bs.Write(d.sy);
    bs.Write(d.sz);
    bs.Write(d.surf_id);
    bs.Write(d.animation);
    send_packet(bs, UNRELIABLE_SEQUENCED, 1);
    if (++SyncSent == 1)
        mc_samp_log("on-foot sync: first packet sent, pos (%.2f, %.2f, %.2f), health %u, rate %u ms", d.x, d.y, d.z,
                    (unsigned)d.health, (unsigned)rate);
    LastSent = d;
    HasSent = true;
    LastSendTime = now;
    OnFootClock.sent(now, rate);
}

// client lama UpdateRemoteInterior -> OnPlayerInteriorChange di server
void send_interior()
{
    const uint8_t i = game::interior();
    if (i == Interior)
        return;
    const uint8_t old = Interior;
    Interior = i;
    RakNet::BitStream bs;
    bs.Write(i);
    send_rpc(&RPC_SetInteriorId, bs, RELIABLE);
    mc_samp_log("interior changed %u -> %u: RPC 118 sent", (unsigned)old, (unsigned)i);
}

// client lama CLocalPlayer::SendStatsUpdate: paket 205 wang + tahap mabuk SA-MP (S5: player_state.cpp, 0..50000)
void send_stats(uint32_t now)
{
    if (now - LastStatsTime < StatsInterval)
        return;
    LastStatsTime = now;
    const int32_t money = game::money(), drunk = drunk_level();
    if (money == LastMoney && drunk == LastDrunk && now - LastStatsSent < StatsRepeat)
        return;
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_STATS_UPDATE);
    bs.Write(money);
    bs.Write(drunk);
    send_packet(bs, UNRELIABLE, 0);
    if (LastMoney == -1)
        mc_samp_log("stats: money %d, drunk level %d (packet 205)", (int)money, (int)drunk);
    LastMoney = money;
    LastDrunk = drunk;
    LastStatsSent = now;
}
}  // namespace

namespace mcsamp
{
void register_player_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_RequestClass, rpc_request_class);
    k->RegisterAsRemoteProcedureCall(&RPC_RequestSpawn, rpc_request_spawn);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetSpawnInfo, rpc_set_spawn_info);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrForceSpawnSelection, rpc_force_class);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerPos, rpc_pos);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerPosFindZ, rpc_pos_find_z);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerFacingAngle, rpc_facing_angle);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerSkin, rpc_skin);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetInterior, rpc_interior);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrTogglePlayerControllable, rpc_controllable);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerHealth, rpc_health);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerArmour, rpc_armour);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraPos, rpc_camera_pos);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraLookAt, rpc_camera_look_at);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetCameraBehindPlayer, rpc_camera_behind);
}

void local_player_process()
{
    const bool zones = state() == State::Connected && Active && settings().zone_names && now_ms() - SpawnTime >= 1000;
    zone_names_update(zones && game::ped_exists() && !game::ped_dead());  // S9k B1
    if (state() != State::Connected)
    {
        passenger_button_hide();  // S6c
        // client lama ProcessLoadingScreen: setiap frame selagi belum / tak tersambung (cari server, menyambung,
        // gmx, putus)
        if (!LoadingScreenReady)
            LoadingScreenReady = game::loading_screen_begin();
        game::loading_screen();
        return;
    }
    LoadingScreenReady = false;
    trace_stage("local player: game process (deferred skin / revive)");
    game::process();
    trace_stage("remote players: peds follow sync (S3, S5, S6b, S8c)");
    remote_players_process();  // S3: ped pemain lain ikut sync
    trace_stage("actors (S18a)");
    actors_process();          // S18a: sebelum animasi yang menunggu (aktor baru dicipta)
    trace_stage("player state (S5)");
    player_state_process();    // S5: mabuk setiap frame, animasi menunggu pustaka
    trace_stage("special actions (S5b)");
    keys_process();            // papan kekunci PC / gamepad: F, G, H
    special_action_process();  // S5b: tari, minum, butang F, had gari / angkat barang
    trace_stage("vehicle state (S7a)");
    vehicle_state_process(now_ms());  // S7a: kebal, mati, enjin / lampu, objektif, kerosakan pemandu (R5 setiap frame)
    trace_stage("vehicle mods colours (S8a)");
    vehicle_mods_process(now_ms());   // S8a: warna server dikekalkan (R5 UpdateColor setiap frame)
    trace_stage("local player: spawn / death / sync");
    if (!game::ped_exists())
    {
        passenger_button_hide();  // S6c
        return;
    }
    const uint32_t now = now_ms();

    if (Active)
    {
        if (game::ped_dead())
        {
            passenger_button_hide();  // S6c
            on_death(now);
            return;
        }
        send_interior();
        if (spectating())
        {
            // S16b: hanya 212 + 203 (tiada sync jalan kaki / kenderaan), sasaran kamera dan wang / mabuk (PC)
            trace_stage("spectating (S16b)");
            passenger_button_hide();
            spectate_process(now, true);
            camera_target_process(now);  // S16c
            send_stats(now);
            return;
        }
        trace_stage("local vehicle: enter / drive / passenger sync (S6a)");
        if (!vehicles_local_process(now))  // S6a: dalam kenderaan = sync 200 / 211, on-foot berhenti
        {
            trace_stage("local on-foot sync + surfing (S3, S8c)");
            send_onfoot(now);              // S3
        }
        else
            surf_local_reset("in a vehicle");  // S8c
        trace_stage("unoccupied vehicle sync (S7b)");
        vehicle_sync_process(now);         // S7b: sync 209 kenderaan kosong yang bergerak dekat kita
        trace_stage("passenger seat button (S6c)");
        passenger_button_process();        // S6c: lepas S6a (keadaan naik / duduk terkini)
        send_stats(now);
        trace_stage("weapons aim + update (S5c)");
        weapons_send(now);  // S5c: aim 203 + senjata 204 (pemandu: aim 500 ms sekali, S6a)
        camera_target_process(now);  // S16c
        return;
    }
    passenger_button_hide();  // S6c: mati / pilih kelas

    if (spectating())
    {
        // S16b: menonton sebelum spawn (kamera log masuk server RP) atau semasa mati (badan dibiar sampai aliran mati
        // GTA habis; spawn semula tetap jalan macam PC)
        trace_stage("spectating (S16b)");
        spectate_process(now, !Wasted);
        trace_stage("local player: spawn / death / sync");
    }

    if (Wasted)
    {
        if (now - DeathTime < WaitAfterDeath)
            return;
        if (game::ped_dying())
            return;
        if (game::ped_health() <= 0.0f)
        {
            // health 0 tapi GTA tak mulakan aliran mati (ped tak masuk animasi mati): jangan tersangkut
            if (!ForcedRevive && now - DeathTime >= DeathFlowLimit)
            {
                ForcedRevive = true;
                mc_samp_log("GTA death flow did not start within %u ms: health restored directly", DeathFlowLimit);
                game::health(100.0f);
            }
            if (ClearedToSpawn && !WantsAnotherClass)
                return;  // client lama: Spawn hanya bila health > 0
        }
        // SA-MP PC (samp.dll 0.3.7-R5, 0x10007d8b): spawn semula hanya kalau server pernah menjawab RequestClass "boleh". Server RP yang
        // terus SetSpawnInfo + SpawnPlayer tanpa jawapan tu: lepas mati pilih kelas dulu (OnPlayerRequestClass), dan skripnya spawn lagi
        if (ClearedToSpawn && !WantsAnotherClass)
        {
            mc_samp_log("respawn: spawn again");
            spawn();
        }
        else
        {
            mc_samp_log("respawn: class selection%s", WantsAnotherClass ? " (ForceClassSelection)" : "");
            Wasted = false;
            class_selection();
            WantsAnotherClass = false;
        }
        return;
    }

    if (spectating())
    {
        close_screen();  // S16b: pilih kelas dimulakan semula bila berhenti menonton tanpa maklumat spawn
        return;
    }

    // client lama ProcessClassSelection: skrin + minta kelas sekali bila belum spawn. SA-MP PC: selagi dialog server
    // terbuka (log masuk masa sambung), pilih kelas belum dimulakan (OnPlayerRequestClass lepas dialog dijawab)
    if (!ScreenOpen && !game::ped_dying() && !dialog_is_open())
    {
        open_screen();
        request_class(SelectedClass);
    }
}

void local_player_connected()
{
    mc_samp_log("local player: connected, class selection (%d classes on server)", (int)settings().spawns_available);
    class_selection();
}

void local_player_disconnected()
{
    close_screen();
    Active = false;
    Wasted = false;
    SelectedClass = 0;
    ShownSkin = -1;
    HasInfo = false;
    ClearedToSpawn = false;
    WaitingClassReply = false;
    forget_taps();
    WaitingSpawnReply = false;
    WantsAnotherClass = false;
    ForcedRevive = false;
    Interior = 0;
    LoadingScreenReady = false;
    HasSent = false;  // S3: sync + stats pertama dilog semula lepas sambung semula
    SyncSent = 0;
    LastSendTime = 0;
    OnFootClock.reset();
    OnFootRepeat.reset();
    LastStatsTime = 0;
    LastStatsSent = 0;
    LastMoney = -1;
    LastDrunk = -1;
    surf_local_reset("disconnected");  // S8c
    mc_samp_log("local player: reset (not connected), loading screen");
}

void local_player_button(SpawnButton b)
{
    if (state() != State::Connected || !ScreenOpen)
        return;
    const int step = b == SpawnButton::Next ? 1 : b == SpawnButton::Prev ? -1 : 0;
    // PC: anak panah + Shift hanya jalan bila server dah benarkan kelas sekarang. OnPlayerRequestClass return 0 (contoh
    // belum log masuk) = tak boleh tukar kelas atau spawn; dulu butang SPAWN masih boleh minta spawn
    if (!ClearedToSpawn && !WaitingClassReply)
    {
        mc_samp_log("class selection button ignored: the server has not allowed class %d", SelectedClass);
        return;
    }
    if (step)
        game::play_sound(step > 0 ? SoundNext : SoundPrev);
    if (!ClearedToSpawn)
    {
        KeptSteps += step;
        KeptSpawn = !step;
        ui_spawn();
        return;
    }
    if (step)
    {
        step_class(step);
        ui_spawn();
    }
    // PC tunggu jawapan sebelum minta lagi (ketik dua kali = OnPlayerRequestSpawn sekali)
    else if (!WaitingSpawnReply || now_ms() - SpawnAskTime >= SpawnAskLimit)
        request_spawn();
}

bool local_player_class_screen()
{
    return state() == State::Connected && ScreenOpen;
}

bool local_player_class_keys()
{
    return local_player_class_screen() && !dialog_is_open() && now_ms() - ClassTime >= ClassKeyWait;
}

bool local_player_class_answered()
{
    return ClearedToSpawn;
}

void local_player_resend_ui()
{
    LastUi.clear();
    ui_spawn();
}

bool local_player_spawned()
{
    return Active && !Wasted && !spectating();
}

void local_player_change_class()
{
    if (state() != State::Connected || !local_player_spawned() || WantsAnotherClass)
        return;
    WantsAnotherClass = true;
    mc_samp_log("F4: class selection after the next death");
    note("info", "Returning to class selection after next death");
}

void local_player_app_left()
{
    if (state() != State::Connected || !Active || spectating() || !game::ped_exists() || game::ped_dead())
        return;
    const uint32_t now = now_ms();
    // Paket sync tak dijamin sampai, dan selepas ni tiada lagi: kalau yang akhir hilang, dia terus berlari di skrin orang lain
    constexpr int Copies = 3;
    for (int i = 0; i < Copies; ++i)
        if (!vehicles_local_app_left(now))
            send_onfoot(now, true);
    mc_samp_log("app left: last sync sent, standing still");
}

uint32_t local_player_send_rate()
{
    // client lama GetOptimumOnFootSendRate: kadar InitGame (LAN 15 ms) + bilangan pemain dalam strim
    const ServerSettings &t = settings();
    return t.lan_mode ? 15u : (uint32_t)std::max<int32_t>(15, t.onfoot_rate) + (uint32_t)remote_streamed_count();
}

void local_player_after_spectating()
{
    if (state() != State::Connected)
        return;
    if (!WantsAnotherClass && spawn())
        return;
    mc_samp_log("spectating ended: class selection%s", WantsAnotherClass ? " (ForceClassSelection)" : ", no spawn info yet");
    WantsAnotherClass = false;
    Active = Wasted = false;
    class_selection();
}

bool local_player_frozen()
{
    return Frozen;
}

bool local_player_ever_spawned()
{
    return SpawnCount > 0;
}

void local_player_notice(const char *kind, const char *text)
{
    note(kind, text);
}

const char *local_player_status()
{
    if (state() != State::Connected)
        Status[0] = 0;
    else if (spectating())
        snprintf(Status, sizeof(Status), "%s", spectate_status());
    else if (Active)
        snprintf(Status, sizeof(Status), "spawn #%u", SpawnCount);
    else if (Wasted)
        snprintf(Status, sizeof(Status), "dead");
    else if (ScreenOpen)
        snprintf(Status, sizeof(Status), "class selection %d/%d", SelectedClass + 1, class_count());
    else
        Status[0] = 0;
    return Status;
}
}  // namespace mcsamp
