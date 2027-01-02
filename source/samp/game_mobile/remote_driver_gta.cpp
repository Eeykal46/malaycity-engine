// C++, source/samp/game_mobile/remote_driver_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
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
// 5. roda depan masa laju: GTA kecilkan sudutnya supaya tayar tak gelincir, untuk pemain sahaja (steer_limit); cengkaman tayar pun lain
//    (MC_STATUS_TYRES): tayar dia berpusing dan berasap di sini sedangkan di skrinnya bergolek biasa;
// 6. bahagian bergerak (forklift, jentolak, dumper, Packer, lori tunda, traktor, Andromada, lori simen): PC gerakkan
//    ikut KEY_ANALOG_UP / DOWN dalam sync 200 dia, dalam ProcessControl supaya kereta / orang di atasnya ikut naik.
//    Pemain sendiri: butang GTA mudah alih gerakkan sampai habis, jadi kekunci dikira dari arah gerakan sebenar.
//    Andromada + lori simen tiada butang dalam GTA mudah alih: diberi butang yang sama (WIDGET_AUTO_HYDRAULICS);
// 7. lampu suluh Police Maverick: hidup / mati dengan KEY_CROUCH dia (PC: HornJustDown);
// 8. Vortex di atas air: GTA apungkan untuk pemain sahaja, kalau tidak dia dikira tenggelam.
// 9. pecut + brek serentak semasa berhenti = tayar pemacu berpusing di tempat (mc_samp_burnout).
// 10. keadaan yang ditukar dengan satu tekanan (hidraulik, lampu suluh, asap Stuntplane dan Cropduster) atau digerakkan sedikit demi
//    sedikit (6). SA-MP membawa kekuncinya sahaja: satu paket yang hilang, atau orang yang baru sampai ke sini, dan keadaannya terbalik
//    atau tersasar sampai bila-bila. Client kita menulis keadaannya sendiri dalam medan lean paket 200 (SA-MP PC memakai medan tu untuk
//    motosikal, keretapi dan Hydra sahaja); 0 = pemain PC: kekuncinya dipakai macam dulu.
// 1-5, 8: status ditukar sekejap oleh pintu MC_SAMP_STATUS (source/doors/mc_doors.h), dipulihkan bila fungsi GTA tu pulang.
#include "../core/game.h"
#include "mc_doors.h"
#include "remote_gta.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/SurfaceTable.h"
#include "Code/Core/Timer.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/Peds/Ped.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Bike.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/handlingMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

extern uint16 TOWTRUCK_HOIST_DOWN_LIMIT, TOWTRUCK_HOIST_UP_LIMIT;  // Automobile.cpp
extern int16 DEFAULT_COLLISION_EXTENDLIMIT;

namespace
{
constexpr float OnFireHealth = 250.0f;  // VEHICLE_HEALTH_ON_FIRE
constexpr int BlownInTheAir = 2;        // CAutomobile::m_statusWhenEngineBlown
constexpr float Radian = 3.14159265f / 180.0f;
constexpr float Wheels = 4.0f;
constexpr uint16_t KeyHorn = 2, KeyAccelerate = 8, KeyBrake = 32, KeyAnalogUp = 2048, KeyAnalogDown = 4096;
constexpr float BurnoutSpeed = 0.03f;  // 1.5 m/s; di telefonnya 0.01
constexpr float StickMax = 128.0f;  // PAD_STICK_MAX
constexpr int VehicleSlots = 2000;  // MAX_VEHICLES 0.3.7

constexpr float StateBase = 150000.0f;  // lean: + 0 .. 65535

bool SearchLight[VehicleSlots];
int32 PartTold[VehicleSlots];  // kedudukan bahagian bergeraknya di telefon dia + 1, 0 = tak diberitahu
bool CementOn;  // lori simen kita: tong berpusing laju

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

// Garpu forklift dan cangkuk lori tunda / traktor: PC bergerak ke hujung (garpu naik, cangkuk turun) dengan KEY_ANALOG_UP, yang lain
// (dozer, dumper, Packer, Andromada) dengan KEY_ANALOG_DOWN
bool up_extends(int32 model)
{
    return model == MODEL_FORKLIFT || model == MODEL_TOWTRUCK || model == MODEL_TRACTOR;
}

// Kadar sama dengan CAutomobile::UpdateMovingCollision / TowTruckControl (positif = ke hujung); lori tunda tak sambung kereta di
// sini (treler ikut sync dia). true = bergerak
bool move_part(CAutomobile *a, uint16_t keys, int32 told)
{
    const int32 model = a->GetModelIndex();
    float stick = (keys & KeyAnalogDown) ? StickMax : (keys & KeyAnalogUp) ? -StickMax : 0.0f;
    if (up_extends(model))
        stick = -stick;
    const float step = CTimer::GetTimeStep();
    const int32 now = a->m_nSuspensionHydraulics, limit = DEFAULT_COLLISION_EXTENDLIMIT;
    int32 next = now;
    if (told >= 0)
    {
        const int32 most = (int32)(30.0f * step) + std::abs(told - now) / 4 + 1;  // laju GTA dan sedikit lagi, supaya ia mengejar
        next = std::min(std::max(told, now - most), now + most);
        if (next == now)
            return false;
        if (model == MODEL_TOWTRUCK || model == MODEL_TRACTOR)
            a->m_nSuspensionHydraulics = (UInt16)next;
        else
            a->UpdateMovingCollision(((float)next + 0.5f) / (float)limit);
        return true;
    }
    if (model == MODEL_TOWTRUCK || model == MODEL_TRACTOR)
    {
        next += (int32)((stick > 0.0f ? 6.0f : 2.0f) * stick * step);
        next = std::min(std::max(next, 0), (int32)TOWTRUCK_HOIST_DOWN_LIMIT);
        if (a->m_pVehicleBeingTowed)
            next = std::max(next, (int32)TOWTRUCK_HOIST_UP_LIMIT);
        a->m_nSuspensionHydraulics = (UInt16)next;
        return next != now;
    }
    if (model == MODEL_CEMENT)
        next += stick < 0.0f ? (int32)(-2.0f * stick * 10.0f * step / StickMax)
                             : -(int32)((stick + 100.0f) * 10.0f * step / StickMax);
    else
        next += (int32)(stick * (model == MODEL_FORKLIFT && stick < 0.0f ? 20.0f : 10.0f) * step / StickMax);
    next = std::min(std::max(next, 0), limit);
    if (next == now)
        return false;
    a->UpdateMovingCollision(((float)next + 0.5f) / (float)limit);  // cabang skrip GTA untuk kereta misi
    return true;
}
}  // namespace

// Pintu CAutomobile::ProcessControl. 0 = tak bergerak: GTA sendiri kosongkan laju sentuhan
extern "C" int mc_samp_moving_part(void *vehicle)
{
    CVehicle *v = (CVehicle *)vehicle;
    if (!moving_part_model(v->GetModelIndex()) || !mc_samp_on() || !remote_driven(v))
        return 0;
    const int32_t driver = mcsamp::game::remote_id_of(v->pDriver);
    const uint16_t id = mcsamp::game::vehicle_id_of(v);
    return move_part((CAutomobile *)v, mcsamp::game::remote_drive_keys((uint16_t)driver), id < VehicleSlots ? PartTold[id] - 1 : -1) ? 1 : 0;
}

extern "C" unsigned int mc_samp_part_button(unsigned int model)
{
    return model == MODEL_ANDROM && mc_samp_on() ? MODEL_PACKER : model;
}

extern "C" int mc_samp_searchlight(void *heli)
{
    const CVehicle *v = (const CVehicle *)heli;
    if (v->GetModelIndex() != MODEL_POLMAV || !mc_samp_on())
        return 0;
    const uint16_t id = mcsamp::game::vehicle_id_of(v);
    if (id >= VehicleSlots || !SearchLight[id])
        return 0;
    if (!remote_driven(v))
        SearchLight[id] = false;  // dia keluar: lampu mati (GTA sama)
    return SearchLight[id] ? 1 : 0;
}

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
        if (mode == MC_STATUS_WATER && v->GetModelIndex() != MODEL_VORTEX)
            return -1;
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

extern "C" int mc_samp_burnout(const void *vehicle)
{
    const CVehicle *v = (const CVehicle *)vehicle;
    return mc_samp_on() && remote_driven(v) && mcsamp::game::remote_burnout(v, mcsamp::game::remote_drive_keys((uint16_t)mcsamp::game::remote_id_of(v->pDriver))) ? 1 : 0;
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
// Syarat CAutomobile / CBike::ProcessControlInputs, longgar sikit: pembetulan kedudukan menggerakkan kenderaan dia sedikit di sini
bool remote_burnout(const CVehicle *v, uint16_t keys)
{
    return (keys & KeyAccelerate) && (keys & KeyBrake) && v->m_nVehicleFlags.bEngineOn && v->GetVehicleType() != VEHICLE_TYPE_BMX &&
           std::fabs(DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetForward())) < BurnoutSpeed;
}

// sudut roda depan paling besar sebelum tayar gelincir. SetGravity negatif: cengkaman negatif, asin(< -1) = bukan nombor
static float grip_angle(float grip, float speed)
{
    return std::asin(std::max(std::min(grip / (speed * speed), 1.0f), 0.0f));
}

// CAutomobile::ProcessControl fSteerLimitNotSkid: 0..1, didarab dengan sudut roda depan (motosikal: GTA sendiri, pintu MC_STATUS_TYRES)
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
    if (v->GetBaseVehicleType() != VEHICLE_TYPE_CAR)
        return 1.0f;
    CAutomobile *a = (CAutomobile *)v;
    if ((a->m_aWheelCounts[0] <= 0.0f && a->m_aWheelCounts[1] <= 0.0f) || a->GetIsHandbrakeOn())
        return 1.0f;
    const float side = DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetRight());
    if ((angle < 0.0f && side > 0.05f) || (angle > 0.0f && side < -0.05f))
        return 1.0f;  // membetulkan gelincir
    grip *= 16.0f / a->m_fMassMultiplier;
    return std::min(grip_angle(grip, speed) / lock, 1.0f);
}

void searchlight_remote_keys(const CVehicle *v, uint16_t before, uint16_t now)
{
    const uint16_t id = vehicle_id_of(v);
    if (v->GetModelIndex() == MODEL_POLMAV && id < VehicleSlots && (now & KeyHorn) && !(before & KeyHorn))
        SearchLight[id] = !SearchLight[id];
}

float vehicle_state_lean(CVehicle *v)
{
    const int32 model = v->GetModelIndex();
    int32 state = hydraulics_high(v);
    if (model == MODEL_POLMAV)
        state = ((const CHeli *)v)->m_bSearchLightOn ? 1 : 0;
    else if (model == MODEL_CROPDUST || model == MODEL_STUNT)
        state = ((const CPlane *)v)->m_fxActive ? 1 : 0;
    else if (moving_part_model(model))
        state = ((const CAutomobile *)v)->m_nSuspensionHydraulics;
    return state < 0 ? 0.0f : StateBase + (float)state;
}

void vehicle_state_told(uint16_t id, CVehicle *v, float lean)
{
    const int32 state = lean >= StateBase && lean < StateBase + 65536.0f ? (int32)(lean - StateBase) : -1;
    const int32 model = v ? v->GetModelIndex() : -1;
    const uint16_t vehicle = v ? vehicle_id_of(v) : (uint16_t)VehicleSlots;
    hydraulics_told(id, state);
    if (vehicle >= VehicleSlots)
        return;
    PartTold[vehicle] = moving_part_model(model) ? state + 1 : 0;
    if (state < 0)
        return;
    if (model == MODEL_POLMAV)
        SearchLight[vehicle] = state != 0;
    else if (model == MODEL_CROPDUST || model == MODEL_STUNT)
        ((CPlane *)v)->m_fxActive = state != 0;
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
    CAutomobile *a = (CAutomobile *)v;
    const uint32 frame = CTimer::m_FrameCounter;
    if (Last == v && LastFrame == frame)
        return Keys;
    if (model == MODEL_CEMENT)
    {
        // PC: numpad 8 ditahan = tong laju, dilepas = perlahan semula. Telefon: butang hidup / mati. GTA kurangkan nilai ni
        // setiap frame bila kayu tak ditekan (UpdateMovingCollision), jadi ditambah lebih
        if (Last != v)
            CementOn = false;
        if (CTouchInterface::IsReleased(CTouchInterface::WIDGET_AUTO_HYDRAULICS, NULL, 2) == true)
            CementOn = !CementOn;
        if (CementOn)
            a->m_nSuspensionHydraulics =
                (UInt16)std::min((int32)a->m_nSuspensionHydraulics + (int32)(28.0f * CTimer::GetTimeStep()),
                                 (int32)DEFAULT_COLLISION_EXTENDLIMIT);
        Keys = CementOn ? KeyAnalogUp : 0;
        Last = v;
        LastFrame = frame;
        return Keys;
    }
    const int32 value = a->m_nSuspensionHydraulics;
    const int32 moved = Last == v ? value - LastValue : 0;
    Keys = moved == 0 ? 0 : (moved > 0) == up_extends(model) ? KeyAnalogUp : KeyAnalogDown;
    Last = v;
    LastValue = value;
    LastFrame = frame;
    return Keys;
}
}  // namespace game
}  // namespace mcsamp
