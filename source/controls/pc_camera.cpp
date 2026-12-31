// C++, source/controls/pc_camera.cpp, PC (MC_PC_CONTROLS)
// Tetikus dan kamera macam GTA SA PC. GTA mudah alih melicinkan gerakan tetikus (kamera mengejar sasaran, 12.5 sesaat) dan guna kadar
// berlainan bagi setiap kamera; PC terus memusing kamera sebanyak tangan bergerak, dengan satu kelajuan untuk semua kamera.
#include "mc_doors.h"

#include "Code/Audio/AudioEngine.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Core/Camera.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/FrontEnd/MobileSettings.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Draw.h"
#include "Code/Task/Task.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/handlingMgr.h"

#include <cmath>

extern float AIMWEAPON_STICK_SENS;  // Camera.cpp

namespace
{
// Radian setiap unit gerakan pada FOV 80. PC lalai 0.0025 (m_fMouseAccelHorzntl); tetapan kelajuan tetikus lalai = 40
float mouse_rate(MobileSetting setting)
{
    return 0.0025f * MobileSettings::Get(setting) / 40.0f;
}

bool mouse_turns(const CPad *pad)
{
    return mc_keyboard_pad() && !pad->DisablePlayerControls;
}

bool camera_key(const CPad *pad)
{
    return pad->NewState.Select && !pad->OldState.Select;
}

void camera_click()
{
    AudioEngine.ReportFrontendAudioEvent(AUDIO_EVENT_FRONTEND_DISPLAY_INFO, 0.0f, 1.0f);
}
}  // namespace

// Pusing kamera sebanyak tetikus bergerak. x, y = pengganda PC kamera tu. Pulang 0 = bukan mod papan kekunci, atau kawalan ditutup
int mc_pc_look(float x, float y, float fov, float *beta, float *alpha)
{
    CPad *pad = CPad::GetPad(0);
    if (!mouse_turns(pad))
        return 0;
    if (pad->JustOutOfFrontEnd || CTimer::GetTimeStep() <= 0.0f)
        return 1;
    const RwV2d moved = pad->GetAmountMouseMoved();  // y positif = ke bawah
    const float up = MobileSettings::Get(MS_InvertLook) ? moved.y : -moved.y;
    *beta -= moved.x * x * mouse_rate(MS_MouseSensitivityX) * fov / 80.0f;
    *alpha += up * y * mouse_rate(MS_MouseSensitivityY) * fov / 80.0f;
    return 1;
}

int mc_pc_look_only(float x, float y, float fov, float *beta, float *alpha)
{
    *beta = *alpha = 0.0f;
    return mc_pc_look(x, y, fov, beta, alpha);
}

// Kamera berjalan kaki, atas bawah. Skrin gelap: kamera kembali ke sudut rehat (GTA sama)
int mc_pc_follow_alpha(float fov, float rest, float *alpha)
{
    if (!mouse_turns(CPad::GetPad(0)))
        return 0;
    if ((TheCamera.GetFading() && TheCamera.GetFadingDirection() == FADING_IN && CDraw::FadeValue > 45) || CDraw::FadeValue > 200)
        *alpha += std::fmin(std::fmax(rest - *alpha, -0.05f), 0.05f);
    else
    {
        float none = 0.0f;
        mc_pc_look(0.0f, 2.5f, fov, &none, alpha);
    }
    return 1;
}

// Kamera kereta. Pulang true = pemain sedang memandang dengan tetikus: kamera tak dipulas balik ke belakang kereta sampai 1 saat selepas
// gerakan terakhir. looking = arah pandangan (toleh kiri, kanan, belakang: tetikus tak memusing)
bool mc_pc_car_look(CCam *cam, CVehicle *vehicle, bool in_car, int looking, float *beta, float *alpha, float *target_alpha)
{
    static float Hold;
    CPad *pad = CPad::GetPad(0);
    const float scale = cam->FOV / 80.0f / 14.0f * AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS;
    const float stick = -McPcPad::AimWeaponLeftRight(pad);
    *beta = std::fabs(stick) * stick * scale;
    *alpha = 0.0f;
    const bool hydraulics = vehicle->GetBaseVehicleType() == VEHICLE_TYPE_CAR && (vehicle->hFlagsLocal & HF_HYDRAULICS_INSTALLED);
    if (hydraulics || vehicle->GetModelIndex() == MODEL_RCTIGER || looking != LOOKING_FORWARD)
        *beta = 0.0f;  // numpad 4 dan 6 menggerakkan hidraulik / turret
    const float lean = McPcPad::GetSteeringUpDown(pad);
    if (in_car && looking == LOOKING_FORWARD && std::fabs(lean) > 120.0f && vehicle->pDriver)
    {
        CTask *task = vehicle->pDriver->GetPedIntelligence()->GetTaskActive();
        if (task && task->GetTaskType() != CTaskTypes::TASK_COMPLEX_LEAVE_CAR)
            *alpha = std::fabs(lean) * lean * scale * 0.6f * (lean > 0.0f ? 0.25f : 0.5f);
    }
    if (looking != LOOKING_FORWARD || !mouse_turns(pad))
        return false;
    const RwV2d moved = pad->GetAmountMouseMoved();
    if ((moved.x != 0.0f || moved.y != 0.0f) && !mc_pc_mouse_drives(vehicle, pad))
    {
        Hold = 50.0f;
        mc_pc_look_only(2.0f, 2.0f, cam->FOV, beta, alpha);
    }
    else
    {
        if (Hold <= 0.0f)
            return false;
        Hold = std::fmax(0.0f, Hold - CTimer::GetTimeStep());
        *beta = *alpha = 0.0f;
    }
    cam->BetaSpeed = cam->AlphaSpeed = 0.0f;
    *target_alpha = cam->Alpha;
    return true;
}

// V: tiga jarak, dalam kereta, kamera sinematik (5). 4 = pandangan atas, tak dipakai
int mc_pc_car_zoom(int zoom, bool no_first_person)
{
    if (!camera_key(CPad::GetPad(0)))
        return zoom;
    camera_click();
    if (zoom == ZOOM_ONE)
        return no_first_person ? ZOOM_FIVE : ZOOM_ZERO;
    if (zoom == ZOOM_ZERO)
        return ZOOM_FIVE;
    return zoom > ZOOM_THREE ? ZOOM_THREE : zoom - 1;
}

int mc_pc_ped_zoom(int zoom)
{
    if (!camera_key(CPad::GetPad(0)))
        return zoom;
    camera_click();
    return zoom <= ZOOM_ONE ? ZOOM_THREE : zoom - 1;
}

// CCamera::Process: butang bidik dilepas = keluar dari kamera bidik terus
void mc_pc_release_aim(void)
{
    CPlayerPed *me = FindPlayerPed(-1);
    if (!me || McPcPad::GetTarget(CPad::GetPad(0)))
        return;
    switch (TheCamera.PlayerWeaponMode.Mode)
    {
    case CCam::MODE_NONE:
    case CCam::MODE_HELICANNON_1STPERSON:
    case CCam::MODE_AIMWEAPON_FROMCAR:
    case CCam::MODE_AIMWEAPON_ATTACHED:
        return;
    case CCam::MODE_CAMERA:
        if (me->m_pAttachToEntity)
            return;
    }
    TheCamera.ClearPlayerWeaponMode();
}
