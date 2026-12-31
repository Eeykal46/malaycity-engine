// C++, source/samp/game_mobile/pad_keys_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a, PC)
// Kekunci SA-MP terus dari pad, macam client PC (CPlayerPed::GetKeys + GetSpecialKey): dihantar selama ditekan, juga semasa server
// membekukan pemain (TogglePlayerControllable 0).
// - Papan kekunci PC: semua kekunci dari CPad::NewState (butang setiap kekunci: source/controls/pc_pad.cpp).
// - Gamepad (semua platform): susunan butang GTA mudah alih kekal dan dibaca macam butang skrin; kekunci SA-MP yang GTA mudah alih
//   tiada ikut pad PC: anak panah kanan = Y, kiri = N, bawah = H, atas = G, R3 = 2, L3 dalam kenderaan = hon.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"

#include "Code/Audio/AudioEngine.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/FrontEnd/HID.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"

bool OS_GamepadButton(unsigned int pad, unsigned int button);  // OSWrapper, tiada dalam fail .h
float OS_GamepadAxis(unsigned int pad, unsigned int axis);

namespace
{
constexpr uint16_t KeySubmission = 512;

enum Button : unsigned
{
    Yes = 1,
    No = 2,
    Back = 4,
    Submission = 8,
    Enter = 16,
    Ride = 32,  // naik sebagai penumpang
    Horn = 64,
};

unsigned gamepad_buttons()
{
    static const struct
    {
        unsigned button, bit;
    } map[] = {
        {OSX360_DPADRIGHT, Yes}, {OSX360_DPADLEFT, No}, {OSX360_DPADDOWN, Back}, {OSX360_R3, Submission},
        {OSX360_Y, Enter},       {OSX360_DPADUP, Ride}, {OSX360_L3, Horn},
    };
    unsigned down = 0;
    for (const auto &m : map)
        if (OS_GamepadButton(0, m.button))
            down |= m.bit;
    return down;
}

unsigned keyboard_buttons()
{
    const CControllerState &s = CPad::GetPad(0)->NewState;
    return (s.DPadRight ? Yes : 0) | (s.DPadLeft ? No : 0) | (s.DPadDown ? Back : 0) | (s.ShockButtonR ? Submission : 0) |
           (s.ButtonTriangle ? Enter : 0) | (s.DPadUp ? Ride : 0) | (s.ShockButtonL ? Horn : 0);
}

enum MenuButton : unsigned
{
    Up = 1,
    Down = 2,
    Pick = 4,
    Leave = 8,
};
constexpr uint32 MenuRepeat = 150;  // ms, CMenuSystem::InputStandardMenu

unsigned menu_buttons()
{
    float vertical = 0.0f;
    bool pick = false, leave = false;
    if (mc_keyboard_pad())
    {
        const CControllerState &s = CPad::GetPad(0)->NewState;
        vertical = s.LeftStickY / 128.0f;
        pick = s.ButtonCross != 0;
        leave = s.ButtonTriangle != 0;
    }
    else if (CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD)
    {
        vertical = OS_GamepadButton(0, OSX360_DPADUP) ? -1.0f : OS_GamepadButton(0, OSX360_DPADDOWN) ? 1.0f : OS_GamepadAxis(0, OSX360_AXIS_Y1);
        pick = OS_GamepadButton(0, OSX360_A);
        leave = OS_GamepadButton(0, OSX360_Y);
    }
    return (vertical < -0.5f ? Up : 0) | (vertical > 0.5f ? Down : 0) | (pick ? Pick : 0) | (leave ? Leave : 0);
}

uint8_t extra_key(unsigned down)  // satu sahaja muat, Y > N > H macam SA-MP PC
{
    return down & Yes ? 1 : down & No ? 2 : down & Back ? 3 : 0;
}

// SA-MP PC: tembak dihantar untuk senjata tangan, payung terjun, dan senjata yang masih ada peluru
bool can_fire(CPed *ped)
{
    if (!ped)
        return true;
    const CWeapon *w = ped->GetWeapon();
    return w->m_eWeaponType <= WEAPONTYPE_CANE || w->m_eWeaponType == WEAPONTYPE_PARACHUTE || w->m_nAmmoTotal > 0;
}
}  // namespace

namespace mcsamp
{
namespace game
{
bool keyboard_keys(CPed *ped, PadKeys &k)
{
    k = PadKeys();
    if (!mc_keyboard_pad())
        return false;
    const CControllerState &s = CPad::GetPad(0)->NewState;
    const bool riding = ped && ped->m_nPedFlags.bInVehicle;
    const bool jetpack = ped && !riding && ped->GetPedIntelligence()->GetTaskJetPack();
    const bool down[] = {
        s.LeftShoulder1 != 0,               // 1 KEY_ACTION
        s.ShockButtonL != 0,                // 2 KEY_CROUCH, hon
        s.ButtonCircle && can_fire(ped),    // 4 KEY_FIRE
        s.ButtonCross != 0,                 // 8 KEY_SPRINT, pecut
        s.ButtonTriangle && !jetpack,       // 16 KEY_SECONDARY_ATTACK
        s.ButtonSquare != 0,                // 32 KEY_JUMP, brek
        s.RightShoulder2 && riding,         // 64 KEY_LOOK_RIGHT
        s.RightShoulder1 != 0,              // 128 KEY_HANDBRAKE, bidik
        s.LeftShoulder2 && riding,          // 256 KEY_LOOK_LEFT
        s.ShockButtonR != 0,                // 512 KEY_SUBMISSION
        s.m_bPedWalk != 0,                  // 1024 KEY_WALK
        s.RightStickY < 0,                  // 2048 KEY_ANALOG_UP
        s.RightStickY > 0,                  // 4096 KEY_ANALOG_DOWN
        s.RightStickX < 0,                  // 8192 KEY_ANALOG_LEFT
        s.RightStickX > 0,                  // 16384 KEY_ANALOG_RIGHT
    };
    for (unsigned i = 0; i < sizeof(down) / sizeof(down[0]); ++i)
        if (down[i])
            k.keys |= (uint16_t)(1u << i);
    k.lr = (uint16_t)s.LeftStickX;
    k.ud = (uint16_t)s.LeftStickY;
    k.extra = extra_key(keyboard_buttons());
    return true;
}

const char *control_key(const char *control)
{
    (void)control;
    return mc_pc_control_name(control);
}

void gamepad_keys(uint16_t &keys, uint8_t &weapon)
{
    if (CHID::GetInputType() != HID_INPUT_TYPE_JOYPAD)
        return;
    const unsigned down = gamepad_buttons();
    if (down & Submission)
        keys |= KeySubmission;
    weapon |= (uint8_t)(extra_key(down) << 6);
}

void key_edges(KeyEdges &p)
{
    static unsigned Before;
    static uint32 Frame;
    p = KeyEdges();
    unsigned now = 0;
    if (mc_keyboard_pad())
        now = keyboard_buttons();
    else if (CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD)
        now = gamepad_buttons();
    const uint32 frame = CTimer::m_FrameCounter;
    const unsigned fresh = frame - Frame <= 1 ? now & ~Before : 0;  // kekunci yang ditahan sejak sebelum tersambung bukan tekanan baru
    Before = now;
    Frame = frame;
    const CPlayerPed *me = FindPlayerPed(-1);
    const bool riding = me && me->m_nPedFlags.bInVehicle;
    p.stop = (fresh & Enter) != 0;
    p.passenger = (fresh & Ride) && !riding;
    p.drive_by = (fresh & Horn) && riding;
}

void menu_keys(MenuKeys &k)
{
    static unsigned Before, Moved;
    static uint32 Frame, MoveTime;
    k = MenuKeys();
    const uint32 frame = CTimer::m_FrameCounter, time = CTimer::m_snTimeInMilliseconds;
    const unsigned now = menu_buttons();
    const bool first = frame - Frame > 1;
    const unsigned fresh = first ? 0 : now & ~Before;
    Before = now;
    Frame = frame;
    if (first)
        Moved = 0;
    const unsigned way = now & (Up | Down);
    if (way != Up && way != Down)
        Moved = 0;
    else if ((fresh & way) || (Moved == way && time - MoveTime > MenuRepeat))
    {
        Moved = way;
        MoveTime = time;
        k.move = way == Up ? -1 : 1;
    }
    k.pick = (fresh & Pick) != 0;
    k.exit = (fresh & Leave) != 0;
}

void menu_sound(MenuSound s)
{
    const tAudioEvent events[] = {AUDIO_EVENT_FRONTEND_HIGHLIGHT, AUDIO_EVENT_FRONTEND_SELECT, AUDIO_EVENT_FRONTEND_BACK};
    AudioEngine.ReportFrontendAudioEvent(events[(int)s], 0.0f, 1.0f);
}
}  // namespace game
}  // namespace mcsamp
