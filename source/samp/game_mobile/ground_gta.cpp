// C++, source/samp/game_mobile/ground_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Tanah yang belum dimuat (audit S0-S14, 22 Dis 2026). Server strim kenderaan + pemain sampai ~200 m, tapi GTA cuma muat
// kolisi kawasan dalam ~120 m dari pemain. Kenderaan kosong di luar tu jatuh tembus peta; bawah -100 GTA "selamatkan" ke
// jalan raya terdekat (CWorld::RemoveFallenCars), dan client kita lapor kedudukan salah tu ke server (paket 209).
// SA-MP PC (hook ProcessControl) dan client Android lama (UJI81): kenderaan tanpa pemandu, tak ditarik, bukan keretapi =
// fizik dibekukan bila lebih 200 m atau kolisi di situ belum dimuat; kenderaan pemain lain = ketinggian ikut sync sahaja.
// Di sini guna mekanisme GTA sendiri untuk entiti skrip: m_nFlags.bIsStaticWaitingForCollision (tak masuk senarai entiti
// bergerak sampai kolisi + IPL dimuat, sama dengan CMissionCleanup::CheckIfCollisionHasLoadedForMissionObjects).
#include "../core/game.h"
#include "mc_doors.h"
#include "remote_gta.h"

#include "Code/Buildings/IplStore.h"
#include "Code/Collision/ColStore.h"
#include "Code/Core/Game.h"
#include "Code/Core/player.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Vehicle.h"

namespace
{
constexpr float PhysicsRange = 200.0f;  // SA-MP PC: jarak 2D dari pemain sendiri
bool BuildingsOnce;
}  // namespace

extern "C" int mc_samp_ground_objects(void)
{
    const bool skip = BuildingsOnce;
    BuildingsOnce = false;
    return !skip && mc_samp_on() ? 1 : 0;
}

extern "C" void mc_samp_ground_buildings_once(void)
{
    BuildingsOnce = true;
}

namespace mcsamp
{
namespace game
{
bool ground_ready(CPhysical *e)
{
    const CPlayerPed *me = FindPlayerPed(-1);
    const CVector &pos = e->GetPosition();
    if (me)
    {
        const float dx = pos.x - me->GetPosition().x, dy = pos.y - me->GetPosition().y;
        if (dx * dx + dy * dy >= PhysicsRange * PhysicsRange)
            return false;
    }
    const int32 area = e->GetIsTypePed() ? (int32)CGame::currArea : (int32)e->GetAreaCode();
    return CColStore::HasCollisionLoaded(pos, area) && CIplStore::HaveIplsLoaded(pos, area);
}

void vehicle_ground(uint16_t id)
{
    CVehicle *v = vehicle_of(id);
    if (!v || v->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
        return;
    const bool driven = v->pDriver || (v->m_pTowingVehicle && v->m_pTowingVehicle->pDriver);
    const bool wait = !driven && !ground_ready(v);
    if (wait == (v->m_nFlags.bIsStaticWaitingForCollision != 0))
        return;
    v->m_nFlags.bIsStaticWaitingForCollision = wait;
    if (wait)
    {
        v->RemoveFromMovingList();
        v->SetMoveSpeed(0.0f, 0.0f, 0.0f);
        v->SetTurnSpeed(0.0f, 0.0f, 0.0f);
    }
    else if (!v->GetIsStatic())
        v->AddToMovingList();
}
}  // namespace game
}  // namespace mcsamp
