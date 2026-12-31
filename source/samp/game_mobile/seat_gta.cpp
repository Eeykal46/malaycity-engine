// C++, source/samp/game_mobile/seat_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S6c naik sebagai penumpang (game.h bahagian S6c). Syarat boleh dinaiki ikut GTA sendiri bila pilih kereta untuk butang kereta
// (CPlayerInfo::FindClosestCarSectorList: bukan meletup, tak terbalik kecuali motosikal; CPad::ExitVehicleJustDown: kawalan
// pemain tak dimatikan). Task naik ikut client R5 CPlayerPed::EnterVehicle = badan arahan skrip TASK_ENTER_CAR_AS_PASSENGER
// (1482, kerusi -1 = pintu 0) dengan masa 3000 ms, diberi lewat GivePedScriptedTask (CEventScriptCommand keutamaan PRIMARY).
// Tiada hook.
#include "../core/game.h"
#include "../core/network.h"
#include "remote_gta.h"

#include "Code/Core/Pad.h"
#include "Code/Core/Pools.h"
#include "Code/Core/World.h"
#include "Code/Event/Events.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskManager.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/Weapon.h"
#include "Code/skeleton/skeleton.h"

#include <algorithm>

namespace
{
constexpr int EnterTime = 3000;  // ms, client R5 send_actor_to_car_passenger

// syarat GTA untuk kereta butang kereta + kenderaan sama kawasan dalaman + ada kerusi
CVehicle *enterable(uint16_t id, CPlayerPed *&ped)
{
    ped = FindPlayerPed(-1);
    CVehicle *v = mcsamp::game::vehicle_of(id);
    if (!ped || !v || v->GetStatus() == STATUS_WRECKED || !v->IsInCurrentArea())
        return NULL;
    if (v->GetMatrix().GetUp().z <= 0.3f && v->GetBaseVehicleType() != VEHICLE_TYPE_BIKE)
        return NULL;  // terbalik
    if (v->m_nVehicleFlags.bIsRCVehicle || (!v->CanBeDriven() && v->m_nMaxPassengers == 0))
        return NULL;
    return v;
}

// pemain boleh kawal ped sekarang: syarat butang kereta GTA sendiri (CPad::ExitVehicleJustDown). Beku
// (TogglePlayerControllable 0 = MakePlayerSafe), kamera skrip, garaj = tiada naik baru.
bool can_start_entering()
{
    CPad *pad = CPad::GetPad(0);
    return pad && !pad->DisablePlayerControls &&
           (!pad->bDisablePlayerEnterCar || mcsamp::game::special_local_restricted());
}

// bulatan ni menindih butang GTA yang sedang nampak? (bersentuh tepi sahaja boleh: di skrin 21:9 butang GTA sendiri pun begitu)
bool over_a_button(const CVector2D &at, float radius)
{
    for (int i = 0; i < CTouchInterface::NUM_WIDGETS; ++i)
    {
        CWidget *w = CTouchInterface::GetWidget((CTouchInterface::WidgetIDs)i);
        if (!w || !w->GetEnabled() || !w->IsButton())
            continue;
        CRect box = w->GetScreenRect();
        if ((box.GetCenter() - at).Magnitude() < 0.9f * (radius + box.Width() * 0.5f))
            return true;
    }
    return false;
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool npc_driven(const CVehicle *v)
{
    const int32_t id = v->pDriver ? remote_id_of(v->pDriver) : -1;
    return id >= 0 && player((uint16_t)id).npc;
}

float vehicle_enter_distance(uint16_t id)
{
    CPlayerPed *p;
    CVehicle *v = can_start_entering() ? enterable(id, p) : NULL;
    return v ? (v->GetPosition() - p->GetPosition()).Magnitude() : -1.0f;
}

bool vehicle_passenger_seats(uint16_t id, uint8_t &seats, uint8_t &free_seats)
{
    CPlayerPed *p;
    CVehicle *v = enterable(id, p);
    if (!v)
        return false;
    seats = std::min<uint8_t>(v->m_nMaxPassengers, 8);
    free_seats = 0;
    for (int i = 0; i < seats; ++i)
        free_seats += !v->pPassengers[i];
    return true;
}

// Kiri butang kereta (tempat dalam demo yang user pilih, 53 unit GTA dari pusat ke pusat). Kalau GTA sedang tunjuk butang di situ
// (tukar senjata atas pickup), atau pemain alih butang kereta ke tepi skrin: atas, kanan, bawah.
bool passenger_button_place(float place[3])
{
    CWidget *car = CTouchInterface::GetWidget(CTouchInterface::WIDGET_ENTER_CAR);
    const float width = (float)RsGlobal.screenWidth, height = (float)RsGlobal.screenHeight;
    if (!car || width <= 0.0f || height <= 0.0f || CHID::GetInputType() != HID_INPUT_TYPE_TOUCH)
        return false;
    CRect box = car->GetScreenRect();
    const CVector2D centre = box.GetCenter();
    const float unit = width / 640.0f, radius = box.Width() * 0.5f;
    if (!(radius > unit))
        return false;  // GTA belum kira tempat butangnya
    const float step = std::max(53.0f * unit, 2.0f * radius + 4.0f * unit);
    static const float Sides[4][2] = {{-1.0f, 0.0f}, {0.0f, -1.0f}, {1.0f, 0.0f}, {0.0f, 1.0f}};
    for (const float *side : Sides)
    {
        const CVector2D at(centre.x + side[0] * step, centre.y + side[1] * step);
        if (at.x < radius || at.x > width - radius || at.y < radius || at.y > height - radius || over_a_button(at, radius))
            continue;
        place[0] = at.x / width;
        place[1] = at.y / height;
        place[2] = radius / width;
        return true;
    }
    return false;
}

bool local_enter_as_passenger(uint16_t id)
{
    CPlayerPed *p;
    CVehicle *v = can_start_entering() ? enterable(id, p) : NULL;
    if (!v || p->m_nPedFlags.bInVehicle || v->m_nMaxPassengers == 0)
        return false;
    if (p->GetWeapon()->m_eWeaponType == WEAPONTYPE_PARACHUTE)
        p->SetCurrentWeapon(WEAPONTYPE_UNARMED);  // client R5 / lama: payung terjun = tangan kosong
    CTaskComplexEnterCarAsPassengerTimed *task = new CTaskComplexEnterCarAsPassengerTimed(v, 0, EnterTime, true);
    task->SetMoveState(PEDMOVE_RUN);  // arahan skrip: CPedIntelligence::ms_iDesiredMoveState lalai = lari
    // GivePedScriptedTask (ped pemain): event disalin (Clone salin task), task asal dipadam bila e keluar skop
    CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
    return p->GetPedIntelligence()->AddEvent(e, false) != NULL;
}
}  // namespace game
}  // namespace mcsamp
