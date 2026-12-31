// C++, platform/pc/cpp/os_mouse.inl, Windows (PC). Sebahagian daripada unity build OS wrapper (platform/shared/oswrapper/os_wrapper.inl,
// makro MC_MOUSE), ganti ANDPointing.cpp (sentuhan) asal.
// Asal: port/linux/platform/SDL.cpp + Input.cpp (Almamu, GPL-3). Satu tetikus, dilapor sebagai tetikus, supaya game pakai susun atur papan
// kekunci + tetikus PC miliknya sendiri (CHIDKeyboardPC). Semua dalam thread utama: gelung acara dan CPad::UpdatePads.
#include "OSWrapper/OS_BASE/OS/OSPointer.h"

bool lockPointer;
bool resetPointer;

static int MouseX, MouseY;
static bool GameLooks;             // GTA sendiri mahu tetikus untuk kamera (pemain boleh bergerak)
static bool PointerLocked;         // kursor disorok, gerakan tetikus = pandangan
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

// source/controls/pc_keys.cpp
bool mc_pc_in_menu(void);
bool mc_pc_input_is_touch(void);
bool mc_pc_hides_pointer(void);

// Satu kekunci (SDL_Scancode) atau butang tetikus (MC_PC_MOUSE + butang SDL) ditekan atau dilepaskan: jadi kekunci asal yang kerjanya pemain
// pilih (key_bindings.h). Menu GTA sentiasa ikut kekunci asal. Lepas ikut tekannya, walaupun menu dibuka di antaranya
static void PressInput(int input, bool down)
{
    static short meanings[SDL_NUM_SCANCODES + 8];  // yang sedang ditekan
    short &held = meanings[input < MC_PC_MOUSE ? input : SDL_NUM_SCANCODES + SDL_min(input - MC_PC_MOUSE, 7)];
    if (down)
        held = (short)(mc_pc_in_menu() ? input : mc_pc_key_meaning(input));
    const int meaning = held ? held : input;
    if (!down)
        held = 0;
    if (mc_pc_ui_key(input, meaning, down))
        return;
    if (meaning < MC_PC_MOUSE)
        SendGameKey((SDL_Scancode)meaning, SDL_GetKeyFromScancode((SDL_Scancode)meaning), down);
    else if (!down || !mc_samp_panel_open())  // lepas sentiasa dihantar, kalau tidak game nampak butang ditekan selamanya
        SendMouseButton(meaning - MC_PC_MOUSE, down);
}

static Uint32 ButtonsDown;  // butang tetikus sebenar yang tekannya sudah melalui PressInput

static void PressButton(int button, bool down)
{
    if (!down && !(ButtonsDown & SDL_BUTTON(button)))
        return;
    ButtonsDown = down ? ButtonsDown | SDL_BUTTON(button) : ButtonsDown & ~SDL_BUTTON(button);
    PressInput(MC_PC_MOUSE + button, down);
}

static void MouseEvent(const SDL_Event &event)
{
    if (mc_pc_ui_mouse(&event))
    {
        if (event.type == SDL_MOUSEMOTION)
            mc_samp_pointer(-1, -1, 0);
        return;
    }
    // Penunjuk nampak di luar halaman: ia memilih dan menyeret objek (editor objek), bukan menembak
    const bool pointer = !SDL_GetRelativeMouseMode() && mc_pc_ui_pointer(GameLooks);
    static bool dragging;
    if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT)
    {
        if (dragging)
            mc_samp_pointer(event.button.x, event.button.y, 0);
        dragging = false;
    }
    else if (pointer && (event.type == SDL_MOUSEMOTION || (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)))
    {
        dragging = dragging || event.type == SDL_MOUSEBUTTONDOWN;
        event.type == SDL_MOUSEMOTION ? mc_samp_pointer(event.motion.x, event.motion.y, dragging)
                                      : mc_samp_pointer(event.button.x, event.button.y, 1);
    }
    // panel mcui terbuka (chat, dialog, ...): tetikus milik panel
    const bool panel = pointer || mc_samp_panel_open();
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
            PressButton(event.button.button, true);
        break;
    case SDL_MOUSEBUTTONUP:
        PressButton(event.button.button, false);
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

// CPad::UpdatePads, setiap frame: lock = game guna tetikus untuk kamera
void OS_PointerLock(bool lock)
{
    GameLooks = lock;
    PointerLocked = lock || mc_pc_hides_pointer();
}

// Pintu CPad::UpdatePads: gerakan tetikus sampai saat ni. Cara asal (kedudukan penunjuk ditolak tengah skrin) lewat satu frame
void mc_pc_mouse_moved(float *x, float *y)
{
    *x = (float)LookMoveX;
    *y = (float)LookMoveY;
    LookMoveX = LookMoveY = 0;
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

// Sekali setiap gelung acara. Tiada skrin sentuh: selagi game dalam mod sentuhan (masa mula, atau gamepad dicabut), tekan satu kekunci
// yang tiada kerja, dan CHID::CheckForInputChange terima itu sebagai papan kekunci PC sedang dipakai. Kursor disorok dan dikunci dalam
// tetingkap bila game guna tetikus untuk kamera.
static void SendKeyState(OSKeyboardKey key, bool down)
{
    OS_KeyboardEventInfo info;
    info.key = key;
    info.keyChar = 0;
    LIB_InputEvent(down ? OSET_KeyboardDown : OSET_KeyboardUp, &info);
}

static void UpdateInputMode()
{
    mc_pc_ui_frame();

    static bool down;
    if (down || mc_pc_input_is_touch())
    {
        down = !down;
        SendKeyState(KK_PAUSE, down);
    }

    // ESC ditanya kepada halaman UI dulu (mc_pc_ui_key); yang tak dipakainya sampai ke GTA di sini, ditekan selama satu ketukan
    static Uint32 escape;
    if (escape && SDL_TICKS_PASSED(SDL_GetTicks(), escape))
    {
        escape = 0;
        SendKeyState(KK_ESCAPE, false);
    }
    if (mc_pc_ui_escape() && !escape)
    {
        escape = SDL_GetTicks() + 80;
        SendKeyState(KK_ESCAPE, true);
    }

    static bool look;
    const bool focus = Window && (SDL_GetWindowFlags(Window) & SDL_WINDOW_INPUT_FOCUS);
    mc_pc_shortcuts(focus);
    const bool wanted = PointerLocked && focus && !mc_samp_panel_open() && !mc_pc_ui_pointer(GameLooks);
    if (wanted != look)
    {
        look = wanted;
        SDL_SetRelativeMouseMode(look ? SDL_TRUE : SDL_FALSE);
        LookMoveX = LookMoveY = 0;
        if (look)
            mc_samp_pointer(-1, -1, 0);
    }
    if (!focus)  // ALT+TAB sambil menembak: lepasnya pergi ke tetingkap lain
        for (int button = SDL_BUTTON_LEFT; ButtonsDown; ++button)
            PressButton(button, false);
}
