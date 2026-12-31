// C++, source/controls/pc_vehicles.cpp, PC (MC_PC_CONTROLS)
// Kenderaan macam GTA SA PC: siren polis (ketuk H = hidup / mati, tahan = hon), kunci sasaran Hydra, kapal terbang dan helikopter dengan
// papan kekunci atau tetikus, stereng dengan tetikus, muncung jet Hydra (numpad 8 / 2), roda pendaratan dan asap (2). Dua suis tetikus:
// launcher > Settings > Controls (PC lalai: terbang hidup, stereng mati).
#include "mc_doors.h"

#include "Code/Core/Camera.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/MobileSettings.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"

#include <cmath>

extern float HARRIER_NOZZLE_ROTATERATE;  // Planes.cpp

bool mc_pc_fly_with_mouse = true, mc_pc_steer_with_mouse;

namespace
{
constexpr uint32 SirenTapMs = 200, HornHoldMs = 100;

struct Flight
{
    const CVehicle *vehicle;
    uint32 frame;
    bool mouse;  // kawalan terakhir = tetikus: sudut kekal sampai kekunci stereng ditekan
    float roll, pitch;
};
Flight Flown;

// Tetikus menolak kayu sedikit demi sedikit; berhampiran tengah kayu kembali sendiri. false = kekunci stereng yang mengawal
bool fly_with_mouse(const CPad *pad, float &roll, float &pitch, float scale, float limit, float rate)
{
    const RwV2d moved = ((CPad *)pad)->GetAmountMouseMoved();
    const bool keys = pad->NewState.LeftStickX || pad->NewState.LeftStickY;
    if (!mc_pc_fly_with_mouse || pad->DisablePlayerControls)
        Flown.mouse = false;
    else if (moved.x != 0.0f || moved.y != 0.0f)
        Flown.mouse = true;
    else if (keys || (roll == 0.0f && pitch == 0.0f))
        Flown.mouse = false;
    if (!Flown.mouse)
        return false;
    if (!pad->NewState.m_bVehicleMouseLook)  // butang kanan ditahan: tetikus memandang keliling
    {
        roll += moved.x * scale;
        pitch += (MobileSettings::Get(MS_InvertLook) ? moved.y : -moved.y) * scale;
    }
    const float back = std::pow(rate, CTimer::GetTimeStep());
    if (std::fabs(roll) < limit)
        roll *= back;
    if (std::fabs(pitch) < limit)
        pitch *= back;
    return true;
}

void board(const CVehicle *vehicle)
{
    const uint32 frame = CTimer::m_FrameCounter;
    if (Flown.vehicle != vehicle || frame - Flown.frame > 2)
    {
        Flown = Flight();
        Flown.vehicle = vehicle;
    }
    Flown.frame = frame;
}
}  // namespace

// CVehicle::ProcessSirenAndHorn, kenderaan bersiren
void mc_pc_siren(CVehicle *vehicle)
{
    static uint32 Pressed;
    static const CVehicle *Held;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    vehicle->m_cHorn = 0;
    if (McPcPad::GetHorn(CPad::GetPad(0)))
    {
        if (Held != vehicle)
        {
            Held = vehicle;
            Pressed = now;
        }
        vehicle->m_cHorn = now - Pressed >= HornHoldMs;
    }
    else if (Held)
    {
        // PC perlahan: satu frame 100 ms menjadikan ketukan 120 ms nampak lebih 200 ms
        if (Held == vehicle && now - Pressed < SirenTapMs + (uint32)(CTimer::GetTimeStep() * 20.0f))
            vehicle->m_nVehicleFlags.bSirenOrAlarm = !vehicle->m_nVehicleFlags.bSirenOrAlarm;
        Held = NULL;
    }
}

// Hydra: butang sasaran baru ditekan = mula mencari dari awal (skrin sentuh: GetTarget sendiri yang buat)
void mc_pc_missile_lock(CPlane *plane)
{
    const CPad *pad = CPad::GetPad(0);
    if (pad->NewState.RightShoulder1 && !pad->OldState.RightShoulder1)
    {
        plane->m_FireMissilePressedTime = 0;
        plane->m_pLastMissileTarget = NULL;
    }
}

// CPlane::ProcessControlInputs, sebelum GTA mudah alih melicinkan kayu (0.069 sesaat kerana jari; PC 0.2)
void mc_pc_plane(CPlane *plane, const CPad *pad)
{
    board(plane);
    if (fly_with_mouse(pad, plane->m_fRollControl, plane->m_fPitchControl, 0.0015f, 0.15f, 0.99f))
        return;
    const float ease = CTimer::GetTimeStep() * 0.2f;
    plane->m_fRollControl += (McPcPad::GetPedWalkLeftRight(pad) / 128.0f - plane->m_fRollControl) * ease;
    plane->m_fPitchControl += (McPcPad::GetPedWalkUpDown(pad) / 128.0f - plane->m_fPitchControl) * ease;
}

// Ekor: Q / E. Vortex tiada ekor, dia ikut stereng (rumus GTA mudah alih, sama dengan PC)
float mc_pc_plane_yaw(CPlane *plane, const CPad *pad)
{
    if (plane->GetModelIndex() == MODEL_VORTEX)
        return McPcPad::GetPedWalkLeftRight(pad) / 128.0f;
    const float yaw = McPcPad::GetLookLeft(pad) ? -1.0f : McPcPad::GetLookRight(pad) ? 1.0f : 0.0f;
    plane->m_fYawControl += (yaw - plane->m_fYawControl) * CTimer::GetTimeStep() * 0.2f;
    return plane->m_fYawControl;
}

void mc_pc_nozzle(CPlane *plane, const CPad *pad)
{
    const int turn = McPcPad::GetCarGunUpDown(pad, NULL);
    if (plane->GetModelIndex() != MODEL_HYDRA || std::abs(turn) <= 10)
        return;
    plane->m_nOldSuspensionHydraulics = plane->m_nSuspensionHydraulics;
    const int next = plane->m_nSuspensionHydraulics + (int)(turn * HARRIER_NOZZLE_ROTATERATE / 128.0f * CTimer::GetTimeStep());
    plane->m_nSuspensionHydraulics = next < 0 ? 0 : next;
}

// CHeli::ProcessControlInputs, lepas GTA mudah alih baca stereng: kekunci terus jadi condong, tetikus menolaknya
void mc_pc_heli(CHeli *heli, const CPad *pad)
{
    board(heli);
    float roll = -Flown.roll;
    if (fly_with_mouse(pad, roll, Flown.pitch, 0.0025f, 0.5f, 0.98f))
    {
        Flown.roll = std::fmin(std::fmax(-roll, -1.0f), 1.0f);
        Flown.pitch = std::fmin(std::fmax(Flown.pitch, -1.0f), 1.0f);
    }
    else
    {
        Flown.roll = McPcPad::GetPedWalkLeftRight(pad) / -128.0f;
        Flown.pitch = McPcPad::GetPedWalkUpDown(pad) / 128.0f;
    }
    heli->m_fRollControl = Flown.roll;
    heli->m_fPitchControl = Flown.pitch;
}

// CVehicle::GetNewSteeringAmt (kereta, motor, bot), lepas GTA kira stereng dari kekunci: berapa lagi supaya ia jadi stereng tetikus. Tetikus
// menolak stereng, dan stereng kembali ke tengah sendiri selagi ia dekat tengah; kekunci mengambilnya semula. Motor: atas bawah = condong
float mc_pc_mouse_steering(CVehicle *vehicle, float steer)
{
    static struct
    {
        const CVehicle *vehicle;
        uint32 frame;
        bool mouse;
        float turn, lean;
    } Wheel;
    if (vehicle->pDriver != FindPlayerPed(-1))
        return 0.0f;
    const CPad *pad = CPad::GetPad(0);
    const int base = vehicle->GetBaseVehicleType();
    CRideAnimData *const rider = vehicle->GetRideAnimData();  // motor, basikal dan quad
    float *const lean = rider ? &rider->m_fLeanFwd : NULL;
    if (Wheel.vehicle != vehicle || CTimer::m_FrameCounter - Wheel.frame > 2)
        Wheel.mouse = false;
    Wheel.vehicle = vehicle;
    Wheel.frame = CTimer::m_FrameCounter;

    const RwV2d moved = ((CPad *)pad)->GetAmountMouseMoved();
    if (!mc_pc_steer_with_mouse || pad->DisablePlayerControls)
        Wheel.mouse = false;
    else if (moved.x != 0.0f || (lean && moved.y != 0.0f))
        Wheel.mouse = true;
    else if (pad->NewState.LeftStickX || (lean && pad->NewState.LeftStickY) || (Wheel.turn == 0.0f && Wheel.lean == 0.0f))
        Wheel.mouse = false;
    if (!Wheel.mouse)
    {
        Wheel.turn = steer;
        Wheel.lean = lean ? *lean : 0.0f;
        return 0.0f;
    }

    const bool looking = pad->NewState.m_bVehicleMouseLook;  // butang kanan ditahan: tetikus memandang keliling
    const float limit = lean ? 0.35f : base == VEHICLE_TYPE_BOAT ? 0.5f : 0.7f;
    const float back = std::pow(lean ? 0.98f : base == VEHICLE_TYPE_BOAT ? 0.985f : 0.975f, CTimer::GetTimeStep());
    const auto push = [&](float &held, float by) {
        if (!looking)
            held = std::fmin(std::fmax(held - by * 0.0035f, -1.0f), 1.0f);
        if (looking || std::fabs(held) < limit)
            held *= back;
    };
    push(Wheel.turn, moved.x);
    if (lean)
    {
        push(Wheel.lean, moved.y);
        *lean = base == VEHICLE_TYPE_BIKE ? Wheel.lean : Wheel.lean / (1.0f - 0.2f * CTimer::GetTimeStep());  // quad: GTA melicinkannya selepas ini
    }
    return Wheel.turn - steer;
}

// Kekunci 2 baru ditekan: roda pendaratan, atau asap Stuntplane / Cropduster
bool mc_pc_flight_button(int mapping)
{
    const CPad *pad = CPad::GetPad(0);
    return mapping == HID_MAPPING_TOGGLE_LANDING_GEAR && !pad->DisablePlayerControls && pad->NewState.ShockButtonR && !pad->OldState.ShockButtonR;
}

// Kamera kereta: tetikus pemandu mengawal kenderaan, bukan kamera, kecuali butang kanan ditahan
bool mc_pc_mouse_drives(const CVehicle *vehicle, const CPad *pad)
{
    if (pad->NewState.m_bVehicleMouseLook || vehicle->pDriver != FindPlayerPed(-1))
        return false;
    const int type = ((CVehicle *)vehicle)->GetVehicleType();
    return type == VEHICLE_TYPE_PLANE || type == VEHICLE_TYPE_HELI ? mc_pc_fly_with_mouse : mc_pc_steer_with_mouse && type != VEHICLE_TYPE_TRAIN;
}
