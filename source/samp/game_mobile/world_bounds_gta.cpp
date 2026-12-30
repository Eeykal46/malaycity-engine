// C++, source/samp/game_mobile/world_bounds_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S15c SetPlayerWorldBounds: badan pemain sendiri (ped atau kenderaan yang dipandu) ditolak balik ke dalam sempadan.
// Laju yang ditulis pada ped di tanah tak berkesan (CPed::UpdatePosition tulis semula dari animasi jalan), sebab tu SA-MP
// PC tekan butang lompat selagi pemain berdiri di luar: di sini lompatan GTA yang sama (CTaskSimplePlayerOnFoot::
// PlayerControlZelda) dimulakan terus. Bila dia tak boleh melompat (sedang membidik, cerun), dia diangkat terus selepas
// setengah saat supaya sempadan tak boleh dilepasi.
#include "../core/game.h"

#include "Code/Core/Camera.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Vehicle.h"

namespace
{
constexpr uint32 LiftAfterMs = 500, JumpLimitMs = 1500;  // berdiri di luar selama ni = diangkat terus
constexpr uint32 NewVisitMs = 200;                       // lebih lama dari ni tanpa tolakan = baru keluar semula
uint32 LastPush, StandingFrom;

// kenderaan yang pemain pandu, NULL = berjalan kaki / penumpang
CVehicle *driven(CPlayerPed *p)
{
    CVehicle *v = p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    return v && v->pDriver == p ? v : NULL;
}

void leave_ground(CPlayerPed *p)
{
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    if (now - LastPush > NewVisitMs || !p->GetIsStanding())
        StandingFrom = now;
    LastPush = now;
    const CPad *pad = CPad::GetPad(0);
    if (!p->GetIsStanding() || pad->DisablePlayerControls)
        return;
    CPedIntelligence *in = p->GetPedIntelligence();
    const bool jumping = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP) != NULL;
    if (now - StandingFrom > (jumping ? JumpLimitMs : LiftAfterMs))
    {
        p->SetIsStanding(false);
        p->SetWasStanding(false);
        return;
    }
    const CTask *active = in->GetTaskActive();
    if (active && active->GetTaskType() == CTaskTypes::TASK_SIMPLE_PLAYER_ON_FOOT && !p->m_nPedFlags.bIsInTheAir &&
        !p->m_pAttachToEntity && !pad->bDisablePlayerJump && !TheCamera.IsTargetingActive(p))
    {
        p->ClearWeaponTarget();
        in->AddTaskPrimary(new CTaskComplexJump(0), false);
    }
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool local_bounds_body(BoundsBody &b)
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || CTimer::m_UserPause || CTimer::m_CodePause || (p->m_nPedFlags.bInVehicle && !driven(p)))
        return false;
    b.vehicle = p->m_nPedFlags.bInVehicle;
    const CPhysical *body = b.vehicle ? (CPhysical *)driven(p) : (CPhysical *)p;
    const CVector &pos = body->GetPosition(), &speed = body->m_vecMoveSpeed;
    b.pos[0] = pos.x;
    b.pos[1] = pos.y;
    b.pos[2] = pos.z;
    b.speed[0] = speed.x;
    b.speed[1] = speed.y;
    b.speed[2] = speed.z;
    return true;
}

void local_bounds_push(const float speed[3])
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || p->m_nPhysicalFlags.bCoorsFrozenByScript)
        return;  // TogglePlayerControllable 0: kedudukan dikunci server
    CPhysical *body = p;
    if (p->m_nPedFlags.bInVehicle)
    {
        CVehicle *v = driven(p);
        if (!v || v->GetVehicleType() == VEHICLE_TYPE_TRAIN)
            return;  // keretapi terikat pada landasan
        body = v;
    }
    else
    {
        armed_weapon(0);
        leave_ground(p);
    }
    body->SetMoveSpeed(speed[0], speed[1], speed[2]);
    CVector pos = body->GetPosition();
    pos.z += 0.04f * CTimer::GetTimeStep();  // PC: 0.04 setiap bingkai pada 50 fps
    body->SetPosition(pos);
}
}  // namespace game
}  // namespace mcsamp
