// C++, mc/samp/core/actors.cpp, semua platform (tiada kod GTA)
// S18a aktor (actors.h). Rujukan (baca sahaja): open.mp NetCode actor.hpp (format), client SA-MP PC 0.3.7 (nota
// ghosty2004/sa-engine docs/re world-entities.md "Actors" + trace-notes.md, dashr9230/sa-mp saco/game/actorped.cpp),
// client Android lama net/actorpool.cpp + scriptrpc.cpp. Client Android lama hantar rosak x 0.33; PC (dan di sini) mentah.
#include "actors.h"

#include "combat.h"
#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "player_state.h"

#include <cmath>
#include <cstdint>

namespace mcsamp
{
namespace
{
constexpr int RetryFrames = 60;
constexpr unsigned MaxLogs = 60;

struct Actor
{
    bool used = false;     // server tunjuk (171) dan belum sorok (172)
    bool created = false;  // ped GTA wujud
    bool waiting = false;  // belum: kolam ped GTA penuh / skin belum dapat dimuat, dicuba lagi
    bool animated = false;  // anim = ApplyActorAnimation terakhir, dimainkan bila dia lewat dicipta
    game::ActorInfo info;
    game::Animation anim;
};
Actor Actors[ActorIds];
int Used, RetryIn;
unsigned ShowLogs, HideLogs, ChangeLogs, IgnoreLogs, Damages;

bool log_ok(unsigned &count, const char *what)
{
    if (count < MaxLogs)
    {
        ++count;
        return true;
    }
    if (count == MaxLogs)
    {
        ++count;
        mc_samp_log("%s: more than %u messages this session, not logged any more", what, MaxLogs);
    }
    return false;
}

int32_t who_of(uint16_t id)
{
    return game::ActorPeds + id;
}

void ignored(const char *what, uint16_t id, const char *why)
{
    if (log_ok(IgnoreLogs, "actors: ignored"))
        mc_samp_log("%s ignored: actor %u, %s", what, (unsigned)id, why);
}

// aktor yang server sudah tunjuk, atau nullptr (PC: RPC untuk aktor yang tiada = diabaikan)
Actor *find(const char *what, uint16_t id)
{
    if (id < ActorIds && Actors[id].used)
        return &Actors[id];
    ignored(what, id, id < ActorIds ? "not shown to me" : "ids are 0-999");
    return nullptr;
}

const char *create(Actor &a)
{
    const game::ActorResult result = game::actor_create(a.info);
    a.created = result == game::ActorResult::Created;
    a.waiting = result == game::ActorResult::Later;
    return a.created   ? ""
           : a.waiting ? ", GTA has no room for another ped now, waiting"
                       : ", not a ped skin, not shown (like SA-MP)";
}

void remove(uint16_t id)
{
    Actor &a = Actors[id];
    if (!a.used)
        return;
    cancel_animation(who_of(id));
    if (a.created)
        game::actor_destroy(id);
    a = Actor();
    --Used;
}

void rpc_show(RPCParameters *r)  // 171: u16 id, u32 skin, vec3, f32 sudut, f32 nyawa, u8 kebal
{
    READ_RPC(r);
    game::ActorInfo i;
    uint32_t skin = 0;
    uint8_t invulnerable = 0;
    if (!bs.Read(i.id) || !bs.Read(skin) || !bs.Read(i.pos[0]) || !bs.Read(i.pos[1]) || !bs.Read(i.pos[2]) ||
        !bs.Read(i.angle) || !bs.Read(i.health) || !bs.Read(invulnerable))
        return ignored("ShowActor", i.id, "short packet");
    if (i.id >= ActorIds)
        return ignored("ShowActor", i.id, "ids are 0-999");
    if (!world_position(i.pos) || !std::isfinite(i.angle) || !health_value(i.health))
        return ignored("ShowActor", i.id, "position, angle or health is not a number");
    i.skin = (int32_t)skin;
    i.invulnerable = invulnerable != 0;
    const bool replaced = Actors[i.id].used;
    remove(i.id);
    Actor &a = Actors[i.id];
    a.used = true;
    a.info = i;
    ++Used;
    const char *state = create(a);
    if (log_ok(ShowLogs, "ShowActor"))
        mc_samp_log("ShowActor: id %u skin %d at (%.2f, %.2f, %.2f) angle %.1f, health %.1f%s%s%s", (unsigned)i.id,
                    (int)i.skin, i.pos[0], i.pos[1], i.pos[2], i.angle, i.health, i.invulnerable ? ", invulnerable" : "",
                    replaced ? ", replaces the old one" : "", state);
}

void rpc_hide(RPCParameters *r)  // 172: u16
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    if (!bs.Read(id) || !find("HideActor", id))
        return;
    remove(id);
    if (log_ok(HideLogs, "HideActor"))
        mc_samp_log("HideActor: id %u, %d left", (unsigned)id, Used);
}

void rpc_apply_animation(RPCParameters *r)  // 173: u16, lepas tu sama dengan ApplyAnimation (86)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    game::Animation anim;
    if (!bs.Read(id) || !read_animation(bs, "ApplyActorAnimation", id, anim))
        return;
    Actor *a = find("ApplyActorAnimation", id);
    if (!a)
        return;
    a->animated = true;
    a->anim = anim;
    if (a->created)
        play_animation(who_of(id), anim, "ApplyActorAnimation");
}

void rpc_clear_animations(RPCParameters *r)  // 174: u16
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    if (!bs.Read(id))
        return;
    Actor *a = find("ClearActorAnimations", id);
    if (!a)
        return;
    a->animated = false;
    cancel_animation(who_of(id));
    if (a->created)
        game::clear_animation(who_of(id));
    if (log_ok(ChangeLogs, "actor changes"))
        mc_samp_log("ClearActorAnimations: id %u", (unsigned)id);
}

void rpc_angle(RPCParameters *r)  // 175: u16, f32
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    float angle = 0.0f;
    if (!bs.Read(id) || !bs.Read(angle))
        return;
    Actor *a = find("SetActorFacingAngle", id);
    if (!a)
        return;
    if (!std::isfinite(angle))
        return ignored("SetActorFacingAngle", id, "angle is not a number");
    a->info.angle = angle;
    if (a->created)
        game::actor_angle(id, angle);
    if (log_ok(ChangeLogs, "actor changes"))
        mc_samp_log("SetActorFacingAngle: id %u angle %.1f", (unsigned)id, angle);
}

void rpc_position(RPCParameters *r)  // 176: u16, vec3
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    float pos[3] = {};
    if (!bs.Read(id) || !bs.Read(pos[0]) || !bs.Read(pos[1]) || !bs.Read(pos[2]))
        return;
    Actor *a = find("SetActorPos", id);
    if (!a)
        return;
    if (!world_position(pos))
        return ignored("SetActorPos", id, "position is not a number");
    for (int i = 0; i < 3; ++i)
        a->info.pos[i] = pos[i];
    if (a->created)
        game::actor_position(id, pos);
    if (log_ok(ChangeLogs, "actor changes"))
        mc_samp_log("SetActorPos: id %u at (%.2f, %.2f, %.2f)", (unsigned)id, pos[0], pos[1], pos[2]);
}

// 178: u16, f32. PC: nyawa ditulis terus; 0 ke bawah = jatuh mati, dan nyawa baru selepas tu tak hidupkan dia semula
// (hanya aktor yang ditunjuk semula hidup)
void rpc_health(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    float health = 0.0f;
    if (!bs.Read(id) || !bs.Read(health))
        return;
    Actor *a = find("SetActorHealth", id);
    if (!a)
        return;
    if (!health_value(health))
        return ignored("SetActorHealth", id, "health is not a number");
    a->info.health = health;
    if (a->created)
        game::actor_health(id, health);
    if (log_ok(ChangeLogs, "actor changes"))
        mc_samp_log("SetActorHealth: id %u health %.1f%s", (unsigned)id, health, health <= 0.0f ? " (dies)" : "");
}

// tiada nama dalam SAMPRPC.h vendor
int RpcShow = 171, RpcHide = 172, RpcAnimation = 173, RpcClearAnimations = 174, RpcAngle = 175, RpcPosition = 176,
    RpcDamage = 177, RpcHealth = 178;
}  // namespace

void register_actor_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RpcShow, rpc_show);
    k->RegisterAsRemoteProcedureCall(&RpcHide, rpc_hide);
    k->RegisterAsRemoteProcedureCall(&RpcAnimation, rpc_apply_animation);
    k->RegisterAsRemoteProcedureCall(&RpcClearAnimations, rpc_clear_animations);
    k->RegisterAsRemoteProcedureCall(&RpcAngle, rpc_angle);
    k->RegisterAsRemoteProcedureCall(&RpcPosition, rpc_position);
    k->RegisterAsRemoteProcedureCall(&RpcHealth, rpc_health);
}

void actors_process()
{
    if (!Used)
        return;
    game::actors_frame();
    if (--RetryIn > 0)
        return;
    RetryIn = RetryFrames;
    for (int i = 0; i < ActorIds; ++i)
    {
        Actor &a = Actors[i];
        if (a.created && !game::actor_exists((uint16_t)i))
        {
            a.created = false;
            a.waiting = true;
            a.animated = a.animated && (a.anim.loop || a.anim.freeze);  // yang main sekali sudah habis
            mc_samp_log("actor %d: its ped was removed by GTA, making it again", i);
        }
        if (!a.waiting || *create(a))
            continue;
        if (log_ok(ShowLogs, "ShowActor"))
            mc_samp_log("ShowActor: id %d is shown now", i);
        if (a.animated)
            play_animation(who_of((uint16_t)i), a.anim, "ApplyActorAnimation");
    }
}

void actors_reset()
{
    if (Used)
        mc_samp_log("actors: %d removed", Used);
    for (int i = 0; i < ActorIds; ++i)
        remove((uint16_t)i);
    RetryIn = 0;
    ShowLogs = HideLogs = ChangeLogs = IgnoreLogs = Damages = 0;
}

bool actor_created(uint16_t id)
{
    return id < ActorIds && Actors[id].created;
}

void actor_local_damage(uint16_t id, float amount, uint32_t weapon, uint32_t bodypart)
{
    if (state() != State::Connected || !local_player_spawned() || !actor_created(id) || !std::isfinite(amount))
        return;
    const uint32_t part = samp_body_part(bodypart);
    RakNet::BitStream bs;
    bs.Write(false);
    bs.Write(id);
    bs.Write(amount);
    bs.Write(weapon);
    bs.Write(part);
    send_rpc(&RpcDamage, bs, RELIABLE_ORDERED);
    if (++Damages <= MaxLogs || Damages % 100 == 0)
        mc_samp_log("GiveDamage to actor %u: %.2f, weapon %u, body part %u (RPC 177 sent)", (unsigned)id, amount,
                    (unsigned)weapon, (unsigned)part);
}
}  // namespace mcsamp
