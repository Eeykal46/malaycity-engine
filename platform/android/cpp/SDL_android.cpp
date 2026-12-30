// C++, platform/android/cpp/SDL_android.cpp, Android armeabi-v7a + arm64-v8a. Sebahagian daripada OSWrapperAndroid.cpp (unity build).
// Yang khusus Android dalam lapisan SDL: surface tetingkap yang Android ambil dan pulangkan (EGL), kadar skrin, maklumat telefon, dan
// main(). Selebihnya dikongsi semua platform: platform/shared/oswrapper.
//
// Susunan app: LauncherActivity (WebView, macam launcher iOS) -> PLAY -> Engine.nativePlay (mc_android_prepare: cache, indeks, data
// lengkap?) -> GameActivity (SDLActivity) -> thread SDL -> SDL_main di bawah -> RunEngine.
#include <SDL_syswm.h>

#include "mc_android.h"

static int McScreenHz()
{
    return mc_android_screen_hz();
}

static Uint32 McWindowFlags(int *, int *)
{
    return SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS;
}

// *paced = 1: skrin sendiri menahan frame pada had tu (had sama atau lebih dari kadar skrin). Selain tu jadual FrameClock yang
// menahan, sementara GameActivity minta mod skrin paling rendah yang cukup (skrin 120 Hz + had 60 = 60 Hz: bateri, suhu).
extern "C" int mc_samp_platform_set_fps(int limit, int *paced)
{
    const int hz = McScreenHz();
    mc_android_request_fps(limit);
    *paced = limit >= hz;
    return hz;
}

// Surface EGL tetingkap sekarang; EGL_NO_SURFACE bila Android dah ambil balik tetingkap (app di latar belakang)
static EGLSurface WindowSurface()
{
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    return SDL_GetWindowWMInfo(Window, &info) && info.subsystem == SDL_SYSWM_ANDROID ? info.info.android.surface : EGL_NO_SURFACE;
}

static void McWindowReady()
{
    int depth = 0, stencil = 0, interval = SDL_GL_GetSwapInterval();
    SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &depth);
    SDL_GL_GetAttribute(SDL_GL_STENCIL_SIZE, &stencil);
    mc_log("SDL GL window: depth %d, stencil %d, swap interval %d, screen up to %d Hz", depth, stencil, interval, McScreenHz());
    // WebView lutsinar mcui atas paparan GL (UiOverlay.java); sentuhan lalu ke game kecuali kawasan UI. SA-MP OFF: skrin muat sahaja
    mc_android_ui_install();
}

// Enjin GTA tak boleh muat semula tekstur ke konteks baru: mula semula dari launcher, dengan mesej (tak pulang)
static void McGraphicsLost()
{
    mc_log("GL context lost: the game starts again from the launcher");
    mc_android_restart("The phone closed the game's graphics while it was in the background. Press PLAY to continue.");
}

// Konteks GL mesti benar-benar terikat bila fungsi ni pulang. App ditinggalkan semasa game masih memuat: tiada surface, dan SDL
// "berjaya" tanpa mengikat apa-apa - tekstur yang dimuat masa tu hilang. Jadi tunggu sampai tetingkap balik.
static void McMakeCurrent()
{
    const Uint32 start = SDL_GetTicks();
    Uint32 surfaceSince = 0;
    bool waited = false;
    while (SDL_GL_MakeCurrent(Window, Context) != 0 || eglGetCurrentContext() == EGL_NO_CONTEXT)
    {
        const EGLint error = eglGetError();
        SDL_GL_MakeCurrent(Window, NULL);  // SDL jangan sangka konteks ni dah terikat pada thread ni
        if (!waited)
            mc_log("GL context waits for the window (%s, EGL error %#x)", SDL_GetError(), error);
        waited = true;
        // tetingkap ada tapi konteks tetap tak boleh diikat: telefon dah buang konteks (semua tekstur hilang sekali)
        if (WindowSurface() == EGL_NO_SURFACE)
            surfaceSince = 0;
        else if (!surfaceSince)
            surfaceSince = SDL_GetTicks();
        else if (SDL_GetTicks() - surfaceSince > 5000)
            McGraphicsLost();
        SDL_Delay(20);
    }
    if (waited)
        mc_log("GL context bound after %u ms", SDL_GetTicks() - start);
}

static void McPresent()
{
    const EGLSurface window = WindowSurface();
    if (window == EGL_NO_SURFACE)
    {
        // app ditinggalkan masa memuat: konteks kekal pada surface lama supaya muat boleh terus, tiada apa untuk dipapar
        SDL_Delay(15);
        return;
    }
    if (window != eglGetCurrentSurface(EGL_DRAW))
    {
        // tetingkap baru lepas app balik ke depan: ikat konteks yang sama kepada surface baru
        static int logged;
        const EGLBoolean bound = eglMakeCurrent(eglGetCurrentDisplay(), window, window, eglGetCurrentContext());
        if (logged++ < 10)
            mc_log("new window surface: %s (EGL error %#x)", bound ? "bound" : "could not be bound", eglGetError());
    }
    SDL_GL_SwapWindow(Window);
}

static void McAppLeft()
{
}

static void McAppBack()
{
}

static const char *McBuildInfo(int index)
{
    static char text[3][80];
    static const char *const names[3] = {"ro.product.manufacturer", "ro.product.name", "ro.product.model"};
    const int i = index < 0 || index > 2 ? 2 : index;
    if (!text[i][0])
        mc_android_property(names[i], text[i], sizeof(text[i]));
    return text[i];
}

static bool DataReady;

extern "C" const char *mc_android_prepare(void)
{
    const char *missing = PrepareData(MC_FILES_PACKAGE);
    DataReady = missing == NULL;
    return missing;
}

// main (SDL_main: SDLActivity panggil dalam thread sendiri selepas surface pertama wujud)
int main(int argc, char *argv[])
{
    mc_android_name_game_thread();
    if (!DataReady)
    {
        // Android buka semula activity game dalam proses baru (memori): GameActivity patutnya dah balik ke launcher
        mc_log("the game was started without the launcher");
        return 1;
    }
    return RunEngine(argv);
}
