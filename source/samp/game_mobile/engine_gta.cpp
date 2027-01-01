// C++, source/samp/game_mobile/engine_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Enjin kenderaan server (audit S0-S14, 22 Dis 2026):
// 1. Enjin mati (SetVehicleParamsEx enjin 0 / ManualVehicleEngineAndLights). GTA mudah alih cuma tahan daya enjin kereta;
//    motosikal, bot dan helikopter masih boleh dipandu. SA-MP PC (hook ProcessControl) kosongkan butang pecut + brek pad
//    dan jadikan helikopter "ditinggalkan" (kipas perlahan sampai berhenti). Di sini: dua baris pintu CPad::GetAccelerate /
//    CPad::GetBrake. Fungsi asal tetap dipanggil supaya butang skrin kekal dan kekunci sebenar dihantar dalam sync macam PC.
// 2. Kapal terbang + bot pemain lain: GTA kira kelajuan kipas untuk status pemain / AI sahaja, jadi kipas mereka berhenti
//    dan enjin senyap di skrin kita. Dikira di sini dari kekunci sync dengan rumus GTA sendiri.
// 3. Keretapi: laju landasan dihad 1.0 (SA-MP PC tampal CTrain::ProcessControl 0x6F8CF8), tak pernah terkeluar landasan.
// 4. Asap Stuntplane / Cropduster: suis = KEY_SUBMISSION (PC ShockButtonR), dihantar dan dibaca. GTA mudah alih hanya ada
//    suis tu pada joypad, jadi kekunci 2 panel kekunci hidupkan asap kita sendiri; kapal terbang lain: kekunci 2 = roda
//    pendaratan (PC), lepas tu peraturan automatik GTA (naik 30 m atas tanah) berhenti sampai kita keluar.
// 5. Mod RC (SA-MP PC + client lama): pemandu kenderaan RC (kita atau orang lain) tak dilukis, objek badannya juga.
#include "../core/game.h"
#include "../core/keys.h"
#include "mc_doors.h"
#include "mc_samp.h"
#include "remote_gta.h"

#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/Core/player.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Boat.h"
#include "Code/Vehicles/DamageMgr.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"

#include <cmath>

using mcsamp::game::InCar;

namespace
{
constexpr int Slots = 2000;  // MAX_VEHICLES 0.3.7
constexpr uint16_t KeyAccelerate = 8, KeyBrake = 32, KeyLookRight = 64, KeyLookLeft = 256, KeySubmission = 512;
constexpr float OnFireHealth = 250.0f;  // VEHICLE_HEALTH_ON_FIRE
constexpr uint32 SmokePulseMs = 200;    // KEY_SUBMISSION ditekan sekejap bila asap kita ditukar
constexpr float TrainSpeedLimit = 1.0f;

bool Off[Slots];     // server matikan enjin kenderaan ni
bool PadInside;      // fungsi pad asal sedang dipanggil dari pintu
bool PadPressed[2];  // butang sebenar masa enjin mati: 0 pecut, 1 brek
const CVehicle *SmokePlane;
bool SmokeOn;
uint32 SmokePulseUntil;
const CVehicle *Flown;     // kapal terbang yang kita pandu frame lepas
uint32 FlownFrame;
unsigned KeyTwoPresses;
bool GearByHand, GearAsked;

bool smoke_plane(const CVehicle *v)
{
    return v->GetModelIndex() == MODEL_CROPDUST || v->GetModelIndex() == MODEL_STUNT;
}

float approach(float from, float to, float rate)
{
    const float step = rate * CTimer::GetTimeStep();
    return from + (to - from) * (step > 1.0f ? 1.0f : step);
}

// Roda kapal terbang pemain lain ikut bit gear sync, dengan animasi GTA (CPlane::ProcessControlInputs): sudut 0 = roda
// turun, 0..1 = sedang naik, 1 = naik, -1..0 = sedang turun
void gear_follow(CPlane *p, bool up)
{
    float &angle = p->m_fLGearAngle;
    if (angle == (up ? 1.0f : 0.0f) || p->pFlyingHandling->fGearUpResMult >= 1.0f || p->GetModelIndex() == MODEL_RCBARON)
        return;
    const float step = CTimer::GetTimeStep() * 0.02f, now = std::fabs(angle);
    if (up)
    {
        for (int i = 0; i < 4; ++i)
            p->Damage.m_Wheel[i] = DT_WHEEL_MISSING;
        angle = now + step;
        if (angle >= 1.0f)
            p->SetGearUp();
    }
    else
    {
        angle = step - now;
        if (angle >= 0.0f)
            p->SetGearDown();
    }
}

// Kekunci 2 baru ditekan sambil memandu kapal terbang ni
void key_two(CPlane *p)
{
    const uint32 frame = CTimer::m_FrameCounter;
    const unsigned presses = mcsamp::key_presses("2");
    const bool pressed = presses != KeyTwoPresses;
    KeyTwoPresses = presses;
    const bool boarded = p != Flown || frame - FlownFrame > 2;
    Flown = p;
    FlownFrame = frame;
    if (boarded)
        GearByHand = GearAsked = false;
    if (boarded || !pressed)
        return;
    if (smoke_plane(p))
    {
        if (p->m_nVehicleFlags.bEngineOn && !p->m_nVehicleFlags.bIsDrowning)
            p->m_fxActive = !p->m_fxActive;
        mc_samp_log("key 2: smoke %s", p->m_fxActive ? "on" : "off");
    }
    else if (p->pFlyingHandling->fGearUpResMult < 1.0f && p->GetModelIndex() != MODEL_RCBARON)
    {
        GearByHand = GearAsked = true;
        mc_samp_log("key 2: landing gear %s", p->m_fLGearAngle <= 0.0f ? "up" : "down");
    }
}

// Heli pemain lain: kawalan dari kekunci sync macam CHeli::ProcessControlInputs dengan pad dia (PC tukar pad), dipakai oleh
// CHeli::ProcessFlyingCarStuff lewat pintu MC_STATUS_ROTOR. Kedudukan + putaran tetap ikut sync (hold_course)
void heli_controls(CHeli *h, const InCar &d)
{
    h->m_fThrottleControl = ((d.keys & KeyAccelerate) ? 1.0f : 0.0f) - ((d.keys & KeyBrake) ? 1.0f : 0.0f);
    h->m_fPitchControl = (float)(int16_t)d.ud / 128.0f;
    h->m_fRollControl = (float)(int16_t)d.lr / -128.0f;
    h->m_fYawControl = ((d.keys & KeyLookRight) ? 1.0f : 0.0f) - ((d.keys & KeyLookLeft) ? 1.0f : 0.0f);
    if (h->m_nHealth < OnFireHealth)
    {
        h->m_fThrottleControl = -0.1f;
        h->m_fYawControl += 0.5f;
    }
    h->SetIsHandbrakeOn(false);
    h->SetGasPedal(0.0f);
    h->SetBrakePedal(1.0f);  // macam CHeli::ProcessControlInputs
}

// CPlane::ProcessControlInputs: di landasan rodanya bergolek selagi dia tak membrek. Tanpa ini brek dari masa pesawat tu kosong kekal
// (CAutomobile::ProcessControl, STATUS_ABANDONED), dan rodanya terseret
void plane_pedals(CPlane *p, uint16_t keys)
{
    const float speed = DotProduct(p->m_vecMoveSpeed, p->GetMatrix().GetForward());
    const bool idle = !(keys & (KeyAccelerate | KeyBrake)) && p->m_vecMoveSpeed.Magnitude() < 0.1f;
    p->SetIsHandbrakeOn(false);
    p->SetGasPedal(0.0f);
    p->SetBrakePedal(speed > 0.0f && (keys & KeyBrake) ? (speed > 0.35f ? 0.5f : 1.0f) : idle ? 0.5f : 0.0f);
}
}  // namespace

// Pintu baris pertama CPad::GetAccelerate / GetBrake: 1 = kita memandu kenderaan server yang enjinnya mati
extern "C" int mc_samp_engine_off(void)
{
    if (PadInside || !mc_samp_on())
        return 0;
    const CPlayerPed *me = FindPlayerPed(-1);
    const CVehicle *v = me && me->m_nPedFlags.bInVehicle ? me->m_pMyVehicle : NULL;
    if (!v || v->pDriver != me || v->m_nVehicleFlags.bEngineOn || mcsamp::game::vehicle_id_of(v) == 0xFFFF)
        return 0;
    PadInside = true;
    return 1;
}

extern "C" short mc_samp_engine_pad(int button, short value)
{
    PadInside = false;
    PadPressed[button & 1] = value > 0;
    return 0;
}

// Pintu CPlane::ProcessControlInputs (kapal terbang kita)
extern "C" int mc_samp_landing_gear(void *plane, int automatic)
{
    if (!GearByHand || plane != (const void *)Flown || !mc_samp_on())
        return automatic;
    const int asked = GearAsked ? 1 : 0;
    GearAsked = false;
    return asked;
}

// Pintu CTrain::ProcessControl, sebelum semakan terkeluar landasan (pemandu = kita)
extern "C" float mc_samp_train_speed(float speed)
{
    if (!mc_samp_on())
        return speed;
    return speed > TrainSpeedLimit ? TrainSpeedLimit : speed < -TrainSpeedLimit ? -TrainSpeedLimit : speed;
}

namespace mcsamp
{
namespace game
{
void engine_state(uint16_t id, CVehicle *v, bool off)
{
    if (id >= Slots)
        return;
    Off[id] = off;
    if (v->GetVehicleType() != VEHICLE_TYPE_HELI)
        return;
    const CPlayerPed *me = FindPlayerPed(-1);
    if (!me || v->pDriver != me)
        return;
    if (off)
    {
        // CHeli::ProcessFlyingCarStuff: kipas perlahan + heli jatuh. Status ni buat GTA tak baca pad: dipanggil di sini
        // supaya butang naik / turun kekal di skrin
        v->SetStatus(STATUS_ABANDONED);
        CPad::GetPad(0)->GetAccelerate();
        CPad::GetPad(0)->GetBrake();
    }
    else if (v->GetStatus() == STATUS_ABANDONED)
        v->SetStatus(STATUS_PLAYER);
}

bool rc_driver(const CPed *ped)
{
    const CVehicle *v = ped->m_nPedFlags.bInVehicle ? ped->m_pMyVehicle : NULL;
    if (!v || v->pDriver != ped)
        return false;
    switch (v->GetModelIndex())
    {
    case 441:  // RC Bandit
    case 464:  // RC Baron
    case 465:  // RC Raider
    case 501:  // RC Goblin
    case 564:  // RC Tiger
    case 594:  // RC Cam
        return true;
    default:
        return false;
    }
}

bool engine_off(uint16_t id)
{
    return id < Slots && Off[id];
}

uint16_t engine_local_keys(CVehicle *v)
{
    uint16_t keys = 0;
    if (!v->m_nVehicleFlags.bEngineOn)
        keys |= (PadPressed[0] ? KeyAccelerate : 0) | (PadPressed[1] ? KeyBrake : 0);
    if (v->GetVehicleType() == VEHICLE_TYPE_PLANE)
        key_two((CPlane *)v);
    if (smoke_plane(v))
    {
        const bool on = ((CPlane *)v)->m_fxActive != 0;
        const uint32 now = CTimer::GetTimeInMilliseconds();
        if (SmokePlane == v && SmokeOn != on)
            SmokePulseUntil = now + SmokePulseMs;
        SmokePlane = v;
        SmokeOn = on;
        if (now < SmokePulseUntil)
            keys |= KeySubmission;
    }
    return keys;
}

void engine_remote(uint16_t id, CVehicle *v, const InCar &d, float &speed, bool stale)
{
    const bool plane = v->GetVehicleType() == VEHICLE_TYPE_PLANE;
    if (v->GetVehicleType() == VEHICLE_TYPE_HELI)
    {
        heli_controls((CHeli *)v, stale || engine_off(id) ? InCar() : d);
        return;
    }
    if (!plane && v->GetVehicleType() != VEHICLE_TYPE_BOAT)
        return;
    if (plane)
    {
        gear_follow((CPlane *)v, d.landing_gear != 0);
        plane_pedals((CPlane *)v, stale ? 0 : d.keys);
    }
    float &fan = plane ? ((CPlane *)v)->m_fEngineSpeed : ((CBoat *)v)->m_fEngineSpeed;
    if (engine_off(id))
    {
        speed = fan;  // GTA sendiri perlahankan
        return;
    }
    const uint16_t keys = stale ? 0 : d.keys;
    const float gas = ((keys & KeyAccelerate) ? 1.0f : 0.0f) - ((keys & KeyBrake) ? 1.0f : 0.0f);
    // CPlane::ProcessFlyingCarStuff / CBoat::ProcessControl (bot biasa: enjin laju hanya bila ada pecut)
    float want = plane || gas != 0.0f ? CPlane::PLANE_STD_PROP_SPEED : 0.0f;
    want += gas > 0.0f   ? gas * (CPlane::PLANE_MAX_PROP_SPEED - CPlane::PLANE_STD_PROP_SPEED)
            : gas < 0.0f ? gas * (CPlane::PLANE_STD_PROP_SPEED - CPlane::PLANE_MIN_PROP_SPEED)
                         : 0.0f;
    if (speed <= 0.0f && v->m_vecMoveSpeed.MagnitudeSqr() > 0.01f)
        speed = want;  // masuk strim sambil terbang / belayar: kipas sudah berpusing
    speed = approach(speed, want, CPlane::PLANE_ROC_PROP_SPEED * (!plane && gas != 0.0f ? 5.0f : 1.0f));
    fan = speed;
    v->m_nVehicleFlags.bEngineOn = true;
    const float side = stale ? 0.0f : (float)(int16_t)d.lr / 128.0f, up = stale ? 0.0f : (float)(int16_t)d.ud / 128.0f;
    if (plane)
    {
        // sayap kemudi, kemudi ekor, semburan jet (CPlane::PreRender; kadar CPlane::ProcessControlInputs)
        CPlane *p = (CPlane *)v;
        p->m_fRollControl = approach(p->m_fRollControl, side, 0.069f);
        p->m_fPitchControl = approach(p->m_fPitchControl, up, 0.069f);
        // kemudi ekor + roda depan: PC = pandang kiri / kanan (Q / E), telefon = kayu
        const float look = ((keys & KeyLookRight) ? 1.0f : 0.0f) - ((keys & KeyLookLeft) ? 1.0f : 0.0f);
        p->m_fYawControl = approach(p->m_fYawControl, look != 0.0f ? look : side, 0.069f);
        const float slow = 1.0f - DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetForward());
        v->SetSteerAngle(-p->m_fYawControl * (v->pHandling->fSteeringLock * 3.14159265f / 180.0f) * (slow > 0.1f ? slow : 0.1f));
        p->m_fThrottleControl = gas;
    }
    else
        // kemudi bot (CBoat::ProcessControlInputs)
        v->SetSteerAngle(-side * (v->pHandling->fSteeringLock * 3.14159265f / 180.0f));
}

void engine_remote_keys(CVehicle *v, uint16_t before, uint16_t now)
{
    if (smoke_plane(v) && (now & KeySubmission) && !(before & KeySubmission))
        ((CPlane *)v)->m_fxActive = !((CPlane *)v)->m_fxActive;
    searchlight_remote_keys(v, before, now);
}
}  // namespace game
}  // namespace mcsamp
