// C++, source/samp/game_mobile/surf_gta.cpp, semua platform mobile (source GTA 2.10)
// S8c jambatan game surfing pemain sendiri (logik dalam teras surfing.cpp). Kenderaan di bawah ped = garis turun dari
// 0.25 m sampai 2 m bawah tengah ped (client lama CPlayerPed::GetEntityUnderPlayer, CWorld::ProcessLineOfSight
// kenderaan + objek; S12b: objek server bergerak = id 2000 + id objek). Offset = matriks kenderaan / objek songsang x
// kedudukan ped. Kunci = ride_on (remote_gta.h), dipakai untuk pemain lain juga. Panggil GTA ikut nama, tiada hook.
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Objects/Object.h"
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

// S12b: id surf sync = kenderaan 1..1999 atau 2000 + id objek server
CPhysical *surf_entity(uint16_t id)
{
    if (id >= 2000)
        return (CPhysical *)mcsamp::game::object_entity((uint16_t)(id - 2000));
    return mcsamp::game::vehicle_of(id);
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
    s.standing = p->GetIsStanding();
    const CVector pos = p->GetPosition();
    const CVector start(pos.x, pos.y, pos.z - 0.25f), end(pos.x, pos.y, pos.z - 2.0f);
    CColPoint col;
    CEntity *hit = NULL;
    if (!CWorld::ProcessLineOfSight(start, end, col, hit, false, true, false, true, false, false, false, false) || !hit)
        return true;  // ped ada, tiada kenderaan / objek di bawah
    if (hit->GetIsTypeObject())
    {
        s.object = object_id_of(hit);  // S12b: objek server (0xFFFF = objek GTA biasa)
        return true;
    }
    if (!hit->GetIsTypeVehicle())
        return true;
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
    CPhysical *v = surf_entity(vehicle);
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
    CPhysical *v = surf_entity(vehicle);
    return p && v && ride_on(p, v, CVector(x, y, z));
}

bool ride_on(CPed *ped, CPhysical *v, const CVector &offset)
{
    const CVector pos = v->GetMatrix() * offset;
    if (!finite(pos))
        return false;
    ped->SetPosition(pos);
    ped->UpdateRwMatrix();
    ped->UpdateRwFrame();
    ped->RemoveAndAdd();  // sektor dunia tempat baru
    // laju ke atas tak diberi: GTA anggap ped yang naik dengan laju sendiri sedang melompat (lif laju)
    const CVector speed = v->m_vecMoveSpeed;
    ped->SetMoveSpeed(speed.x, speed.y, speed.z < 0.0f ? speed.z : 0.0f);
    ped->m_vecTurnSpeed.z = v->m_vecTurnSpeed.z;
    return true;
}
}  // namespace game
}  // namespace mcsamp
