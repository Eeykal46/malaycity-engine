// C++, tools/gta_harness/surf_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Berdiri dan berjalan atas benda yang bergerak: objek server (MoveObject: lif, jambatan, pentas) dan atap kereta. Teras
// surfing.cpp + jambatan surf_gta.cpp, object_gta.cpp dan fizik ped GTA SEBENAR (CWorld::Process). "Kita" = ped biasa; hanya
// jambatan surfing yang melihat dia sebagai pemain.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/vehicles.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/core/objects.h"
#include "source/samp/core/surfing.cpp"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Peds/CivilianPed.h"
#include "Code/Objects/Object.h"
#include "Code/Objects/ObjectData.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskGoTo.h"
#include "Code/Task/TaskManager.h"

#include <chrono>

using game::InCar;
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

static bool Moving;  // MoveObject sedang berjalan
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
bool ground_ready(CPhysical *)
{
    return true;
}
}  // namespace game
bool object_surfable(uint16_t id)
{
    return id == 5 && Moving;
}
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}

void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}

static const float FloorTop = 20.0f;
static const int FrameMs = 16;
static CPed *Me;

static void as_player(bool on)
{
    CWorld::Players[0].pPed = (CPlayerPed *)(on ? Me : Own);
}

// pintu hujung fizik (doors.cpp): "kita" ialah pemain hanya semasa jambatan surfing berjalan
extern "C" void mc_samp_after_physics(void)
{
    as_player(true);
    mcsamp::surf_after_physics();
    as_player(false);
    game::remote_surf_after_physics();
}

// satu frame telefon: objek digerakkan teras, kemudian kunci surfing, kemudian fizik GTA
static void frame(const CVector *object, const CVector &speed, bool walk)
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    if (object)
    {
        game::ObjectPose pose = {};
        pose.right[0] = pose.forward[1] = pose.up[2] = 1.0f;
        pose.pos[0] = object->x;
        pose.pos[1] = object->y;
        pose.pos[2] = object->z;
        pose.speed[0] = speed.x;
        pose.speed[1] = speed.y;
        pose.speed[2] = speed.z;
        game::object_place(5, pose, true);
    }
    OnFoot d;
    d.ud = walk ? (uint16_t)-128 : 0;
    as_player(true);
    mcsamp::surf_local_lock(d);
    mcsamp::surf_local_fill(d);
    as_player(false);
    Me->m_extractedVelocity = CVector2D(0.0f, walk ? 1.4f * FrameMs / 1000.0f : 0.0f);
    CWorld::Process();
}

static void rides(const char *what, const CVector &speed, bool walk, float seconds)
{
    CVector at(1405.0f, 1005.0f, 40.0f);
    game::ObjectPose pose = {};
    pose.right[0] = pose.forward[1] = pose.up[2] = 1.0f;
    pose.pos[0] = at.x;
    pose.pos[1] = at.y;
    pose.pos[2] = at.z;
    game::object_create(5, 3001, pose);
    CCivilianPed *ped = new CCivilianPed(PEDTYPE_CIVMALE, 7);
    ped->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
    ped->SetCharCreatedBy(MISSION_CHAR);
    ped->SetPosition(CVector(at.x, at.y - 6.0f, at.z + 1.5f));
    CWorld::Add(ped);
    Me = ped;
    Moving = false;
    for (int i = 0; i < 40; ++i)
        frame(&at, CVector(0.0f, 0.0f, 0.0f), false);
    CObject *object = game::object_entity(5);
    const CVector place = ped->GetPosition() - object->GetPosition();
    if (walk)
        ped->GetPedIntelligence()->GetTaskManager()->SetTask(new CTaskSimpleGoToPoint(PEDMOVE_WALK, at + CVector(0.0f, 5000.0f, 0.0f), 0.5f, false, false),
                                                             CTaskManager::TASK_PRIORITY_PRIMARY, false);
    Moving = true;
    float slip = 0.0f, high = 0.0f;
    int falls = 0;
    float walked = 0.0f;
    for (int t = 0; t < (int)(seconds * 1000.0f); t += FrameMs)
    {
        at += speed * (FrameMs / 1000.0f);
        frame(&at, speed, walk);
        walked += walk ? 1.4f * FrameMs / 1000.0f : 0.0f;
        const CVector off = ped->GetPosition() - object->GetPosition() - place - CVector(0.0f, walked, 0.0f);
        slip = std::max(slip, off.Magnitude2D());
        high = std::max(high, std::fabs(off.z));
        falls += !ped->GetIsStanding();
    }
    check(slip < (walk ? 0.6f : 0.02f) && high < 0.02f && falls < 3, "%s: slips %.2f m, %.2f m up or down, in the air for %d frames", what, slip, high, falls);
    Moving = false;
    mcsamp::surf_local_reset("test");
    CWorld::Remove(ped);
    delete ped;
    game::object_destroy(5);
}

// ---- atap kereta yang dipandu pemain lain (paket 200 setiap 32-48 ms); pemain ketiga menumpang ikut paket 207 dia
static CVector in_car(CVehicle *v, const CVector &world)
{
    return Invert(v->GetMatrix()) * world;
}

static void car_roof(const char *what, float speed, float radius)
{
    const CVector start(1205.0f, 1012.0f, FloorTop + 1.5f);
    CVehicle *v = spawn(20, MODEL_INFERNUS, start.x, start.y, start.z);
    driver(1, 20, start.x, start.y, start.z);
    CCivilianPed *ped = new CCivilianPed(PEDTYPE_CIVMALE, 7);
    ped->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
    ped->SetCharCreatedBy(MISSION_CHAR);
    ped->SetPosition(CVector(start.x, start.y - 0.3f, start.z + 2.5f));
    CWorld::Add(ped);
    Me = ped;
    mcsamp::RemoteInfo other;
    other.id = 2;
    other.skin = 7;
    other.x = start.x;
    other.y = start.y;
    other.z = start.z + 4.0f;
    game::remote_create(other);
    const CVector other_place(0.3f, 1.2f, 1.8f);
    CVector place(0.0f, 0.0f, 0.0f), origin(0.0f, 0.0f, 0.0f);
    float slip = 0.0f, high = 0.0f, other_slip = 0.0f;
    int next = 0, falls = 0;
    uint32 seed = 7;
    for (int t = -2000; t < 5000; t += FrameMs)
    {
        const float s = std::max(t, 0) / 1000.0f;
        const float heading = radius != 0.0f ? speed * s / radius : 0.0f;
        if (t < 0)
            origin = v->GetPosition();
        if (t >= next)
        {
            seed = seed * 1103515245 + 12345;
            next = t + 32 + (seed >> 16) % 17;
            const CVector pos = origin + (radius != 0.0f ? CVector(-radius * (1.0f - std::cos(heading)), radius * std::sin(heading), 0.0f)
                                                         : CVector(0.0f, speed * s, 0.0f));
            InCar d;
            CMatrix m;
            m.SetRotateZ(heading);
            game::quat_from_matrix(m, d.qw, d.qx, d.qy, d.qz);
            d.x = pos.x;
            d.y = pos.y;
            d.z = pos.z;
            d.vx = -std::sin(heading) * speed / 50.0f;
            d.vy = std::cos(heading) * speed / 50.0f;
            d.car_health = 1000.0f;
            d.health = 100;
            d.keys = 8;
            game::remote_incar(1, 20, d);
            OnFoot f;
            f.x = pos.x;
            f.y = pos.y;
            f.z = pos.z + 1.8f;
            f.qw = 1.0f;
            f.health = 100;
            f.surf_id = 20;
            f.sx = other_place.x;
            f.sy = other_place.y;
            f.sz = other_place.z;
            game::remote_onfoot(2, f);
        }
        CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
        CTimer::m_snTimeInMilliseconds += FrameMs;
        CTimer::m_FrameCounter++;
        game::remote_process();
        OnFoot d;
        as_player(true);
        mcsamp::surf_local_lock(d);
        mcsamp::surf_local_fill(d);
        as_player(false);
        Me->m_extractedVelocity = CVector2D(0.0f, 0.0f);
        CWorld::Process();
        const CVector here = in_car(v, Me->GetPosition());
        if (t < 0)
        {
            place = here;
            continue;
        }
        slip = std::max(slip, (here - place).Magnitude2D());
        high = std::max(high, std::fabs(here.z - place.z));
        falls += !Me->GetIsStanding();
        other_slip = std::max(other_slip, (in_car(v, game::remote_ped_of(2)->GetPosition()) - other_place).Magnitude());
    }
    check(slip < 0.02f && high < 0.02f && falls < 3, "%s: I slip %.2f m, %.2f m up or down, in the air for %d frames", what, slip, high, falls);
    check(other_slip < 0.02f, "    the other one on the roof is %.2f m from his place", other_slip);
    mcsamp::surf_local_reset("test");
    CWorld::Remove(ped);
    delete ped;
    game::remote_destroy(2);
    game::remote_destroy(1);
    game::vehicle_destroy(20);
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    start_vehicles();
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    CObjectData::ms_aObjectInfo[0].m_fMass = 99999.0f;
    Own->SetPosition(CVector(1400.0f, 1050.0f, 40.0f));
    printf("---- standing on a moving server object\n");
    rides("lift going up at 2 m/s", CVector(0.0f, 0.0f, 2.0f), false, 5.0f);
    rides("lift going up at 10 m/s", CVector(0.0f, 0.0f, 10.0f), false, 3.0f);
    rides("lift going down at 2 m/s", CVector(0.0f, 0.0f, -2.0f), false, 5.0f);
    rides("lift going down at 10 m/s", CVector(0.0f, 0.0f, -10.0f), false, 3.0f);
    rides("platform sideways at 5 m/s", CVector(5.0f, 0.0f, 0.0f), false, 5.0f);
    rides("platform sideways at 20 m/s", CVector(20.0f, 0.0f, 0.0f), false, 5.0f);
    printf("---- walking on it\n");
    rides("object standing still", CVector(0.0f, 0.0f, 0.0f), true, 4.0f);
    rides("platform sideways at 5 m/s", CVector(5.0f, 0.0f, 0.0f), true, 4.0f);
    rides("lift going up at 2 m/s", CVector(0.0f, 0.0f, 2.0f), true, 4.0f);
    rides("lift going down at 2 m/s", CVector(0.0f, 0.0f, -2.0f), true, 4.0f);
    printf("---- on the roof of a car driven by another player\n");
    handling(MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f);
    for (int i = 0; i < 12; ++i)
        for (int j = 0; j < 12; ++j)
            make_floor(1100.0f + 20.0f * i, 1000.0f + 20.0f * j, FloorTop);
    Own->SetPosition(CVector(1290.0f, 1100.0f, FloorTop + 1.0f));  // jauh dari jalan kereta tu
    car_roof("standing still", 0.0f, 0.0f);
    car_roof("straight on at 36 km/h", 10.0f, 0.0f);
    car_roof("straight on at 90 km/h", 25.0f, 0.0f);
    car_roof("circle of 40 m at 54 km/h", 15.0f, 40.0f);
    printf("surf_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
