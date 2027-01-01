// C++, source/controls/pc_keys.cpp, PC (MC_PC_CONTROLS)
// Tetikus, kekunci yang GTA mudah alih tersalah petakan, jadual kekunci untuk bahagian GTA yang tak lalu CPad, dan butang skrin yang tak wujud.
#include "mc_doors.h"

#include "Code/Core/Pad.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/HIDKeyboard.h"
#include "Code/FrontEnd/MobileMenu.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/skeleton/skeleton.h"
#include "OSWrapper/OS_BASE/LIB/LIBInput.h"

extern "C" const char *mc_pc_control_key(const char *control);  // platform/pc/cpp/key_bindings.cpp

namespace
{
constexpr int NoKey = KK_MAX, NoButton = -1, Negative = 1;
constexpr int NumpadEnter = KK_AT;  // platform/shared/oswrapper/os_input.inl

// Berjalan, memandu, menembak dan kamera dibaca dari CPad::NewState (pc_pad.cpp). Jadual ni untuk menu, cutscene, mini game, skrip misi
// (contohnya payung terjun) dan gambar kekunci dalam teks bantuan. Mapping yang tiada di sini tak mungkin ditekan.
const McPcKey Keys[] = {
    {KK_SPACE, HID_MAPPING_SPRINT, 0, NoButton},
    {KK_LEFTSHIFT, HID_MAPPING_JUMP, 0, NoButton},
    {KK_C, HID_MAPPING_CROUCH, 0, NoButton},
    {NoKey, HID_MAPPING_ATTACK, 0, LEFT_MOUSE_BUTTON},
    {KK_LEFTCONTROL, HID_MAPPING_ATTACK, 0, NoButton},
    {KK_F, HID_MAPPING_ENTER_CAR, 0, NoButton},
    {KK_ENTER, HID_MAPPING_ENTER_CAR, 0, NoButton},
    {KK_Q, HID_MAPPING_PREV_WEAPON, 0, NoButton},
    {KK_E, HID_MAPPING_NEXT_WEAPON, 0, NoButton},
    {NoKey, HID_MAPPING_PED_LOOK_BACK, 0, MIDDLE_MOUSE_BUTTON},
    {KK_TAB, HID_MAPPING_VITAL_STATS, 0, NoButton},
    {KK_TAB, HID_MAPPING_SWAP_WEAPONS_AND_PURCHASE, 0, NoButton},
    {KK_TAB, HID_MAPPING_PHONE, 0, NoButton},
    {NoKey, HID_MAPPING_WEAPON_ZOOM_IN, 0, MOUSE_WHEEL_FORWARD},
    {NoKey, HID_MAPPING_WEAPON_ZOOM_OUT, 0, MOUSE_WHEEL_BACKWARD},
    {KK_A, HID_MAPPING_PED_MOVE_X, Negative, NoButton},
    {KK_D, HID_MAPPING_PED_MOVE_X, 0, NoButton},
    {KK_W, HID_MAPPING_PED_MOVE_Y, Negative, NoButton},
    {KK_S, HID_MAPPING_PED_MOVE_Y, 0, NoButton},
    {KK_F, HID_MAPPING_DROP_ITEM, 0, NoButton},
    {KK_ENTER, HID_MAPPING_DROP_ITEM, 0, NoButton},

    {KK_W, HID_MAPPING_ACCELERATE, 0, NoButton},
    {KK_S, HID_MAPPING_BRAKE, 0, NoButton},
    {KK_SPACE, HID_MAPPING_HANDBRAKE, 0, NoButton},
    {KK_A, HID_MAPPING_VEHICLE_STEER_X, Negative, NoButton},
    {KK_D, HID_MAPPING_VEHICLE_STEER_X, 0, NoButton},
    {KK_A, HID_MAPPING_VEHICLE_STEER_LEFT, 0, NoButton},
    {KK_D, HID_MAPPING_VEHICLE_STEER_RIGHT, 0, NoButton},
    {KK_H, HID_MAPPING_HORN, 0, NoButton},
    {KK_CAPSLOCK, HID_MAPPING_HORN, 0, NoButton},
    {KK_R, HID_MAPPING_RADIO_PREV_STATION, 0, NoButton},
    {KK_4, HID_MAPPING_RADIO_NEXT_STATION, 0, NoButton},
    {KK_Q, HID_MAPPING_VEHICLE_LOOK_LEFT, 0, NoButton},
    {KK_E, HID_MAPPING_VEHICLE_LOOK_RIGHT, 0, NoButton},
    {NoKey, HID_MAPPING_VEHICLE_LOOK_BACK, 0, MIDDLE_MOUSE_BUTTON},
    {KK_NP4, HID_MAPPING_TURRET_LEFT, 0, NoButton},
    {KK_NP6, HID_MAPPING_TURRET_RIGHT, 0, NoButton},
    {NoKey, HID_MAPPING_VEHICLE_BOMB, 0, LEFT_MOUSE_BUTTON},
    {KK_LEFTCONTROL, HID_MAPPING_NITRO, 0, NoButton},
    {KK_2, HID_MAPPING_MISSION_START_AND_CANCEL, 0, NoButton},
    {KK_PLUS, HID_MAPPING_MISSION_START_AND_CANCEL, 0, NoButton},
    {KK_2, HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE, 0, NoButton},
    {KK_PLUS, HID_MAPPING_MISSION_START_AND_CANCEL_VIGILANTE, 0, NoButton},
    {NoKey, HID_MAPPING_MAGNET, 0, LEFT_MOUSE_BUTTON},
    {NoKey, HID_MAPPING_DROP_CRANE, 0, LEFT_MOUSE_BUTTON},
    {NoKey, HID_MAPPING_GRAB, 0, LEFT_MOUSE_BUTTON},
    {NoKey, HID_MAPPING_STINGER, 0, LEFT_MOUSE_BUTTON},

    {KK_G, HID_MAPPING_GANG_RECRUIT, 0, NoButton},
    {KK_G, HID_MAPPING_GANG_FOLLOW, 0, NoButton},
    {KK_H, HID_MAPPING_GANG_IGNORE, 0, NoButton},
    {KK_H, HID_MAPPING_GANG_HOLD_POSITION, 0, NoButton},
    {KK_A, HID_MAPPING_TAKE_COVER_LEFT, 0, NoButton},
    {KK_D, HID_MAPPING_TAKE_COVER_RIGHT, 0, NoButton},
    {KK_R, HID_MAPPING_KISS, 0, NoButton},
    {KK_ARROWUP, HID_MAPPING_RHYTHM_UP, 0, NoButton},
    {KK_ARROWDOWN, HID_MAPPING_RHYTHM_DOWN, 0, NoButton},
    {KK_ARROWLEFT, HID_MAPPING_RHYTHM_LEFT, 0, NoButton},
    {KK_ARROWRIGHT, HID_MAPPING_RHYTHM_RIGHT, 0, NoButton},
    {KK_E, HID_MAPPING_GYM_ACTION, 0, NoButton},
    {KK_Z, HID_MAPPING_GYM_EASIER_LEVEL, 0, NoButton},
    {KK_C, HID_MAPPING_GYM_HARDER_LEVEL, 0, NoButton},
    {KK_W, HID_MAPPING_BLACK_JACK_SPLIT, 0, NoButton},
    {KK_D, HID_MAPPING_BLACK_JACK_DOUBLE, 0, NoButton},
    {KK_A, HID_MAPPING_BLACK_JACK_HIT, 0, NoButton},
    {KK_S, HID_MAPPING_BLACK_JACK_STAND, 0, NoButton},
    {KK_C, HID_MAPPING_PLACE_BET, 0, NoButton},
    {KK_Z, HID_MAPPING_REMOVE_BET, 0, NoButton},

    {KK_SPACE, HID_MAPPING_SKIP_CUTSCENE, 0, NoButton},
    {KK_ENTER, HID_MAPPING_SKIP_CUTSCENE, 0, NoButton},
    {NumpadEnter, HID_MAPPING_SKIP_CUTSCENE, 0, NoButton},
    // Kedai, bengkel mod, kasino: SPACE memilih dan membeli, kekunci keluar kenderaan kembali dan keluar (GTA SA PC)
    {KK_SPACE, HID_MAPPING_ACCEPT, 0, NoButton},
    {NumpadEnter, HID_MAPPING_ACCEPT, 0, NoButton},
    {KK_F, HID_MAPPING_CANCEL, 0, NoButton},
    {KK_ENTER, HID_MAPPING_CANCEL, 0, NoButton},
    {KK_ESCAPE, HID_MAPPING_CANCEL, 0, NoButton},
    {KK_W, HID_MAPPING_MENU_UP, 0, NoButton},
    {KK_ARROWUP, HID_MAPPING_MENU_UP, 0, NoButton},
    {KK_S, HID_MAPPING_MENU_DOWN, 0, NoButton},
    {KK_ARROWDOWN, HID_MAPPING_MENU_DOWN, 0, NoButton},
    {KK_A, HID_MAPPING_MENU_LEFT, 0, NoButton},
    {KK_ARROWLEFT, HID_MAPPING_MENU_LEFT, 0, NoButton},
    {KK_D, HID_MAPPING_MENU_RIGHT, 0, NoButton},
    {KK_ARROWRIGHT, HID_MAPPING_MENU_RIGHT, 0, NoButton},
    {KK_SPACE, HID_MAPPING_MENU_ACCEPT, 0, NoButton},
    {KK_ENTER, HID_MAPPING_MENU_ACCEPT, 0, NoButton},
    {NumpadEnter, HID_MAPPING_MENU_ACCEPT, 0, NoButton},
    {KK_ESCAPE, HID_MAPPING_MENU_BACK, 0, NoButton},
    {KK_BACKSPACE, HID_MAPPING_MENU_BACK, 0, NoButton},
    {NoKey, NoButton, 0, NoButton},
};
}  // namespace

// Belum ada kekunci yang ditekan: GTA masih menunjukkan butang skrin (platform/pc/cpp/os_mouse.inl menukarnya)
bool mc_pc_input_is_touch(void)
{
    return CHID::GetInputType() == HID_INPUT_TYPE_TOUCH;
}

bool mc_pc_in_menu(void)
{
    return gMobileMenu.IsActive();
}

// Penunjuk Windows disorok walau GTA sendiri melepaskannya: dalam SA-MP pemain yang server bekukan masih bermain, dan gamepad tak guna
// tetikus. Menu GTA memang perlukan penunjuk
bool mc_pc_hides_pointer(void)
{
    if (gMobileMenu.IsActive() || mc_pc_input_is_touch())
        return false;
    return mc_samp_on() || (CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD && !CPad::GetPad(0)->DisablePlayerControls);
}

const McPcKey *mc_pc_keys(void)
{
    return Keys;
}

const char *mc_pc_control_name(const char *control)
{
    return CHID::GetInputType() == HID_INPUT_TYPE_JOYPAD ? NULL : mc_pc_control_key(control);
}

// GTA mudah alih terlupa SPACE (lari, brek tangan), menukar \ dengan /, dan menjadikan NUM LOCK, SCROLL LOCK dan PAUSE bahagi papan angka.
// ENTER papan angka = senjata seterusnya, bukan naik kenderaan
int mc_pc_key(int code)
{
    switch (code)
    {
    case ' ': return KK_SPACE;
    case rsNUMPAD_ENTER: return NumpadEnter;
    case '\\': return KK_BACKSLASH;
    case '/': return KK_FORWARDSLASH;
    case rsNUMLOCK:
    case rsSCROLL_LOCK:
    case rsPAUSE_BREAK: return KK_MAX;
    default: return -1;
    }
}

void mc_pc_mouse_buttons(CMouseControllerState *supported)
{
    supported->m_bLeftButton = supported->m_bRightButton = supported->m_bMiddleButton = true;
    supported->m_bWheelMovedUp = supported->m_bWheelMovedDown = true;
}

void mc_pc_mouse_wheel(CMouseControllerState *state)
{
    state->m_fWheelMoved = LIB_PointerGetWheel(0);
    state->m_bWheelMovedUp = state->m_fWheelMoved > 0.0f;
    state->m_bWheelMovedDown = state->m_fWheelMoved < 0.0f;
}

// Butang skrin yang kod GTA baca terus. frames 1 = kod game; skrip misi guna 2, dan masih boleh membaca kayu gerak lewat papan kekunci
bool mc_pc_no_widget(int widget, int frames)
{
    switch (widget)
    {
    case CTouchInterface::WIDGET_PED_MOVE:
    case CTouchInterface::WIDGET_LOOK:
    case CTouchInterface::WIDGET_ENTER_CAR:
    case CTouchInterface::WIDGET_CRANE_UP:
    case CTouchInterface::WIDGET_CRANE_DOWN:
    case CTouchInterface::WIDGET_HELICOPTER_MAGNET_UP:
    case CTouchInterface::WIDGET_HELICOPTER_MAGNET_DOWN:
        return frames == 1;
    case CTouchInterface::WIDGET_SWAP_WEAPONS:
    case CTouchInterface::WIDGET_PURCHASE:
        return true;
    default:
        return false;
    }
}
