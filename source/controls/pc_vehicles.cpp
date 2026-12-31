// C++, source/controls/pc_vehicles.cpp, PC (MC_PC_CONTROLS)
// Kenderaan macam GTA SA PC: siren polis (ketuk H = hidup / mati, tahan = hon), kunci sasaran Hydra, kapal terbang dan helikopter dengan
// papan kekunci atau tetikus (PC lalai: terbang dengan tetikus hidup), muncung jet Hydra (numpad 8 / 2), roda pendaratan dan asap (2).
#include "mc_doors.h"

#include "Code/Core/Camera.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/MobileSettings.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"

#include <cmath>

extern float HARRIER_NOZZLE_ROTATERATE;  // Planes.cpp

bool mc_pc_fly_with_mouse = true;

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

// Kekunci 2 baru ditekan: roda pendaratan, atau asap Stuntplane / Cropduster
bool mc_pc_flight_button(int mapping)
{
    const CPad *pad = CPad::GetPad(0);
    return mapping == HID_MAPPING_TOGGLE_LANDING_GEAR && !pad->DisablePlayerControls && pad->NewState.ShockButtonR && !pad->OldState.ShockButtonR;
}

// Kamera kereta: dalam kapal terbang dan helikopter tetikus mengawal penerbangan, kecuali butang kanan ditahan
bool mc_pc_mouse_flies(const CVehicle *vehicle, const CPad *pad)
{
    const int type = ((CVehicle *)vehicle)->GetVehicleType();
    return mc_pc_fly_with_mouse && !pad->NewState.m_bVehicleMouseLook && (type == VEHICLE_TYPE_PLANE || type == VEHICLE_TYPE_HELI);
}
