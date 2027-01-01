// C++, source/samp/game_mobile/spectate_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S16b jambatan spectate (game.h; teras spectate.cpp) + pintu #139 (awal CCamera::Process) dan #140 (kamera jalan kaki).
// - Badan sendiri: 20 m atas kamera, nyawa 100 (SA-MP PC teleport dia setiap frame dan dia jatuh sikit setiap kali). Di
//   sini dia juga dibekukan, tanpa perlanggaran dan tak dilukis, jadi cukup dipindah bila kamera dah bergerak 4 m.
//   Kamera yang masih ikut dia (belum ada pandangan) tak menggerakkan dia: kalau tak, dua-dua memanjat tanpa henti.
// - AttachCameraToObject semasa menonton (kamera terbang): kamera jalan kaki GTA pada badan yang disimpan, kedudukannya
//   ditindih oleh objek. Kamera GTA mudah alih berpusing ikut arah gerak orang yang diikut; PC dengan tetikus tidak.
//   Titik ikutan kamera dialih sama banyak dengan badan, jadi hanya seretan skrin yang pusing pandangan.
// - Butang: semasa kerja game berjalan, pad ped dimatikan (bit sendiri dalam DisablePlayerControls) supaya badan yang
//   disimpan tak menumbuk atau melompat. Dari awal kamera sampai frame seterusnya pad hidup: seretan skrin pusing kamera
//   dan butang GTA biasa jadi kekunci sync 212: tembak = KEY_FIRE, bidik = KEY_HANDBRAKE, lari = KEY_SPRINT, ketik lari dua
//   kali = KEY_JUMP, kayu bedik = kekunci anak panah. Beku server (bit skrip 0x20) tak halang penonton, sama PC.
// - Kamera ikut pemain lain: arahan 0159 / 0158 (CCamera::TakeControl). GTA hanya ikut ped jenis pemain; ped pemain lain
//   kita ped biasa, pintu #140 benarkan dia.
#include "../core/camera.h"
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Core/Camera.h"
#include "Code/Core/Pad.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Vehicle.h"

#include <cmath>

namespace
{
constexpr UInt16 SpectateControls = 0x4000;  // bit sendiri (S11c mod pilih TextDraw: 0x8000)
constexpr UInt16 ScriptControls = 0x20;      // SET_PLAYER_CONTROL: TogglePlayerControllable 0, pilih kelas
constexpr uint16_t KeyFire = 4, KeySprint = 8, KeyJump = 32, KeyAim = 128;
constexpr float ParkHeight = 20.0f;                    // m
constexpr float ParkAgain = 4.0f;                      // m, mesti lebih 3: CCam::Process licinkan gerakan lebih kecil
constexpr float StickDeadZone = 40.0f;                 // daripada 128
constexpr int16_t ArrowKey = 128;

bool Watching;
mcsamp::game::SpectatorInput Input;  // dibaca di awal kamera, dipakai sekali oleh sync frame seterusnya

int16_t arrow(float axis, float length)
{
    // lapan arah macam dua kekunci anak panah: paksi dikira bila lebih sin 22.5 darjah daripada tolakan
    return std::fabs(axis) > 0.3827f * length ? (axis < 0.0f ? (int16_t)-ArrowKey : ArrowKey) : (int16_t)0;
}

void read_buttons(CPad *pad)
{
    typedef CTouchInterface T;
    mcsamp::game::PadKeys k;
    if (mcsamp::game::keyboard_keys(FindPlayerPed(-1), k))
    {
        Input = mcsamp::game::SpectatorInput();
        Input.lr = (int16_t)k.lr;
        Input.ud = (int16_t)k.ud;
        Input.keys = k.keys;
        return;
    }
    const float x = (float)pad->GetPedWalkLeftRight(), y = (float)pad->GetPedWalkUpDown();
    const float length = std::sqrt(x * x + y * y);
    Input = mcsamp::game::SpectatorInput();
    if (length > StickDeadZone)
    {
        Input.lr = arrow(x, length);
        Input.ud = arrow(y, length);
    }
    // butang tembak + bidik = pasangan yang GTA tunjuk bila pemain pegang senjata: dua tempat berlainan di skrin. Butang
    // tumbuk (tempat sama dengan bidik) dibaca tanpa ditunjuk, untuk joypad.
    if (T::IsTouched(T::WIDGET_VC_SHOOT, NULL, 1) || T::IsTouched(T::WIDGET_ATTACK, NULL, 0))
        Input.keys |= KeyFire;
    if (T::IsTouched(T::WIDGET_ENTER_TARGETING, NULL, 1))
        Input.keys |= KeyAim;
    const T::WidgetIDs sprint = T::GetWidget(T::WIDGET_BUTTON_SPRINT) ? T::WIDGET_BUTTON_SPRINT : T::WIDGET_SPRINT;
    if (T::IsTouched(sprint, NULL, 1))
        Input.keys |= KeySprint;
    if (T::IsDoubleTapped(sprint, false, 1))
        Input.keys |= KeyJump;
    uint8_t extra = 0;  // 212 tiada tempat untuk Y / N / H
    mcsamp::game::gamepad_keys(Input.keys, extra);
}

void park(CPlayerPed *p)
{
    CCam &c = TheCamera.Cams[TheCamera.ActiveCam];
    const bool followed = c.CamTargetEntity == p && !c.m_bCamLookingAtVector;
    CVector at = TheCamera.GetPosition();
    at.z += ParkHeight;
    const CVector moved = at - p->GetPosition();
    if (!p->m_nPedFlags.bInVehicle &&
        ((followed && !TheCamera.m_bPersistCamPos) || moved.MagnitudeSqr() <= ParkAgain * ParkAgain))
        return;
    p->Teleport(at, false);
    if (followed)
    {
        c.m_aTargetHistoryPos[0] += moved;
        c.m_aTargetHistoryPos[1] += moved;
    }
}

void take_control(CEntity *target, Int16 mode)
{
    // gerakan skrip lama (InterpolateCameraPos kekal di hujung) mesti dilepas, kalau tak kamera tak ikut sasaran
    mcsamp::game::camera_ordered();
    TheCamera.InitialiseScriptableComponents();
    TheCamera.TakeControl(target, mode, CCamera::TRANS_JUMP_CUT, SCRIPT_CAM_CONTROL);
}
}  // namespace

namespace mcsamp
{
namespace game
{
void spectate_frame(bool body)
{
    Watching = true;
    local_hud(false);
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || !body)
        return;
    CPad::GetPad(0)->DisablePlayerControls |= SpectateControls;
    p->m_nHealth = 100.0f;
    park(p);
    p->SetUsesCollision(false);
    p->m_nPhysicalFlags.bCoorsFrozenByScript = true;
}

void spectate_end()
{
    if (!Watching)
        return;
    Watching = false;
    Input = SpectatorInput();
    CPad::GetPad(0)->DisablePlayerControls &= (UInt16)~SpectateControls;
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p)
        return;
    p->SetUsesCollision(true);
    p->m_nPhysicalFlags.bCoorsFrozenByScript = false;
    p->m_nFlags.bIsVisible = true;
}

bool spectator_input(SpectatorInput &in)
{
    if (!FindPlayerPed(-1))
        return false;
    in = Input;
    Input = SpectatorInput();  // menu jeda: kamera tak jalan, butang lama tak boleh kekal ditekan
    const CVector &pos = TheCamera.GetPosition();
    in.pos[0] = pos.x;
    in.pos[1] = pos.y;
    in.pos[2] = pos.z;
    return true;
}

bool camera_on_player(uint16_t id, uint8_t mode)
{
    CPed *ped = remote_ped_of(id);
    if (!ped)
        return false;
    take_control(ped, mode == 2 ? CCam::MODE_FIXED : mode == 3 ? CCam::MODE_WHEELCAM : CCam::MODE_FOLLOWPED);
    return true;
}

bool camera_on_vehicle(uint16_t id, uint8_t mode)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return false;
    take_control(v, mode == 2 ? CCam::MODE_FIXED : mode == 3 ? CCam::MODE_WHEELCAM : CCam::MODE_BEHINDCAR);
    return true;
}

void spectate_after_process()
{
    if (!Watching)
        return;
    CPad::GetPad(0)->DisablePlayerControls &= (UInt16)~SpectateControls;
    CPlayerPed *p = FindPlayerPed(-1);
    if (p && p->m_nPhysicalFlags.bCoorsFrozenByScript)
        p->m_nFlags.bIsVisible = false;  // CCamera::CamControl tunjuk ped pemain semula setiap frame
}
}  // namespace game
}  // namespace mcsamp

extern "C" void mc_samp_camera_process(void)
{
    if (!mc_samp_active())
        return;
    mcsamp::camera_follow();
    if (!Watching)
        return;
    CPad *pad = CPad::GetPad(0);
    pad->DisablePlayerControls &= (UInt16)~(SpectateControls | ScriptControls);
    read_buttons(pad);
}

extern "C" int mc_samp_follow_ped_begin(void *entity)
{
    if (!mc_samp_remote_ped(entity))
        return 0;
    CPed *p = (CPed *)entity;
    if (!p->GetPedIntelligence()->GetTaskActive())
        return 0;  // Process_FollowPed_SA baca task aktif tanpa semak
    // dia duduk dalam kenderaan (skrip belum tukar ke PlayerSpectateVehicle): kamera tak terhimpit di dalamnya
    if (p->m_nPedFlags.bInVehicle && p->m_pMyVehicle)
        CWorld::pIgnoreEntity = p->m_pMyVehicle;
    return 1;
}

extern "C" void mc_samp_follow_ped_end(void)
{
    CWorld::pIgnoreEntity = NULL;
}
