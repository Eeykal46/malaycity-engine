// C++, source/samp/core/special_action.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5b special action (special_action.h). Ditulis semula dari client Android lama (net/localplayer.cpp
// ApplySpecialAction, GetSpecialAction, Process bahagian tari / angkat tangan / telefon / kencing / stuff;
// net/remoteplayer.cpp ProcessSpecialActions + ProcessAnimation; game/playerped.cpp StartDancing, ProcessDancing,
// ApplyStuff, ProcessSpecialAction, GetNetworkAnimation, PlayNetworkAnimation) dan disemak dengan rekonstruksi client
// SA-MP PC 0.3.7-R5 (github.com/dashr9230/SA-MP saco: CPlayerPed::HandsUp guna -2 = tiada had masa, susunan
// CLocalPlayer::GetSpecialAction, CRemotePlayer aksi pemain lain). Tiada kod GTA: kerja dalam game lewat game.h.
#include "special_action.h"

#include "anim_names.h"
#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "local_player.h"
#include "player_state.h"
#include "spectate.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <string>
#include <unordered_map>

namespace mcsamp
{
namespace
{
using game::LocalPed;
namespace sa = game::special;

constexpr uint32_t StuffAnimTime = 3500;      // ms: satu teguk / sedut (client lama m_dwLastPerformStuffAnimTick)
constexpr int32_t DrinkDrunk = 1250;           // bir / wain: tahap mabuk naik (client lama ApplyStuff)
constexpr uint32_t DanceIdleWait = 500;        // ms: animasi tari asas tak diulang lebih kerap dari ni
constexpr uint32_t RemoteRetry = 500;          // ms: cuba lagi aksi pemain lain yang gagal mula (model belum dimuat)
constexpr uint32_t RemoteAnimStopWait = 1000;  // ms: client lama m_dwMcAnimStopTick

// client R5 / lama: pustaka + animasi asas setiap gaya tari (DANCE1..4), gerak ikut kayu bedik (8 arah x pecut)
const char DanceLibs[4][16] = {"WOP", "GFUNK", "RUNNINGMAN", "STRIP"};
const char DanceIdle[4][16] = {"DANCE_LOOP", "DANCE_LOOP", "DANCE_LOOP", "STR_Loop_B"};
const char DanceFemale[16][12] = {"DANCE_G1", "DANCE_G2",  "DANCE_G3",  "DANCE_G4",  "DANCE_G5",  "DANCE_G6",
                                  "DANCE_G7", "DANCE_G8",  "DANCE_G9",  "DANCE_G10", "DANCE_G11", "DANCE_G12",
                                  "DANCE_G13", "DANCE_G14", "DANCE_G15", "DANCE_G16"};
const char DanceMale[16][12] = {"DANCE_B1", "DANCE_B2",  "DANCE_B3",  "DANCE_B4",  "DANCE_B5",  "DANCE_B6",
                                "DANCE_B7", "DANCE_B8",  "DANCE_B9",  "DANCE_B10", "DANCE_B11", "DANCE_B12",
                                "DANCE_B13", "DANCE_B14", "DANCE_B15", "DANCE_B16"};
const char StripMoves[16][12] = {"strip_A", "strip_B", "strip_C", "strip_D", "strip_E", "strip_F", "strip_G", "STR_A2B",
                                 "STR_B2A", "STR_B2C", "STR_C1",  "STR_C2",  "STR_C2B", "STR_A2B", "STR_B2C", "STR_C2"};

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

const char *action_name(uint8_t a)
{
    switch (a)
    {
    case sa::None:
        return "NONE";
    case sa::Duck:
        return "DUCK";
    case sa::Jetpack:
        return "USEJETPACK";
    case sa::EnterVehicle:
        return "ENTER_VEHICLE";
    case sa::ExitVehicle:
        return "EXIT_VEHICLE";
    case 5:
        return "DANCE1";
    case 6:
        return "DANCE2";
    case 7:
        return "DANCE3";
    case 8:
        return "DANCE4";
    case sa::HandsUp:
        return "HANDSUP";
    case sa::Cellphone:
        return "USECELLPHONE";
    case sa::Sitting:
        return "SITTING";
    case sa::StopCellphone:
        return "STOPUSECELLPHONE";
    case sa::Beer:
        return "DRINK_BEER";
    case sa::Cigar:
        return "SMOKE_CIGGY";
    case sa::Wine:
        return "DRINK_WINE";
    case sa::Sprunk:
        return "DRINK_SPRUNK";
    case sa::Cuffed:
        return "CUFFED";
    case sa::Carry:
        return "CARRY";
    case sa::Pissing:
        return "PISSING";
    default:
        return "?";
    }
}

bool is_stuff(uint8_t a)
{
    return a == sa::Beer || a == sa::Cigar || a == sa::Wine || a == sa::Sprunk;
}

const char *name_of(uint16_t id)
{
    const char *n = player(id).name;
    return n[0] ? n : "?";
}

game::Animation make_anim(const char *lib, const char *name, float delta, bool loop, bool lock_x, bool lock_y,
                          bool freeze, int32_t time)
{
    game::Animation a;
    snprintf(a.lib, sizeof(a.lib), "%s", lib);
    snprintf(a.name, sizeof(a.name), "%s", name);
    a.delta = delta;
    a.loop = loop;
    a.lock_x = lock_x;
    a.lock_y = lock_y;
    a.freeze = freeze;
    a.time = time;
    return a;
}

// client R5 / lama CPlayerPed::ProcessSpecialAction: angkat barang = animasi separa badan atas ditahan (freeze, masa
// 1 ms: task habis, pose kekal, pemain boleh berjalan); berhenti = animasi sama tanpa freeze (hilang sendiri)
void carry_anim(int32_t who, bool on)
{
    play_animation(who, make_anim("CARRY", "crry_prtial", on ? 4.1f : 4.0f, false, false, false, on, 1),
                   on ? "carry" : "carry end");
}

// ---------------------------------------------------------------- pemain sendiri

int DanceStyle = -1;  // client R5 m_iDanceState / m_iDanceStyle: 0..3, -1 = tak menari
int DanceMove = -1;   // gerak terakhir (gerak sama tak diulang)
uint32_t DanceIdleAt;
bool Phone, Piss, Cuffed, Carry;  // client R5: tanda (bukan keadaan task GTA), dilapor dalam sync
uint8_t Stuff;                    // Beer / Cigar / Wine / Sprunk di tangan, 0 = tiada
bool StuffBusy;
uint32_t StuffAt;
uint32_t RestartAt;                  // semakan terakhir: telefon / kencing masih berjalan dalam GTA
constexpr uint32_t RestartWait = 500;
bool KeyStop, KeyUse;  // butang mcui, diproses frame seterusnya
bool WasDead;
std::string UiLast;
int PanelLast = -1;  // panel kekunci mcui terakhir dihantar (1 nampak, 0 sorok)
uint8_t LastReported;

void stop_dance(const char *why)
{
    if (DanceStyle < 0)
        return;
    DanceStyle = -1;
    DanceMove = -1;
    game::clear_animation(LocalPed);  // client R5 StopDancing: TeleportTo kedudukan sendiri (task dibuang)
    mc_samp_log("special action: dance stopped (%s)", why);
}

void stop_phone(const char *why)
{
    if (!Phone)
        return;
    Phone = false;
    game::special_stop(LocalPed, sa::Cellphone);
    mc_samp_log("special action: cellphone put away (%s)", why);
}

// client R5 / lama StartPissing: animasi PAULNMAC:PISS_LOOP berulang + kesan air "PETROLCAN" (jambatan)
game::Animation piss_anim()
{
    return make_anim("PAULNMAC", "PISS_LOOP", 4.0f, true, false, false, false, -1);
}

void stop_piss(const char *why)
{
    if (!Piss)
        return;
    Piss = false;
    game::special_stop(LocalPed, sa::Pissing);
    game::clear_animation(LocalPed);  // client R5 StopPissing: TeleportTo kedudukan sendiri
    mc_samp_log("special action: pissing stopped (%s)", why);
}

void stop_stuff(const char *why)
{
    if (!Stuff)
        return;
    const uint8_t s = Stuff;
    Stuff = 0;
    StuffBusy = false;
    game::special_stop(LocalPed, s);
    mc_samp_log("special action: %s dropped (%s)", action_name(s), why);
}

void stop_hands_up(const char *why)
{
    if (!game::special_has(LocalPed, sa::HandsUp))
        return;
    game::special_stop(LocalPed, sa::HandsUp);
    mc_samp_log("special action: hands down (%s)", why);
}

void stop_carry()
{
    if (!Carry)
        return;
    Carry = false;
    game::special_stop(LocalPed, sa::Carry);
    carry_anim(LocalPed, false);
}

void stop_cuffed()
{
    if (!Cuffed)
        return;
    Cuffed = false;
    game::special_stop(LocalPed, sa::Cuffed);
}

void start_dance(int style)
{
    DanceStyle = style;
    DanceMove = -1;
    DanceIdleAt = now_ms();
    // client R5 StartDancing (pemain sendiri): animasi asas, delta 16, berulang
    play_animation(LocalPed, make_anim(DanceLibs[style], DanceIdle[style], 16.0f, true, false, false, false, -1),
                   "dance");
}

// client R5 / lama CLocalPlayer::ApplySpecialAction (RPC 88): aksi lain dihentikan dulu, kemudian aksi baru
void apply_local(uint8_t action)
{
    const char *why = "special action changed";
    if (action != sa::Cellphone && action != sa::StopCellphone)
        stop_phone(why);
    if (action != sa::Jetpack && game::special_has(LocalPed, sa::Jetpack))
        game::special_stop(LocalPed, sa::Jetpack);
    if (action != sa::HandsUp)
        stop_hands_up(why);
    if (DanceStyle >= 0 && (action < sa::Dance1 || action > sa::Dance4))
        stop_dance(why);
    if (action != sa::Pissing)
        stop_piss(why);
    if (Stuff && !is_stuff(action))
        stop_stuff(why);
    if (action != sa::Cuffed)
        stop_cuffed();
    if (action != sa::Carry)
        stop_carry();

    bool ok = true;
    switch (action)
    {
    case sa::None:
        break;
    case sa::Cellphone:
        ok = Phone || game::special_start(LocalPed, sa::Cellphone);
        Phone = ok;
        break;
    case sa::StopCellphone:
        stop_phone("STOPUSECELLPHONE");
        break;
    case sa::Jetpack:
        ok = game::special_has(LocalPed, sa::Jetpack) || game::special_start(LocalPed, sa::Jetpack);
        break;
    case sa::HandsUp:
        ok = game::special_start(LocalPed, sa::HandsUp);
        break;
    case sa::Pissing:
        if (!Piss)
        {
            ok = game::special_start(LocalPed, sa::Pissing);
            if (ok)
                play_animation(LocalPed, piss_anim(), "piss");
        }
        Piss = ok;
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        ok = !game::ped_in_vehicle(LocalPed) && !game::special_has(LocalPed, sa::EnterVehicle);
        if (ok)
            start_dance(action - sa::Dance1);
        break;
    case sa::Beer:
    case sa::Cigar:
    case sa::Wine:
    case sa::Sprunk:
        if (Stuff && Stuff != action)
            mc_samp_log("special action: %s replaced by %s", action_name(Stuff), action_name(action));
        ok = game::special_start(LocalPed, action);  // objek lain di tangan diganti
        if (ok)
        {
            Stuff = action;
            StuffBusy = false;
        }
        else
            stop_stuff("new object not possible");  // objek lama (kalau ada) jangan tinggal separuh
        break;
    case sa::Cuffed:
        ok = game::special_start(LocalPed, sa::Cuffed);
        Cuffed = ok;
        break;
    case sa::Carry:
        ok = game::special_start(LocalPed, sa::Carry);
        Carry = ok;
        if (ok)
            carry_anim(LocalPed, true);
        break;
    default:
        // DUCK / ENTER_VEHICLE / EXIT_VEHICLE / SITTING: lapor sahaja (client R5 sama)
        mc_samp_log("SetPlayerSpecialAction %u %s: report-only action, ignored", (unsigned)action,
                    action_name(action));
        return;
    }
    mc_samp_log("SetPlayerSpecialAction %u %s%s", (unsigned)action, action_name(action),
                ok ? "" : ": not possible now (in, entering or leaving a vehicle, or no ped)");
}

void rpc_special(RPCParameters *r)  // 88: u8
{
    READ_RPC(r);
    uint8_t action = 0;
    if (!bs.Read(action))
        return;
    if (!game::ped_exists())
        return;
    apply_local(action);
}

void use_stuff(uint32_t now)
{
    // client lama ApplyStuff (KEY_FIRE): satu teguk / sedut setiap 3.5 s, bir + wain = mabuk + 1250
    if (StuffBusy && now - StuffAt < StuffAnimTime)
        return;
    if (game::animation_playing(LocalPed))
        return;
    if (Stuff == sa::Cigar)
        play_animation(LocalPed, make_anim("GANGS", "smkcig_prtl", 700.0f, false, false, false, false, 2750), "smoke");
    else
        play_animation(LocalPed,
                       make_anim("BAR", game::ped_female(LocalPed) ? "dnk_stndF_loop" : "dnk_stndM_loop", 4.0f, false,
                                 false, false, false, -1),
                       "drink");
    if (Stuff == sa::Beer || Stuff == sa::Wine)
        add_drunk(DrinkDrunk);
    StuffBusy = true;
    StuffAt = now;
}

// client R5 / lama CPlayerPed::ProcessDancing (pemain sendiri): animasi asas bila tiada animasi, gerak ikut kayu bedik
// (zon mati 32), kekunci pecut = gerak + 8, gerak sama tak diulang
void process_dance(uint32_t now)
{
    if (!game::animation_playing(LocalPed) && !animation_pending(LocalPed) && now - DanceIdleAt >= DanceIdleWait)
    {
        DanceIdleAt = now;
        play_animation(LocalPed,
                       make_anim(DanceLibs[DanceStyle], DanceIdle[DanceStyle], 4.0f, true, false, false, false, -1),
                       "dance");
    }
    int16_t lr = 0, ud = 0;
    bool sprint = false;
    game::local_stick(lr, ud, sprint);
    const bool up = ud < -32, down = ud > 32, left = lr < -32, right = lr > 32;
    int move;
    if (up && !left && !right)
        move = 0;
    else if (down && !left && !right)
        move = 1;
    else if (left && !up && !down)
        move = 2;
    else if (right && !up && !down)
        move = 3;
    else if (up && left)
        move = 4;
    else if (up && right)
        move = 5;
    else if (down && left)
        move = 6;
    else if (down && right)
        move = 7;
    else
        return;
    if (sprint)
        move += 8;
    if (move == DanceMove)
        return;
    DanceMove = move;
    const char *name = DanceStyle == 3                   ? StripMoves[move]
                       : game::ped_female(LocalPed) ? DanceFemale[move]
                                                         : DanceMale[move];
    play_animation(LocalPed, make_anim(DanceLibs[DanceStyle], name, 4.0f, false, false, false, false, -1),
                   "dance move");
}

void stop_all_local(const char *why, bool all)
{
    stop_dance(why);
    stop_hands_up(why);
    stop_phone(why);
    stop_piss(why);
    stop_stuff(why);
    if (all)
    {
        stop_cuffed();
        stop_carry();
        if (game::special_has(LocalPed, sa::Jetpack))
            game::special_stop(LocalPed, sa::Jetpack);
    }
}

// UI mcui panel kekunci: aksi yang F boleh hentikan + sama ada butang tumbuk = minum / hisap
void ui_update()
{
    const char *t = nullptr, *use = nullptr;
    if (DanceStyle >= 0)
        t = "STOP DANCE";
    else if (game::special_has(LocalPed, sa::HandsUp))
        t = "HANDS DOWN";
    else if (Phone)
        t = "PUT PHONE AWAY";
    else if (Piss)
        t = "STOP";
    else if (Stuff)
    {
        t = Stuff == sa::Cigar ? "DROP CIGAR" : "DROP BOTTLE";
        use = Stuff == sa::Cigar ? "SMOKE" : "SIP";
    }
    char json[96] = "null";
    if (t)
        snprintf(json, sizeof(json), "{\"f\":\"%s\",\"use\":\"%s\"}", t, use ? use : "");
    if (UiLast != json)
    {
        UiLast = json;
        mc_ui_send("sa", json);
    }
}

// ---------------------------------------------------------------- animasi sync (jadual ID)

std::unordered_map<uint32_t, uint16_t> NativeIds;  // kunci nama animasi GTA -> ID pertama dalam jadual (client R5)

uint16_t native_id(uint32_t key)
{
    if (NativeIds.empty())
        for (uint16_t i = 1; i <= AnimCount; ++i)
        {
            const char *sep = strchr(AnimNames[i], ':');
            if (sep && sep[1])
                NativeIds.emplace(game::anim_key(sep + 1), i);
        }
    const auto it = NativeIds.find(key);
    return it == NativeIds.end() ? 0 : it->second;
}

// client lama CPlayerPed::GetNetworkAnimation (ikut R5): task animasi bernama = ID jadual + bendera; animasi asli GTA
// = ID nama itu + delta 4 (di dalam air: sudut badan, body_animation_gta.cpp) + bit asli; tiada dalam jadual = 0xFFFFFFFF
// (pemain lain tak main semula)
uint32_t local_anim_value()
{
    game::NetAnim a;
    if (!game::local_animation(a))
        return 0;
    if (a.named)
    {
        static char last_lib[16], last_name[24];
        static uint16_t last_id;
        if (strcmp(a.lib, last_lib) != 0 || strcmp(a.name, last_name) != 0)
        {
            memcpy(last_lib, a.lib, sizeof(last_lib));
            memcpy(last_name, a.name, sizeof(last_name));
            last_id = anim_id(a.lib, a.name);
        }
        if (!last_id)
            return 0xFFFFFFFFu;
        AnimFlags f;
        f.delta = a.delta;
        f.loop = a.loop;
        f.lock_x = a.lock_x;
        f.lock_y = a.lock_y;
        f.freeze = a.freeze;
        f.time = a.time;
        return (uint32_t)last_id | (uint32_t)anim_flags_encode(f) << 16;
    }
    if (!a.native_key)
        return 0;
    const uint16_t id = native_id(a.native_key);
    if (!id)
        return 0xFFFFFFFFu;
    AnimFlags f;
    f.delta = a.delta;
    f.native = true;
    return (uint32_t)id | (uint32_t)anim_flags_encode(f) << 16;
}

// ---------------------------------------------------------------- pemain lain

struct RemoteSpecial
{
    uint8_t action = 0;
    uint32_t anim = 0;
    bool server_anim = false;  // RPC 86 server pada pemain ni sejak nilai sync terakhir berubah
    uint16_t server_anim_id = 0;  // ID jadual animasi RPC 86 tu (sync lapor animasi sama = jangan mula semula)
    uint32_t anim_stop_at = 0;
    uint32_t next_try = 0;
    unsigned logs = 0;
    unsigned para_logs = 0;  // S9i: had log payung terjun sendiri (log aksi lain banyak sebelum dia terjun)
};
RemoteSpecial Remotes[MaxPlayers];

bool remote_log_ok(RemoteSpecial &r)
{
    ++r.logs;
    return r.logs <= 40 || r.logs % 50 == 0;
}

void remote_anim(uint16_t id, RemoteSpecial &r, uint32_t value, uint8_t action, uint32_t now)
{
    // client lama CRemotePlayer::ProcessAnimation (ikut R5): bit asli = pemain tu jalan / lari sendiri, ped kita ikut
    // sync kedudukan; nilai berubah = main animasi dari jadual; nilai 0 + ped masih dalam animasi bernama + server tak
    // ApplyAnimation pada pemain ni = animasi dihentikan (tak tersangkut berulang)
    uint32_t v = value;
    if (v & 0x80000000u)
        v = 0;
    if (v != r.anim)
    {
        r.anim = v;
        r.server_anim = false;
        const uint16_t aid = (uint16_t)(v & 0xFFFF);
        const bool by_server =
            aid && aid == r.server_anim_id && (game::animation_playing(id) || animation_pending(id));
        r.server_anim_id = 0;
        if (by_server)
        {
            // ApplyAnimation forcesync: server dah main animasi ni pada ped tu, dan client pemain tu lapor animasi
            // sama dalam sync. Main semula = animasi bermula semula sekejap lepas mula (tersentak).
            if (remote_log_ok(r))
                mc_samp_log("network animation of %s (id %u): %s already applied by the server, not restarted",
                            name_of(id), (unsigned)id, AnimNames[aid]);
        }
        else if (aid)
        {
            char lib[16], name[24];
            if (anim_split(aid, lib, sizeof(lib), name, sizeof(name)))
            {
                const AnimFlags f = anim_flags_decode((uint16_t)(v >> 16));
                play_animation(id, make_anim(lib, name, f.delta, f.loop, f.lock_x, f.lock_y, f.freeze, f.time),
                               "network animation");
            }
            else if (remote_log_ok(r))
                mc_samp_log("network animation of %s (id %u): animation id %u not in the table, ignored", name_of(id),
                            (unsigned)id, (unsigned)aid);
        }
        // S9i: R5 CPed::ApplyPackedAnimation -> ProcessParachuteEvent (client lama 25 Nov): animasi PARACHUTE dia =
        // payung terjun di ped dia (objek 3131 + animasi objek); jambatan semak senjata dia 46 (payung terjun)
        char plib[16], pname[24];
        if (aid && anim_split(aid, plib, sizeof(plib), pname, sizeof(pname)) && !strcasecmp(plib, "PARACHUTE"))
        {
            if (++r.para_logs <= 30 || r.para_logs % 100 == 0)
                mc_samp_log("parachute of %s (id %u): animation PARACHUTE:%s", name_of(id), (unsigned)id, pname);
            game::remote_parachute(id, pname);
        }
    }
    if (!r.server_anim && v == 0 && action != sa::Carry && action != sa::Pissing && !is_stuff(action) &&
        now - r.anim_stop_at >= RemoteAnimStopWait && game::animation_playing(id))
    {
        r.anim_stop_at = now;
        game::animation_stop(id);
        if (remote_log_ok(r))
            mc_samp_log("network animation of %s (id %u) stopped (sync animation 0)", name_of(id), (unsigned)id);
    }
}
}  // namespace

void register_special_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetSpecialAction, rpc_special);
}

void special_ui_key(SpecialKey key)
{
    if (key == SpecialKey::Stop)
        KeyStop = true;
    else
        KeyUse = true;
}

void panel_update(bool on)
{
    if (PanelLast == (int)on)
        return;
    PanelLast = on;
    mc_ui_send("kp", on ? "1" : "0");
}

// Butang kereta GTA ditekan masa menari / bertelefon / kencing / memegang botol (PC: F menghentikan aksi tu dulu). Task GTA sudah
// diganti task naik, jadi hanya keadaan kita ditutup; menghentikannya cara biasa membuang task naik tu juga
void entering_vehicle()
{
    const bool any = Phone || Piss || DanceStyle >= 0;
    if (Phone)
        game::special_stop(LocalPed, sa::Cellphone);
    if (Piss)
        game::special_stop(LocalPed, sa::Pissing);
    Phone = Piss = false;
    DanceStyle = DanceMove = -1;
    if (any)
        mc_samp_log("special action: ended by entering a vehicle");
    stop_stuff("entering a vehicle");
}

void special_action_process()
{
    game::special_process();
    // S16b: menonton (juga sebelum spawn) = panel kekal, skrip spectate guna F / ALT / 2
    panel_update(game::ped_exists() && (spectating() || (!game::ped_dead() && local_player_spawned())));
    if (!game::ped_exists())
        return;
    const uint32_t now = now_ms();
    if (game::ped_dead())
    {
        // client R5 / lama: mati = tari, telefon, kencing, stuff dihentikan (gari / angkat barang ikut server)
        if (!WasDead)
            stop_all_local("death", false);
        WasDead = true;
        KeyStop = KeyUse = false;
        ui_update();
        return;
    }
    WasDead = false;

    // client R5 CLocalPlayer::Process: F, dalam kenderaan atau jetpack hentikan tari / angkat tangan / telefon /
    // kencing / stuff
    const bool in_vehicle = game::ped_in_vehicle(LocalPed);
    const bool jetpack = game::special_has(LocalPed, sa::Jetpack);
    // butang tumbuk GTA = KEY_FIRE SA-MP PC (minum / hisap); GTA sendiri tak tumbuk bila ped pegang objek
    if (Stuff && game::local_attack_pressed())
        KeyUse = true;
    if (!in_vehicle && (Phone || Piss || Stuff || DanceStyle >= 0) && game::special_has(LocalPed, sa::EnterVehicle))
        entering_vehicle();
    if (KeyStop || in_vehicle || jetpack)
        stop_all_local(KeyStop ? "F key" : in_vehicle ? "in a vehicle" : "jetpack", false);
    else if (KeyUse && Stuff)
        use_stuff(now);
    KeyStop = KeyUse = false;

    if (DanceStyle >= 0)
        process_dance(now);
    // SetPlayerPos membuang semua task GTA. Server dan orang lain masih nampak dia bertelefon / kencing, jadi di skrinnya juga
    if ((Phone || Piss) && now - RestartAt >= RestartWait && !game::ped_in_vehicle(LocalPed))
    {
        RestartAt = now;
        if (Phone && !game::special_has(LocalPed, sa::Cellphone))
            game::special_start(LocalPed, sa::Cellphone);
        if (Piss && !game::animation_playing(LocalPed) && !animation_pending(LocalPed))
            play_animation(LocalPed, piss_anim(), "piss");
    }
    if (Carry && !in_vehicle && !game::animation_held(LocalPed, "crry_prtial") && !animation_pending(LocalPed))  // dalam kenderaan: selepas dia turun
        carry_anim(LocalPed, true);
    ui_update();
}

void special_action_stop(const char *why)
{
    if (game::ped_exists())
        stop_all_local(why, true);
}

void special_action_disconnected()
{
    if (game::ped_exists())
        stop_all_local("disconnected", true);
    DanceStyle = -1;
    Phone = Piss = Cuffed = Carry = false;
    Stuff = 0;
    KeyStop = KeyUse = false;
    WasDead = false;
    for (RemoteSpecial &r : Remotes)
        r = RemoteSpecial();
    if (UiLast != "null")
    {
        UiLast = "null";
        mc_ui_send("sa", "null");
    }
    panel_update(false);
}

void special_resend_ui()
{
    UiLast.clear();
    PanelLast = -1;
}

void special_fill_onfoot(OnFoot &d)
{
    // client R5 CLocalPlayer::GetSpecialAction: jetpack, tari, angkat tangan, telefon, kencing, tunduk, masuk / keluar
    // kenderaan, stuff, gari, angkat barang. Tunduk dari jambatan (local_onfoot sudah isi DUCK).
    uint8_t a = sa::None;
    if (game::special_has(LocalPed, sa::Jetpack))
        a = sa::Jetpack;
    else if (DanceStyle >= 0)
        a = (uint8_t)(sa::Dance1 + DanceStyle);
    else if (game::special_has(LocalPed, sa::HandsUp))
        a = sa::HandsUp;
    else if (Phone)
        a = sa::Cellphone;
    else if (Piss)
        a = sa::Pissing;
    else if (d.special_action == sa::Duck)
        a = sa::Duck;
    else if (game::special_has(LocalPed, sa::EnterVehicle))
        a = sa::EnterVehicle;
    else if (game::special_has(LocalPed, sa::ExitVehicle))
        a = sa::ExitVehicle;
    else if (Stuff)
        a = Stuff;
    else if (Cuffed)
        a = sa::Cuffed;
    else if (Carry)
        a = sa::Carry;
    d.special_action = a;
    d.animation = local_anim_value();
    if (a != LastReported)
    {
        mc_samp_log("special action reported in on-foot sync: %u %s", (unsigned)a, action_name(a));
        LastReported = a;
    }
}

void remote_special_process(uint16_t id, uint8_t action, uint32_t animation)
{
    if (id >= MaxPlayers)
        return;
    RemoteSpecial &r = Remotes[id];
    const int32_t who = id;
    const uint32_t now = now_ms();
    if (action != r.action)
    {
        if (remote_log_ok(r))
            mc_samp_log("special action of %s (id %u): %s -> %s", name_of(id), (unsigned)id, action_name(r.action),
                        action_name(action));
        r.action = action;
        r.next_try = 0;
    }
    if (now >= r.next_try)
    {
        // client R5 CRemotePlayer (aksi pemain lain): tunduk, telefon, jetpack, angkat tangan, kencing, stuff, gari,
        // angkat barang. Tari: dari animasi sync sahaja (R5 sama). Semua henti dulu, baru mula: animasi henti (angkat
        // barang, kencing) tak tindih animasi aksi baru dalam frame yang sama.
        const bool keep = action == sa::EnterVehicle || action == sa::ExitVehicle;  // gari / angkat barang kekal (R5)
        for (uint8_t s : {sa::Duck, sa::Cellphone, sa::Jetpack, sa::HandsUp})
            if (action != s && game::special_has(who, s))
                game::special_stop(who, s);
        if (action != sa::Pissing && game::special_has(who, sa::Pissing))
        {
            game::special_stop(who, sa::Pissing);
            game::animation_stop(who);
        }
        if (!is_stuff(action))  // stuff ke stuff: objek di tangan diganti masa mula
            for (uint8_t s : {sa::Beer, sa::Cigar, sa::Wine, sa::Sprunk})
                if (game::special_has(who, s))
                    game::special_stop(who, s);
        if (action != sa::Cuffed && !keep && game::special_has(who, sa::Cuffed))
            game::special_stop(who, sa::Cuffed);
        if (action != sa::Carry && !keep && game::special_has(who, sa::Carry))
        {
            game::special_stop(who, sa::Carry);
            carry_anim(who, false);
        }

        bool ok = true;
        if (action == sa::Pissing && !game::special_has(who, sa::Pissing))
        {
            ok = game::special_start(who, sa::Pissing);
            if (ok)
                play_animation(who, piss_anim(), "piss");  // R5 StartPissing: animasi + kesan air
        }
        else if ((action == sa::Duck || action == sa::Cellphone || action == sa::Jetpack || action == sa::HandsUp ||
                  action == sa::Cuffed || action == sa::Carry || is_stuff(action)) &&
                 !game::special_has(who, action) && !((action == sa::Cellphone || action == sa::HandsUp) && game::special_waits(id)))
            ok = game::special_start(who, action);  // angkat barang: animasi ditahan di bawah
        if (!ok)
            r.next_try = now + RemoteRetry;
    }
    if (action == sa::Carry && !game::ped_in_vehicle(who) && !game::animation_held(who, "crry_prtial") && !animation_pending(who))
        carry_anim(who, true);
    remote_anim(id, r, animation, action, now);
}

void remote_special_reset(uint16_t id)
{
    if (id < MaxPlayers)
        Remotes[id] = RemoteSpecial();
}

void remote_special_server_anim(uint16_t id, uint16_t anim)
{
    if (id >= MaxPlayers)
        return;
    Remotes[id].server_anim = true;
    Remotes[id].server_anim_id = anim;
}
bool special_local_cuffed()
{
    return Cuffed;
}

// S8b: sync penumpang 211 bit 7 = bergari (client lama 19 Nov, sama PC / R5: iSpecialAction CUFFED / NONE ikut bit).
// Hanya gari disentuh: 211 tiada aksi / animasi lain, jadi keadaan lain kekal sampai sync on-foot datang semula.
void remote_special_passenger(uint16_t id, bool cuffed)
{
    if (id >= MaxPlayers)
        return;
    RemoteSpecial &r = Remotes[id];
    const int32_t who = id;
    const uint32_t now = now_ms();
    if (cuffed == game::special_has(who, sa::Cuffed))
    {
        if (cuffed)
            r.action = sa::Cuffed;
        else if (r.action == sa::Cuffed)
            r.action = 0;
        return;
    }
    if (now < r.next_try)
        return;
    if (cuffed && !game::special_start(who, sa::Cuffed))
    {
        r.next_try = now + RemoteRetry;  // ped belum ada / dibuang GTA: cuba lagi
        return;
    }
    if (!cuffed)
        game::special_stop(who, sa::Cuffed);
    r.action = cuffed ? sa::Cuffed : 0;
    r.next_try = 0;
    if (remote_log_ok(r))
        mc_samp_log("passenger %s (id %u) %s (sync 211 bit 7)", name_of(id), (unsigned)id,
                    cuffed ? "cuffed" : "no longer cuffed");
}

}  // namespace mcsamp
