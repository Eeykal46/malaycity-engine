// C++, tools/gta_harness/keyboard_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Papan kekunci Bluetooth, iPad dengan papan kekunci dan emulator Android di PC: platform/shared/oswrapper/os_input.inl SEBENAR + LIBInput,
// CHID, CPad dan CTouchInterface GTA sebenar. Dijumpai dalam emulator (27 Dis 2026): satu huruf menukar GTA ke mod papan kekunci, kamera
// berpusing tanpa henti dan semua butang sentuh hilang sampai dua jari menyentuh serentak; huruf yang ditaip dalam chat ikut menggerakkan
// pemain; kekunci yang dilepas selepas panel terbuka tersangkut.
#define protected public
#define private public
#include "tools/gta_harness/harness.h"

#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/FrontEnd/HID.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/Renderer/sprite2d.h"
#include "Code/skeleton/skeleton.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_event/nv_event.h"

#include <SDL.h>

#include "mc_samp.h"

#include <cmath>

// ---- pembungkus: susunan yang sama dengan os_wrapper.inl
int windowSize[2] = {2532, 1170};
static SDL_atomic_t TouchEvents;
extern "C" void mc_log(const char *, ...)
{
}
double OS_TimeAccurate()
{
    return CTimer::m_snTimeInMilliseconds / 1000.0;
}
unsigned int OS_ScreenGetWidth()
{
    return windowSize[0];
}
unsigned int OS_ScreenGetHeight()
{
    return windowSize[1];
}
#define OS_PointerLock UnusedPointerLock
#include "OSWrapper/OS_AND/ANDPointing.cpp"
#undef OS_PointerLock
#define LIB_PointerGetCoordinates PointerCoordinates
#include "OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#undef LIB_PointerGetCoordinates
#include "platform/shared/oswrapper/os_input.inl"

extern "C" int SDL_AtomicAdd(SDL_atomic_t *a, int v)
{
    const int before = a->value;
    a->value += v;
    return before;
}
void OS_ApplicationEvent(OSEventType, void *)
{
}
void CSprite2d::SetTexture(char *)  // tiada gambar di sini
{
    mpTexture = NULL;
}
void CSprite2d::SetTexture(char *, char *)
{
    mpTexture = NULL;
}

static bool Panel;  // panel mcui terbuka
extern "C" int mc_samp_panel_open(void)
{
    return Panel;
}

// ---- papan kekunci palsu: SDL ingat kekunci yang ditekan
static bool Down[SDL_NUM_SCANCODES];
static void key(SDL_Scancode code, bool down)
{
    if (Down[code] == down)
        return;  // SDL tak hantar keadaan yang sama dua kali
    Down[code] = down;
    SDL_KeyboardEvent e = {};
    e.state = down ? SDL_PRESSED : SDL_RELEASED;
    e.keysym.scancode = code;
    e.keysym.sym = 'a';
    SendKey(e);
}
extern "C" void SDL_ResetKeyboard(void)
{
    for (int i = 0; i < SDL_NUM_SCANCODES; i++)
        if (Down[i])
            key((SDL_Scancode)i, false);
}

static int Checks, Failures;
static void check(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Checks++;
    Failures += !ok;
}

static float MouseMoved;  // jumlah gerakan "tetikus" yang kamera nampak
static void frame()
{
    CTimer::m_snTimeInMilliseconds += 16;
    ReleaseKeys();
    LIB_InputUpdate(0);
    CHID::CheckForInputChange();
    CPad::UpdatePads();
    const RwV2d moved = CPad::GetPad(0)->GetAmountMouseMoved();
    MouseMoved += fabsf(moved.x) + fabsf(moved.y);
}
static void frames(int n)
{
    while (n-- > 0)
        frame();
}
static bool game_holds(OSKeyboardKey k)
{
    const OSPointerState s = LIB_KeyboardState(k);
    return s == OSPS_ButtonPressed || s == OSPS_ButtonDown;
}
static void finger(int n, bool down, int x = 1800, int y = 500)
{
    AND_TouchEvent(down ? 2 : 1, n, x, y);
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    RsGlobal.screenWidth = windowSize[0], RsGlobal.screenHeight = windowSize[1];
    CTouchInterface::m_nMaxTouches = 2;
    CPad::GetPad(0)->Clear(true, true);
    CPad::GetPad(0)->DisablePlayerControls = 0;

    finger(0, true), frames(3), finger(0, false), frames(3);
    check(CHID::GetInputType() == HID_INPUT_TYPE_TOUCH, "starts with touch controls");

    key(SDL_SCANCODE_W, true), frames(5);
    check(CHID::GetInputType() == HID_INPUT_TYPE_KEYBOARD, "a letter on a Bluetooth keyboard: keyboard controls");
    check(game_holds(KK_W), "W is held in the game");
    key(SDL_SCANCODE_W, false), frames(200);
    check(!game_holds(KK_W), "W is released");
    check(MouseMoved == 0.0f, "the camera does not turn by itself");
    if (MouseMoved)
        printf("     moved %.0f\n", MouseMoved);

    finger(0, true), frames(2);
    check(CHID::GetInputType() == HID_INPUT_TYPE_TOUCH, "one finger brings the touch buttons back");
    finger(0, false), frames(2);

    // chat dibuka semasa W ditekan; lepasnya pergi ke panel
    key(SDL_SCANCODE_W, true), frames(3);
    Panel = true;
    frames(3);
    check(!game_holds(KK_W), "a key held while the chat opens is released");
    Down[SDL_SCANCODE_W] = false;
    key(SDL_SCANCODE_S, true), frames(2);
    check(!game_holds(KK_S), "typing in the chat does not move the player");
    Panel = false;  // ENTER / S dilepas selepas panel ditutup
    key(SDL_SCANCODE_S, false), frame();
    check(LIB_KeyboardState(KK_S) == OSPS_ButtonUp, "its release after the chat closed is not a button press");
    frames(2);
    key(SDL_SCANCODE_W, true), frames(2);
    check(game_holds(KK_W), "W works again after the chat");
    key(SDL_SCANCODE_W, false), frames(2);

    // Back Android = ESC: tak pernah menukar ke mod papan kekunci
    finger(0, true), frames(2), finger(0, false), frames(2);
    key(SDL_SCANCODE_AC_BACK, true), frame();
    check(LIB_KeyboardState(KK_ESCAPE) == OSPS_ButtonPressed, "the Android Back button is ESC in the game");
    key(SDL_SCANCODE_AC_BACK, false), frames(2);
    check(CHID::GetInputType() == HID_INPUT_TYPE_TOUCH, "Back keeps the touch controls");

    printf("keyboard_check: %d of %d checks failed\n", Failures, Checks);
    return Failures != 0;
}
