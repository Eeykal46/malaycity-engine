// C++, platform/ios/platform/SDL_ios.cpp, iOS arm64. Sebahagian daripada OSWrapperIOS.cpp (unity build).
// Asal: port/linux/platform/SDL.cpp (Almamu, GPL-3). Apa yang nv_event, nv_util, nv_apk_file, nv_thread, war_gamepad
// dan war_media buat di Android, atas SDL2 (UIKit) dan sistem fail iOS.
// Beza dengan port Linux:
// - sentuhan: SDL_FINGER* jadi NV_EVENT_MULTITOUCH (format Java Android asal), jadi ANDMain + ANDPointing.cpp asal
//   yang uruskan joystick, butang dan kamera; tiada tetikus, dan game kekal dalam mod sentuh
// - kitar hayat: thread GL diparkir sebelum app ke latar belakang (iOS bunuh app yang guna GL di latar belakang)
// - launcher dulu (platform/ios/launcher, macam LauncherActivity Android): muat turun data, MAIN, baru enjin mula
// - fail, macam Android: fail APK GTA dalam MalayCity.app/assets/, data lain fail lepas yang launcher muat turun ke
//   Documents/ (tiada OBB), dan fail user (simpanan, tetapan) dalam folder yang sama; semua nampak dalam app Files
//   kecuali fail APK
// - thread game dapat stack sekurang-kurangnya 1 MiB macam Android (lalai Darwin cuma 512 KiB)
// - log ke Documents/log.txt (5 run lepas: log_previous.txt, log_previous_2.txt ... _5): launcher, data yang dijumpai, setiap fail yang game
//   buka (sekali setiap fail), GL, thread, FPS + memori + bunyi setiap 5 s, kitar hayat, gamepad, crash
// - bunyi: OpenAL Soft 1.15.1 game (sama dengan Android) + backend SDL, platform/shared/openal
#include <SDL.h>
#include <SDL_syswm.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <sys/stat.h>

#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_apk_file/nv_apk_file.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_thread/nv_thread.h"
#include "mc_audio.h"
#include "mc_cache.h"
#include "mc_ios_file.h"
#include "mc_ios_launcher.h"
#include "mc_ios_system.h"
#include "mc_ios_ui.h"
#include "mc_samp.h"

// Had jari serentak: AND_TouchEvent (ANDPointing.cpp) simpan dua titik, sama macam game Android
#define MC_FINGER_MAX 2
// Stack thread game paling kecil: lalai pthread bionic Android ~1 MiB, Darwin 512 KiB
#define MC_STACK_THREAD_MIN (1024 * 1024)
// Masa paling lama tunggu thread GL lepaskan konteks sebelum app ke latar belakang
#define MC_PARK_GL_MS 2000

bool DoInitGraphics = true;
char StorageRootBuffer[512];
char StorageBaseRootBuffer[512];

// Folder data launcher (<rumah>/Documents/), dengan '/' di hujung: fail lepas yang dimuat turun ikut manifest.json
static char DataPath[512];
// <MalayCity.app>/assets/, dengan '/' di hujung: fail APK GTA yang dibundle
static char AppAssetPath[512];

static SDL_Window *Window;
static SDL_GLContext Context;
// Framebuffer + renderbuffer warna paparan SDL (UIKit, CAEAGLLayer). Di iOS skrin BUKAN framebuffer 0: SDL cipta FBO
// sendiri, dan renderbuffer warna dia MESTI terikat bila SDL_GL_SwapWindow dipanggil (presentRenderbuffer, lihat
// SDL_syswm.h "colorbuffer"). Game Android (RQES2Texture.cpp RQ_Command_rqTargetCreate) ikat renderbuffer render
// target dan tak pulangkan, sebab di Android EGL tak kisah. Tanpa ikat semula: iOS present renderbuffer yang salah,
// GL_INVALID_OPERATION (0x502) setiap frame dan skrin hitam walaupun game jalan 60 FPS (uji iPhone 8 Dis 2026).
static GLuint ViewFramebuffer, ViewColorbuffer;
static SDL_GameController *Controllers[4];

// Window

// Kadar paparan (S20, had FPS). Skrin iPhone Pro 120 Hz (Info.plist CADisableMinimumFrameDurationOnPhone), yang lain 60 Hz.
// DisplayInterval: minta kadar skrin 1 / n dari yang tertinggi, supaya skrin 120 Hz tak dibiar laju bila game 60 FPS (bateri,
// suhu). SDL sendiri minta 120 Hz sentiasa. Dari thread UI sahaja.
static void DisplayInterval(void *interval)
{
    SDL_iPhoneSetAnimationCallback(Window, (int)(intptr_t)interval, [](void *) {}, NULL);
}

static int ScreenHz()
{
    SDL_DisplayMode mode;
    return SDL_GetDesktopDisplayMode(0, &mode) == 0 && mode.refresh_rate > 0 ? mode.refresh_rate : 60;
}

// Present biasa SDL sahaja (presentRenderbuffer:). Build 154 cuba presentRenderbuffer:afterMinimumDuration: supaya 60 FPS atas skrin
// 120 Hz sekata: dalam rakaman user (23 Dis 2026) gambar GTA hilang (hitam) mulai frame pertama yang guna panggilan tu, sedangkan
// skrin muat dengan present biasa nampak. Jangan guna balik tanpa ujian telefon.
// *paced = 1: vsync sendiri menahan frame pada had tu (skrin 60 Hz + had 60). Selain tu jadual FrameClock yang menahan.
extern "C" int mc_samp_platform_set_fps(int limit, int *paced)
{
    const int hz = ScreenHz();
    const bool even = limit >= hz || hz % limit == 0;
    if (hz > 60)
        mc_ios_on_main_thread(DisplayInterval, (void *)(intptr_t)(even && limit < hz ? hz / limit : 1));
    *paced = limit >= hz;
    return hz;
}

static SDL_atomic_t InBackground;
static SDL_atomic_t ThreadsWithContext;
static thread_local bool HasContext;

bool NVEventEGLInit()
{
    if (Window)
        return true;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);  // lalai SDL di iOS: RGB565
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_RETAINED_BACKING, 0);  // game lukis semula seluruh skrin setiap frame

    SDL_DisplayMode mode;
    int w = 1280, h = 720;
    if (SDL_GetDesktopDisplayMode(0, &mode) == 0)
    {
        w = SDL_max(mode.w, mode.h);  // landskap
        h = SDL_min(mode.w, mode.h);
    }
    Window = SDL_CreateWindow("MALAYCITY", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, w, h,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS |
                                  SDL_WINDOW_ALLOW_HIGHDPI);
    if (!Window || !(Context = SDL_GL_CreateContext(Window)))
    {
        mc_ios_log("GLES2 window/context failed: %s", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MALAYCITY", "Couldn't start OpenGL ES 2.", NULL);
        exit(1);
    }
    if (ScreenHz() > 60)
        DisplayInterval((void *)2);  // GTA asal tanpa SA-MP: 60 Hz cukup
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (SDL_GetWindowWMInfo(Window, &info) && info.subsystem == SDL_SYSWM_UIKIT)
    {
        ViewFramebuffer = info.info.uikit.framebuffer;
        ViewColorbuffer = info.info.uikit.colorbuffer;
        // SA-MP ON: WebView lutsinar mcui atas paparan GL (MCUiOverlay.swift); sentuhan lalu ke game kecuali kawasan UI
        if (mc_samp_active())
            mc_ui_install((void *)info.info.uikit.window);
    }
    GLint fb = 0, rb = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &rb);
    mc_ios_log("SDL GL view: framebuffer %u, color renderbuffer %u (currently bound: %d, %d)", ViewFramebuffer,
               ViewColorbuffer, fb, rb);
    // saiz dalam piksel sebenar (skrin Retina): renderer dan koordinat sentuhan guna saiz yang sama
    SDL_GL_GetDrawableSize(Window, &windowSize[0], &windowSize[1]);
    mc_ios_log("screen %dx%d pixels (%dx%d points)", windowSize[0], windowSize[1], w, h);
    SDL_GL_MakeCurrent(Window, NULL);
    return true;
}

static SDL_atomic_t GLInfoLogged;

static void LogGLInfo()
{
    if (!SDL_AtomicCAS(&GLInfoLogged, 0, 1))
        return;
    const char *extensions = (const char *)glGetString(GL_EXTENSIONS);
    mc_ios_log("GL: %s | %s | %s", (const char *)glGetString(GL_VENDOR), (const char *)glGetString(GL_RENDERER),
               (const char *)glGetString(GL_VERSION));
    mc_ios_log("GL extensions: %s", extensions ? extensions : "(none)");
    // RQES2Misc.cpp pilih format tekstur ikut sambungan ni: PVR dulu, kemudian DXT/ATC, kemudian ETC
    mc_ios_log("GL texture format of the game: %s",
               extensions && strstr(extensions, "GL_IMG_texture_compression_pvrtc") ? "PVR" : "NOT PVR (check!)");
}

void NVEventEGLMakeCurrent()
{
    SDL_GL_MakeCurrent(Window, Context);
    if (!HasContext)
    {
        HasContext = true;
        SDL_AtomicIncRef(&ThreadsWithContext);
    }
    LogGLInfo();
}

void NVEventEGLUnmakeCurrent()
{
    if (HasContext)
    {
        glFinish();  // kerja GPU thread ni siap sebelum konteks dilepas (app mungkin nak ke latar belakang)
        HasContext = false;
        SDL_AtomicDecRef(&ThreadsWithContext);
    }
    SDL_GL_MakeCurrent(Window, NULL);
}

// Semak gambar: 15 titik dibaca dari penimbal skrin sejurus sebelum present, untuk baris status. Jadi log tahu beza "game lukis
// hitam" dengan "gambar ada tapi tak sampai ke skrin" (skrin hitam 23 Dis 2026: log lama tak boleh beza). Baca balik = tunggu GPU
// siap, jadi jarang sahaja: 30 saat pertama setiap 5 saat, lepas tu seminit sekali; selagi hitam, setiap 5 saat.
static Uint32 PictureDue;            // masa semakan seterusnya (SDL_GetTicks)
static int PictureLit = -1;          // titik yang tak hitam dalam semakan terakhir (-1 = belum disemak)
static int PictureBright;            // purata cerah 0-100
#define MC_PICTURE_POINTS 15

static void CheckPicture()
{
    static Uint32 first;
    const Uint32 now = SDL_GetTicks();
    if (!first)
    {
        first = now;
        PictureDue = now + 3000;
    }
    if (!SDL_TICKS_PASSED(now, PictureDue))
        return;
    GLint fb = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb);
    if ((GLuint)fb != ViewFramebuffer)
        glBindFramebuffer(GL_FRAMEBUFFER, ViewFramebuffer);
    int lit = 0, sum = 0;
    for (int i = 0; i < MC_PICTURE_POINTS; i++)
    {
        GLubyte c[4] = {0, 0, 0, 0};
        glReadPixels(windowSize[0] * (2 * (i % 5) + 1) / 10, windowSize[1] * (2 * (i / 5) + 1) / 6, 1, 1, GL_RGBA,
                     GL_UNSIGNED_BYTE, c);
        const int bright = SDL_max(c[0], SDL_max(c[1], c[2]));
        lit += bright > 3;
        sum += bright;
    }
    if ((GLuint)fb != ViewFramebuffer)
        glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fb);
    PictureLit = lit;
    PictureBright = sum * 100 / (255 * MC_PICTURE_POINTS);
    PictureDue = now + (lit && now - first > 30000 ? 60000 : 5000);
}

// Setiap MC_LOG_STATUS_MS: FPS, memori, sentuhan, ralat GL (dari thread GL, yang pegang konteks)
#define MC_LOG_STATUS_MS 5000
static SDL_atomic_t TouchEvents;
static Uint32 RebindSwaps;  // swap yang jumpa renderbuffer lain terikat (diikat semula ke paparan), dalam tempoh ini

static void LogStatus()
{
    static Uint32 last, frames, totalFrames;
    frames++;
    totalFrames++;
    Uint32 now = SDL_GetTicks();
    if (totalFrames == 1)
    {
        mc_ios_log("first frame displayed");
        last = now;
        frames = 0;
        return;
    }
    if (now - last < MC_LOG_STATUS_MS)
        return;
    GLenum error = glGetError();
    char audio_text[96];
    mc_audio_status(audio_text, sizeof(audio_text));
    char picture[64] = "not checked yet";
    if (PictureLit >= 0)
        snprintf(picture, sizeof(picture), "%s%d of %d points lit, brightness %d%%", PictureLit ? "" : "BLACK, ", PictureLit,
                 MC_PICTURE_POINTS, PictureBright);
    mc_ios_log("status: %.1f FPS, frame %u, picture: %s, memory %u MB (free %u MB), touches %d, GL error %#x, rebinds %u, "
               "audio: %s",
               frames * 1000.0f / (now - last), totalFrames, picture, mc_ios_memory_mb(), mc_ios_memory_free_mb(),
               SDL_AtomicSet(&TouchEvents, 0), error, RebindSwaps, audio_text);
    RebindSwaps = 0;
    while (error != GL_NO_ERROR && (error = glGetError()) != GL_NO_ERROR)
        ;
    last = now;
    frames = 0;
}

void NVEventEGLSwapBuffers()
{
    if (SDL_AtomicGet(&InBackground))
        return;
    static Uint32 swaps;
    static int diagSwaps, diagRebinds;
    swaps++;
    GLint rb = 0;
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &rb);
    const bool rebind = ViewColorbuffer && (GLuint)rb != ViewColorbuffer;
    // diagnosis: 3 swap pertama, dan 3 swap pertama yang perlu ikat semula (lepas game cipta render target)
    const bool diag = diagSwaps < 3 || (rebind && diagRebinds < 3);
    GLint fb = 0;
    GLenum frameError = GL_NO_ERROR;
    if (diag)
    {
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb);
        // kosongkan ralat dari lukisan frame ni, supaya ralat selepas present datang dari present sahaja
        for (GLenum e; (e = glGetError()) != GL_NO_ERROR;)
            if (frameError == GL_NO_ERROR)
                frameError = e;
    }
    if (rebind)
    {
        RebindSwaps++;
        glBindRenderbuffer(GL_RENDERBUFFER, ViewColorbuffer);
    }
    CheckPicture();
    SDL_GL_SwapWindow(Window);
    if (diag)
    {
        mc_ios_log("swap %u: framebuffer %d (view %u), renderbuffer %d (view %u)%s, GL error frame %#x, "
                   "after present %#x",
                   swaps, fb, ViewFramebuffer, rb, ViewColorbuffer, rebind ? " rebound" : "", frameError,
                   glGetError());
        diagSwaps++;
        if (rebind)
            diagRebinds++;
    }
    LogStatus();
}

// GL_QCOM_alpha_test tiada di GPU Apple. RQES2State.cpp ambil glAlphaFuncQCOM tanpa semak NULL, jadi beri fungsi kosong.
static void GL_APIENTRY NoAlphaFuncQCOM(GLenum func, GLclampf ref)
{
}

extern "C" __eglMustCastToProperFunctionPointerType eglGetProcAddress(const char *procname)
{
    void *proc = SDL_GL_GetProcAddress(procname);
    if (!proc && !strcmp(procname, "glAlphaFuncQCOM"))
        return (__eglMustCastToProperFunctionPointerType)NoAlphaFuncQCOM;
    return (__eglMustCastToProperFunctionPointerType)proc;
}

// Keyboard: papan kekunci Bluetooth sahaja (tiada papan kekunci skrin, macam port Linux)

static OSKeyboardKey KeyFromScancode(SDL_Scancode code)
{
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
    KEY(KP_PERIOD, NPPERIOD); KEY(KP_ENTER, ENTER);
#undef KEY
    default:
        return KK_MAX;
    }
}

static void SendKey(const SDL_KeyboardEvent &key)
{
    if (key.repeat)
        return;
    OS_KeyboardEventInfo info;
    info.key = KeyFromScancode(key.keysym.scancode);
    if (info.key == KK_MAX)
        return;
    info.keyChar = key.keysym.sym < 128 ? key.keysym.sym : 0;
    LIB_InputEvent(key.state == SDL_PRESSED ? OSET_KeyboardDown : OSET_KeyboardUp, &info);
}

void OS_KeyboardRequest(int show)
{
    mc_ios_log("game requested the on-screen keyboard (%d): not supported yet", show);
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

// Gamepads (MFi, Xbox, PlayStation lewat GameController.framework), dalam susunan kelas CHIDJoystick: butang A B X Y
// start back L1 R1 atas bawah kiri kanan L3 R3, dan paksi kiri x, kiri y, kanan x, kanan y, picu kiri, picu kanan

static void OpenControllers()
{
    for (int i = 0; i < 4; i++)
    {
        if (Controllers[i] && !SDL_GameControllerGetAttached(Controllers[i]))
        {
            mc_ios_log("gamepad %d dicabut", i);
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
            mc_ios_log("gamepad %d: %s", slot, Controllers[slot] ? SDL_GameControllerName(Controllers[slot]) : SDL_GetError());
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

// Acara NV yang datang dari luar SDL_PollEvent (pemerhati kitar hayat): disimpan, kemudian dipulangkan satu-satu

#define MC_EVENT_QUEUE 16
static NVEvent QueuedEvents[MC_EVENT_QUEUE];
static int QueuedHead, QueuedCount;
static SDL_SpinLock QueueLock;

static void QueueEvent(NVEventType type)
{
    SDL_AtomicLock(&QueueLock);
    if (QueuedCount < MC_EVENT_QUEUE)
    {
        NVEvent &ev = QueuedEvents[(QueuedHead + QueuedCount) % MC_EVENT_QUEUE];
        memset(&ev, 0, sizeof(ev));
        ev.m_type = type;
        QueuedCount++;
    }
    SDL_AtomicUnlock(&QueueLock);
}

static bool PopQueuedEvent(NVEvent *ev)
{
    bool found = false;
    SDL_AtomicLock(&QueueLock);
    if (QueuedCount)
    {
        *ev = QueuedEvents[QueuedHead];
        QueuedHead = (QueuedHead + 1) % MC_EVENT_QUEUE;
        QueuedCount--;
        found = true;
    }
    SDL_AtomicUnlock(&QueueLock);
    return found;
}

// Kitar hayat. Pemerhati ni dipanggil terus dalam SDL_PumpEvents (thread utama, dalam NVEventGetNextEvent), semasa
// UIKit beritahu app nak tidak aktif. Kesan NV_EVENT_PAUSE ANDMain dibuat di sini, bukan dibaris: thread GL mesti
// berhenti sebelum fungsi ni pulang, sebab app mungkin terus masuk latar belakang.

static void ParkGLThread()
{
    if (HasContext)
        glFinish();
    int own = HasContext ? 1 : 0;
    Uint32 start = SDL_GetTicks();
    while (SDL_AtomicGet(&ThreadsWithContext) > own)
    {
        if (SDL_GetTicks() - start > MC_PARK_GL_MS)
        {
            mc_ios_log("GL thread did not release the context within %d ms", MC_PARK_GL_MS);
            return;
        }
        SDL_Delay(1);
    }
}

static int SDLCALL AppEvents(void *userdata, SDL_Event *event)
{
    switch (event->type)
    {
    case SDL_APP_WILLENTERBACKGROUND:
        SDL_AtomicSet(&InBackground, 1);
        mc_samp_app_left();
        if (!IsAndroidPaused)
        {
            // sebelum game siap dimuat, cuma tanda jeda (ANDMain tunggu NV_EVENT_RESUME)
            if (AND_AppStarted)
                OS_ApplicationEvent(OSET_Pause, NULL);
            IsAndroidPaused = 1;
            WasAndroidPaused = 1;
        }
        ParkGLThread();
        mc_ios_background_time(mc_samp_active() != 0);  // sambungan server terus dijawab ~30 s
        mc_ios_log("app moved to background");
        break;
    case SDL_APP_DIDENTERFOREGROUND:
        mc_ios_background_time(false);
        SDL_AtomicSet(&InBackground, 0);
        QueueEvent(NV_EVENT_RESUME);
        mc_ios_log("app back in foreground");
        break;
    case SDL_APP_LOWMEMORY:
        QueueEvent(NV_EVENT_LOMEM);
        mc_ios_log("low memory warning");
        break;
    case SDL_APP_TERMINATING:
        QueueEvent(NV_EVENT_QUIT);
        break;
    }
    return 1;
}

// Skrin sentiasa hidup: OS_ScreenSetWakeLock dipanggil dari thread game, UIKit mesti diubah dari thread utama

static SDL_atomic_t WakeLockWanted = {1};
static bool WakeLockApplied = true;  // SDL matikan pemasa skrin rehat secara lalai

void AND_ScreenSetWakeLock(bool enabled)
{
    SDL_AtomicSet(&WakeLockWanted, enabled ? 1 : 0);
}

static void ApplyWakeLock()
{
    bool wanted = SDL_AtomicGet(&WakeLockWanted) != 0;
    if (wanted == WakeLockApplied)
        return;
    WakeLockApplied = wanted;
    if (wanted)
        SDL_DisableScreenSaver();
    else
        SDL_EnableScreenSaver();
}

// Acara: input terus ke lapisan LIB_ (papan kekunci, gamepad) atau jadi NVEvent (sentuhan, saiz, kitar hayat)

static int StartupEvent;

static bool TranslateEvent(const SDL_Event &event, NVEvent *ev)
{
    switch (event.type)
    {
    case SDL_QUIT:
        ev->m_type = NV_EVENT_QUIT;
        return true;
    case SDL_WINDOWEVENT:
        if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
        {
            ev->m_type = NV_EVENT_WINDOW_SIZE;
            SDL_GL_GetDrawableSize(Window, &ev->m_data.m_size.m_w, &ev->m_data.m_size.m_h);
            mc_ios_log("screen size changed: %dx%d", ev->m_data.m_size.m_w, ev->m_data.m_size.m_h);
            return true;
        }
        return false;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        SendKey(event.key);
        return false;
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP:
        return TouchEvent(event.type, event.tfinger, ev);
    case SDL_CONTROLLERDEVICEADDED:
    case SDL_CONTROLLERDEVICEREMOVED:
        OpenControllers();
        return false;
    default:
        return false;
    }
}

int32_t NVEventGetNextEvent(NVEvent *ev, int waitMSecs)
{
    if (StartupEvent < 2)
    {
        if (StartupEvent++ == 0)
        {
            ev->m_type = NV_EVENT_WINDOW_SIZE;
            ev->m_data.m_size.m_w = windowSize[0];
            ev->m_data.m_size.m_h = windowSize[1];
        }
        else
            ev->m_type = NV_EVENT_RESUME;
        return true;
    }

    ApplyWakeLock();
    Uint32 start = SDL_GetTicks();
    for (;;)
    {
        if (PopQueuedEvent(ev))
            return true;
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (TranslateEvent(event, ev))
                return true;
            if (PopQueuedEvent(ev))
                return true;
        }
        if (PopQueuedEvent(ev))
            return true;
        if (waitMSecs == 0)
            return false;
        if (waitMSecs > 0 && SDL_GetTicks() - start >= (Uint32)waitMSecs)
            return false;
        SDL_WaitEventTimeout(NULL, 100);
    }
}

void nv_shader_init()
{
}

void NvUtilInit()
{
}

// Fail (arahan user 8 Dis 2026: macam app Android): fail APK GTA dalam MalayCity.app/assets/, data lain fail lepas yang
// launcher muat turun ke Documents/, tiada OBB. Susunan cari, sama macam Android: APK dulu, kemudian folder data,
// kemudian NvFOpen sendiri cuba folder simpanan. Semua tanpa kira huruf besar/kecil (mc_ios_file.cpp).

// assetfile.txt senaraikan assets: game minta ikut nama sahaja, tanpa folder ("AMERICAN.GXT" ialah Text/american.gxt),
// macam FindFileName nv_apk_file di Android
static OSArray<char *> AssetNames;

static void LoadAssetNames()
{
    const char *path = mc_ios_file_asset("assetfile.txt");
    FILE *list = path ? fopen(path, "rb") : NULL;
    if (!list)
        return;
    char line[512];
    while (fgets(line, sizeof(line), list))
    {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0])
            AssetNames.Add(strdup(line));
    }
    fclose(list);
}

static const char *FindAsset(const char *path)
{
    for (unsigned int i = 0; i < AssetNames.n(); i++)
    {
        if (!strcasecmp(path, AssetNames[i]))
            return AssetNames[i];
    }
    for (unsigned int i = 0; i < AssetNames.n(); i++)
    {
        const char *name = strrchr(AssetNames[i], '/');
        if (name && !strcasecmp(path, name + 1))
            return AssetNames[i];
    }
    return path;
}

NvAPKFile *NvAPKOpen(const char *path)
{
    char normal[512];
    snprintf(normal, sizeof(normal), "%s", path);
    for (char *c = normal; *c; c++)
    {
        if (*c == '\\')
            *c = '/';
    }
    const char *name = normal[0] == '.' && normal[1] == '/' ? normal + 2 : normal;
    if (!name[0])
        return NULL;
    const char *full = NULL;
    // SA-MP ON (mc/samp): fail yang SA-MP ganti dari SAMP/ (main.scm, script.img, gta.dat, ...), kemudian fail data
    // launcher dulu sebelum APK, macam client Android lama (NvFOpen dialih ke folder files/ sahaja)
    char samp[256];
    if (mc_samp_redirect_file(name, samp, sizeof(samp)))
    {
        full = mc_ios_file_data(samp);
        if (full)
            mc_samp_log("file %s -> %s", name, samp);
        else
            mc_samp_log("file %s: %s MISSING from data, using the original file", name, samp);
    }
    if (!full && mc_samp_data_first())
        full = mc_ios_file_data(name);
    // fail APK; assetfile.txt beri folder kepada nama tanpa folder, macam FindFileName Android
    if (!full)
        full = mc_ios_file_asset(FindAsset(name));
    // fail data launcher (Documents/): di Android fail lepas dalam folder files/ (fopen lewat StorageRootBuffer dalam
    // NvFOpen), ikut laluan penuh sahaja
    if (!full)
        full = mc_ios_file_data(name);
    if (!full)
        return NULL;
    McFilePath = full;
    return (NvAPKFile *)fopen(full, "rb");
}

void NvAPKClose(NvAPKFile *file)
{
    fclose((FILE *)file);
}

int NvAPKGetc(NvAPKFile *stream)
{
    return fgetc((FILE *)stream);
}

char *NvAPKGets(char *s, int size, NvAPKFile *stream)
{
    return fgets(s, size, (FILE *)stream);
}

size_t NvAPKSize(NvAPKFile *stream)
{
    FILE *file = (FILE *)stream;
    long position = ftell(file);
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, position, SEEK_SET);
    return size;
}

long int NvAPKSeek(NvAPKFile *stream, long int offset, int type)
{
    return fseek((FILE *)stream, offset, type);
}

long int NvAPKTell(NvAPKFile *stream)
{
    return ftell((FILE *)stream);
}

size_t NvAPKRead(void *ptr, size_t size, size_t nmemb, NvAPKFile *stream)
{
    return fread(ptr, size, nmemb, (FILE *)stream);
}

int NvAPKEOF(NvAPKFile *stream)
{
    return feof((FILE *)stream);
}

int AND_FileDelete(const char *filename)
{
    return remove(filename) == 0;
}

int AND_FileRename(const char *oldFilename, const char *newFilename, int overWrite)
{
    if (!overWrite && access(newFilename, F_OK) == 0)
        return 0;
    return rename(oldFilename, newFilename) == 0;
}

// OBB tak digunakan (data = fail lepas dari launcher, macam app Android MALAYCITY). Laluan ni tak pernah wujud, jadi
// ZIP_FileCreate gagal dan CFileMgr::Initialise langkau kedua-dua arkib; setiap fail dicari lewat NvAPKOpen.
char *AND_FileGetArchiveName(OSFileArchive type)
{
    char *name = (char *)malloc(1024);
    snprintf(name, 1024, "%s.no-obb/%s", DataPath, type == OSFA_DataPatch ? "patch.obb" : "main.obb");
    return name;
}

// Thread: tiada JNI. Stack sekurang-kurangnya MC_STACK_THREAD_MIN, dan setiap thread dapat tindanan isyarat ganti
// supaya crash stack penuh pun masuk log.

struct ThreadStart
{
    void *(*routine)(void *);
    void *arg;
};

static void *RunThread(void *data)
{
    ThreadStart start = *(ThreadStart *)data;
    free(data);
    mc_ios_catch_crash_thread();
    void *ret = start.routine(start.arg);
    mc_ios_log("thread ended");
    return ret;
}

int NVThreadSpawnJNIThread(pthread_t *thread, const pthread_attr_t *attr, const char *name,
                           void *(*start_routine)(void *), void *arg)
{
    pthread_attr_t attrs;
    pthread_attr_init(&attrs);
    size_t stackSize = 0;
    if (attr)
    {
        int detach;
        sched_param param;
        if (pthread_attr_getdetachstate(attr, &detach) == 0)
            pthread_attr_setdetachstate(&attrs, detach);
        if (pthread_attr_getschedparam(attr, &param) == 0)
            pthread_attr_setschedparam(&attrs, &param);
        pthread_attr_getstacksize(attr, &stackSize);
    }
    pthread_attr_setstacksize(&attrs, SDL_max(stackSize, (size_t)MC_STACK_THREAD_MIN));

    size_t finalStack = 0;
    pthread_attr_getstacksize(&attrs, &finalStack);
    mc_ios_log("new thread: %s (stack %zu KiB)", name ? name : "?", finalStack / 1024);
    ThreadStart *start = (ThreadStart *)malloc(sizeof(ThreadStart));
    start->routine = start_routine;
    start->arg = arg;
    int ret = pthread_create(thread, &attrs, RunThread, start);
    if (ret != 0)
    {
        free(start);
        mc_ios_log("pthread_create %s failed: %d", name ? name : "?", ret);
    }
    pthread_attr_destroy(&attrs);
    return ret;
}

// Peranti

int AND_DeviceType()
{
    // ANDMain: memori MB dari bit 6, bit 1 = lebih dari satu teras. ANDSystem: bit 0 set = telefon (OSDF_Phone),
    // kosong = tablet (iPad)
    int memoryMB = SDL_GetSystemRAM();
    int type = (memoryMB << 6) | (SDL_GetCPUCount() > 1 ? 2 : 0) | (SDL_IsTablet() ? 0 : 1);
    mc_ios_log("AND_DeviceType: RAM %d MB, %d cores, %s", memoryMB, SDL_GetCPUCount(), SDL_IsTablet() ? "tablet" : "phone");
    return type;
}

int AND_GetDeviceInfo(int index)
{
    // 1: ada skrin sentuh (CloudSaves.cpp hasTouchScreen, HIDJoystick.cpp). Indeks lain: maksud belum diketahui
    return index == 1 ? 1 : 0;
}

const char *AND_GetAndroidBuildinfo(int index)
{
    // ANDSystem baca 0 pengeluar, 1 produk, 2 model (untuk kenal Amazon/NVIDIA sahaja)
    switch (index)
    {
    case 0: return "Apple";
    case 1: return "iOS";
    default: return mc_ios_model();
    }
}

const char *AND_GetDeviceID()
{
    return "ios";
}

const char *AND_GetAppId()
{
    return "malaycity-ios";
}

bool AND_DeviceIsTV()
{
    return false;
}

int AND_DeviceLocale()
{
    return 0;
}

int AND_GetSpecialBuildType()
{
    return 0;
}

void nvGetSystemCapabilities(NvSysCaps *syscaps, bool getGLESFeatures)
{
    memset(syscaps, 0, sizeof(*syscaps));
    syscaps->cpu_num_cores = SDL_GetCPUCount();
    syscaps->mem_total_mb = SDL_GetSystemRAM();
}

// main (SDL_main: SDL panggil dari UIApplicationMain selepas app siap dilancar, pada main thread)

// Fail penanda: assetfile.txt (fail APK dalam app), dan pangkalan tekstur menu PVR (data launcher): game paksa format
// PVR untuk "menu" (MobileMenu.cpp, Init_overlay.cpp), dan iOS pilih PVR untuk semua (GL_IMG_texture_compression_pvrtc)
#define MC_MARKER_APK "assetfile.txt"
#define MC_MARKER_DATA "texdb/menu/menu.pvr.dat"

static const char *MissingData()
{
    if (!mc_ios_file_asset(MC_MARKER_APK))
    {
        mc_ios_log("no %s in %s: GTA APK files are not bundled in this build", MC_MARKER_APK, AppAssetPath);
        return "This build of the app does not contain the GTA files from the APK yet, so the game cannot start.";
    }
    if (!mc_ios_file_data(MC_MARKER_DATA))
    {
        mc_ios_log("no %s in the launcher data folder", MC_MARKER_DATA);
        return "The game data is not complete. Let the launcher finish the download, then press PLAY again.";
    }
    return NULL;
}

int main(int argc, char *argv[])
{
    char home[400];
    if (!mc_ios_home_folder(home, sizeof(home)))
        return 1;
    char path[512];
    snprintf(path, sizeof(path), "%s/Documents", home);
    mkdir(path, 0755);
    mc_ios_log_start(path);

    char app[400];
    if (!mc_ios_folder_app(app, sizeof(app)))
        snprintf(app, sizeof(app), ".");
    snprintf(AppAssetPath, sizeof(AppAssetPath), "%s/assets/", app);
    // NvFOpen letak ni di depan laluan mutlak (fail arkib), yang relatif kepadanya di Android
    StorageBaseRootBuffer[0] = 0;
    mc_ios_log("APK files: %s", AppAssetPath);

    // Launcher dulu, macam LauncherActivity Android sebelum activity game: muat turun data, nama, MAIN. Kalau data
    // masih tak lengkap selepas MAIN, beritahu pemain dan kembali ke launcher.
    snprintf(path, sizeof(path), "%s/Documents/files.txt", home);
    for (;;)
    {
        if (!mc_launcher_run())
        {
            mc_ios_log("launcher could not be opened");
            return 1;
        }
        snprintf(DataPath, sizeof(DataPath), "%s/", mc_launcher_folder_data());
        // Macam Android: folder game (getExternalFilesDir, WarMedia.GetGameBaseDirectory) ialah folder muat turun
        // launcher DAN folder fail user. Jadi simpanan (GTASAsf*.b), gta_sa.set dan Adjustable.cfg (keep=true dalam
        // manifest, dibaca dari kawasan user oleh CTouchInterface::LoadFromFile) duduk di situ juga.
        snprintf(StorageRootBuffer, sizeof(StorageRootBuffer), "%s", mc_launcher_folder_data());
        mc_ios_log("data + saves: %s", DataPath);
        mc_ios_log("player: %s, server %s, server version %s", mc_launcher_name(),
                   mc_launcher_host()[0] ? "set" : "MISSING", mc_launcher_server_version());
        // cache muat GTA ikut suis SA-MP + cop data (platform/shared/cache), sebelum indeks: cache lapuk dibuang dulu
        Uint32 cacheStart = SDL_GetTicks();
        char cache[320];
        mc_cache_check(DataPath, mc_launcher_samp(), cache, sizeof(cache));
        mc_ios_log("%s (%u ms)", cache, SDL_GetTicks() - cacheStart);
        Uint32 indexStart = SDL_GetTicks();
        mc_ios_file_clear();
        mc_ios_file_index(AppAssetPath, DataPath);
        mc_ios_log("data index: %u ms", SDL_GetTicks() - indexStart);
        mc_ios_file_report(path);
        const char *missing = MissingData();
        if (!missing && chdir(DataPath) != 0)
            missing = "The game data folder cannot be opened.";
        if (!missing)
            break;
        mc_ios_log("game data incomplete: back to launcher");
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MALAYCITY", missing, NULL);
    }
    // SA-MP (mc/samp): suis launcher. ON = terus masuk dunia SA-MP, OFF = GTA asal tanpa SA-MP (asingkan bug)
    mc_samp_setup(mc_launcher_samp(), mc_launcher_name());
    // S20: alamat server awam dari launcher (tab SA-MP), versi client biasa 0.3.7. Kosong = S1 (uji): cari server SA-MP dalam WiFi
    // yang sama (server ujian di laptop user, port 7777). Server MALAYCITY sebenar (host manifest) belum disambung sampai user setuju.
    if (mc_launcher_samp() && !mc_samp_server_address(mc_launcher_address(), NULL))
        mc_samp_server_lan(7777, mc_launcher_server_version());

    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");  // sentuhan terus sebagai sentuhan, bukan tetikus palsu
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");  // leret pertama cuma tunjuk bar, kedua baru ke Home
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0)
    {
        mc_ios_log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_version linked;
    SDL_GetVersion(&linked);
    mc_ios_log("SDL %d.%d.%d, RAM %d MB, %d cores, %s", linked.major, linked.minor, linked.patch, SDL_GetSystemRAM(),
               SDL_GetCPUCount(), SDL_IsTablet() ? "tablet" : "phone");

    // bunyi: subsistem SDL di thread utama, log OpenAL ke log app; peranti dibuka bila game buat konteks OpenAL
    mc_audio_setup();

    SDL_AddEventWatch(AppEvents, NULL);
    OpenControllers();
    LoadAssetNames();
    mc_ios_log("assets listed (assetfile.txt): %u", AssetNames.n());

    mc_ios_log("NVEventAppMain start");
    NVEventAppMain(1, argv);

    mc_ios_log("exit");
    SDL_Quit();
    return 0;
}
