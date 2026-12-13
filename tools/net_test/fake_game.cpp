// C++17, tools/net_test/fake_game.cpp, Linux (CI / mesin pembangun).
// Game palsu untuk ujian CI tanpa GTA: tulis mc/samp/core/game.h dengan ped olok-olok. Setiap arahan dilog
// "PALSU ..." supaya samp_test boleh semak RPC server sampai ke "game". Aliran mati GTA ditiru: bunuh() -> 3 s
// "animasi mati / wasted" -> hidup semula dengan health 100 (macam CGameLogic RestorePlayerStuffDuringResurrection).
#include "mc_samp.h"

#include "../../mc/samp/core/game.h"

#include <chrono>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>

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
bool Walk;  // S3: bot berjalan dalam bulatan (arg "walk")
int32_t Money = 500;  // S3 semak "money 500"; S5 GivePlayerMoney / ResetPlayerMoney ubah
int32_t DrunkVisual = -1;

// S5: pustaka animasi palsu. "PED" sentiasa ada; pustaka lain "dimuat" 0.3 s selepas diminta (uji laluan menunggu
// pustaka); pustaka bermula "NOSUCH" tiada.
struct FakeLib
{
    std::string name;
    double requested;
};
std::vector<FakeLib> Libs;

struct FakeRemote
{
    bool present = false;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    unsigned moves = 0;
};
FakeRemote Remotes[1004];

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

bool local_onfoot(OnFoot &d)
{
    if (P.dead || P.health <= 0.0f)
        return false;
    d = OnFoot();
    d.x = P.x;
    d.y = P.y;
    d.z = P.z;
    float heading = P.angle * 3.14159265f / 180.0f;
    if (Walk)
    {
        // bulatan jejari 3 m, satu pusingan 8 s (kira-kira laju jalan kaki)
        const double t = seconds() * 2.0 * 3.14159265 / 8.0;
        d.x = P.x + 3.0f * (float)std::cos(t);
        d.y = P.y + 3.0f * (float)std::sin(t);
        const float speed = 3.0f * 2.0f * 3.14159265f / 8.0f / 50.0f;  // unit GTA = meter setiap frame 50 fps
        d.vx = -speed * (float)std::sin(t);
        d.vy = speed * (float)std::cos(t);
        heading = std::atan2(-d.vx, d.vy);
        d.keys = 0;
        d.ud = 0xFF80;  // kayu bedik ke depan
    }
    // konvensyen quaternion SA-MP (client lama CQuaternion::SetFromMatrix): arah h -> qz = -sin(h / 2)
    d.qw = std::cos(heading * 0.5f);
    d.qz = -std::sin(heading * 0.5f);
    d.health = (uint8_t)P.health;
    d.armour = (uint8_t)P.armour;
    return true;
}

int32_t money()
{
    return Money;
}

bool local_place(Place &p)
{
    p = Place();
    p.x = P.x;
    p.y = P.y;
    p.z = P.z;
    p.heading = P.angle;
    p.model = P.skin;
    mc_samp_log("FAKE local_place %.1f %.1f %.1f skin %d", P.x, P.y, P.z, P.skin);
    return true;
}

bool remote_create(const RemoteInfo &r)
{
    if (r.id >= 1004)
        return false;
    FakeRemote &f = Remotes[r.id];
    f = FakeRemote();
    f.present = true;
    f.x = r.x;
    f.y = r.y;
    f.z = r.z;
    mc_samp_log("FAKE remote_create id %u skin %d pos %.1f %.1f %.1f color %08X", (unsigned)r.id, (int)r.skin, r.x, r.y,
                r.z, (unsigned)r.color);
    return true;
}

void remote_destroy(uint16_t id)
{
    if (id < 1004)
        Remotes[id] = FakeRemote();
    mc_samp_log("FAKE remote_destroy id %u", (unsigned)id);
}

void remote_onfoot(uint16_t id, const OnFoot &d)
{
    if (id >= 1004 || !Remotes[id].present)
        return;
    FakeRemote &f = Remotes[id];
    const float dx = d.x - f.x, dy = d.y - f.y;
    if (dx * dx + dy * dy < 1.0f)
        return;
    f.x = d.x;
    f.y = d.y;
    f.z = d.z;
    if (++f.moves <= 5)
        mc_samp_log("FAKE remote_moved id %u pos %.1f %.1f %.1f", (unsigned)id, d.x, d.y, d.z);
}

void remote_skin(uint16_t id, int32_t skin)
{
    mc_samp_log("FAKE remote_skin id %u skin %d", (unsigned)id, (int)skin);
}

void remote_color(uint16_t id, uint32_t rgba)
{
    mc_samp_log("FAKE remote_color id %u %08X", (unsigned)id, (unsigned)rgba);
}

void remote_marker(uint16_t id, bool show, float x, float y, float z, uint32_t rgba)
{
    (void)x;
    (void)y;
    (void)z;
    (void)rgba;
    (void)id;
    (void)show;
}

void remote_process()
{
}

// ---- S5a
void give_money(int32_t amount)
{
    Money += amount;
    mc_samp_log("FAKE give_money %d -> %d", (int)amount, (int)Money);
}

void drunk_visuals(int32_t amount)
{
    if (amount == DrunkVisual)
        return;
    // log hanya 0, nilai pertama selepas 0, dan gandaan 50 (nilai turun setiap frame semasa mabuk)
    const bool show = amount == 0 || DrunkVisual <= 0 || amount % 50 == 0;
    DrunkVisual = amount;
    if (show)
        mc_samp_log("FAKE drunk_visuals %d", (int)amount);
}

void gravity(float g)
{
    mc_samp_log("FAKE gravity %.4f", g);
}

void velocity(float x, float y, float z)
{
    mc_samp_log("FAKE velocity %.3f %.3f %.3f", x, y, z);
}

void weapon_skill(int32_t type, uint16_t level)
{
    mc_samp_log("FAKE weapon_skill type %d level %u", (int)type, (unsigned)level);
}

void fighting_style(int32_t who, uint8_t style)
{
    if (who == LocalPed)
        mc_samp_log("FAKE fighting_style self %u", (unsigned)style);
    else
        mc_samp_log("FAKE fighting_style id %d %u", (int)who, (unsigned)style);
}

AnimResult animation(int32_t who, const Animation &a)
{
    if (!strncmp(a.lib, "NOSUCH", 6))
        return AnimResult::Invalid;
    if (strcmp(a.lib, "PED") != 0)
    {
        FakeLib *lib = nullptr;
        for (FakeLib &l : Libs)
            if (l.name == a.lib)
                lib = &l;
        if (!lib)
        {
            Libs.push_back({a.lib, seconds()});
            mc_samp_log("FAKE animation library %s requested", a.lib);
            return AnimResult::Loading;
        }
        if (seconds() - lib->requested < 0.3)
            return AnimResult::Loading;
    }
    if (who == LocalPed)
        mc_samp_log("FAKE animation self %s:%s loop %d time %d", a.lib, a.name, (int)a.loop, (int)a.time);
    else
        mc_samp_log("FAKE animation id %d %s:%s loop %d time %d", (int)who, a.lib, a.name, (int)a.loop, (int)a.time);
    return AnimResult::Played;
}

void clear_animation(int32_t who)
{
    if (who == LocalPed)
        mc_samp_log("FAKE clear_animation self");
    else
        mc_samp_log("FAKE clear_animation id %d", (int)who);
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

// S3: arg "walk" samp_test
void fake_walk(bool on)
{
    Walk = on;
}
