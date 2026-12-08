// C++, platform/ios/platform/SDL_ios.cpp, iOS arm64. Sebahagian daripada OSWrapperIOS.cpp (unity build).
// Asal: port/linux/platform/SDL.cpp (Almamu, GPL-3). Apa yang nv_event, nv_util, nv_apk_file, nv_thread, war_gamepad
// dan war_media buat di Android, atas SDL2 (UIKit) dan sistem fail iOS.
// Beza dengan port Linux:
// - sentuhan: SDL_FINGER* jadi NV_EVENT_MULTITOUCH (format Java Android asal), jadi ANDMain + ANDPointing.cpp asal
//   yang uruskan joystick, butang dan kamera; tiada tetikus, dan game kekal dalam mod sentuh
// - kitar hayat: thread GL diparkir sebelum app ke latar belakang (iOS bunuh app yang guna GL di latar belakang)
// - fail: Documents/gamedata (data game) dan Documents/save (simpanan), nampak dalam app Files
// - thread game dapat stack sekurang-kurangnya 1 MiB macam Android (lalai Darwin cuma 512 KiB)
// - log + crash ditulis ke Documents/log.txt
#include <SDL.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <sys/stat.h>

#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_apk_file/nv_apk_file.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_thread/nv_thread.h"
#include "mc_ios_sistem.h"

// Had jari serentak: AND_TouchEvent (ANDPointing.cpp) simpan dua titik, sama macam game Android
#define MC_JARI_MAX 2
// Stack thread game paling kecil: lalai pthread bionic Android ~1 MiB, Darwin 512 KiB
#define MC_STACK_THREAD_MIN (1024 * 1024)
// Masa paling lama tunggu thread GL lepaskan konteks sebelum app ke latar belakang
#define MC_PARKIR_GL_MS 2000

bool DoInitGraphics = true;
char StorageRootBuffer[512];
char StorageBaseRootBuffer[512];

// <rumah>/Documents/gamedata/, dengan '/' di hujung: assets/ APK, main.obb, patch.obb
static char DataPath[512];

static SDL_Window *Window;
static SDL_GLContext Context;
static SDL_GameController *Controllers[4];

// Window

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
        fprintf(stderr, "tetingkap/konteks GLES2 gagal: %s\n", SDL_GetError());
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MALAYCITY", "Couldn't start OpenGL ES 2.", NULL);
        exit(1);
    }
    // saiz dalam piksel sebenar (skrin Retina): renderer dan koordinat sentuhan guna saiz yang sama
    SDL_GL_GetDrawableSize(Window, &windowSize[0], &windowSize[1]);
    fprintf(stderr, "skrin %dx%d piksel (%dx%d titik)\n", windowSize[0], windowSize[1], w, h);
    SDL_GL_MakeCurrent(Window, NULL);
    return true;
}

void NVEventEGLMakeCurrent()
{
    SDL_GL_MakeCurrent(Window, Context);
    if (!HasContext)
    {
        HasContext = true;
        SDL_AtomicIncRef(&ThreadsWithContext);
    }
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

void NVEventEGLSwapBuffers()
{
    if (!SDL_AtomicGet(&InBackground))
        SDL_GL_SwapWindow(Window);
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

static Finger Fingers[MC_JARI_MAX];

static int ToPixel(float normal, int size)
{
    int pixel = (int)(normal * size);
    return SDL_clamp(pixel, 0, size - 1);
}

static bool TouchEvent(Uint32 type, const SDL_TouchFingerEvent &finger, NVEvent *ev)
{
    int slot = -1;
    for (int i = 0; i < MC_JARI_MAX; i++)
    {
        if (Fingers[i].down && Fingers[i].id == finger.fingerId)
            slot = i;
    }
    if (type == SDL_FINGERDOWN)
    {
        if (slot >= 0)
            return false;
        for (int i = 0; i < MC_JARI_MAX && slot < 0; i++)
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

    int action[MC_JARI_MAX];
    for (int i = 0; i < MC_JARI_MAX; i++)
        action[i] = Fingers[i].down ? NV_MULTITOUCH_MOVE : NV_MULTITOUCH_UP;
    if (type == SDL_FINGERDOWN)
        action[slot] = NV_MULTITOUCH_DOWN;
    else if (type == SDL_FINGERUP)
    {
        action[slot] = NV_MULTITOUCH_UP;
        Fingers[slot].down = false;
    }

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
            Controllers[slot] = SDL_GameControllerOpen(joystick);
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

#define MC_BARIS_ACARA 16
static NVEvent QueuedEvents[MC_BARIS_ACARA];
static int QueuedHead, QueuedCount;
static SDL_SpinLock QueueLock;

static void QueueEvent(NVEventType type)
{
    SDL_AtomicLock(&QueueLock);
    if (QueuedCount < MC_BARIS_ACARA)
    {
        NVEvent &ev = QueuedEvents[(QueuedHead + QueuedCount) % MC_BARIS_ACARA];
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
        QueuedHead = (QueuedHead + 1) % MC_BARIS_ACARA;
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
        if (SDL_GetTicks() - start > MC_PARKIR_GL_MS)
        {
            fprintf(stderr, "thread GL tak lepaskan konteks dalam %d ms\n", MC_PARKIR_GL_MS);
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
        if (!IsAndroidPaused)
        {
            // sebelum game siap dimuat, cuma tanda jeda (ANDMain tunggu NV_EVENT_RESUME)
            if (AND_AppStarted)
                OS_ApplicationEvent(OSET_Pause, NULL);
            IsAndroidPaused = 1;
            WasAndroidPaused = 1;
        }
        ParkGLThread();
        fprintf(stderr, "app ke latar belakang\n");
        break;
    case SDL_APP_DIDENTERFOREGROUND:
        SDL_AtomicSet(&InBackground, 0);
        QueueEvent(NV_EVENT_RESUME);
        fprintf(stderr, "app kembali ke depan\n");
        break;
    case SDL_APP_LOWMEMORY:
        QueueEvent(NV_EVENT_LOMEM);
        fprintf(stderr, "amaran memori rendah\n");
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

// Fail: assets APK sebagai fail biasa dalam Documents/gamedata/assets

// assetfile.txt senaraikan assets: game minta ikut nama sahaja, tanpa folder ("AMERICAN.GXT" ialah Text/american.gxt),
// macam FindFileName nv_apk_file di Android
static OSArray<char *> AssetNames;

static void LoadAssetNames()
{
    FILE *list = fopen("assets/assetfile.txt", "rb");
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
    char full[1024];
    snprintf(full, sizeof(full), "%sassets/%s", DataPath, FindAsset(name));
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

// OBB boleh disalin dengan nama pendek (main.obb) atau nama asal Android (main.8.com.rockstargames.gtasa.obb), supaya
// pemain tak perlu tukar nama dalam app Files. Pulang laluan mutlak: NvFOpen letak StorageBaseRootBuffer ("") + "/"
// di depan, dan ZIPFile simpan laluan dalam char[260].
static void ArchivePath(char *out, size_t size, const char *shortName, const char *androidName)
{
    snprintf(out, size, "%s%s", DataPath, shortName);
    if (access(out, F_OK) == 0)
        return;
    char android[1024];
    snprintf(android, sizeof(android), "%s%s", DataPath, androidName);
    if (access(android, F_OK) == 0)
        snprintf(out, size, "%s", android);
}

char *AND_FileGetArchiveName(OSFileArchive type)
{
    char *name = (char *)malloc(1024);
    switch (type)
    {
    case OSFA_DataMain:
        ArchivePath(name, 1024, "main.obb", "main.8.com.rockstargames.gtasa.obb");
        break;
    case OSFA_DataPatch:
        ArchivePath(name, 1024, "patch.obb", "patch.8.com.rockstargames.gtasa.obb");
        break;
    default:
        name[0] = 0;
        break;
    }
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
    mc_ios_tangkap_crash_thread();
    return start.routine(start.arg);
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

    ThreadStart *start = (ThreadStart *)malloc(sizeof(ThreadStart));
    start->routine = start_routine;
    start->arg = arg;
    int ret = pthread_create(thread, &attrs, RunThread, start);
    if (ret != 0)
    {
        free(start);
        fprintf(stderr, "pthread_create %s gagal: %d\n", name ? name : "?", ret);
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
    return (memoryMB << 6) | (SDL_GetCPUCount() > 1 ? 2 : 0) | (SDL_IsTablet() ? 0 : 1);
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

// main (SDL_main: SDL panggil dari UIApplicationMain selepas app siap dilancar)

static bool DataReady()
{
    char path[1024];
    struct stat info;
    ArchivePath(path, sizeof(path), "main.obb", "main.8.com.rockstargames.gtasa.obb");
    if (stat(path, &info) != 0)
        return false;
    fprintf(stderr, "arkib utama: %s\n", path);
    snprintf(path, sizeof(path), "%sassets", DataPath);
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

int main(int argc, char *argv[])
{
    char home[400];
    if (!mc_ios_folder_rumah(home, sizeof(home)))
        return 1;
    char path[512];
    snprintf(path, sizeof(path), "%s/Documents", home);
    mkdir(path, 0755);
    snprintf(path, sizeof(path), "%s/Documents/log.txt", home);
    mc_ios_log_mula(path);

    snprintf(DataPath, sizeof(DataPath), "%s/Documents/gamedata/", home);
    snprintf(StorageRootBuffer, sizeof(StorageRootBuffer), "%s/Documents/save/", home);
    // NvFOpen letak ni di depan laluan mutlak (fail arkib), yang relatif kepadanya di Android
    StorageBaseRootBuffer[0] = 0;
    mkdir(DataPath, 0755);
    mkdir(StorageRootBuffer, 0755);
    fprintf(stderr, "data: %s\nsimpanan: %s\n", DataPath, StorageRootBuffer);

    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");  // sentuhan terus sebagai sentuhan, bukan tetikus palsu
    SDL_SetHint(SDL_HINT_ACCELEROMETER_AS_JOYSTICK, "0");
    SDL_SetHint(SDL_HINT_IOS_HIDE_HOME_INDICATOR, "2");  // leret pertama cuma tunjuk bar, kedua baru ke Home
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0)
    {
        fprintf(stderr, "SDL_Init gagal: %s\n", SDL_GetError());
        return 1;
    }

    if (chdir(DataPath) != 0 || !DataReady())
    {
        fprintf(stderr, "data game tiada dalam %s\n", DataPath);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MALAYCITY",
                                 "Game data not found.\n\nIn the Files app, open On My iPhone > MALAYCITY > gamedata "
                                 "and copy in the assets folder from the APK and the two OBB files (main and patch). "
                                 "Then open the app again.",
                                 NULL);
        SDL_Quit();
        return 1;
    }

    SDL_AddEventWatch(AppEvents, NULL);
    OpenControllers();
    LoadAssetNames();
    fprintf(stderr, "assets disenaraikan: %u\n", AssetNames.n());

    NVEventAppMain(1, argv);

    fprintf(stderr, "keluar\n");
    SDL_Quit();
    return 0;
}
