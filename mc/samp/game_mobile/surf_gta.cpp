// C++, mc/samp/game_mobile/surf_gta.cpp, semua platform mobile (source GTA 2.10)
// S8c jambatan game surfing pemain sendiri (logik dalam teras surfing.cpp). Kenderaan di bawah ped = garis turun dari
// 0.25 m sampai 2 m bawah tengah ped (client lama CPlayerPed::GetEntityUnderPlayer, CWorld::ProcessLineOfSight
// kenderaan sahaja; objek bergerak: fasa objek nanti). Offset = matriks kenderaan songsang x kedudukan ped. Kunci =
// kedudukan ped ikut matriks kenderaan x offset, laju x y + pusing z dari kenderaan (client lama UpdateSurfing, R5
// ApplySurfingPhysics). Panggil GTA ikut nama, tiada hook.
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Vehicle.h"

#include <cmath>

namespace
{
constexpr uint16_t NoVehicle = 0xFFFF;

bool finite(const CVector &v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

// R5 ProcessSurfing: task naik / keluar kenderaan = bukan menumpang (kunci jangan tarik ped dari pintu)
bool vehicle_task(CPed *p)
{
    CPedIntelligence *in = p->GetPedIntelligence();
    return in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_DRIVER) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR);
}

CPlayerPed *walking_ped()
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || p->m_nPedFlags.bInVehicle || p->m_nHealth <= 0.0f || vehicle_task(p))
        return NULL;
    return p;
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool local_surf_probe(SurfProbe &s)
{
    s = SurfProbe();
    CPlayerPed *p = walking_ped();
    if (!p)
        return false;
    const CVector pos = p->GetPosition();
    const CVector start(pos.x, pos.y, pos.z - 0.25f), end(pos.x, pos.y, pos.z - 2.0f);
    CColPoint col;
    CEntity *hit = NULL;
    if (!CWorld::ProcessLineOfSight(start, end, col, hit, false, true, false, false, false, false, false, false) || !hit ||
        !hit->GetIsTypeVehicle())
        return true;  // ped ada, tiada kenderaan di bawah
    CVehicle *v = (CVehicle *)hit;
    const uint16_t id = vehicle_id_of(v);
    if (id == NoVehicle || id == 0)
        return true;  // kenderaan GTA bukan dari server
    s.vehicle = id;
    s.has_driver = v->pDriver != NULL;
    s.model = v->GetModelIndex();
    s.distance = (v->GetPosition() - pos).Magnitude();
    return true;
}

bool local_surf_offset(uint16_t vehicle, float &x, float &y, float &z)
{
    CPlayerPed *p = walking_ped();
    CVehicle *v = vehicle_of(vehicle);
    if (!p || !v)
        return false;
    const CVector o = Invert(v->GetMatrix()) * p->GetPosition();
    if (!finite(o))
        return false;
    x = o.x;
    y = o.y;
    z = o.z;
    return true;
}

bool local_surf_lock(uint16_t vehicle, float x, float y, float z)
{
    CPlayerPed *p = walking_ped();
    CVehicle *v = vehicle_of(vehicle);
    if (!p || !v)
        return false;
    const CVector pos = v->GetMatrix() * CVector(x, y, z);
    if (!finite(pos))
        return false;
    p->SetPosition(pos);
    // laju jatuh (z) ped kekal macam client lama; pusing z ikut kenderaan (R5 memcpy turn z)
    p->m_vecMoveSpeed.x = v->m_vecMoveSpeed.x;
    p->m_vecMoveSpeed.y = v->m_vecMoveSpeed.y;
    p->m_vecTurnSpeed.z = v->m_vecTurnSpeed.z;
    return true;
}
}  // namespace game
}  // namespace mcsamp
