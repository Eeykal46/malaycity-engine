// C++, platform/pc/cpp/SDL_pc.cpp, Windows (PC). Sebahagian daripada OSWrapperPC.cpp (unity build).
// Yang khusus PC dalam lapisan SDL: tetingkap, OpenGL ES lewat ANGLE (libEGL.dll + libGLESv2.dll sebelah exe: Direct3D 11, atau 9 pada
// GPU lama), kadar skrin, dan main(). Selebihnya dikongsi semua platform: platform/shared/oswrapper.
#include <SDL_syswm.h>

#include "mc_pc.h"

// Tetingkap game. Saiznya ditulis oleh thread tetingkap dan dibaca oleh thread game pada awal frame (source/graphics/window_size.cpp).
#define MC_LEAST_W 800  // halaman UI masih muat (tools/layout_check)
#define MC_LEAST_H 450
static struct
{
    int w = 1280, h = 720;  // bila bukan seluruh skrin
    bool full = true;
    SDL_atomic_t now;     // lebar << 16 | tinggi
    SDL_atomic_t covers;  // seluruh skrin
    bool changed;         // saiz baru yang game belum tahu
    Uint32 told;          // masa game kali terakhir diberitahu
    Uint32 keep;          // masa untuk menyimpannya, 0 = tiada
} Size;

extern "C" void mc_pc_window_size(int w, int h, int full_screen)
{
    Size.w = w;
    Size.h = h;
    Size.full = full_screen != 0;
}

extern "C" int mc_pc_window_now(int *width, int *height)
{
    const int now = SDL_AtomicGet(&Size.now);
    *width = now >> 16;
    *height = now & 0xFFFF;
    return SDL_AtomicGet(&Size.covers);
}

// Monitor lebih kecil daripada saiz yang disimpan (monitor lain, komputer riba): muat di atas bar tugas, nisbah sama
static void FitWindow(int display, int *w, int *h)
{
    SDL_Rect room;
    if (SDL_GetDisplayUsableBounds(display < 0 ? 0 : display, &room) != 0)
        return;
    const int frame = 2 * (GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER)), wanted_w = *w, wanted_h = *h;
    const double fits = SDL_min((double)(room.w - frame) / *w, (double)(room.h - frame - GetSystemMetrics(SM_CYCAPTION)) / *h);
    if (fits <= 0.0 || fits >= 1.0)
        return;
    *w = (int)(*w * fits) & ~1;
    *h = (int)(*h * fits) & ~1;
    mc_log("a window of %dx%d does not fit this screen (%dx%d without the taskbar): %dx%d", wanted_w, wanted_h, room.w, room.h, *w, *h);
}

static Uint32 McWindowFlags(int *w, int *h)
{
    mc_pc_step("opening the game window");
    if (Size.full)
        return SDL_WINDOW_FULLSCREEN_DESKTOP;  // tanpa bingkai, resolusi desktop: ALT+TAB terus, tiada tukar mod skrin
    *w = Size.w;
    *h = Size.h;
    FitWindow(0, w, h);
    return SDL_WINDOW_RESIZABLE;
}

static bool CoversScreen()
{
    return (SDL_GetWindowFlags(Window) & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN_DESKTOP;
}

static void KeepSize()
{
    Size.keep = 0;
    const Uint32 flags = SDL_GetWindowFlags(Window);
    if (!CoversScreen() && !(flags & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED)))  // saiz biasa tetingkap yang dibesarkan kekal
        SDL_GetWindowSize(Window, &Size.w, &Size.h);
    mc_pc_window_changed(Size.w, Size.h, CoversScreen());
}

static void TellSize()
{
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(Window, &w, &h);
    Size.changed = false;
    Size.told = SDL_GetTicks();
    if (w <= 0 || h <= 0 || (SDL_GetWindowFlags(Window) & SDL_WINDOW_MINIMIZED))
        return;
    SDL_AtomicSet(&Size.now, w << 16 | h);
    SDL_AtomicSet(&Size.covers, CoversScreen());
    mc_pc_ui_size(w, h);
}

// Setiap pusingan gelung acara. Semasa tetingkap ditarik gelung ni terhenti dalam Windows, tapi game berjalan terus: lihat WindowEvents
static void McWindowFollow()
{
    if (Size.changed)
        TellSize();
    if (Size.keep && SDL_TICKS_PASSED(SDL_GetTicks(), Size.keep))
        KeepSize();
}

extern "C" void mc_pc_window_switch(void)
{
    if (!Window)
        return;
    const int display = SDL_GetWindowDisplayIndex(Window);
    Size.changed = true;
    Size.keep = SDL_max(SDL_GetTicks() + 1000, 1u);
    if (!CoversScreen())
    {
        SDL_SetWindowFullscreen(Window, SDL_WINDOW_FULLSCREEN_DESKTOP);
        return;
    }
    int w = Size.w, h = Size.h;
    FitWindow(display, &w, &h);
    SDL_SetWindowFullscreen(Window, 0);
    SDL_SetWindowResizable(Window, SDL_TRUE);
    SDL_SetWindowMinimumSize(Window, MC_LEAST_W, MC_LEAST_H);
    SDL_SetWindowSize(Window, w, h);
    SDL_SetWindowPosition(Window, SDL_WINDOWPOS_CENTERED_DISPLAY(display < 0 ? 0 : display), SDL_WINDOWPOS_CENTERED_DISPLAY(display < 0 ? 0 : display));
}

static int McScreenHz()
{
    SDL_DisplayMode mode;
    const int display = Window ? SDL_GetWindowDisplayIndex(Window) : 0;
    return SDL_GetDesktopDisplayMode(display < 0 ? 0 : display, &mode) == 0 && mode.refresh_rate > 0 ? mode.refresh_rate : 60;
}

// *paced = 1: vsync sendiri menahan frame pada had tu. Selain tu jadual FrameClock yang menahan.
extern "C" int mc_samp_platform_set_fps(int limit, int *paced)
{
    const int hz = McScreenHz();
    *paced = limit >= hz;
    return hz;
}

static void McWindowReady()
{
    int depth = 0, stencil = 0;
    SDL_GL_GetAttribute(SDL_GL_DEPTH_SIZE, &depth);
    SDL_GL_GetAttribute(SDL_GL_STENCIL_SIZE, &stencil);
    const bool vsync = SDL_GL_SetSwapInterval(1) == 0;
    SDL_DisplayMode mode;
    if (SDL_GetDesktopDisplayMode(0, &mode) != 0)
        memset(&mode, 0, sizeof(mode));
    mc_log("SDL GL window: depth %d, stencil %d, vsync %s, desktop %dx%d at %d Hz, %s", depth, stencil, vsync ? "on" : SDL_GetError(),
           mode.w, mode.h, mode.refresh_rate, Size.full ? "full screen" : "in a window");

    // hitam, bukan apa-apa yang tertinggal dalam memori GPU, sampai skrin muat (halaman UI) keluar
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    SDL_GL_SwapWindow(Window);
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(Window, &w, &h);
    SDL_AtomicSet(&Size.now, w << 16 | h);
    SDL_AtomicSet(&Size.covers, CoversScreen());
    if (!Size.full)
        SDL_SetWindowMinimumSize(Window, SDL_min(w, MC_LEAST_W), SDL_min(h, MC_LEAST_H));
    if (SDL_GetWindowWMInfo(Window, &info))
        mc_pc_ui_open(info.info.win.window, w, h);
    mc_pc_step("closing the launcher");
    mc_pc_launcher_close();
    mc_pc_step(NULL);
}

static void McMakeCurrent()
{
    if (SDL_GL_MakeCurrent(Window, Context) != 0)
        mc_log("GL context could not be bound: %s", SDL_GetError());
}

static void McGraphicsLost();

static void McPresent()
{
    mc_pc_ui_draw(windowSize[0], windowSize[1]);
    mc_pc_picture_frame(windowSize[0], windowSize[1]);
    if (!eglSwapBuffers(eglGetCurrentDisplay(), eglGetCurrentSurface(EGL_DRAW)))  // SDL_GL_SwapWindow tak memberitahu bila gagal
    {
        const EGLint error = eglGetError();
        if (error == EGL_CONTEXT_LOST)
            McGraphicsLost();
        static int logged;
        if (logged++ < 5)
            mc_log("the picture could not be shown, EGL error %#x", error);
    }
    mc_pc_frame();
}

static void McAppLeft()
{
}

static void McAppBack()
{
}

// Pemacu GPU dimulakan semula oleh Windows (tersekat, dikemas kini) atau GPU ditukar: semua tekstur GTA hilang dan enjin tak boleh memuatnya ke
// konteks baru. Sama dengan telefon: program dibuka semula, launcher memberitahu sebabnya. Tak pulang
static void McGraphicsLost()
{
    mc_log("the graphics device was lost (driver restarted or updated): the program starts again");
    mc_samp_leave();
    mc_pc_start_again(MC_PC_AGAIN_GRAPHICS);
}

static const char *McBuildInfo(int index)
{
    switch (index)
    {
    case 0: return "PC";
    case 1: return "Windows";
    default: return mc_sys_model();
    }
}

// GL_QCOM_alpha_test tiada di GPU PC. RQES2State.cpp ambil glAlphaFuncQCOM tanpa semak NULL, jadi beri fungsi kosong (macam iOS). Takrif
// ni menang atas eglGetProcAddress libEGL.dll: game dan SA-MP dipaut dengan pustaka import (platform/pc/angle), SDL muat DLL sendiri.
static void GL_APIENTRY NoAlphaFuncQCOM(GLenum, GLclampf)
{
}

extern "C" __eglMustCastToProperFunctionPointerType EGLAPIENTRY eglGetProcAddress(const char *procname)
{
    void *proc = SDL_GL_GetProcAddress(procname);
    if (!proc && !strcmp(procname, "glAlphaFuncQCOM"))
        return (__eglMustCastToProperFunctionPointerType)NoAlphaFuncQCOM;
    return (__eglMustCastToProperFunctionPointerType)proc;
}

// Sebaik Windows memberitahu, sebelum gelung game membacanya
static int SDLCALL WindowEvents(void *, SDL_Event *event)
{
    if (event->type == SDL_QUIT)  // butang X, ALT+F4: macam /q. Thread lukisan masih hidup, jadi jangan musnahkan tetingkap dengan SDL_Quit
    {
        mc_log("the window was closed: exit");
        if (Size.keep)
            KeepSize();
        mc_samp_leave();
        mc_pc_exit(0);
    }
    if ((event->type == SDL_AUDIODEVICEADDED || event->type == SDL_AUDIODEVICEREMOVED) && !event->adevice.iscapture)
        mc_audio_outputs_changed(event->type == SDL_AUDIODEVICEREMOVED ? event->adevice.which : 0);
    if (event->type != SDL_WINDOWEVENT)
        return 1;
    if (event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
    {
        Size.changed = true;
        Size.keep = SDL_max(SDL_GetTicks() + 1000, 1u);
        if (SDL_GetTicks() - Size.told > 100)  // sedang ditarik: 10 kali sesaat, yang terakhir dari McWindowFollow
            TellSize();
    }
    else if (event->window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
        mc_pc_ui_focus();
    return 1;
}

// Komputer riba dua GPU: pemacu NVIDIA dan AMD membaca nama ni dalam exe, dan memberinya GPU yang kuat
extern "C"
{
    __declspec(dllexport) DWORD NvOptimusEnablement = 1;
    __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

// main (SDL_main: SDL2main tukar baris arahan Windows jadi UTF-8 dahulu)
int main(int argc, char *argv[])
{
    mc_pc_start();
    int done = mc_pc_launcher(argc, argv);
    const char *missing;
    while (done < 0 && (missing = PrepareData(mc_pc_assets_folder())) != NULL)
        done = mc_pc_launcher_again(missing);
    if (done >= 0)
        mc_pc_exit(done);
    // ANGLE, bukan OpenGL ES pemacu GPU (WGL_EXT_create_context_es2_profile): sama di semua PC, dan tak bergantung pada pemacu OpenGL
    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
    // skrin sentuh PC: jari jadi tetikus (os_mouse.inl). OVERRIDE: RunEngine matikan ni untuk telefon
    SDL_SetHintWithPriority(SDL_HINT_TOUCH_MOUSE_EVENTS, "1", SDL_HINT_OVERRIDE);
    SDL_AddEventWatch(WindowEvents, NULL);
    mc_pc_exit(RunEngine(argv));
}
