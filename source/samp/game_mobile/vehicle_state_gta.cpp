// C++, source/samp/game_mobile/vehicle_state_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S7a jambatan keadaan kenderaan (game.h bahagian S7a). Ikut client Android lama (game/vehicle.cpp
// UpdateDamageStatus / GetPanelDamageStatus / SetWheelPoppedStatus / SetComponentOpenState / OpenWindow / CloseWindow
// / SetDoorState / ApplyEngineState / ApplyLightState / SetInvulnerable / SetPlateText / ProcessMarkers,
// net/vehiclepool.cpp CVehiclePool::Process) tetapi GTA dipanggil terus ikut nama, macam badan arahan skrip GTA:
// OPEN_CAR_DOOR_A_BIT, LOCK_CAR_DOORS, SET_CAR_PROOFS, SET_CAN_BURST_CAR_TYRES, FORCE_CAR_LIGHTS, IS_CAR_IN_WATER,
// SET_VEHICLE_AREA_VISIBLE, ADD_BLIP_FOR_CAR. Kerosakan: CAutomobile::SetBumperDamage / SetPanelDamage / SetDoorDamage bagi bahagian yang
// berubah sahaja. (Dulu SetupDamageAfterLoad macam muat simpanan: cermin depan tak disentuh, dan setiap bahagian yang sudah tercabut terbang
// semula pada setiap perubahan.) Tiada hook.
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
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

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>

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

// Pintu belakang: SA-MP hanya ada tempat untuk empat pintu (bonet, but, dua depan), jadi pemain lain tak pernah nampak pintu belakang yang
// kemek atau tercabut. Petak "panel belakang kiri / kanan" dalam panels tak pernah dipakai GTA (tiada bahagian kereta di situ), PC pun
// mengabaikannya, dan server menyimpan serta meneruskannya: status pintu belakang duduk di situ
constexpr uint32_t RearPanels = 15u << (4 * REAR_LEFT_PANEL) | 15u << (4 * REAR_RIGHT_PANEL);
uint32_t rear_doors(const CDamageManager &m)
{
    return (uint32_t)(m.m_Door[REAR_LEFT_DOOR] & 7) << (4 * REAR_LEFT_PANEL) | (uint32_t)(m.m_Door[REAR_RIGHT_DOOR] & 7) << (4 * REAR_RIGHT_PANEL);
}

uint32_t panel_of(uint32_t panels, int panel)
{
    return (panels >> (4 * panel)) & 15;
}

// Satu panel atau pintu sampai ke status dia, langkah demi langkah macam di telefon pemandu (CDamageManager::ProgressPanelDamage /
// ProgressDoorDamage): dua langgaran dalam satu paket pun nampak penyok dahulu, kemudian longgar. Bahagian yang tercabut terbang sekali
// sahaja, dan tak terbang langsung kalau ia memang sudah tiada (kenderaan baru masuk strim, atau dibaiki separuh)
void damage_panel(CAutomobile *a, ePanels panel, uint32_t to, bool quiet)
{
    CDamageManager &m = a->Damage;
    to = std::min(to, (uint32_t)DT_PANEL_MISSING);
    for (uint32_t s = m.GetPanelStatus(panel) + 1; s <= to; ++s)
    {
        m.SetPanelStatus(panel, s);
        if (panel == FRONT_BUMPER || panel == REAR_BUMPER)
            a->SetBumperDamage(panel, quiet);
        else
            a->SetPanelDamage(panel, quiet);
    }
}

void damage_door(CAutomobile *a, eDoors door, uint32_t to, bool quiet)
{
    CDamageManager &m = a->Damage;
    to = std::min(to, (uint32_t)DT_DOOR_MISSING);
    const uint32_t first = to == DT_DOOR_SWINGING_FREE ? DT_DOOR_SWINGING_FREE : DT_DOOR_BASHED;
    for (uint32_t s = std::max(m.GetDoorStatus(door) + 1, first); s <= to; ++s)
    {
        if (s == DT_DOOR_BASHED)
            a->Door[door].Open(0.0f);
        m.SetDoorStatus(door, s);
        a->SetDoorDamage(door, quiet);  // model tanpa pintu berayun menukar statusnya sendiri
    }
}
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
        d.panels = (m.m_Panels & ~RearPanels) | rear_doors(m);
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

void vehicle_set_damage(uint16_t id, const VehicleDamage &wanted, bool arrives)
{
    CVehicle *v = vehicle_of(id);
    if (CAutomobile *a = car_of(v))
    {
        CDamageManager &m = a->Damage;
        VehicleDamage now, d = wanted;
        for (int i = 0; i < 6; ++i)
        {
            // Pintu yang berayun tertutup sendiri di telefon pemandu (1 ke 0, 3 ke 2): ditutup sahaja, kereta tu tak dibaiki
            const uint32_t to = i < 4 ? (d.doors >> (i * 8)) & 7 : panel_of(d.panels, i == 4 ? REAR_LEFT_PANEL : REAR_RIGHT_PANEL);
            const uint32_t from = m.GetDoorStatus((eDoors)i);
            if ((from != DT_DOOR_SWINGING_FREE && from != DT_DOOR_BASHED_AND_SWINGING_FREE) || to + 1 != from || !a->m_aCarNodes[DoorNodes[i]])
                continue;
            a->OpenDoor(NULL, DoorNodes[i], (eDoors)i, 0.0f, !arrives);
            m.SetDoorStatus((eDoors)i, to);
        }
        vehicle_damage(id, now);
        // Pemandu dengan client PC tak menghantar pintu belakang (0): yang sudah rosak di sini kekal sehingga kereta dibaiki
        const bool repaired = !(d.panels & ~RearPanels) && !d.doors && !d.lights;
        for (const ePanels p : {REAR_LEFT_PANEL, REAR_RIGHT_PANEL})
            if (!repaired && (panel_of(d.panels, p) > DT_DOOR_MISSING || panel_of(d.panels, p) < panel_of(now.panels, p)))
                d.panels = (d.panels & ~(15u << (4 * p))) | (now.panels & (15u << (4 * p)));
        if (now.panels != d.panels || now.doors != d.doors || now.lights != d.lights)
        {
            // client lama UpdateDamageStatus: ada bahagian kurang rosak (baiki) = Fix dulu, tayar dikekalkan
            bool less = false;
            for (int i = 0; i < 7 && !less; ++i)
                less = panel_of(d.panels, i) < panel_of(now.panels, i);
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
            const bool quiet = arrives || less;
            for (const ePanels p : {FRONT_LEFT_PANEL, FRONT_RIGHT_PANEL, WINDSCREEN_PANEL, FRONT_BUMPER, REAR_BUMPER})
                damage_panel(a, p, panel_of(d.panels, p), quiet);
            for (int i = 0; i < 4; ++i)
                damage_door(a, (eDoors)i, (d.doors >> (i * 8)) & 7, quiet);
            damage_door(a, REAR_LEFT_DOOR, panel_of(d.panels, REAR_LEFT_PANEL), quiet);
            damage_door(a, REAR_RIGHT_DOOR, panel_of(d.panels, REAR_RIGHT_PANEL), quiet);
            for (int i = FRONT_LEFT_DOOR; i <= FRONT_RIGHT_DOOR; ++i)
                if (!arrives && ((d.doors >> (i * 8)) & 1) && !((now.doors >> (i * 8)) & 1))
                    door_swings(v, DoorNodes[i]);
            m.m_Lights = d.lights;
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
            const bool burst = (wanted.tyres >> (1 - i)) & 1;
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
    // Kereta di atas bumbungnya: GTA mengurangkan nyawa setiap kereta kecuali kereta pemain sendiri. Kereta orang lain: telefon pemandunya
    // yang mengira; kalau tidak, nyawanya turun sendiri di antara dua paket
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_CAR)
        ((CAutomobile *)v)->m_nAutomobileFlags.bDoesNotGetDamagedUpsideDown = v->pDriver && v->pDriver != FindPlayerPed(-1);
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

// GTA menyalakan enjin dan memulakan kiraan 5 saat bila ia mengira kerosakan. Nyawa dari paket melangkauinya: kiraan bermula semula pada
// langgaran seterusnya, di satu telefon sahaja, dan kereta yang sama meletup beberapa saat lebih awal di telefon lain
void vehicle_told_health(CVehicle *v, float health)
{
    constexpr float OnFire = 250.0f;     // VEHICLE_HEALTH_ON_FIRE
    constexpr float NearlyDone = 3000.0f;  // ms: kiraan di sini sudah selama ni dan dia kata kereta tu sudah tiada nyawa = sudah meletup
    if (!std::isfinite(health))
        return;
    CAutomobile *car = v->GetBaseVehicleType() == VEHICLE_TYPE_CAR ? (CAutomobile *)v : NULL;
    CBike *bike = v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE ? (CBike *)v : NULL;
    const float counted = car ? car->m_BlowUpTimer : bike ? bike->m_BlowUpTimer : 0.0f;
    if (health <= 0.0f && v->GetStatus() != STATUS_WRECKED && (counted > NearlyDone || v->DelayedExplosion))  // sumbunya: lihat FuseHealth
        v->BlowUpCar(v->pLastDamageEntity, false);
    if (v->GetStatus() == STATUS_WRECKED)
        return;
    v->m_nHealth = health;
    if (car && health < OnFire && car->Damage.GetEngineStatus() < ENGINE_STATUS_ON_FIRE)
    {
        car->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE);
        car->m_BlowUpTimer = 0.0f;
    }
    else if (car && health >= OnFire && car->Damage.GetEngineStatus() >= ENGINE_STATUS_ON_FIRE)
        car->Damage.SetEngineStatus(0);  // dibaiki: bukan lagi kereta yang terbakar (GTA meninggalkan pintunya terbuka)
    if (bike && health < OnFire && !bike->m_nBikeFlags.bEngineOnFire)
    {
        bike->m_nBikeFlags.bEngineOnFire = true;
        bike->m_BlowUpTimer = 0.0f;
    }
    else if (bike && health >= OnFire)
        bike->m_nBikeFlags.bEngineOnFire = false;
}

// Kereta yang nyawanya dihabiskan oleh letupan (bom tangan, roket) hanya meletup 1 hingga 3 s kemudian, dan GTA memilih lamanya secara
// rawak di telefon pemandunya. Di sini lamanya ikut nombor kenderaan, jadi semua telefon sama. Sementara menunggu, pemandunya berkata
// nyawa keretanya 1; 0 = sudah meletup
constexpr float FuseHealth = 1.0f;
static uint16 fuse_ms(uint16_t id)
{
    return (uint16)(1000u + id * 997u % 2000u);
}

float vehicle_reported_health(const CVehicle *v)
{
    return v->m_nHealth <= 0.0f && v->DelayedExplosion && v->GetStatus() != STATUS_WRECKED ? FuseHealth : v->m_nHealth;
}

void vehicle_told_by_driver(uint16_t id, CVehicle *v, float health)
{
    vehicle_told_health(v, health);
    if (health > 0.0f && health <= FuseHealth && v->GetStatus() != STATUS_WRECKED && !v->DelayedExplosion)
        v->DelayedExplosion = fuse_ms(id);
}

// GTA membundarkan masa setiap frame ke bawah (sumbu 2.4 s menjadi 3 s pada 60 FPS dan 3.2 s pada 120 FPS), jadi masa tamatnya dikira di sini
static void keep_fuse(uint16_t id, CVehicle *v)
{
    static std::unordered_map<uint16_t, uint32> Ends;
    if (!v->DelayedExplosion)
    {
        Ends.erase(id);
        return;
    }
    constexpr int32 LongEnough = 500;  // ms: GTA tak menghabiskannya dalam satu frame
    const uint32 now = CTimer::GetTimeInMilliseconds();
    const auto end = Ends.emplace(id, now + fuse_ms(id)).first;
    const int32 left = (int32)(end->second - now);
    v->DelayedExplosion = (uint16)(left > 0 ? std::max(left, LongEnough) : 1);
}

int vehicle_dead(uint16_t id)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return 0;
    keep_fuse(id, v);
    CAutomobile *a = v->GetBaseVehicleType() == VEHICLE_TYPE_CAR ? (CAutomobile *)v : NULL;
    // Bila seseorang keluar dari bangkai, GTA menjadikannya "kereta yang ditinggalkan", dan ia meletup sekali lagi 5 saat kemudian
    if (a && v->GetStatus() != STATUS_WRECKED && v->m_nHealth <= 0.0f && a->Damage.GetEngineStatus() >= ENGINE_STATUS_MAX)
        v->SetStatus(STATUS_WRECKED);
    if (v->GetStatus() == STATUS_WRECKED || (v->m_nHealth <= 0.0f && !v->DelayedExplosion))
    {
        // roda yang tercabut dalam letupan dipilih GTA secara rawak: roda yang sama di semua skrin
        if (a && v->GetStatus() == STATUS_WRECKED)
            for (int i = 0; i < 4; ++i)
                if (i == id % 4)
                    a->Damage.SetWheelStatus(i, DT_WHEEL_MISSING);
                else if (a->Damage.GetWheelStatus(i) == DT_WHEEL_MISSING)
                    a->Damage.SetWheelStatus(i, DT_WHEEL_INTACT);
        return 1;
    }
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
