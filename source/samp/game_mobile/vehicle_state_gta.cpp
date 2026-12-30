// C++, source/samp/game_mobile/vehicle_state_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S7a jambatan keadaan kenderaan (game.h bahagian S7a). Ikut client Android lama (game/vehicle.cpp
// UpdateDamageStatus / GetPanelDamageStatus / SetWheelPoppedStatus / SetComponentOpenState / OpenWindow / CloseWindow
// / SetDoorState / ApplyEngineState / ApplyLightState / SetInvulnerable / SetPlateText / ProcessMarkers,
// net/vehiclepool.cpp CVehiclePool::Process) tetapi GTA dipanggil terus ikut nama, macam badan arahan skrip GTA:
// OPEN_CAR_DOOR_A_BIT, LOCK_CAR_DOORS, SET_CAR_PROOFS, SET_CAN_BURST_CAR_TYRES, FORCE_CAR_LIGHTS, IS_CAR_IN_WATER,
// SET_VEHICLE_AREA_VISIBLE, ADD_BLIP_FOR_CAR. Kerosakan terus pada CDamageManager (client lama: alamat memori) lalu
// CAutomobile::SetupDamageAfterLoad macam muat simpanan. Tiada hook.
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Core/Pools.h"
#include "Code/Core/World.h"
#include "Code/FrontEnd/Radar.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/HierarchyIds.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Bike.h"
#include "Code/Vehicles/DamageMgr.h"
#include "Code/Vehicles/Heli.h"    // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"

#include <cstdint>

using mcsamp::game::VehicleDamage;

namespace
{
constexpr uint32 ObjectiveColour = 0xE2C063FF;  // SA-MP hudcolor 1006 (penanda objektif, client lama MC_BlipColour)
constexpr uint32 DotColour = 0x89A4C440;        // SA-MP hudcolor 1004 (kenderaan kosong)
constexpr float DotRange = 200.0f;              // R5 CVehicle::ProcessMarkers
constexpr int DotKeepFree = 60;                 // slot radar yang ditinggalkan untuk penanda lain
constexpr uint16 AlarmMs = 20000;               // client lama SetAlarmState(20000)
constexpr float SinkRange = 200.0f;             // R5 CVehiclePool::Process: tenggelam dalam 200 m pemain sahaja
char BlipOwner[] = "samp";

// kereta biasa (SA-MP VEHICLE_SUBTYPE_CAR): panel / pintu / lampu / tingkap. Trak raksasa, quad, treler, heli,
// kapal terbang tiada (client lama GetVehicleSubtype)
CAutomobile *car_of(CVehicle *v)
{
    return v && v->GetVehicleType() == VEHICLE_TYPE_CAR ? (CAutomobile *)v : NULL;
}

CBike *bike_of(CVehicle *v)
{
    return v && v->GetVehicleType() == VEHICLE_TYPE_BIKE ? (CBike *)v : NULL;
}

// pintu SA-MP (0 bonet, 1 but, 2 depan kiri, 3 depan kanan, 4 belakang kiri, 5 belakang kanan) = eDoors GTA
// (BONNET, BOOT, FRONT_LEFT_DOOR, FRONT_RIGHT_DOOR, REAR_LEFT_DOOR, REAR_RIGHT_DOOR)
const int32 DoorNodes[6] = {CAR_BONNET, CAR_BOOT, CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR};
// tingkap SA-MP (0 pemandu, 1 penumpang, 2 belakang kiri, 3 belakang kanan) = frame pintu (client lama 10, 8, 11, 9)
const int32 WindowNodes[4] = {CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR};

// CVehicle::CustomCarPlate_TextureDestroy / _TextureCreate dilindungi (protected): dipanggil lewat penunjuk ahli yang
// dibentuk dalam kelas terbitan (C++ sah: akses diperiksa ikut kelas yang menamakan ahli; objek PlateAccess tak pernah
// dicipta). Urutan client lama SetPlateText: buang tekstur plat, teks pada model, cipta semula, kosongkan teks model.
struct PlateAccess : CVehicle
{
    static void apply(CVehicle *v, CVehicleModelInfo *mi, char *text)
    {
        void (CVehicle::*destroy)() = &PlateAccess::CustomCarPlate_TextureDestroy;
        bool8 (CVehicle::*create)(CVehicleModelInfo *) = &PlateAccess::CustomCarPlate_TextureCreate;
        (v->*destroy)();
        mi->SetCustomCarPlateText(text);
        (v->*create)(mi);
        mi->SetCustomCarPlateText(NULL);
    }
};
}  // namespace

namespace mcsamp
{
namespace game
{
bool vehicle_damage(uint16_t id, VehicleDamage &d)
{
    CVehicle *v = vehicle_of(id);
    d = VehicleDamage();
    if (CAutomobile *a = car_of(v))
    {
        const CDamageManager &m = a->Damage;
        d.panels = m.m_Panels;
        d.doors = (uint32_t)m.m_Door[BONNET] | (uint32_t)m.m_Door[BOOT] << 8 | (uint32_t)m.m_Door[FRONT_LEFT_DOOR] << 16 |
                  (uint32_t)m.m_Door[FRONT_RIGHT_DOOR] << 24;
        d.lights = (uint8_t)(m.m_Lights & 0xFF);
        for (int i = 0; i < 4; ++i)  // m_Wheel: 0 depan kiri, 1 belakang kiri, 2 depan kanan, 3 belakang kanan
            if (m.m_Wheel[i] != DT_WHEEL_INTACT)
                d.tyres |= (uint8_t)(1 << (3 - i));
        return true;
    }
    if (CBike *b = bike_of(v))
    {
        for (int i = 0; i < 2; ++i)  // 0 depan, 1 belakang
            if (b->m_nWheelStatus[i] != DT_WHEEL_INTACT)
                d.tyres |= (uint8_t)(1 << (1 - i));
        return true;
    }
    return false;
}

void vehicle_set_damage(uint16_t id, const VehicleDamage &d)
{
    CVehicle *v = vehicle_of(id);
    if (CAutomobile *a = car_of(v))
    {
        CDamageManager &m = a->Damage;
        VehicleDamage now;
        vehicle_damage(id, now);
        if (now.panels != d.panels || now.doors != d.doors || now.lights != d.lights)
        {
            // client lama UpdateDamageStatus: ada bahagian kurang rosak (baiki) = Fix dulu, tayar dikekalkan
            bool less = false;
            for (int i = 0; i < 7 && !less; ++i)
                less = ((d.panels >> (i * 4)) & 15) < ((now.panels >> (i * 4)) & 15);
            for (int i = 0; i < 4 && !less; ++i)
                less = ((d.doors >> (i * 8)) & 7) < ((now.doors >> (i * 8)) & 7);
            for (int i = 0; i < 4 && !less; ++i)
                less = ((d.lights >> (i * 2)) & 3) < ((now.lights >> (i * 2)) & 3);
            if (less)
            {
                uint8 wheels[4];
                for (int i = 0; i < 4; ++i)
                    wheels[i] = m.m_Wheel[i];
                a->Fix();
                for (int i = 0; i < 4; ++i)
                    m.m_Wheel[i] = wheels[i];
            }
            for (int i = 0; i < 4; ++i)
            {
                uint32 status = (d.doors >> (i * 8)) & 7;
                m.SetDoorStatus((eDoors)i, status > DT_DOOR_MISSING ? (uint32)DT_DOOR_MISSING : status);
            }
            m.m_Panels = d.panels;
            m.m_Lights = d.lights;
            a->SetupDamageAfterLoad();  // macam muat simpanan: bampar, bonet, but, pintu, sayap ikut status
        }
        for (int i = 0; i < 4; ++i)
        {
            const bool burst = (d.tyres >> (3 - i)) & 1;
            if (burst != (m.m_Wheel[i] != DT_WHEEL_INTACT))
                m.SetWheelStatus(i, burst ? DT_WHEEL_BURST : DT_WHEEL_INTACT);
        }
        return;
    }
    if (CBike *b = bike_of(v))
        for (int i = 0; i < 2; ++i)
        {
            const bool burst = (d.tyres >> (1 - i)) & 1;
            if (burst != (b->m_nWheelStatus[i] != DT_WHEEL_INTACT))
                b->m_nWheelStatus[i] = burst ? DT_WHEEL_BURST : DT_WHEEL_INTACT;
        }
}

void vehicle_lock(uint16_t id, bool locked)
{
    if (CVehicle *v = vehicle_of(id))
        v->SetCarDoorLocks(locked ? CARLOCK_LOCKED : CARLOCK_UNLOCKED);
}

void vehicle_door(uint16_t id, uint8_t door, bool open)
{
    CAutomobile *a = car_of(vehicle_of(id));
    if (!a || door > 5 || a->IsDoorMissing((eDoors)door) || !a->m_aCarNodes[DoorNodes[door]])
        return;
    a->OpenDoor(NULL, DoorNodes[door], (eDoors)door, open ? 1.0f : 0.0f, true);  // OPEN_CAR_DOOR_A_BIT
}

void vehicle_window(uint16_t id, uint8_t window, bool open)
{
    CAutomobile *a = car_of(vehicle_of(id));
    if (!a || window > 3 || !a->m_pRwObject)
        return;
    if (open)
        a->SetWindowOpenFlag((uint8)WindowNodes[window]);
    else
        a->ClearWindowOpenFlag((uint8)WindowNodes[window]);
}

void vehicle_alarm(uint16_t id, bool on)
{
    if (CVehicle *v = vehicle_of(id))
        v->CarAlarmState = on ? AlarmMs : 0;
}

void vehicle_siren(uint16_t id, bool on)
{
    if (CVehicle *v = vehicle_of(id))
        v->m_nVehicleFlags.bSirenOrAlarm = on;
}

void vehicle_objective(uint16_t id, bool on)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return;
    const int32 index = CPools::GetVehiclePool().GetIndex(v);
    CRadar::ClearBlipForEntity(BLIPTYPE_CAR, index);
    if (!on)
        return;
    // ADD_BLIP_FOR_CAR (blip radar + anak panah atas kenderaan); SetEntityBlip abaikan warna (merah ancaman), jadi
    // warna ditukar selepas itu macam client lama set_marker_color
    const int32 blip = CRadar::SetEntityBlip(BLIPTYPE_CAR, index, 0, BLIPDISPLAY_BOTH, BlipOwner);
    if (blip != -1)
        CRadar::ChangeBlipColour(blip, ObjectiveColour);
}

bool vehicle_empty_near(uint16_t id)
{
    CVehicle *v = vehicle_of(id);
    const CPlayerPed *p = FindPlayerPed(-1);
    if (!v || !p || v->pDriver || v->m_pTowingVehicle || v->GetStatus() == STATUS_WRECKED)
        return false;
    for (CPed *passenger : v->pPassengers)
        if (passenger)
            return false;
    return (v->GetPosition() - p->GetPosition()).MagnitudeSqr() < DotRange * DotRange;
}

bool vehicle_dot(uint16_t id, bool on)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return false;
    const int32 index = CPools::GetVehiclePool().GetIndex(v);
    if (!on)
    {
        CRadar::ClearBlipForEntity(BLIPTYPE_CAR, index);
        return true;
    }
    // radar GTA mobile 250 slot dikongsi: titik kenderaan jangan habiskan tempat pemain, ikon peta dan checkpoint
    int free_slots = 0;
    for (const sRadarTrace &t : CRadar::ms_RadarTrace)
        free_slots += t.bTrackingBlip ? 0 : 1;
    if (free_slots < DotKeepFree)
        return false;
    const int32 blip = CRadar::SetEntityBlip(BLIPTYPE_CAR, index, 0, BLIPDISPLAY_BLIPONLY, BlipOwner);  // R5 0161 (1, 2)
    if (blip == -1)
        return false;
    CRadar::ChangeBlipColour(blip, DotColour);
    return true;
}

void vehicle_engine_lights(uint16_t id, int8_t engine, int8_t lights, bool manual)
{
    CVehicle *v = vehicle_of(id);
    if (!v || v->GetStatus() == STATUS_WRECKED)
        return;
    v->SetBodyDirtLevel(0.0f);  // SA-MP PC tak pasang tekstur kotor langsung; GTA kotorkan sikit-sikit masa dipandu
    v->m_nVehicleFlags.bConsideredByPlayer = !npc_driven(v);  // butang kereta GTA langkau kenderaan bot server
    if (manual)
    {
        // ManualVehicleEngineAndLights: hanya params server (client lama: belum ditetap = mati)
        v->m_nVehicleFlags.bEngineOn = engine == 1;
        engine_state(id, v, engine != 1);
        v->OverrideLights = lights == 1 ? FORCE_CAR_LIGHTS_ON : FORCE_CAR_LIGHTS_OFF;
        v->m_nVehicleFlags.bLightsOn = lights == 1;
        return;
    }
    // automatik (R5 / client lama): enjin belum ditetap = hidup bila ada pemandu; lampu belum ditetap = GTA
    if (engine == 0 || engine == 1)
        v->m_nVehicleFlags.bEngineOn = engine == 1;
    else
        v->m_nVehicleFlags.bEngineOn = v->pDriver != NULL;
    engine_state(id, v, engine == 0);
    if (lights == 1)
    {
        v->OverrideLights = NO_CAR_LIGHT_OVERRIDE;
        v->m_nVehicleFlags.bLightsOn = true;
    }
    else if (lights == 0)
    {
        v->OverrideLights = FORCE_CAR_LIGHTS_OFF;
        v->m_nVehicleFlags.bLightsOn = false;
    }
}

void vehicle_proofs(uint16_t id, bool on)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return;
    // SET_CAR_PROOFS + SET_CAN_BURST_CAR_TYRES (R5 set_car_immunities 1,1,1,1,1 + toggle_car_tires_vulnerable 0)
    v->m_nPhysicalFlags.bNotDamagedByBullets = on;
    v->m_nPhysicalFlags.bNotDamagedByFlames = on;
    v->m_nPhysicalFlags.bIgnoresExplosions = on;
    v->m_nPhysicalFlags.bNotDamagedByCollisions = on;
    v->m_nPhysicalFlags.bNotDamagedByMelee = on;
    v->m_nVehicleFlags.bTyresDontBurst = on;
}

int vehicle_dead(uint16_t id)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return 0;
    if (v->GetStatus() == STATUS_WRECKED || v->m_nHealth <= 0.0f)
        return 1;
    // R5 HasSunk (IS_CAR_IN_WATER) bukan bot, dalam 200 m: guna bIsDrowning (CAutomobile / CBike set bersama
    // bIsInWater bila tenggelam) supaya kapal terbang / heli terapung tak dikira mati
    CPlayerPed *p = FindPlayerPed(-1);
    if (v->GetBaseVehicleType() != VEHICLE_TYPE_BOAT && v->m_nVehicleFlags.bIsDrowning && p &&
        (v->GetPosition() - p->GetPosition()).Magnitude() < SinkRange)
        return 2;
    return 0;
}

void vehicle_plate(uint16_t id, const char *text)
{
    CVehicle *v = vehicle_of(id);
    if (!v || !text)
        return;
    CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(v->GetModelIndex());
    if (!mi || !mi->CustomCarPlatingAvailable())
        return;  // model tiada bahan plat
    char plate[9] = {};
    for (int i = 0; i < 8 && text[i]; ++i)
        plate[i] = text[i];
    PlateAccess::apply(v, mi, plate);
}

void vehicle_interior(uint16_t id, uint8_t interior)
{
    if (CVehicle *v = vehicle_of(id))
        v->SetAreaCode(interior);  // SET_VEHICLE_AREA_VISIBLE
}
}  // namespace game
}  // namespace mcsamp
