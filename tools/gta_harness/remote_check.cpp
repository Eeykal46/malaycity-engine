// C++, tools/gta_harness/remote_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Pemain lain jalan kaki (remote_gta.cpp: remote_create, remote_onfoot, remote_process) atas kod ped GTA SEBENAR:
// CCivilianPed, task, fizik + kolisi (CWorld::Process). Dia berjalan / berlari / berhenti / terjun ikut paket 207 yang dibuat
// di sini; diukur berapa jauh ped di skrin kita dari tempat dia yang sebenar. Animasi tiada fail data, jadi laju langkahnya
// (jalan 1.4, lari 4.2, pecut 6.4 m/s) diberi di sini.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/people.h"

#include "mc/samp/core/game.h"
#include "mc/samp/core/network.h"
#include "mc/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Peds/CivilianPed.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskPlayer.h"
#include "Code/Vehicles/Floater.h"
#include "Code/Vehicles/WaterLevel.h"

#include <chrono>

namespace game = mcsamp::game;
using mcsamp::OnFoot;

// jam jambatan = jam game
namespace std
{
namespace chrono
{
inline namespace _V2
{
steady_clock::time_point steady_clock::now() noexcept
{
    return time_point(duration((int64_t)CTimer::m_snTimeInMilliseconds * 1000000));
}
}  // namespace _V2
}  // namespace chrono
}  // namespace std

static mcsamp::ServerSettings Server;
namespace mcsamp
{
const ServerSettings &settings()
{
    return Server;
}
const Player &player(int)
{
    static Player p;
    return p;
}
namespace game
{
void head_look_local(uint32)  // ped ujian tiada tulang
{
}
void head_look_remote(uint16_t, CPed *, uint32)
{
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}

// ---- laut: aras 0 untuk y > 1500
bool CWaterLevel::GetWaterLevelNoWaves(float, float y, float, float *level, float *big, float *small)
{
    if (y < 1500.0f)
        return false;
    *level = 0.0f;
    if (big)
        *big = 0.0f;
    if (small)
        *small = 0.0f;
    return true;
}

void cBuoyancy::AddSplashParticles(CPhysical *, CVector, CVector, CVector, bool8)  // tiada kesan
{
}

void CTaskSimpleSwim::ProcessEffects(CPed *)
{
}
void CAudioEngine::ReportWaterSplash(CPhysical *, float, bool8)
{
}
void Fx_c::TriggerWaterSplash(CVector &)
{
}
void CAnimManager::AddAnimBlockRef(int32)
{
}
void CAnimManager::RemoveAnimBlockRef(int32)
{
}

static const float FloorTop = 20.0f;
static const int FrameMs = 16;
static const float LaunchSeconds = 0.2f;  // animasi lompat sebelum kaki naik

static void feet(CPed *ped)  // langkah animasi yang sedang main
{
    const struct
    {
        AnimationId id;
        float speed;
    } steps[] = {{ANIM_STD_WALK, 1.4f}, {ANIM_STD_RUN, 4.2f}, {ANIM_STD_RUNFAST, 6.4f}};
    float speed = 0.0f;
    for (const auto &s : steps)
        if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), s.id))
            speed += s.speed * a->GetBlendAmount();
    ped->m_extractedVelocity = CVector2D(0.0f, speed * FrameMs / 1000.0f);
}

static void frame(CPed *ped)
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    game::remote_process();
    feet(ped);
    CWorld::Process();
}

static CPed *enter(uint16_t id, const CVector &at)
{
    mcsamp::RemoteInfo r;
    r.id = id;
    r.skin = 7;
    r.x = at.x;
    r.y = at.y;
    r.z = at.z;
    r.color = 0xFFFFFFFF;
    game::remote_create(r);
    CPed *ped = game::remote_ped_of(id);
    for (int i = 0; i < 30; ++i)
        frame(ped);
    return ped;
}

static OnFoot packet(const CVector &pos, const CVector &speed, float heading, uint16_t keys)
{
    OnFoot d;
    d.x = pos.x;
    d.y = pos.y;
    d.z = pos.z;
    d.vx = speed.x;
    d.vy = speed.y;
    d.vz = speed.z;
    d.qw = std::cos(heading * 0.5f);
    d.qz = -std::sin(heading * 0.5f);  // quaternion SA-MP = songsang
    d.keys = keys;
    d.health = 100;
    return d;
}

// ---- jalan lurus, pusing 90 darjah, berhenti
struct Walk
{
    const char *name;
    float speed;  // m/s dia yang sebenar
    uint16_t keys;
};

static void walking(uint16_t id, const Walk &w)
{
    const CVector start(1205.0f, 1005.0f, FloorTop + 1.0f);
    CPed *ped = enter(id, start);
    check(ped->GetIsStanding() && dist(ped->GetPosition(), start) < 0.1f, "%s: he stands where he should", w.name);
    const float turn_at = 3.0f, stop_at = 6.0f;
    float total = 0.0f, most = 0.0f, jerk = 0.0f, worst_heading = 0.0f, after_stop = 0.0f;
    int n = 0, next = 0, stands = 0, settle = -1;
    CVector real = start, last = ped->GetPosition();
    for (int t = 0; t < 8000; t += FrameMs)
    {
        const float s = t / 1000.0f;
        const float heading = s < turn_at ? 0.0f : 1.5707963f;  // utara, kemudian barat
        const bool moving = s < stop_at;
        const CVector way(-std::sin(heading), std::cos(heading), 0.0f);
        const CVector speed = moving ? way * (w.speed / 50.0f) : CVector(0.0f, 0.0f, 0.0f);
        if (t >= next)
        {
            next = t + 40;
            game::remote_onfoot(id, packet(real, speed, heading, moving ? w.keys : 0));
        }
        frame(ped);
        real += speed * (FrameMs / 20.0f);
        const CVector now = ped->GetPosition();
        const float away = (now - real).Magnitude2D();
        if (moving && s > 1.0f && (s < turn_at || s > turn_at + 0.5f))
        {
            total += away;
            most = std::max(most, away);
            ++n;
            jerk = std::max(jerk, std::fabs((now - last).Magnitude2D() - w.speed * FrameMs / 1000.0f));
            worst_heading = std::max(worst_heading, std::fabs(CGeneral::LimitRadianAngle(ped->m_fCurrentHeading - heading)));
            stands += !plays(ped, "0:1") && ped->GetMoveState() == PEDMOVE_STILL;
        }
        if (!moving && settle < 0 && away < 0.15f)
            settle = t - (int)(stop_at * 1000.0f);
        if (!moving)
            after_stop = away;
        last = now;
    }
    check(total / n < 0.35f && most < 0.6f, "    average %.2f m from where he really is, at most %.2f m", total / n, most);
    check(jerk < 0.08f, "    even steps: at most %.3f m off in a frame", jerk);
    check(worst_heading < 0.25f, "    looks where he goes (%.0f degrees at most)", worst_heading * 57.3f);
    check(stands == 0, "    never stops on the way (%d frames)", stands);
    check(after_stop < 0.1f && settle >= 0 && settle < 600 && ped->GetMoveState() == PEDMOVE_STILL,
          "    he stops: %.2f m away at the end, in place after %d ms, feet still", after_stop, settle);
    game::remote_destroy(id);
}

// ---- di udara: laluan sebenar dikira dengan graviti GTA, ped kita hanya nampak paket
struct Air
{
    float away = 0.0f, most = 0.0f, after = 0.0f, jerk = 0.0f;  // m; after = 1 s selepas mendarat
    int land_wait = -1;                                          // ms dia berdiri lebih lambat / awal dari sebenar
    unsigned jumps = 0;
};

static Air in_the_air(uint16_t id, CVector real, float run, float up, float edge_y, float floor_after, uint16_t keys)
{
    Air a;
    CPed *ped = enter(id, real);
    CVector speed(0.0f, run / 50.0f, 0.0f), last = ped->GetPosition();
    bool flying = false;
    int next = 0, landed = -1, stood = -1, n = 0;
    bool jumped = false, climbing = false;
    const int key_time = 1000, launch_time = key_time + (int)(LaunchSeconds * 1000.0f);  // KEY_JUMP, kemudian dia naik
    for (int t = 0; t < 6000; t += FrameMs)
    {
        const float step = FrameMs / 20.0f;
        const bool jump_now = up > 0.0f && t >= launch_time && !jumped;
        if (jump_now)
        {
            jumped = flying = true;
            speed.z = up / 50.0f;
            speed.y = std::max(speed.y, 0.05f);  // GTA: lompat di tempat pun gerak ke depan (CTaskSimpleInAir)
        }
        if (!flying && landed < 0 && edge_y > 0.0f && real.y > edge_y)
            flying = true;
        const uint16_t jump_key = up > 0.0f && t >= key_time && t < key_time + 200 ? 32 : 0;
        if (t >= next)
        {
            next = t + 40;
            game::remote_onfoot(id, packet(real, speed, 0.0f, keys | jump_key));
        }
        frame(ped);
        real += speed * step;
        if (flying)
        {
            speed.z -= 0.008f * step;
            if (real.z <= floor_after && speed.z < 0.0f)
            {
                real.z = floor_after;
                speed = CVector(0.0f, run / 50.0f, 0.0f);
                flying = false;
                landed = t;
            }
        }
        climbing |= ped->GetPedIntelligence()->GetTaskClimb() != NULL;
        const CVector now = ped->GetPosition();
        const float away = dist(now, real);
        if (flying)
        {
            a.away += away;
            ++n;
            a.most = std::max(a.most, away);
        }
        if (t > 500)
            a.jerk = std::max(a.jerk, dist(now - last, speed * step));
        if (landed >= 0 && stood < 0 && ped->GetIsStanding())
            stood = t;
        if (landed >= 0 && t - landed > 1000)
            a.after = std::max(a.after, away);
        last = now;
    }
    a.away /= n ? n : 1;
    a.land_wait = stood < 0 ? -1 : stood - landed;
    check(!climbing, "    no climbing out of nowhere");
    game::remote_destroy(id);
    return a;
}

static void air()
{
    printf("---- jumping and falling\n");
    const float ground = FloorTop + 1.0f;
    Air a = in_the_air(10, CVector(1205.0f, 1005.0f, ground), 4.2f, 6.0f, 0.0f, ground, 0);
    check(a.away < 0.35f && a.most < 0.6f, "running jump: average %.2f m away in the air, at most %.2f m", a.away, a.most);
    check(a.land_wait >= 0 && a.land_wait < 300 && a.after < 0.3f, "    lands %d ms after him, then %.2f m away at most", a.land_wait, a.after);
    a = in_the_air(11, CVector(1205.0f, 1005.0f, ground), 0.0f, 6.0f, 0.0f, ground, 0);
    check(a.away < 0.35f && a.most < 0.6f, "jump on the spot: average %.2f m away in the air, at most %.2f m", a.away, a.most);
    check(a.land_wait >= 0 && a.land_wait < 300 && a.after < 0.3f, "    lands %d ms after him, then %.2f m away at most", a.land_wait, a.after);
    a = in_the_air(12, CVector(1220.0f, 1160.0f, FloorTop + 16.0f), 4.2f, 0.0f, 1170.0f, ground, 0);
    check(a.away < 0.5f && a.most < 1.2f, "runs off a roof 15 m up: average %.2f m away while falling, at most %.2f m", a.away, a.most);
    check(a.land_wait >= 0 && a.land_wait < 300 && a.after < 0.3f, "    lands %d ms after him, then %.2f m away at most", a.land_wait, a.after);
}

// ---- paket berhenti (telefon dia masuk terowong), kemudian sambung semula di tempat lain
static void silence()
{
    printf("---- his packets stop and come back\n");
    const CVector start(1205.0f, 1005.0f, FloorTop + 1.0f);
    CPed *ped = enter(20, start);
    const CVector speed(0.0f, 4.2f / 50.0f, 0.0f);
    CVector real = start;
    for (int t = 0; t < 2000; t += FrameMs)
    {
        if (t % 48 == 0)
            game::remote_onfoot(20, packet(real, speed, 0.0f, 0));
        frame(ped);
        real += speed * (FrameMs / 20.0f);
    }
    for (int t = 0; t < 3000; t += FrameMs)
        frame(ped);
    const CVector waits = ped->GetPosition();
    check(dist(waits, real) < 1.2f && ped->GetMoveState() == PEDMOVE_STILL, "3 s of silence: he stands %.2f m from the last place", dist(waits, real));
    real.y += 30.0f;
    for (int t = 0; t < 500; t += FrameMs)
    {
        if (t % 48 == 0)
            game::remote_onfoot(20, packet(real, CVector(0.0f, 0.0f, 0.0f), 0.0f, 0));
        frame(ped);
    }
    check(dist(ped->GetPosition(), real) < 0.1f, "back 30 m further on: he is there (%.2f m)", dist(ped->GetPosition(), real));
    game::remote_destroy(20);
}

// ---- berenang: di permukaan, berhenti, menyelam, naik semula
static void swimming()
{
    printf("---- swimming\n");
    const float surface = -0.55f;  // titik tengah ped di permukaan
    CVector real(1205.0f, 1600.0f, surface);
    Own->SetPosition(CVector(1215.0f, 1620.0f, 5.0f));  // lebih 120 m dari kita: tanah / laut belum dimuat
    mcsamp::RemoteInfo r;
    r.id = 30;
    r.skin = 7;
    r.x = real.x;
    r.y = real.y;
    r.z = real.z;
    game::remote_create(r);
    CPed *ped = game::remote_ped_of(30);
    const struct
    {
        const char *name;
        float seconds, along, up;  // m/s
        uint16_t keys;
    } parts[] = {{"swims", 5.0f, 1.6f, 0.0f, 0}, {"crawls", 4.0f, 3.2f, 0.0f, 8}, {"treads water", 3.0f, 0.0f, 0.0f, 0},
                 {"dives", 3.0f, 2.0f, -1.2f, 4}, {"comes up again", 3.0f, 2.0f, 1.2f, 4}, {"swims on", 3.0f, 1.6f, 0.0f, 0}};
    int next = 0, clock = 0;
    for (const auto &p : parts)
    {
        const CVector speed(0.0f, p.along / 50.0f, p.up / 50.0f);
        float total = 0.0f, most = 0.0f;
        int n = 0, dry = 0;
        for (int t = 0; t < (int)(p.seconds * 1000.0f); t += FrameMs, clock += FrameMs)
        {
            if (clock >= next)
            {
                next = clock + 40;
                game::remote_onfoot(30, packet(real, speed, 0.0f, p.keys));
            }
            frame(ped);
            real += speed * (FrameMs / 20.0f);
            if (t < 1000)
                continue;
            const float away = dist(ped->GetPosition(), real);
            total += away;
            most = std::max(most, away);
            dry += !ped->GetPedIntelligence()->GetTaskSwim();
            ++n;
        }
        check(dry == 0 && total / n < 0.6f && most < 1.0f, "%s: average %.2f m away, at most %.2f m, swim task gone in %d frames", p.name, total / n, most, dry);
    }
    check(ped->m_nHealth == 100.0f, "he does not drown (health %.0f)", ped->m_nHealth);
    game::remote_destroy(30);

    // masuk strim semasa sudah berenang laju di permukaan (crawl: 0.2 m bawah air)
    for (const float depth : {-0.2f, -0.4f, -0.55f})
    {
        r.id = 31;
        r.y = 1600.0f;
        r.z = depth;
        game::remote_create(r);
        ped = game::remote_ped_of(31);
        real = CVector(r.x, r.y, r.z);
        const CVector speed(0.0f, 3.2f / 50.0f, 0.0f);
        int swims = -1;
        for (int t = 0; t < 2000 && swims < 0; t += FrameMs)
        {
            if (t % 48 == 0)
                game::remote_onfoot(31, packet(real, speed, 0.0f, 8));
            frame(ped);
            real += speed * (FrameMs / 20.0f);
            if (ped->GetPedIntelligence()->GetTaskSwim())
                swims = t;
        }
        check(swims >= 0 && swims < 500, "comes into view %.2f m deep at the surface: he swims after %d ms", -depth, swims);
        game::remote_destroy(31);
    }

    // terjun dari 30 m: laluan dia dikira macam air()
    r.id = 32;
    r.y = 1600.0f;
    r.z = 30.0f;
    game::remote_create(r);
    ped = game::remote_ped_of(32);
    real = CVector(r.x, r.y, r.z);
    CVector fall(0.0f, 0.0f, 0.0f);
    int wet = -1, swims = -1;
    for (int t = 0; t < 6000; t += FrameMs)
    {
        if (t % 48 == 0)
            game::remote_onfoot(32, packet(real, fall, 0.0f, 0));
        frame(ped);
        real += fall * (FrameMs / 20.0f);
        if (real.z > -0.5f && wet < 0)
            fall.z -= 0.008f * FrameMs / 20.0f;
        else
        {
            if (wet < 0)
                wet = t;
            // dia berenang: turun sekejap, kemudian naik ke 0.55 m bawah permukaan
            fall.z = t - wet < 500 ? -0.04f : real.z < -0.56f ? 0.03f : 0.0f;
        }
        if (wet >= 0 && swims < 0 && ped->GetPedIntelligence()->GetTaskSwim())
            swims = t - wet;
    }
    check(swims >= 0 && swims < 300, "falls 30 m into the sea: he swims %d ms after he is in the water", swims);
    check(dist(ped->GetPosition(), real) < 0.3f, "    and is %.2f m from where he is", dist(ped->GetPosition(), real));
    game::remote_destroy(32);
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    for (int launch : {ANIM_STD_JUMP_LAUNCH, ANIM_STD_JUMP_LAUNCH_R})
        AnimSeconds["0:" + std::to_string(launch)] = LaunchSeconds;
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j)
            make_floor(1100.0f + 20.0f * i, 1000.0f + 20.0f * j, FloorTop);
    Own->SetPosition(CVector(1200.0f, 1100.0f, FloorTop + 1.0f));
    printf("---- on foot: straight on, a corner, stop\n");
    walking(1, {"walking", 1.4f, 0});
    walking(2, {"walking a little slower than the animation", 1.1f, 0});
    walking(3, {"running", 4.2f, 0});
    walking(4, {"running faster than the animation", 4.9f, 0});
    walking(5, {"sprinting", 6.4f, 8});
    walking(6, {"sprinting faster than the animation", 7.3f, 8});
    make_floor(1220.0f, 1160.0f, FloorTop + 15.0f);  // bumbung 20 x 20 m
    for (int j = 0; j < 3; ++j)
        make_floor(1220.0f, 1180.0f + 20.0f * j, FloorTop);
    air();
    silence();
    swimming();
    printf("remote_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
