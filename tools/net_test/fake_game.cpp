// C++17, tools/net_test/fake_game.cpp, Linux (CI / mesin pembangun).
// Game palsu untuk ujian CI tanpa GTA: tulis mc/samp/core/game.h dengan ped olok-olok. Setiap arahan dilog
// "PALSU ..." supaya samp_test boleh semak RPC server sampai ke "game". Aliran mati GTA ditiru: bunuh() -> 3 s
// "animasi mati / wasted" -> hidup semula dengan health 100 (macam CGameLogic RestorePlayerStuffDuringResurrection).
#include "mc_samp.h"

#include "../../mc/samp/core/game.h"

#include <chrono>

namespace
{
struct FakePed
{
    float x = 0.0f, y = 0.0f, z = 0.0f, angle = 0.0f, health = 100.0f, armour = 0.0f;
    int skin = 0, pending_skin = -1;
    uint8_t interior = 0;
    bool set_controllable = true, dead = false;
    double death_time = 0.0;
};
FakePed P;

double seconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool ped_exists()
{
    return true;
}

bool ped_dead()
{
    return P.health <= 0.0f || P.dead;
}

bool ped_dying()
{
    return P.dead;
}

float ped_health()
{
    return P.health;
}

uint8_t interior()
{
    return P.interior;
}

uint8_t death_reason()
{
    return 255;
}

bool loading_screen_begin()
{
    P.set_controllable = false;
    mc_samp_log("FAKE loading_screen_begin");
    return true;
}

void loading_screen()
{
}

void class_selection()
{
    P.health = 100.0f;
    P.set_controllable = false;
    mc_samp_log("FAKE class_selection");
}

bool spawn(const SpawnInfo &s, bool first)
{
    P.x = s.x;
    P.y = s.y;
    P.z = s.z + 0.5f;
    P.angle = s.angle;
    P.skin = s.skin;
    P.set_controllable = true;
    mc_samp_log("FAKE spawn skin %d pos %.1f %.1f %.1f angle %.1f weapons %d/%d/%d ammo %d%s", (int)s.skin, s.x, s.y,
                s.z, s.angle, (int)s.weapons[0], (int)s.weapons[1], (int)s.weapons[2], (int)s.ammo[0],
                first ? " first" : "");
    return true;
}

void set_position(float x, float y, float z)
{
    P.x = x;
    P.y = y;
    P.z = z;
    mc_samp_log("FAKE set_position %.1f %.1f %.1f", x, y, z);
}

void set_position_find_z(float x, float y, float z)
{
    P.x = x;
    P.y = y;
    P.z = 13.5f;
    mc_samp_log("FAKE find_z %.1f %.1f %.1f", x, y, z);
}

void angle(float degrees)
{
    P.angle = degrees;
    mc_samp_log("FAKE angle %.1f", degrees);
}

void skin(int32_t model)
{
    if (P.dead || P.health <= 0.0f)
    {
        P.pending_skin = model;
        mc_samp_log("FAKE skin %d deferred (dead)", (int)model);
        return;
    }
    P.skin = model;
    mc_samp_log("FAKE skin %d", (int)model);
}

void interior(uint8_t id)
{
    P.interior = id;
    mc_samp_log("FAKE interior %u", (unsigned)id);
}

void set_controllable(bool enabled)
{
    P.set_controllable = enabled;
    mc_samp_log("FAKE set_controllable %d", enabled ? 1 : 0);
}

void health(float h)
{
    P.health = h;
    mc_samp_log("FAKE health %.1f", h);
}

void armour(float a)
{
    P.armour = a;
    mc_samp_log("FAKE armour %.1f", a);
}

void clear_weapons()
{
}

void kill()
{
    P.health = 0.0f;
    P.dead = true;
    P.death_time = seconds();
    mc_samp_log("FAKE kill");
}

void play_sound(int id)
{
    mc_samp_log("FAKE play_sound %d", id);
}

void camera_position(float x, float y, float z)
{
    mc_samp_log("FAKE camera_position %.1f %.1f %.1f", x, y, z);
}

void camera_look_at(float x, float y, float z, uint8_t type)
{
    mc_samp_log("FAKE camera_look_at %.1f %.1f %.1f type %u", x, y, z, (unsigned)type);
}

void camera_behind()
{
    mc_samp_log("FAKE camera_behind");
}

void process()
{
    if (P.dead && seconds() - P.death_time >= 3.0)
    {
        P.dead = false;
        P.health = 100.0f;
        mc_samp_log("FAKE respawn (GTA death flow simulated 3 s)");
    }
    if (!P.dead && P.pending_skin >= 0)
    {
        P.skin = P.pending_skin;
        P.pending_skin = -1;
        mc_samp_log("FAKE skin %d (deferred skin applied)", P.skin);
    }
}
}  // namespace game
}  // namespace mcsamp
