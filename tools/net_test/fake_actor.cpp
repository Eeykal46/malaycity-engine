// C++17, tools/net_test/fake_actor.cpp, Linux (CI / mesin pembangun).
// Aktor olok-olok S18a untuk ujian tanpa GTA (game.h bahagian S18a): setiap arahan dilog "FAKE actor ...". Aktor kebal
// tak menerima rosak dan yang mati kekal mati, macam jambatan sebenar (actor_gta.cpp). Pencetus samp_test:
// "actor:hit:<id>" = tembakan kita kena dia (206 + RPC 177), "actor:aim:<id>" = sasaran kunci 1.5 s (paket 204).
#include "mc_samp.h"

#include "../../source/samp/core/actors.h"
#include "../../source/samp/core/combat.h"
#include "../../source/samp/core/game.h"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <map>

extern "C" void fake_bad_number(const char *function, float value);
uint8_t fake_armed_weapon();                      // fake_game.cpp
void fake_ped_place(float pos[3]);                // fake_game.cpp

namespace
{
struct FakeActor
{
    mcsamp::game::ActorInfo info;
    bool dead = false;
};
std::map<uint16_t, FakeActor> Actors;
int Room = 1000;  // tempat dalam "kolam ped" (fake_actor_room)
int Target = -1;
double TargetUntil;

double seconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void numbers(const char *function, const float *v, int n, float far)
{
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(v[i]) || std::fabs(v[i]) > far)
            fake_bad_number(function, v[i]);
}

FakeActor *find(uint16_t id)
{
    const auto it = Actors.find(id);
    return it == Actors.end() ? nullptr : &it->second;
}

void set_health(uint16_t id, FakeActor &a, float health)
{
    numbers("actor_health", &health, 1, 1.0e31f);
    a.info.health = health;
    if (health > 0.0f || a.dead)
        return;
    a.dead = true;
    mc_samp_log("FAKE actor %u falls down dead", (unsigned)id);
}
}  // namespace

void fake_actor_room(int peds)
{
    Room = peds;
}

void fake_actor_lost(uint16_t id)  // GTA buang ped dia sendiri
{
    Actors.erase(id);
}

bool fake_actor_at(uint16_t id, float pos[3])
{
    const FakeActor *a = find(id);
    if (a)
        std::memcpy(pos, a->info.pos, sizeof(a->info.pos));
    return a != nullptr;
}

void fake_actor_action(const char *action)
{
    const char *colon = std::strchr(action, ':');
    const uint16_t id = colon ? (uint16_t)std::atoi(colon + 1) : 0xFFFF;
    const FakeActor *a = find(id);
    if (!a)
    {
        mc_samp_log("FAKE actor %s: not in the game", action);
        return;
    }
    if (!std::strncmp(action, "aim:", 4))
    {
        Target = id;
        TargetUntil = seconds() + 1.5;
        mc_samp_log("FAKE aiming at actor %u", (unsigned)id);
        return;
    }
    mcsamp::Bullet b;  // aktor bukan pemain: 206 "kena dunia", macam SA-MP PC
    b.weapon = fake_armed_weapon();
    fake_ped_place(b.origin);
    b.origin[2] += 0.6f;
    for (int i = 0; i < 3; ++i)
        b.hit[i] = b.offset[i] = a->info.pos[i];
    mc_samp_log("FAKE shot hits actor %u%s", (unsigned)id, a->info.invulnerable ? " (bulletproof, no damage)" : "");
    mcsamp::combat_local_bullet(b);
    if (!a->info.invulnerable)
        mcsamp::actor_local_damage(id, 25.0f, b.weapon, 3);
}

namespace mcsamp
{
namespace game
{
ActorResult actor_create(const ActorInfo &a)
{
    numbers("actor_create", a.pos, 3, 1.0e6f);
    numbers("actor_create", &a.angle, 1, 360.0f);
    if (a.id >= ActorIds || a.skin < 0 || a.skin > 311)
        return ActorResult::NoSkin;
    Actors.erase(a.id);
    if ((int)Actors.size() >= Room)
        return ActorResult::Later;
    FakeActor &f = Actors[a.id];
    f.info = a;
    mc_samp_log("FAKE actor %u created: skin %d at %.1f %.1f %.1f angle %.1f health %.1f%s", (unsigned)a.id, (int)a.skin,
                a.pos[0], a.pos[1], a.pos[2], a.angle, a.health, a.invulnerable ? " invulnerable" : "");
    set_health(a.id, f, a.health);
    return ActorResult::Created;
}

void actor_destroy(uint16_t id)
{
    if (Actors.erase(id))
        mc_samp_log("FAKE actor %u removed", (unsigned)id);
}

bool actor_exists(uint16_t id)
{
    return find(id) != nullptr;
}

void actor_position(uint16_t id, const float pos[3])
{
    numbers("actor_position", pos, 3, 1.0e6f);
    if (FakeActor *a = find(id))
        std::memcpy(a->info.pos, pos, sizeof(a->info.pos));
    mc_samp_log("FAKE actor %u moved to %.1f %.1f %.1f", (unsigned)id, pos[0], pos[1], pos[2]);
}

void actor_angle(uint16_t id, float degrees)
{
    numbers("actor_angle", &degrees, 1, 360.0f);
    if (FakeActor *a = find(id))
        a->info.angle = degrees;
    mc_samp_log("FAKE actor %u turns to %.1f", (unsigned)id, degrees);
}

void actor_health(uint16_t id, float health)
{
    if (FakeActor *a = find(id))
    {
        mc_samp_log("FAKE actor %u health %.1f%s", (unsigned)id, health, a->dead ? " (already dead)" : "");
        set_health(id, *a, health);
    }
}

void actors_frame()
{
}

int32_t local_target_actor()
{
    return Target >= 0 && seconds() < TargetUntil && find((uint16_t)Target) ? Target : -1;
}
}  // namespace game
}  // namespace mcsamp
