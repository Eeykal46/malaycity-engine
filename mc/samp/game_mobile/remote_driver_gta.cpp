// C++, mc/samp/game_mobile/remote_driver_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// Kenderaan yang dipandu pemain lain, peraturan GTA "pemain sahaja" (audit S0-S14 pusingan kedua, 23 Dis 2026). Dalam
// SA-MP PC ped pemain lain ialah CPlayerPed dan kenderaan dia STATUS_PLAYER (pad + kamera ditukar masa ProcessControl).
// Ped kita CCivilianPed dan kenderaan dia STATUS_PLAYER_PLAYBACKFROMBUFFER (GTA tak baca pad kita, tiada AI), tapi GTA
// ada peraturan lain ikut status tu:
// 1. hon: status bukan pemain = corak hon AI. m_cHorn 1 = petak terakhir corak = senyap, jadi hon dia tak berbunyi;
// 2. enjin heli + kapal terbang kipas: cari bank bunyi kenderaan yang KITA pandu, jadi senyap (PC: STATUS_PHYSICS);
// 3. heli / kapal terbang yang terbakar: letupan roket rawak di tempat dia (boleh bunuh kita), dan tak meletup masa
//    terhempas;
// 4. kipas heli: tiada pusingan mula, bilah yang mencederakan, angin dan habuk;
// 5. roda depan masa laju: GTA kecilkan sudutnya supaya tayar tak gelincir, untuk pemain sahaja (steer_limit);
// 6. bahagian bergerak (forklift, jentolak, dumper, Packer, lori tunda, traktor, Andromada, lori simen): PC gerakkan
//    ikut KEY_ANALOG_UP / DOWN dalam sync 200 dia. Pemain sendiri: butang GTA mudah alih gerakkan sampai habis, jadi
//    kekunci dikira dari arah gerakan sebenar.
// 1-4: status ditukar sekejap oleh pintu MC_SAMP_STATUS (mc/doors/mc_doors.h), dipulihkan bila fungsi GTA tu pulang.
#include "../core/game.h"
#include "mc_doors.h"
#include "remote_gta.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/SurfaceTable.h"
#include "Code/Core/Timer.h"
#include "Code/Peds/Ped.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Bike.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/handlingMgr.h"

#include <algorithm>
#include <cmath>

extern uint16 TOWTRUCK_HOIST_DOWN_LIMIT, TOWTRUCK_HOIST_UP_LIMIT;  // Automobile.cpp
extern int16 DEFAULT_COLLISION_EXTENDLIMIT;

namespace
{
constexpr float OnFireHealth = 250.0f;  // VEHICLE_HEALTH_ON_FIRE
constexpr int BlownInTheAir = 2;        // CAutomobile::m_statusWhenEngineBlown
constexpr float Radian = 3.14159265f / 180.0f;
constexpr float Wheels = 4.0f;
constexpr uint16_t KeyAnalogUp = 2048, KeyAnalogDown = 4096;
constexpr float StickMax = 128.0f;  // PAD_STICK_MAX

bool remote_driven(const CVehicle *v)
{
    return v->GetStatus() == STATUS_PLAYER_PLAYBACKFROMBUFFER && v->pDriver &&
           mcsamp::game::remote_id_of(v->pDriver) >= 0;
}

// kenderaan yang ada bahagian bergerak (CAutomobile::ProcessControl: UpdateMovingCollision / TowTruckControl)
bool moving_part_model(int32 model)
{
    switch (model)
    {
    case MODEL_DUMPER:
    case MODEL_PACKER:
    case MODEL_DOZER:
    case MODEL_FORKLIFT:
    case MODEL_CEMENT:
    case MODEL_ANDROM:
    case MODEL_TOWTRUCK:
    case MODEL_TRACTOR:
        return true;
    default:
        return false;
    }
}
}  // namespace

extern "C" int mc_samp_status_begin(void *vehicle, int mode, int *set)
{
    if (!vehicle || !mc_samp_on())
        return -1;
    CVehicle *v = (CVehicle *)vehicle;
    const int old = v->GetStatus();
    if (mode == MC_STATUS_HORN)
    {
        // PC (0x100A3690): semua kenderaan, bukan pemain lain sahaja
        if (old == STATUS_WRECKED)
            return -1;
        *set = v->pDriver && v->pDriver->m_nPedFlags.bInVehicle ? STATUS_PLAYER : STATUS_ABANDONED;
    }
    else
    {
        if (!remote_driven(v) || (mode == MC_STATUS_ROTOR && mcsamp::game::engine_off(mcsamp::game::vehicle_id_of(v))))
            return -1;
        *set = mode == MC_STATUS_SOUND ? STATUS_PHYSICS : STATUS_PLAYER;
    }
    if (*set == old)
        return -1;
    v->SetStatus(*set);
    return old;
}

extern "C" void mc_samp_status_end(void *vehicle, int set, int old)
{
    CVehicle *v = (CVehicle *)vehicle;
    if (v->GetStatus() == set)  // meletup di tengah jalan: STATUS_WRECKED kekal
        v->SetStatus(old);
}

// Syarat sama dengan CAutomobile::ProcessControl (STATUS_PLAYER): enjin meletup di udara, lepas tu sentuh sesuatu
extern "C" int mc_samp_aircraft_crashed(void *vehicle, int in_air)
{
    const CAutomobile *a = (const CAutomobile *)vehicle;
    const int type = a->GetVehicleType();
    if ((type != VEHICLE_TYPE_HELI && type != VEHICLE_TYPE_PLANE) || !mc_samp_on() || a->GetStatus() != STATUS_PLAYER ||
        a->m_nHealth >= OnFireHealth || a->m_statusWhenEngineBlown != BlownInTheAir || !a->pDriver ||
        mcsamp::game::remote_id_of(a->pDriver) < 0)
        return 0;
    const bool hit = a->GetDamageImpulseMagnitude() > 0.0f && a->m_vecDamageNormal.z > 0.0f;
    return (hit || !in_air) && (a->m_vecMoveSpeed.z >= 0.0f || a->m_nPhysicalFlags.bIsInWater) ? 1 : 0;
}

namespace mcsamp
{
namespace game
{
// CAutomobile / CBike::ProcessControl fSteerLimitNotSkid: 0..1, didarab dengan sudut roda depan
float steer_limit(CVehicle *v, float angle)
{
    const CVector &fwd = v->GetMatrix().GetForward();
    const float speed = DotProduct(v->m_vecMoveSpeed, fwd), lock = v->pHandling->fSteeringLock * Radian;
    if (speed <= 0.01f || lock <= 0.0f || angle == 0.0f)
        return 1.0f;
    CColPoint contact;
    contact.SetSurfaceTypeA(SURFACE_TYPE_WHEELBASE);
    contact.SetSurfaceTypeB(SURFACE_TYPE_TARMAC);
    float grip = G_fGravity * v->pHandling->fTractionMultiplier / Wheels * g_surfaceInfos.GetAdhesiveLimit(contact);
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
    {
        CBike *b = (CBike *)v;
        if (b->m_aWheelCounts[0] <= 0.0f && b->m_aWheelCounts[1] <= 0.0f)
            return 1.0f;
        grip *= b->m_fExtraTractionMult * b->pBikeHandling->fSpeedSteerFrac * Wheels;
        float limit = std::asin(std::min(grip / (speed * speed), 1.0f)) / lock;
        const float lean = b->RideAnimData.m_fLeanAngle;
        if ((angle < 0.0f && lean < 0.0f) || (angle > 0.0f && lean > 0.0f))
            limit *= 2.0f;
        return std::min(limit, 1.0f);
    }
    if (v->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return 1.0f;
    CAutomobile *a = (CAutomobile *)v;
    if ((a->m_aWheelCounts[0] <= 0.0f && a->m_aWheelCounts[1] <= 0.0f) || a->GetIsHandbrakeOn())
        return 1.0f;
    const float side = DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetRight());
    if ((angle < 0.0f && side > 0.05f) || (angle > 0.0f && side < -0.05f))
        return 1.0f;  // membetulkan gelincir
    grip *= 16.0f / a->m_fMassMultiplier;
    return std::min(std::asin(std::min(grip / (speed * speed), 1.0f)) / lock, 1.0f);
}

// Setiap frame, kenderaan yang dipandu pemain lain: kayu kanan pad PC = KEY_ANALOG_DOWN +128, KEY_ANALOG_UP -128. Kadar
// sama dengan CAutomobile::UpdateMovingCollision / TowTruckControl; lori tunda tak sambung kereta di sini (treler ikut
// sync dia)
void moving_part_remote_frame(CVehicle *v, uint16_t keys)
{
    const int32 model = v->GetModelIndex();
    if (!moving_part_model(model) || v->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return;
    CAutomobile *a = (CAutomobile *)v;
    const float stick = (keys & KeyAnalogDown) ? StickMax : (keys & KeyAnalogUp) ? -StickMax : 0.0f;
    const float step = CTimer::GetTimeStep();
    const int32 now = a->m_nSuspensionHydraulics, limit = DEFAULT_COLLISION_EXTENDLIMIT;
    int32 next = now;
    if (model == MODEL_TOWTRUCK || model == MODEL_TRACTOR)
    {
        next += (int32)((stick > 0.0f ? 6.0f : 2.0f) * stick * step);
        next = std::min(std::max(next, 0), (int32)TOWTRUCK_HOIST_DOWN_LIMIT);
        if (a->m_pVehicleBeingTowed)
            next = std::max(next, (int32)TOWTRUCK_HOIST_UP_LIMIT);
        a->m_nSuspensionHydraulics = (UInt16)next;
        return;
    }
    if (model == MODEL_CEMENT)
        next += stick < 0.0f ? (int32)(-2.0f * stick * 10.0f * step / StickMax)
                             : -(int32)((stick + 100.0f) * 10.0f * step / StickMax);
    else
        next += (int32)(stick * (model == MODEL_FORKLIFT && stick < 0.0f ? 20.0f : 10.0f) * step / StickMax);
    next = std::min(std::max(next, 0), limit);
    if (next != now)  // cabang skrip GTA untuk kereta misi (CONTROL_MOVABLE_VEHICLE_PART)
        a->UpdateMovingCollision(((float)next + 0.5f) / (float)limit);
}

// local_incar: sekali setiap frame GTA (dipanggil lebih dari sekali = nilai sama)
uint16_t moving_part_local_keys(CVehicle *v)
{
    static const CVehicle *Last;
    static int32 LastValue;
    static uint32 LastFrame;
    static uint16_t Keys;
    const int32 model = v->GetModelIndex();
    if (!moving_part_model(model) || v->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
    {
        Last = NULL;
        return 0;
    }
    const int32 value = ((CAutomobile *)v)->m_nSuspensionHydraulics;
    const uint32 frame = CTimer::m_FrameCounter;
    if (Last == v && LastFrame == frame)
        return Keys;
    const int32 moved = Last == v ? value - LastValue : 0;
    if (model == MODEL_CEMENT)
        Keys = moved > 0 ? KeyAnalogUp : 0;  // turun sendiri bila butang dilepas
    else
        Keys = moved > 0 ? KeyAnalogDown : moved < 0 ? KeyAnalogUp : 0;
    Last = v;
    LastValue = value;
    LastFrame = frame;
    return Keys;
}
}  // namespace game
}  // namespace mcsamp
