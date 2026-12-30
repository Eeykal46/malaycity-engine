// C++, source/controls/pc_pad.cpp, PC (MC_PC_CONTROLS)
// Jawapan fungsi CPad ikut papan kekunci + tetikus, sama dengan GTA SA PC mod pad 0 (lalai, satu-satunya yang papan kekunci guna).
// NewState / OldState diisi CControllerConfigManager dari jadual kekunci PC, dengan nama butang PlayStation:
//
//   butang         berjalan kaki                      memandu
//   LeftStick      W A S D + anak panah               W A S D (stereng), anak panah atas / bawah
//   ButtonCross    SPACE (lari)                       W (pecut)
//   ButtonSquare   SHIFT kiri (lompat)                S (brek)
//   ButtonTriangle F, ENTER (naik / turun)            F, ENTER
//   ButtonCircle   tetikus kiri, CTRL kiri (tembak)   tetikus kiri, ALT kiri (senjata kenderaan)
//   LeftShoulder1  TAB (aksi)                         CTRL kiri (senjata kedua, nitro, lompat BMX)
//   LeftShoulder2  Q (senjata sebelum)                Q (toleh kiri)
//   RightShoulder1 tetikus kanan (bidik)              SPACE (brek tangan)
//   RightShoulder2 E (senjata seterusnya)             E (toleh kanan)
//   ShockButtonL   C (tunduk)                         H, CAPS LOCK (hon)
//   ShockButtonR   tetikus tengah (toleh belakang)    2 (submisi, asap, roda pendaratan)
//   RightStick     numpad 4 6 (8 2 dengan gamepad)    numpad 4 6 8 2 (hidraulik, turret, garpu)
//   DPad           Y kanan, N kiri, G atas, H bawah   Y, N, radio: roda tetikus
//   Select         V (kamera)                         V
#include "mc_doors.h"

#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/MobileSettings.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Task/Task.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Weapons/WeaponInfo.h"

namespace
{
bool blocked(const CPad *pad)
{
    return pad->DisablePlayerControls != 0;
}

bool just_down(int16 now, int16 before)
{
    return now && !before;
}

bool just_up(int16 now, int16 before)
{
    return !now && before;
}

// Memegang senjata, menembak dari kenderaan, atau melekat pada sesuatu: LeftShoulder1 pun menembak
bool second_fire_button(const CPad *pad, CPed *ped)
{
    if (!ped || pad->bDisablePlayerFireWeaponWithL1)
        return false;
    CPedIntelligence *mind = ped->GetPedIntelligence();
    if (mind->GetTaskUseGun() || ped->m_pAttachToEntity)
        return true;
    CTask *task = mind->GetTaskActiveSimplest();
    return task && task->GetTaskType() == CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY;
}

const CPlayerPed *player_of(const CPad *pad)
{
    return pad == CPad::GetPad(0) ? FindPlayerPed(-1) : NULL;
}
}  // namespace

extern "C" int mc_keyboard_pad(void)
{
    return CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD;
}

short McPcPad::GetSteeringLeftRight(CPad *pad)
{
    if (blocked(pad))
        return 0;
    // mabuk: stereng lewat beberapa frame (CPad::Update menggerakkan penimbal ni)
    pad->SteeringLeftRightBuffer[0] = pad->NewState.LeftStickX;
    return pad->SteeringLeftRightBuffer[pad->DrunkDrivingBufferUsed];
}

short McPcPad::GetSteeringUpDown(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.LeftStickY;
}

short McPcPad::GetCarGunUpDown(const CPad *pad, const CAutomobile *part_owner)
{
    if (blocked(pad))
        return 0;
    if (part_owner)
    {
        // Tiga kenderaan ni: rumus mudah alih (ditulis untuk butang skrin, positif = ke hujung) terbalik dari rumus PC
        const int32 model = part_owner->GetModelIndex();
        if (model == MODEL_TOWTRUCK || model == MODEL_TRACTOR || model == MODEL_FORKLIFT)
            return -pad->NewState.RightStickY;
    }
    return pad->NewState.RightStickY;
}

short McPcPad::GetCarGunLeftRight(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.RightStickX;
}

short McPcPad::GetPedWalkLeftRight(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.LeftStickX;
}

short McPcPad::GetPedWalkUpDown(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.LeftStickY;
}

bool McPcPad::GetLookLeft(const CPad *pad)
{
    // Q dan E ditekan serentak = toleh belakang: satu frame tunggu sebelum toleh ke tepi
    if (blocked(pad) || just_down(pad->NewState.LeftShoulder2, pad->OldState.LeftShoulder2) ||
        just_up(pad->NewState.RightShoulder2, pad->OldState.RightShoulder2))
        return false;
    return pad->NewState.LeftShoulder2 && !pad->NewState.RightShoulder2;
}

bool McPcPad::GetLookRight(const CPad *pad)
{
    if (blocked(pad) || just_down(pad->NewState.RightShoulder2, pad->OldState.RightShoulder2) ||
        just_up(pad->NewState.LeftShoulder2, pad->OldState.LeftShoulder2))
        return false;
    return pad->NewState.RightShoulder2 && !pad->NewState.LeftShoulder2;
}

bool McPcPad::GetLookBehindForCar(const CPad *pad)
{
    return !blocked(pad) && (pad->NewState.LeftShoulder2 || pad->OldState.LeftShoulder2) &&
           (pad->NewState.RightShoulder2 || pad->OldState.RightShoulder2);
}

bool McPcPad::GetLookBehindForPed(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.ShockButtonR;
}

bool McPcPad::GetHorn(const CPad *pad)
{
    if (blocked(pad) || !pad->NewState.ShockButtonL)
        return false;
    // SA-MP: penumpang tekan H untuk mula menembak dari tingkap, bukan hon kereta orang
    const CPlayerPed *me = player_of(pad);
    return !me || !me->m_nPedFlags.bInVehicle || !me->m_pMyVehicle || me->m_pMyVehicle->pDriver == me;
}

bool McPcPad::HornJustDown(const CPad *pad)
{
    return GetHorn(pad) && !pad->OldState.ShockButtonL;
}

bool McPcPad::GetHydraulicJump(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.ShockButtonR;
}

short McPcPad::GetCarGunFired(const CPad *pad)
{
    if (blocked(pad))
        return 0;
    if (pad->NewState.ButtonCircle)
        return 1;
    return pad->NewState.LeftShoulder1 && !pad->bDisablePlayerFireWeaponWithL1 ? 2 : 0;
}

short McPcPad::CarGunJustDown(const CPad *pad)
{
    if (blocked(pad))
        return 0;
    if (just_down(pad->NewState.ButtonCircle, pad->OldState.ButtonCircle))
        return 1;
    return just_down(pad->NewState.LeftShoulder1, pad->OldState.LeftShoulder1) && !pad->bDisablePlayerFireWeaponWithL1 ? 2 : 0;
}

// Roket: Hydra dengan CTRL kiri (tetikus kiri = flare), Hunter dan yang lain dengan tetikus kiri
bool McPcPad::UseRocket(const CPad *pad)
{
    const CVehicle *vehicle = FindPlayerVehicle(-1, false);
    return CarGunJustDown(pad) == (vehicle && vehicle->GetModelIndex() == MODEL_HYDRA ? 2 : 1);
}

short McPcPad::GetHandBrake(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.RightShoulder1;
}

short McPcPad::GetBrake(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.ButtonSquare;
}

short McPcPad::GetAccelerate(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.ButtonCross;
}

bool McPcPad::GetAccelerateJustDown(const CPad *pad)
{
    return !blocked(pad) && just_down(pad->NewState.ButtonCross, pad->OldState.ButtonCross);
}

bool McPcPad::GetExitVehicle(const CPad *pad)
{
    return !blocked(pad) && !pad->bDisablePlayerEnterCar && !pad->bDoorsLocked && pad->NewState.ButtonTriangle;
}

// check_touch = skrin sentuh akan tunjuk butang naik / turun: kenderaan ada = sah. false tanpa kenderaan = PlayerControlDucked bertanya
// adakah pemain mahu berdiri: PC berdiri juga bila dia mula berlari
bool McPcPad::ExitVehicleJustDown(const CPad *pad, bool check_touch, const CVehicle *vehicle)
{
    if (blocked(pad))
        return false;
    if (!check_touch && vehicle)
        return false;
    if (!check_touch && pad->NewState.ButtonCross)
        return true;
    return !pad->bDisablePlayerEnterCar && !pad->bDoorsLocked &&
           just_down(pad->NewState.ButtonTriangle, pad->OldState.ButtonTriangle);
}

bool McPcPad::DropItemJustDown(const CPad *pad)
{
    return !blocked(pad) && !pad->bDisablePlayerEnterCar && just_down(pad->NewState.ButtonTriangle, pad->OldState.ButtonTriangle);
}

int McPcPad::GetWeapon(const CPad *pad, const CPed *ped)
{
    if (blocked(pad) || pad->bDisablePlayerFireWeapon)
        return 0;
    return pad->NewState.ButtonCircle + (second_fire_button(pad, (CPed *)ped) ? pad->NewState.LeftShoulder1 : 0);
}

bool McPcPad::WeaponJustDown(const CPad *pad, const CPed *ped)
{
    if (blocked(pad) || pad->bDisablePlayerFireWeapon)
        return false;
    return just_down(pad->NewState.ButtonCircle, pad->OldState.ButtonCircle) ||
           (just_down(pad->NewState.LeftShoulder1, pad->OldState.LeftShoulder1) && second_fire_button(pad, (CPed *)ped));
}

signed char McPcPad::GetMeleeAttack(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.ButtonCircle ? 1 : 0;
}

// 1 = pukulan biasa, 2 = pukulan kedua (F sambil membidik); LSHIFT sambil membidik = menangkis (GetBlock); SPACE = 3, dikira tekanan tapi
// tiada pukulan (PC sama)
signed char McPcPad::MeleeAttackJustDown(const CPad *pad)
{
    if (blocked(pad))
        return 0;
    if (just_down(pad->NewState.ButtonCircle, pad->OldState.ButtonCircle))
        return 1;
    const CPlayerPed *me = player_of(pad);
    if (!pad->NewState.RightShoulder1 && !(me && me->m_pEntLockOnTarget))
        return 0;
    if (just_down(pad->NewState.ButtonCross, pad->OldState.ButtonCross))
        return 3;
    if (pad->NewState.ButtonSquare)
        return 4;
    return just_down(pad->NewState.ButtonTriangle, pad->OldState.ButtonTriangle) ? 2 : 0;
}

bool McPcPad::GetBlock(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.RightShoulder1 && pad->NewState.ButtonSquare;
}

bool McPcPad::CycleWeaponLeftJustDown(const CPad *pad)
{
    return !pad->bDisablePlayerCycleWeapon && ShiftTargetLeftJustDown(pad);
}

bool McPcPad::CycleWeaponRightJustDown(const CPad *pad)
{
    return !pad->bDisablePlayerCycleWeapon && ShiftTargetRightJustDown(pad);
}

bool McPcPad::ShiftTargetLeftJustDown(const CPad *pad)
{
    return !blocked(pad) && just_down(pad->NewState.LeftShoulder2, pad->OldState.LeftShoulder2);
}

bool McPcPad::ShiftTargetRightJustDown(const CPad *pad)
{
    return !blocked(pad) && just_down(pad->NewState.RightShoulder2, pad->OldState.RightShoulder2);
}

bool McPcPad::NextStationJustUp(const CPad *pad)
{
    return !blocked(pad) && just_up(pad->NewState.DPadUp, pad->OldState.DPadUp);
}

bool McPcPad::LastStationJustUp(const CPad *pad)
{
    return !blocked(pad) && just_up(pad->NewState.DPadDown, pad->OldState.DPadDown);
}

// Butang bidik ditahan. Senjata teropong (sniper, roket, kamera): hanya masa butang baru ditekan, macam PC (TargetJustDown)
int McPcPad::GetEnterTargeting(const CPad *pad)
{
    if (!GetTarget(pad))
        return 0;
    CPlayerPed *me = FindPlayerPed(-1);
    if (me && CWeaponInfo::GetWeaponInfo(me->GetWeapon()->GetWeaponType(), me->GetWeaponSkill())->IsWeaponFlagSet(WEAPONINFO_FIRSTPERSON))
        return pad->OldState.RightShoulder1 ? 0 : 1;
    return 1;
}

bool McPcPad::GetTarget(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.RightShoulder1;
}

bool McPcPad::GetDuck(const CPad *pad)
{
    return !blocked(pad) && !pad->bDisablePlayerDuck && pad->NewState.ShockButtonL;
}

bool McPcPad::DuckJustDown(const CPad *pad)
{
    return GetDuck(pad) && !pad->OldState.ShockButtonL;
}

bool McPcPad::GetAbortClimb(const CPad *pad)
{
    return !blocked(pad) && !pad->bDisablePlayerEnterCar && pad->NewState.ButtonTriangle;
}

bool McPcPad::GetBunnyHopDown(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.LeftShoulder1;
}

bool McPcPad::GetJump(const CPad *pad)
{
    return !blocked(pad) && !pad->bDisablePlayerJump && pad->NewState.ButtonSquare;
}

bool McPcPad::JumpJustDown(const CPad *pad)
{
    return GetJump(pad) && !pad->OldState.ButtonSquare;
}

bool McPcPad::DiveJustDown(const CPad *pad)
{
    return WeaponJustDown(pad, FindPlayerPed(-1));
}

bool McPcPad::GetSprint(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.ButtonCross;
}

bool McPcPad::SprintJustDown(const CPad *pad)
{
    return GetSprint(pad) && !pad->OldState.ButtonCross;
}

// TAB dalam SA-MP = senarai pemain, bukan statistik CJ
short McPcPad::GetDisplayVitalStats(const CPad *pad, const CPed *ped)
{
    if (blocked(pad) || pad->bDisablePlayerDisplayVitalStats || mc_samp_on())
        return 0;
    if (ped)
    {
        CPedIntelligence *mind = ((CPed *)ped)->GetPedIntelligence();
        CTask *task = mind->GetTaskActiveSimplest();
        if (mind->GetTaskUseGun() || (task && task->GetTaskType() == CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY))
            return 0;
    }
    return pad->NewState.LeftShoulder1 ? 1 : 0;
}

bool McPcPad::CollectPickupJustDown(const CPad *pad)
{
    return !blocked(pad) && just_down(pad->NewState.LeftShoulder1, pad->OldState.LeftShoulder1);
}

bool McPcPad::GetForceCameraBehindPlayer(const CPad *pad)
{
    return !blocked(pad) && pad->NewState.LeftShoulder1 && !mc_samp_on();
}

bool McPcPad::SniperZoomIn(const CPad *pad)
{
    return !blocked(pad) && (pad->NewState.LeftShoulder2 || pad->NewState.ButtonSquare);
}

bool McPcPad::SniperZoomOut(const CPad *pad)
{
    return !blocked(pad) && (pad->NewState.RightShoulder2 || pad->NewState.ButtonCross);
}

short McPcPad::AimWeaponLeftRight(const CPad *pad)
{
    return blocked(pad) ? 0 : pad->NewState.RightStickX;
}

short McPcPad::AimWeaponUpDown(const CPad *pad)
{
    if (blocked(pad))
        return 0;
    return MobileSettings::Get(MS_InvertLook) ? -pad->NewState.RightStickY : pad->NewState.RightStickY;
}

bool McPcPad::ConversationYesJustDown(const CPad *pad)
{
    return !blocked(pad) && just_down(pad->NewState.DPadRight, pad->OldState.DPadRight);
}

bool McPcPad::ConversationNoJustDown(const CPad *pad)
{
    return !blocked(pad) && just_down(pad->NewState.DPadLeft, pad->OldState.DPadLeft);
}

bool McPcPad::GetGroupControlForward(const CPad *pad, bool check_widget)
{
    return !blocked(pad) && check_widget && pad->NewState.DPadUp;
}

bool McPcPad::GetGroupControlBack(const CPad *pad, bool check_widget)
{
    return !blocked(pad) && check_widget && pad->NewState.DPadDown;
}

bool McPcPad::GroupControlForwardJustDown(const CPad *pad, bool check_widget)
{
    return GetGroupControlForward(pad, check_widget) && !pad->OldState.DPadUp;
}

bool McPcPad::GroupControlBackJustDown(const CPad *pad, bool check_widget)
{
    return GetGroupControlBack(pad, check_widget) && !pad->OldState.DPadDown;
}
