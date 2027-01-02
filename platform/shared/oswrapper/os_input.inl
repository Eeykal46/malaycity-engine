// C++, platform/shared/oswrapper/os_input.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Input SDL ke lapisan LIB_ GTA: papan kekunci, sentuhan (NV_EVENT_MULTITOUCH, format Java Android asal, jadi ANDMain +
// ANDPointing.cpp asal yang uruskan joystick, butang dan kamera) dan gamepad.

// Had jari serentak: AND_TouchEvent (ANDPointing.cpp) simpan dua titik, sama macam game Android
#define MC_FINGER_MAX 2

static SDL_GameController *Controllers[4];
#ifdef MC_PC_CONTROLS
static void PressInput(int input, bool down);
#endif

// Keyboard: papan kekunci Bluetooth / USB sahaja (papan kekunci skrin: mcui). Butang Back Android = ESC, macam peta kunci asal
// (ANDKeyboard.cpp: NV_KEYCODE_BACK -> KK_ESCAPE).

static OSKeyboardKey KeyFromScancode(SDL_Scancode code)
{
#ifdef MC_PC_CONTROLS
    if (code == SDL_SCANCODE_F11 || code == SDL_SCANCODE_F12)
        return KK_MAX;  // suis ujian Rockstar (CHID::CheckForInputChange): GTA terkunci dalam mod sentuhan
#endif
    if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F12)
        return (OSKeyboardKey)(KK_F1 + (code - SDL_SCANCODE_F1));
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9)
        return (OSKeyboardKey)(KK_1 + (code - SDL_SCANCODE_1));
    switch (code)
    {
#define KEY(sdl, kk) case SDL_SCANCODE_##sdl: return KK_##kk
    KEY(ESCAPE, ESCAPE); KEY(GRAVE, TILDE); KEY(0, 0); KEY(MINUS, MINUS); KEY(EQUALS, EQUALS);
    KEY(BACKSPACE, BACKSPACE); KEY(TAB, TAB); KEY(Q, Q); KEY(W, W); KEY(E, E); KEY(R, R); KEY(T, T); KEY(Y, Y);
    KEY(U, U); KEY(I, I); KEY(O, O); KEY(P, P); KEY(LEFTBRACKET, LEFTBRACKET); KEY(RIGHTBRACKET, RIGHTBRACKET);
    KEY(BACKSLASH, BACKSLASH); KEY(CAPSLOCK, CAPSLOCK); KEY(A, A); KEY(S, S); KEY(D, D); KEY(F, F); KEY(G, G);
    KEY(H, H); KEY(J, J); KEY(K, K); KEY(L, L); KEY(SEMICOLON, SEMICOLON); KEY(APOSTROPHE, APOSTROPHE);
    KEY(RETURN, ENTER); KEY(LSHIFT, LEFTSHIFT); KEY(Z, Z); KEY(X, X); KEY(C, C); KEY(V, V); KEY(B, B); KEY(N, N);
    KEY(M, M); KEY(COMMA, COMMA); KEY(PERIOD, PERIOD); KEY(SLASH, FORWARDSLASH); KEY(RSHIFT, RIGHTSHIFT);
    KEY(LCTRL, LEFTCONTROL); KEY(LALT, LEFTALT); KEY(SPACE, SPACE); KEY(RALT, RIGHTALT); KEY(RCTRL, RIGHTCONTROL);
    KEY(PRINTSCREEN, PRINTSCREEN); KEY(PAUSE, PAUSE); KEY(INSERT, INSERT); KEY(DELETE, DELETE); KEY(HOME, HOME);
    KEY(END, END); KEY(PAGEUP, PAGEUP); KEY(PAGEDOWN, PAGEDOWN); KEY(UP, ARROWUP); KEY(DOWN, ARROWDOWN);
    KEY(LEFT, ARROWLEFT); KEY(RIGHT, ARROWRIGHT); KEY(KP_DIVIDE, NPDIVIDE); KEY(KP_MULTIPLY, NPMULTIPLY);
    KEY(KP_MINUS, NPMINUS); KEY(KP_7, NP7); KEY(KP_8, NP8); KEY(KP_9, NP9); KEY(KP_PLUS, PLUS); KEY(KP_4, NP4);
    KEY(KP_5, NP5); KEY(KP_6, NP6); KEY(KP_1, NP1); KEY(KP_2, NP2); KEY(KP_3, NP3); KEY(KP_0, NP0);
    KEY(KP_PERIOD, NPPERIOD); KEY(AC_BACK, ESCAPE);
#ifdef MC_PC_CONTROLS
    KEY(KP_ENTER, AT);  // kekunci sendiri: senjata seterusnya, bukan naik kenderaan (source/controls/pc_keys.cpp)
#else
    KEY(KP_ENTER, ENTER);
#endif
#undef KEY
    default:
        return KK_MAX;
    }
}

static bool KeyHeld[KK_MAX];  // tekan yang sudah dihantar ke game

static void SendGameKey(SDL_Scancode code, SDL_Keycode letter, bool down)
{
    OS_KeyboardEventInfo info;
    info.key = KeyFromScancode(code);
    if (info.key == KK_MAX)
        return;
    // panel mcui terbuka (chat, dialog, ...): huruf yang ditaip bukan arahan game. Lepas tanpa tekan pun tak dihantar: GTA kira lepas
    // sebagai "butang ditekan"
    if (down ? mc_samp_panel_open() != 0 : !KeyHeld[info.key])
        return;
    KeyHeld[info.key] = down;
    static bool logged;
    if (!logged && info.key != KK_ESCAPE)
    {
        logged = true;
        mc_log("keyboard: a key other than Back was pressed, the game uses keyboard controls until the screen is touched");
    }
    info.keyChar = letter < 128 ? letter : 0;
    LIB_InputEvent(down ? OSET_KeyboardDown : OSET_KeyboardUp, &info);
}

// Untuk sistem di atas SA-MP: halaman web server yang mendengar kekunci
static void ReportKey(const SDL_KeyboardEvent &key)
{
    static const struct
    {
        int mod, held;
    } all[] = {{KMOD_SHIFT, MC_HELD_SHIFT}, {KMOD_CTRL, MC_HELD_CONTROL}, {KMOD_ALT, MC_HELD_ALT},
               {KMOD_GUI, MC_HELD_META},    {KMOD_CAPS, MC_HELD_CAPS},    {KMOD_NUM, MC_HELD_NUM}};
#ifdef MC_PC_CONTROLS
    if (key.state == SDL_PRESSED && mc_pc_ui_typing())
        return;
#endif
    int held = 0;
    for (const auto &m : all)
        if (key.keysym.mod & m.mod)
            held |= m.held;
    const SDL_Keycode letter = key.keysym.sym & SDLK_SCANCODE_MASK ? 0 : key.keysym.sym;
    mc_samp_keyboard(key.keysym.scancode, letter, held, key.state == SDL_PRESSED, key.repeat);
}

static void SendKey(const SDL_KeyboardEvent &key)
{
    ReportKey(key);
    if (key.repeat)
        return;
#ifdef MC_PC_CONTROLS
    PressInput(key.keysym.scancode, key.state == SDL_PRESSED);  // os_mouse.inl: kekunci boleh ditukar pemain
#else
    SendGameKey(key.keysym.scancode, key.keysym.sym, key.state == SDL_PRESSED);
#endif
}

// Panel terbuka semasa kekunci sedang ditekan: lepasnya pergi ke panel (Android: view lain yang dapat fokus), jadi game nampak ia ditekan
// selama-lamanya. SDL sendiri yang melepaskannya, supaya tekan seterusnya tak dikira ulangan.
static void ReleaseKeys()
{
    if (!mc_samp_panel_open())
        return;
    for (bool held : KeyHeld)
    {
        if (held)
        {
            SDL_ResetKeyboard();
            return;
        }
    }
}

#ifndef MC_MOUSE
// Satu huruf pada papan kekunci (Bluetooth, emulator PC) menukar GTA ke mod papan kekunci + tetikus: CPad::UpdatePads mengira pandangan
// dari jarak penunjuk 0 ke tengah skrin, sebab di PC tetikus sentiasa dipulangkan ke tengah. Telefon tiada tetikus, jadi kamera berpusing
// tanpa henti. Bacaan pertama selepas "kunci" (= UpdatePads) dapat tepat di tengah; jari tetap menggerakkan kamera (WIDGET_LOOK).
static bool LookAsked;

void OS_PointerLock(bool lock)
{
    LookAsked = lock;
}

int LIB_PointerGetCoordinates(int device, int *x, int *y, float *force)
{
    const int found = PointerCoordinates(device, x, y, force);
    if (LookAsked && device == 0)
    {
        LookAsked = false;
        *x = RsGlobal.screenWidth / 2;
        *y = RsGlobal.screenHeight / 2;
    }
    return found;
}
#endif

void OS_KeyboardRequest(int show)
{
    mc_log("game requested the on-screen keyboard (%d): not supported yet", show);
}

bool OS_KeyboardIsSoftVisible()
{
    return false;
}

void AND_KeyboardInitialize()
{
}

void AND_KeyboardEvent(bool pressed, int keyCode, int metaState, bool forceHandle)
{
}

// Sentuhan: dua slot tetap (Points[0] dan [1] ANDPointing). Setiap acara jari jadi satu NV_EVENT_MULTITOUCH dengan
// tindakan dan kedudukan kedua-dua slot, macam Java Android hantar. Slot yang tak ditekan kekal dengan kedudukan
// terakhirnya, bukan (0,0): ProcessEvents anggap (0,0) di slot kedua sebagai "jari kedua diangkat" dan boleh tukar
// slot kalau jari pertama dekat situ.

struct Finger
{
    SDL_FingerID id;
    bool down;
    int x, y;
};

static Finger Fingers[MC_FINGER_MAX];

static int ToPixel(float normal, int size)
{
    int pixel = (int)(normal * size);
    return SDL_clamp(pixel, 0, size - 1);
}

static bool TouchEvent(Uint32 type, const SDL_TouchFingerEvent &finger, NVEvent *ev)
{
    int slot = -1;
    for (int i = 0; i < MC_FINGER_MAX; i++)
    {
        if (Fingers[i].down && Fingers[i].id == finger.fingerId)
            slot = i;
    }
    if (type == SDL_FINGERDOWN)
    {
        if (slot >= 0)
            return false;
        for (int i = 0; i < MC_FINGER_MAX && slot < 0; i++)
        {
            if (!Fingers[i].down)
                slot = i;
        }
        if (slot < 0)
            return false;  // jari ketiga: diabaikan, macam game Android
        Fingers[slot].id = finger.fingerId;
        Fingers[slot].down = true;
    }
    else if (slot < 0)
        return false;

    Fingers[slot].x = ToPixel(finger.x, windowSize[0]);
    Fingers[slot].y = ToPixel(finger.y, windowSize[1]);
    if (Fingers[slot].x == 0 && Fingers[slot].y == 0)
        Fingers[slot].x = 1;  // (0,0) bermaksud "tiada jari" kepada ProcessEvents

    int action[MC_FINGER_MAX];
    for (int i = 0; i < MC_FINGER_MAX; i++)
        action[i] = Fingers[i].down ? NV_MULTITOUCH_MOVE : NV_MULTITOUCH_UP;
    if (type == SDL_FINGERDOWN)
        action[slot] = NV_MULTITOUCH_DOWN;
    else if (type == SDL_FINGERUP)
    {
        action[slot] = NV_MULTITOUCH_UP;
        Fingers[slot].down = false;
    }

    SDL_AtomicIncRef(&TouchEvents);
    ev->m_type = NV_EVENT_MULTITOUCH;
    ev->m_data.m_multi.m_action = (NVMultiTouchEventType)(action[0] | action[1] << NV_MULTITOUCH_POINTER_SHIFT);
    ev->m_data.m_multi.m_x1 = Fingers[0].x;
    ev->m_data.m_multi.m_y1 = Fingers[0].y;
    ev->m_data.m_multi.m_x2 = Fingers[1].x;
    ev->m_data.m_multi.m_y2 = Fingers[1].y;
    return true;
}

// Gamepad (iOS: GameController.framework, Android: InputDevice; Xbox, PlayStation, ...), dalam susunan kelas CHIDJoystick: butang A B X Y
// start back L1 R1 atas bawah kiri kanan L3 R3, dan paksi kiri x, kiri y, kanan x, kanan y, picu kiri, picu kanan

static void OpenControllers()
{
    for (int i = 0; i < 4; i++)
    {
        if (Controllers[i] && !SDL_GameControllerGetAttached(Controllers[i]))
        {
            mc_log("gamepad %d unplugged", i);
            SDL_GameControllerClose(Controllers[i]);
            Controllers[i] = NULL;
        }
    }
    for (int joystick = 0; joystick < SDL_NumJoysticks(); joystick++)
    {
        if (!SDL_IsGameController(joystick))
            continue;
        SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(joystick);
        int slot = -1;
        for (int i = 3; i >= 0; i--)
        {
            if (Controllers[i] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(Controllers[i])) == id)
            {
                slot = -2;
                break;
            }
            if (!Controllers[i])
                slot = i;
        }
        if (slot >= 0)
        {
            Controllers[slot] = SDL_GameControllerOpen(joystick);
            mc_log("gamepad %d: %s", slot, Controllers[slot] ? SDL_GameControllerName(Controllers[slot]) : SDL_GetError());
        }
    }
}

int WarGamepad_GetGamepadType(int padId)
{
    return Controllers[padId] ? OSGT_Xbox360 : -1;
}

int WarGamepad_GetGamepadButtons(int padId)
{
    static const SDL_GameControllerButton buttons[] = {
        SDL_CONTROLLER_BUTTON_A,          SDL_CONTROLLER_BUTTON_B,           SDL_CONTROLLER_BUTTON_X,
        SDL_CONTROLLER_BUTTON_Y,          SDL_CONTROLLER_BUTTON_START,       SDL_CONTROLLER_BUTTON_BACK,
        SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SDL_CONTROLLER_BUTTON_DPAD_UP,
        SDL_CONTROLLER_BUTTON_DPAD_DOWN,  SDL_CONTROLLER_BUTTON_DPAD_LEFT,   SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
        SDL_CONTROLLER_BUTTON_LEFTSTICK,  SDL_CONTROLLER_BUTTON_RIGHTSTICK,
    };
    int mask = 0;
    if (Controllers[padId])
    {
        for (int i = 0; i < 14; i++)
        {
            if (SDL_GameControllerGetButton(Controllers[padId], buttons[i]))
                mask |= 1 << i;
        }
    }
    return mask;
}

float WarGamepad_GetGamepadAxis(int padId, int axisID)
{
    static const SDL_GameControllerAxis axes[] = {
        SDL_CONTROLLER_AXIS_LEFTX,       SDL_CONTROLLER_AXIS_LEFTY,        SDL_CONTROLLER_AXIS_RIGHTX,
        SDL_CONTROLLER_AXIS_RIGHTY,      SDL_CONTROLLER_AXIS_TRIGGERLEFT,  SDL_CONTROLLER_AXIS_TRIGGERRIGHT,
    };
    if (!Controllers[padId] || axisID < 0 || axisID >= 6)
        return 0.0f;
    return SDL_GameControllerGetAxis(Controllers[padId], axes[axisID]) / 32767.0f;
}

void WarGamepad_GetGamepadTrack(int padId, int trackId, int *x, int *y)
{
    *x = *y = 0;
}
