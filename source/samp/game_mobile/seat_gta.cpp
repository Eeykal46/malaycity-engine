// C++, source/samp/game_mobile/seat_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S6c butang G (game.h bahagian S6c, pilihan user 3b1 14 Dis 2026): baca kenderaan server untuk panel kerusi mcui dan
// beri task naik pemain sendiri. Syarat boleh dinaiki ikut GTA sendiri bila pilih kereta untuk butang kereta
// (CPlayerInfo::FindClosestCarSectorList: bukan meletup, tak terbalik kecuali motosikal; CVehicle::CanBeDriven: treler
// / RC tiada pemandu; CPad::ExitVehicleJustDown: kawalan pemain tak dimatikan). Nama = GXT kenderaan (TheText, nama yang GTA tunjuk bila naik). Titik pintu = sisi kotak
// kenderaan yang paling dekat pemain, di aras kerusi hadapan / belakang (data model sahaja: tiada animasi / ujian
// perlanggaran setiap frame), diunjur ke skrin macam nametag (CSprite::CalcScreenCoors, buang kalau z < 1). Task naik
// ikut client R5 CPlayerPed::EnterVehicle = badan arahan skrip TASK_ENTER_CAR_AS_PASSENGER (1482, kerusi -1 = pintu
// 0) / TASK_ENTER_CAR_AS_DRIVER (1483) dengan masa 3000 ms, diberi lewat GivePedScriptedTask (CEventScriptCommand
// keutamaan PRIMARY). Tiada hook.
#include "../core/game.h"
#include "../core/network.h"
#include "remote_gta.h"

#include "Code/Core/Pad.h"
#include "Code/Core/Pools.h"
#include "Code/Core/World.h"
#include "Code/Event/Events.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Sprite.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskManager.h"
#include "Code/Text/text.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/Weapon.h"
#include "Code/skeleton/skeleton.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

using mcsamp::game::SeatPanel;

namespace
{
constexpr int EnterTime = 3000;  // ms, client R5 send_actor_to_car_passenger / _driverseat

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

// nama GXT kenderaan (GxtChar 16 bit) -> ASCII boleh cetak; tiada dalam GXT = kunci nama model. Kunci disalin ke
// penimbal 9 bait: m_gameName 8 aksara tanpa penamat bila nama penuh 8 (contoh INFERNUS). Nama model terakhir
// disimpan (panel tanya kenderaan yang sama setiap frame).
void vehicle_name(CVehicle *v, char *out, size_t size)
{
    static int32 CachedModel = -1;
    static char CachedName[24];
    if (v->GetModelIndex() == CachedModel)
    {
        snprintf(out, size, "%s", CachedName);
        return;
    }
    CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(v->GetModelIndex());
    char key[9] = {};
    if (mi)
        memcpy(key, mi->GetGameName(), 8);
    size_t n = 0;
    if (key[0])
        if (const GxtChar *t = TheText.Get(key))
            for (; *t && n + 1 < size; ++t)
                if (*t >= 0x20 && *t < 0x7F)
                    out[n++] = (char)*t;
    if (!n)
        for (; key[n] && n < 8 && n + 1 < size; ++n)
            out[n] = key[n];
    out[n] = 0;
    if (!n)
        snprintf(out, size, "Vehicle");
    CachedModel = v->GetModelIndex();
    snprintf(CachedName, sizeof(CachedName), "%s", out);
}

// titik pintu dalam koordinat dunia: sisi kotak (kiri / kanan ikut pemain), aras kerusi hadapan atau belakang (yang
// lebih dekat pemain, kerusi belakang hanya bila kenderaan ada 3 penumpang), 0.35 m atas kerusi (dihad bumbung)
CVector door_point(CVehicle *v, const CVector &ped_pos)
{
    CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(v->GetModelIndex());
    const CBoundingBox &box = CModelInfo::GetBoundingBox(v->GetModelIndex());
    const CMatrix &m = v->GetMatrix();
    const CVector d = ped_pos - v->GetPosition();
    const float lx = DotProduct(d, m.GetRight()), ly = DotProduct(d, m.GetForward());
    CVector seat = mi->GetFrontSeatPosn();
    const CVector &back = mi->GetBackSeatPosn();
    if (v->m_nMaxPassengers >= 3 && back.MagnitudeSqr() > 0.0f && ly < (seat.y + back.y) * 0.5f)
        seat = back;
    const float x = lx >= 0.0f ? box.GetBoundBoxMax().x : box.GetBoundBoxMin().x;
    const float z = std::min(seat.z + 0.35f, box.GetBoundBoxMax().z);
    return m * CVector(x, seat.y, z);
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

bool vehicle_seat_panel(uint16_t id, SeatPanel &s)
{
    CPlayerPed *p;
    CVehicle *v = enterable(id, p);
    if (!v)
        return false;
    s = SeatPanel();
    vehicle_name(v, s.name, sizeof(s.name));
    s.seats = std::min<uint8_t>(v->m_nMaxPassengers, 8);
    for (int i = 0; i < s.seats; ++i)
        if (!v->pPassengers[i])
            s.free_seats++;
    // bergari / angkat barang, atau bot server memandu: penumpang sahaja (SA-MP PC)
    s.driver_seat = v->CanBeDriven() && !special_local_restricted() && !npc_driven(v);
    s.driver_taken = v->pDriver != NULL;
    const CVector a = door_point(v, p->GetPosition());
    const RwV3d in = {a.x, a.y, a.z};
    RwV3d out = {0.0f, 0.0f, 0.0f};
    const float sw = (float)RsGlobal.screenWidth, sh = (float)RsGlobal.screenHeight;
    if (CSprite::CalcScreenCoors(in, &out, NULL, NULL, false, false) && out.z >= 1.0f && sw > 0.0f && sh > 0.0f)
    {
        s.sx = out.x / sw;
        s.sy = out.y / sh;
        s.on_screen = s.sx > -0.02f && s.sx < 1.02f && s.sy > -0.02f && s.sy < 1.02f;
    }
    return true;
}

bool local_enter_vehicle(uint16_t id, bool passenger)
{
    CPlayerPed *p;
    CVehicle *v = can_start_entering() ? enterable(id, p) : NULL;
    if (!v || p->m_nPedFlags.bInVehicle ||
        (passenger ? v->m_nMaxPassengers == 0 : !v->CanBeDriven() || special_local_restricted() || npc_driven(v)))
        return false;
    if (p->GetWeapon()->m_eWeaponType == WEAPONTYPE_PARACHUTE)
        p->SetCurrentWeapon(WEAPONTYPE_UNARMED);  // client R5 / lama: payung terjun = tangan kosong
    CTask *task;
    if (passenger)
    {
        CTaskComplexEnterCarAsPassengerTimed *t = new CTaskComplexEnterCarAsPassengerTimed(v, 0, EnterTime, true);
        t->SetMoveState(PEDMOVE_RUN);  // arahan skrip: CPedIntelligence::ms_iDesiredMoveState lalai = lari
        task = t;
    }
    else
    {
        CTaskComplexEnterCarAsDriverTimed *t = new CTaskComplexEnterCarAsDriverTimed(v, EnterTime);
        t->SetMoveState(PEDMOVE_RUN);
        task = t;
    }
    // GivePedScriptedTask (ped pemain): event disalin (Clone salin task), task asal dipadam bila e keluar skop
    CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
    return p->GetPedIntelligence()->AddEvent(e, false) != NULL;
}
}  // namespace game
}  // namespace mcsamp
