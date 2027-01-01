// C++, source/samp/core/player_state.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5a keadaan pemain dari server (player_state.h). Ditulis semula dari client Android lama (net/scriptrpc.cpp
// ScrGivePlayerMoney, ScrResetPlayerMoney, ScrSetPlayerWantedLevel, ScrSetPlayerDrunkLevel, ScrSetGravity,
// ScrSetPlayerVelocity, ScrSetPlayerFightingStyle, ScrApplyPlayerAnimation, ScrClearPlayerAnimations; net/netrpc.cpp
// SetPlayerSkillLevel; game/playerped.cpp ProcessDrunk, ApplyAnimation + ProcessPendingAnimation) tanpa kod GTA.
// Format RPC disemak dengan open.mp (Shared/NetCode/core.hpp): 86 tulis loop/lockX/lockY/freeze sebagai BIT.
#include "player_state.h"

#include "anim_names.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "remote_players.h"
#include "special_action.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr float DefaultGravity = 0.008f;  // GTA asal (Physical.h GRAVITY)
constexpr int32_t MaxDrunk = 50000;      // client lama SetDrunkLevel
constexpr int32_t DrunkSteerLevel = 2000, DrunkSteerStrongLevel = 5000;  // audit S1: stereng goyang masa memandu
constexpr uint32_t DrunkSteerInterval = 200;
constexpr int32_t DrunkHudLevel = 5000;  // wiki SA-MP + PC: lebih dari ni = HUD + radar disorok
constexpr int SkillTypes = 11;           // WEAPONSKILL_PISTOL .. SNIPERRIFLE
constexpr uint16_t MaxSkill = 1000;
constexpr uint32_t AnimLoadLimit = 5000;  // ms: pustaka animasi tak dimuat dalam masa ni = batal (client lama R5)
constexpr int MaxPending = 256;  // S18a: banyak aktor boleh masuk serentak, setiap satu dengan animasi

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

int32_t Drunk;              // tahap mabuk SA-MP 0..50000
int32_t AppliedVisual = -1;  // kesan mabuk terakhir yang dipakai pada GTA (0..250)
uint8_t Wanted;
bool ShopName;  // S17a: server beri nama kedai
float Gravity = DefaultGravity;
uint32_t DrunkSteerTime;
bool DrunkHud;  // HUD sedang disorok sebab mabuk
uint16_t Skills[MaxPlayers][SkillTypes];

struct PendingAnim
{
    bool active = false;
    int32_t who = 0;
    game::Animation anim;
    uint32_t since = 0;
    const char *why = "ApplyAnimation";
};
PendingAnim Pending[MaxPending];

// had log: sesetengah gamemode panggil ApplyAnimation / GivePlayerMoney kerap
unsigned LogCount;
// Had seminit, bukan seumur hidup: dulu selepas 120 baris, arahan yang jarang (kedai, graviti) hilang dari log bila server sudah lama dimain
bool log_ok()
{
    static uint32_t minute = 0;
    const uint32_t now = now_ms() / 60000;
    if (now != minute)
    {
        minute = now;
        LogCount = 0;
    }
    return ++LogCount <= 60;
}

const char *name_of(uint16_t id)
{
    if (id == settings().my_id)
        return "self";
    const char *n = player(id).name;
    return n[0] ? n : "?";
}

// id pemain -> sasaran game (pemain sendiri atau ped pemain lain dalam strim). false = tiada ped untuk id ni.
bool target_of(uint16_t id, int32_t &who)
{
    if (id == settings().my_id)
    {
        who = game::LocalPed;
        return true;
    }
    if (id < MaxPlayers && remote_streamed(id))
    {
        who = id;
        return true;
    }
    return false;
}

const char *style_name(uint8_t style)
{
    switch (style)
    {
    case 4:
        return "NORMAL";
    case 5:
        return "BOXING";
    case 6:
        return "KUNGFU";
    case 7:
        return "KNEEHEAD";
    case 15:
        return "GRABKICK";
    case 16:
        return "ELBOW";
    default:
        return nullptr;  // bukan gaya SA-MP (8..14 = combo senjata GTA, lain = luar jadual combo)
    }
}

bool same_text(const char *a, const char *b)
{
    for (; *a && *b; ++a, ++b)
        if ((*a | 0x20) != (*b | 0x20))
            return false;
    return *a == *b;
}

void drunk_hud(bool hidden)
{
    if (hidden == DrunkHud)
        return;
    DrunkHud = hidden;
    game::drunk_hud(hidden);
    if (log_ok())
        mc_samp_log("drunk level %d: GTA HUD and radar %s", (int)Drunk,
                    hidden ? "hidden (more than 5000, like SA-MP)" : "back");
}

// client lama ProcessDrunk: <= 2000 tiada kesan, lebih = tahap x 0.02 (maks 250, < 5 jadi 0)
int32_t drunk_visual(int32_t level)
{
    if (level <= 2000)
        return 0;
    int32_t v = (int32_t)(level * 0.02f);
    if (v > 250)
        v = 250;
    return v < 5 ? 0 : v;
}

void cancel_pending(int32_t who)
{
    for (PendingAnim &p : Pending)
        if (p.active && p.who == who)
            p.active = false;
}

const char *AnimWhy = "ApplyAnimation";  // sebab dalam log (RPC 86, atau S5b: tari, minum, sync pemain lain)

void log_anim(const char *what, int32_t who, const game::Animation &a)
{
    if (!log_ok())
        return;
    char actor[24];
    snprintf(actor, sizeof(actor), "actor %d", (int)(who - game::ActorPeds));
    mc_samp_log("%s %s %s:%s (delta %.1f, loop %d, lock %d/%d, freeze %d, time %d): %s", AnimWhy,
                who == game::LocalPed ? "self" : who >= game::ActorPeds ? actor : name_of((uint16_t)who), a.lib, a.name,
                a.delta, (int)a.loop, (int)a.lock_x, (int)a.lock_y, (int)a.freeze, (int)a.time, what);
}

void play(int32_t who, const game::Animation &a)
{
    cancel_pending(who);
    switch (game::animation(who, a))
    {
    case game::AnimResult::Played:
        log_anim("played", who, a);
        return;
    case game::AnimResult::Invalid:
        log_anim("library or animation not found, ignored", who, a);
        return;
    case game::AnimResult::Loading:
        break;
    }
    // pustaka belum dimuat: diminta, dimainkan sebaik dimuat (client lama ProcessPendingAnimation, had 5 s)
    PendingAnim *slot = nullptr;
    for (PendingAnim &p : Pending)
        if (!p.active)
        {
            slot = &p;
            break;
        }
    if (!slot)
    {
        log_anim("too many animations waiting for their library, ignored", who, a);
        return;
    }
    slot->active = true;
    slot->who = who;
    slot->anim = a;
    slot->since = now_ms();
    slot->why = AnimWhy;
    log_anim("library loading, plays when loaded", who, a);
}

// ---------------------------------------------------------------- RPC server -> client

void rpc_give_money(RPCParameters *r)  // 18: i32
{
    READ_RPC(r);
    int32_t amount = 0;
    if (!bs.Read(amount))
        return;
    const int32_t before = game::money();
    game::give_money(amount);
    if (log_ok())
        mc_samp_log("GivePlayerMoney %d: money %d -> %d", (int)amount, (int)before, (int)game::money());
}

void rpc_reset_money(RPCParameters *r)  // 20: tiada data (client lama ResetLocalMoney: tolak wang sekarang)
{
    (void)r;
    const int32_t before = game::money();
    game::give_money(-before);
    if (log_ok())
        mc_samp_log("ResetPlayerMoney: money %d -> %d", (int)before, (int)game::money());
}

void rpc_wanted(RPCParameters *r)  // 133: u8
{
    READ_RPC(r);
    uint8_t level = 0;
    if (!bs.Read(level))
        return;
    Wanted = level > 6 ? 6 : level;  // HUD GTA 6 bintang (client lama sama)
    if (log_ok())
        mc_samp_log("SetPlayerWantedLevel %u (HUD shows %u stars)", (unsigned)level, (unsigned)Wanted);
}

void rpc_drunk(RPCParameters *r)  // 35: i32
{
    READ_RPC(r);
    int32_t level = 0;
    if (!bs.Read(level))
        return;
    Drunk = level < 0 ? 0 : level > MaxDrunk ? MaxDrunk : level;
    if (log_ok())
        mc_samp_log("SetPlayerDrunkLevel %d (visual effect %d)", (int)Drunk, (int)drunk_visual(Drunk));
}

void rpc_gravity(RPCParameters *r)  // 146: f32
{
    READ_RPC(r);
    float g = 0.0f;
    if (!bs.Read(g) || !std::isfinite(g) || g < -50.0f || g > 50.0f)
        return;
    Gravity = g;
    game::gravity(g);
    if (log_ok())
        mc_samp_log("SetPlayerGravity %.4f", g);
}

void rpc_velocity(RPCParameters *r)  // 90: vec3 (pemain sendiri)
{
    READ_RPC(r);
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!bs.Read(x) || !bs.Read(y) || !bs.Read(z) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
        std::fabs(x) > 1000.0f || std::fabs(y) > 1000.0f || std::fabs(z) > 1000.0f)
        return;
    game::velocity(x, y, z);
    if (log_ok())
        mc_samp_log("SetPlayerVelocity (%.3f, %.3f, %.3f)", x, y, z);
}

void rpc_skill(RPCParameters *r)  // 34: u16 id, u32 jenis, u16 tahap
{
    READ_RPC(r);
    uint16_t id = 0, level = 0;
    uint32_t type = 0;
    if (!bs.Read(id) || !bs.Read(type) || !bs.Read(level))
        return;
    if (id >= MaxPlayers || type >= (uint32_t)SkillTypes)
    {
        mc_samp_log("SetPlayerSkillLevel id %u type %u: out of range, ignored", (unsigned)id, (unsigned)type);
        return;
    }
    if (level > MaxSkill)
        level = MaxSkill;
    Skills[id][type] = level;
    if (id == settings().my_id)
        game::weapon_skill((int32_t)type, level);
    // pemain lain: disimpan, dipakai bila ped pegang senjata (S5c aim + senjata pemain lain)
    if (log_ok())
        mc_samp_log("SetPlayerSkillLevel id %u (%s) type %u level %u%s", (unsigned)id, name_of(id), (unsigned)type,
                    (unsigned)level, id == settings().my_id ? "" : " (stored for the other player)");
}

void rpc_fighting_style(RPCParameters *r)  // 89: u16 id, u8 gaya
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t style = 4;
    if (!bs.Read(id) || !bs.Read(style))
        return;
    const char *n = style_name(style);
    if (!n)
    {
        mc_samp_log("SetPlayerFightingStyle id %u style %u: not a SA-MP style, ignored", (unsigned)id, (unsigned)style);
        return;
    }
    int32_t who = 0;
    const bool ok = target_of(id, who);
    if (ok)
        game::fighting_style(who, style);
    if (log_ok())
        mc_samp_log("SetPlayerFightingStyle id %u (%s) style %u %s%s", (unsigned)id, name_of(id), (unsigned)style, n,
                    ok ? "" : " (not streamed, ignored)");
}

// 86: u16 id, u8 + pustaka, u8 + nama, f32 delta, bit loop, bit lockX, bit lockY, bit freeze, u32 masa
void rpc_apply_animation(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    game::Animation a;
    if (!bs.Read(id) || !read_animation(bs, "ApplyAnimation", id, a))
        return;
    int32_t who = 0;
    if (!target_of(id, who))
    {
        if (log_ok())
            mc_samp_log("ApplyAnimation id %u %s:%s: player not streamed, ignored", (unsigned)id, a.lib, a.name);
        return;
    }
    AnimWhy = "ApplyAnimation";
    play(who, a);
    if (who != game::LocalPed)
        remote_special_server_anim(id, anim_id(a.lib, a.name));  // S5b: animasi dari server (sync 0 / sama)
}

void rpc_clear_animation(RPCParameters *r)  // 87: u16 id
{
    READ_RPC(r);
    uint16_t id = 0;
    if (!bs.Read(id))
        return;
    int32_t who = 0;
    if (!target_of(id, who))
        return;
    cancel_pending(who);  // client lama R5: animasi yang menunggu pustaka juga dibatal
    game::clear_animation(who);
    if (log_ok())
        mc_samp_log("ClearAnimations id %u (%s)", (unsigned)id, name_of(id));
}

// 33 SetPlayerShopName: 32 bait mentah (open.mp StaticString: bait selepas penamat = sampah), kosong = buang. Skrip SA-MP
// (SAMP/main.scm) baca nama ni dan mula skrip kedai dalam interior (FDPIZA, FDBURG, FDCHICK, AMMUN1..5). PC: 32 aksara
// tanpa penamat ditolak.
void rpc_shop_name(RPCParameters *r)
{
    READ_RPC(r);
    char name[33] = {0};
    if (!bs.Read(name, 32) || strlen(name) >= 32)
        return;
    for (char *c = name; *c; ++c)
        if ((uint8_t)*c < 0x21 || (uint8_t)*c > 0x7E)
            return;  // bukan nama kedai (skrip GTA guna huruf + nombor sahaja)
    const bool ok = game::shop_name(name);
    if (ok)
        ShopName = name[0] != 0;
    if (!log_ok())
        return;
    if (!name[0])
        mc_samp_log("SetPlayerShopName: cleared%s", ok ? "" : " (no player yet)");
    else
        mc_samp_log("SetPlayerShopName \"%s\": %s", name, ok ? "shop script can start" : "ignored (not a GTA shop name)");
}

int RpcSetShopName = 33;  // SAMPRPC.h tiada nama untuk ID ni
}  // namespace

void register_state_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrHaveSomeMoney, rpc_give_money);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrResetMoney, rpc_reset_money);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerWantedLevel, rpc_wanted);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerDrunkLevel, rpc_drunk);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetGravity, rpc_gravity);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerVelocity, rpc_velocity);
    k->RegisterAsRemoteProcedureCall(&RPC_SetPlayerSkillLevel, rpc_skill);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetFightingStyle, rpc_fighting_style);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrApplyPlayerAnimation, rpc_apply_animation);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrClearPlayerAnimations, rpc_clear_animation);
    k->RegisterAsRemoteProcedureCall(&RpcSetShopName, rpc_shop_name);  // S17a
}

void player_state_process()
{
    const uint32_t now = now_ms();
    for (PendingAnim &p : Pending)
    {
        if (!p.active)
            continue;
        AnimWhy = p.why;
        if (now - p.since >= AnimLoadLimit)
        {
            p.active = false;
            log_anim("library did not load within 5 s, cancelled", p.who, p.anim);
            continue;
        }
        const game::AnimResult res = game::animation(p.who, p.anim);
        if (res == game::AnimResult::Loading)
            continue;
        p.active = false;
        char what[64];
        snprintf(what, sizeof(what), res == game::AnimResult::Played ? "played after %u ms (library loaded)"
                                                                     : "not found after loading, ignored",
                 (unsigned)(now - p.since));
        log_anim(what, p.who, p.anim);
    }
    // SA-MP: kesan dari tahap sekarang, lepas tu tahap turun 1 setiap frame (client lama ProcessDrunk; skrip server
    // kira FPS dari ni). Kesan dipakai setiap frame bila mabuk.
    const int32_t v = drunk_visual(Drunk);
    if (Drunk > 0 || v != AppliedVisual)
    {
        game::drunk_visuals(v);
        AppliedVisual = v;
    }
    drunk_hud(Drunk > DrunkHudLevel);
    // PC ProcessDrunk: memandu mabuk (> 2000) = stereng goyang rawak setiap 200 ms
    if (Drunk > DrunkSteerLevel && now - DrunkSteerTime >= DrunkSteerInterval)
    {
        DrunkSteerTime = now;
        game::drunk_steering(Drunk >= DrunkSteerStrongLevel);
    }
    if (Drunk > 0)
        --Drunk;
}

void player_state_connected()
{
    float g = settings().gravity;
    if (!std::isfinite(g) || g < -50.0f || g > 50.0f)
        g = DefaultGravity;
    Gravity = g;
    game::gravity(g);
}

void player_state_disconnected()
{
    for (PendingAnim &p : Pending)
        p.active = false;
    Drunk = 0;
    if (AppliedVisual != 0)
        game::drunk_visuals(0);
    AppliedVisual = 0;
    drunk_hud(false);
    Wanted = 0;
    if (ShopName)
        game::shop_name("");  // S17a: kedai server lama
    ShopName = false;
    if (Gravity != DefaultGravity)
        game::gravity(DefaultGravity);
    Gravity = DefaultGravity;
    memset(Skills, 0, sizeof(Skills));
    // gmx + sambungan putus (PC / client lama ShutdownForGameModeRestart): wang dan perisai 0. Server anggap pemain baru
    // masuk dan beri wang semula; wang lama yang tinggal = HUD tunjuk jumlah berganda
    const int32_t left = game::money();
    if (left != 0)
    {
        game::give_money(-left);
        mc_samp_log("money %d -> 0, armour 0 (server restarting or connection closed)", (int)left);
    }
    game::armour(0.0f);
}

uint8_t wanted_level()
{
    return Wanted;
}

int32_t drunk_level()
{
    return Drunk;
}

void drunk_reset()
{
    if (Drunk > 0 && log_ok())
        mc_samp_log("drunk level %d -> 0 (death)", (int)Drunk);
    Drunk = 0;
}

void remote_state_stream_in(uint16_t id, const uint16_t skills[11], uint8_t style)
{
    if (id >= MaxPlayers)
        return;
    for (int i = 0; i < SkillTypes; ++i)
        Skills[id][i] = skills[i] > MaxSkill ? MaxSkill : skills[i];
    if (style_name(style))
        game::fighting_style(id, style);
}

void remote_state_stream_out(uint16_t id)
{
    cancel_pending((int32_t)id);
}

uint16_t remote_skill(uint16_t id, int type)
{
    return id < MaxPlayers && type >= 0 && type < SkillTypes ? Skills[id][type] : 0;
}

void play_animation(int32_t who, const game::Animation &a, const char *why)
{
    AnimWhy = why ? why : "animation";
    play(who, a);
}

void cancel_animation(int32_t who)
{
    cancel_pending(who);
}

bool read_animation(RakNet::BitStream &bs, const char *what, uint16_t id, game::Animation &a)
{
    uint8_t lib_len = 0, name_len = 0;
    char lib[256] = {}, name[256] = {};
    uint32_t time = 0;
    if (!bs.Read(lib_len) || (lib_len && !bs.Read(lib, lib_len)) || !bs.Read(name_len) ||
        (name_len && !bs.Read(name, name_len)) || !bs.Read(a.delta) || !bs.Read(a.loop) || !bs.Read(a.lock_x) ||
        !bs.Read(a.lock_y) || !bs.Read(a.freeze) || !bs.Read(time))
        return false;
    lib[lib_len] = 0;
    name[name_len] = 0;
    if (!lib_len || !name_len || lib_len >= sizeof(a.lib) || name_len >= sizeof(a.name) || !std::isfinite(a.delta))
    {
        if (log_ok())
            mc_samp_log("%s id %u: invalid library \"%s\" / name \"%s\", ignored", what, (unsigned)id, lib, name);
        return false;
    }
    if (same_text(lib, "SEX"))  // SA-MP PC abaikan pustaka ni terus
    {
        if (log_ok())
            mc_samp_log("%s id %u: library SEX is ignored (like SA-MP)", what, (unsigned)id);
        return false;
    }
    memcpy(a.lib, lib, lib_len + 1);
    memcpy(a.name, name, name_len + 1);
    a.time = (int32_t)time;
    return true;
}

bool animation_pending(int32_t who)
{
    for (const PendingAnim &p : Pending)
        if (p.active && p.who == who)
            return true;
    return false;
}

void add_drunk(int32_t amount)
{
    const int32_t before = Drunk;
    int64_t v = (int64_t)Drunk + amount;
    Drunk = v < 0 ? 0 : v > MaxDrunk ? MaxDrunk : (int32_t)v;
    if (log_ok())
        mc_samp_log("drunk level %d -> %d (drink)", (int)before, (int)Drunk);
}
}  // namespace mcsamp
