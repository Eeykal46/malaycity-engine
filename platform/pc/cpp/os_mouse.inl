// C++, platform/pc/cpp/os_mouse.inl, Windows (PC). Sebahagian daripada unity build OS wrapper (platform/shared/oswrapper/os_wrapper.inl,
// makro MC_MOUSE), ganti ANDPointing.cpp (sentuhan) asal.
// Asal: port/linux/platform/SDL.cpp + Input.cpp (Almamu, GPL-3). Satu tetikus, dilapor sebagai tetikus, supaya game pakai susun atur papan
// kekunci + tetikus PC miliknya sendiri (CHIDKeyboardPC). Semua dalam thread utama: gelung acara dan CPad::UpdatePads.
#include "OSWrapper/OS_BASE/OS/OSPointer.h"

bool lockPointer;
bool resetPointer;

static int MouseX, MouseY;
static bool PointerLocked;         // game sedang guna tetikus untuk kamera
static int LookMoveX, LookMoveY;   // gerakan tetikus sejak CPad bertanya kali terakhir
static Uint32 MouseHeld;           // butang (SDL_BUTTON) yang tekannya sudah dihantar ke game

static void SendMouseMove(int x, int y)
{
    OS_PointerMoveEventInfo info;
    info.deviceId = 0;
    info.lastX = MouseX;
    info.lastY = MouseY;
    info.x = MouseX = x;
    info.y = MouseY = y;
    info.time = OS_TimeAccurate();
    info.force = 0.0f;
    LIB_InputEvent(OSET_PointerMove, &info);
}

static void SendMouseButton(int button, bool down)
{
    OS_PointerButtonEventInfo info;
    info.deviceId = 0;
    switch (button)  // susunan MouseButtons game: kiri, kanan, tengah
    {
    case SDL_BUTTON_LEFT: info.buttonId = 0; break;
    case SDL_BUTTON_RIGHT: info.buttonId = 1; break;
    case SDL_BUTTON_MIDDLE: info.buttonId = 2; break;
    default: return;
    }
    if (down)
        MouseHeld |= SDL_BUTTON(button);
    else if (MouseHeld & SDL_BUTTON(button))
        MouseHeld &= ~SDL_BUTTON(button);
    else
        return;  // tekannya tak pernah dihantar: GTA kira lepas sebagai "butang ditekan"
    info.x = MouseX;
    info.y = MouseY;
    info.time = OS_TimeAccurate();
    info.force = 0.0f;
    info.state = down ? OSPS_ButtonPressed : OSPS_ButtonReleased;
    LIB_InputEvent(OSET_PointerButton, &info);
}

static void MouseEvent(const SDL_Event &event)
{
    // panel mcui terbuka (chat, dialog, ...): tetikus milik panel. Lepas tetap dihantar, kalau tidak game nampak butang ditekan selamanya
    const bool panel = mc_samp_panel_open() != 0;
    switch (event.type)
    {
    case SDL_MOUSEMOTION:
        if (panel)
            break;
        if (SDL_GetRelativeMouseMode())
        {
            LookMoveX += event.motion.xrel;
            LookMoveY += event.motion.yrel;
        }
        else
            SendMouseMove(event.motion.x, event.motion.y);
        break;
    case SDL_MOUSEBUTTONDOWN:
        if (!panel)
            SendMouseButton(event.button.button, true);
        break;
    case SDL_MOUSEBUTTONUP:
        SendMouseButton(event.button.button, false);
        break;
    case SDL_MOUSEWHEEL:
        if (!panel)
        {
            OS_PointerWheelInfo info;
            info.deviceId = 0;
            info.time = OS_TimeAccurate();
            info.fWheelDelta = event.wheel.y;
            LIB_InputEvent(OSET_PointerWheel, &info);
        }
        break;
    }
}

// CPad::UpdatePads panggil ni setiap frame, sejurus sebelum ia mengira jarak penunjuk ke tengah skrin sebagai gerakan tetikus: bila
// dikunci, beritahu apa yang bergerak sejak panggilan lepas, dikira dari tengah.
void OS_PointerLock(bool lock)
{
    PointerLocked = lock;
    if (!lock)
        return;
    const int x = LookMoveX, y = LookMoveY;
    LookMoveX = LookMoveY = 0;
    SendMouseMove(OS_ScreenGetWidth() / 2 + x, OS_ScreenGetHeight() / 2 + y);
}

int OS_PointerGetNumber()
{
    return 1;
}

OSPointingDevice OS_PointerGetType(int deviceIndex)
{
    return deviceIndex == 0 ? OSPD_Mouse : OSPD_Invalid;
}

void AND_TouchInitialize()
{
}

void AND_TouchEvent(int, int, int, int)  // skrin sentuh PC: SDL tukar jari jadi tetikus (SDL_pc.cpp)
{
}

bool mc_pc_input_is_touch();  // mc_pc_game.cpp

// Sekali setiap gelung acara. Tiada skrin sentuh: selagi game dalam mod sentuhan (masa mula, atau gamepad dicabut), tekan satu kekunci
// yang tiada kerja, dan CHID::CheckForInputChange terima itu sebagai papan kekunci PC sedang dipakai. Kursor disorok dan dikunci dalam
// tetingkap bila game guna tetikus untuk kamera.
static void UpdateInputMode()
{
    static bool down;
    if (down || mc_pc_input_is_touch())
    {
        down = !down;
        OS_KeyboardEventInfo info;
        info.key = KK_PAUSE;
        info.keyChar = 0;
        LIB_InputEvent(down ? OSET_KeyboardDown : OSET_KeyboardUp, &info);
    }

    static bool look;
    const bool focus = Window && (SDL_GetWindowFlags(Window) & SDL_WINDOW_INPUT_FOCUS);
    const bool wanted = PointerLocked && focus && !mc_samp_panel_open();
    if (wanted != look)
    {
        look = wanted;
        SDL_SetRelativeMouseMode(look ? SDL_TRUE : SDL_FALSE);
        LookMoveX = LookMoveY = 0;
    }
    if (!focus && MouseHeld)  // ALT+TAB sambil menembak: lepasnya pergi ke tetingkap lain
    {
        SendMouseButton(SDL_BUTTON_LEFT, false);
        SendMouseButton(SDL_BUTTON_RIGHT, false);
        SendMouseButton(SDL_BUTTON_MIDDLE, false);
    }
}
