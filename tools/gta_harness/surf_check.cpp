// C++, tools/gta_harness/surf_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Berdiri dan berjalan atas benda yang bergerak: objek server (MoveObject: lif, jambatan, pentas) dan atap kereta. Teras
// surfing.cpp + jambatan surf_gta.cpp, object_gta.cpp dan fizik ped GTA SEBENAR (CWorld::Process). "Kita" = ped biasa; hanya
// jambatan surfing yang melihat dia sebagai pemain.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/people.h"

#include "mc/samp/core/game.h"
#include "mc/samp/core/objects.h"
#include "mc/samp/core/surfing.cpp"
#include "mc/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Peds/CivilianPed.h"
#include "Code/Objects/Object.h"
#include "Code/Objects/ObjectData.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskGoTo.h"
#include "Code/Task/TaskManager.h"

namespace game = mcsamp::game;
using mcsamp::OnFoot;

static bool Moving;  // MoveObject sedang berjalan
namespace mcsamp
{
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

static const int FrameMs = 16;
static CPed *Me;

static void as_player(bool on)
{
    CWorld::Players[0].pPed = (CPlayerPed *)(on ? Me : Own);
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
    const CVector place = ped->GetPosition() - at;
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
        const CVector off = ped->GetPosition() - at - place - CVector(0.0f, walked, 0.0f);
        slip = std::max(slip, off.Magnitude2D());
        high = std::max(high, std::fabs(off.z));
        falls += !ped->GetIsStanding();
    }
    // GTA gerakkan ped satu frame selepas objek diletak: laju x 16 ms di depan
    const float lead = speed.Magnitude2D() * FrameMs / 1000.0f;
    check(slip < lead + (walk ? 0.5f : 0.05f) && high < 0.2f && (falls < 3 || speed.z < -5.0f), "%s: slips %.2f m, %.2f m up or down, in the air for %d frames", what, slip, high, falls);
    Moving = false;
    mcsamp::surf_local_reset("test");
    CWorld::Remove(ped);
    delete ped;
    game::object_destroy(5);
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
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
    printf("surf_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
