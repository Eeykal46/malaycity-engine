// C++, platform/pc/cpp/SDL_pc.cpp, Windows (PC). Sebahagian daripada OSWrapperPC.cpp (unity build).
// Yang khusus PC dalam lapisan SDL: tetingkap, OpenGL ES lewat ANGLE (libEGL.dll + libGLESv2.dll sebelah exe: Direct3D 11, atau 9 pada
// GPU lama), kadar skrin, dan main(). Selebihnya dikongsi semua platform: platform/shared/oswrapper.
#include <SDL_syswm.h>

#include "mc_pc.h"

static int WantedW, WantedH;  // 0 = seluruh skrin

extern "C" void mc_pc_window_size(int w, int h)
{
    WantedW = w;
    WantedH = h;
}

static Uint32 McWindowFlags(int *w, int *h)
{
    mc_pc_step("opening the game window");
    if (WantedW <= 0 || WantedH <= 0)
        return SDL_WINDOW_FULLSCREEN_DESKTOP;  // tanpa bingkai, resolusi desktop: ALT+TAB terus, tiada tukar mod skrin
    *w = WantedW;
    *h = WantedH;
    // Monitor lebih kecil daripada saiz yang disimpan (monitor lain, komputer riba): muat di atas bar tugas, nisbah sama
    SDL_Rect room;
    if (SDL_GetDisplayUsableBounds(0, &room) == 0)
    {
        const int frame = 2 * (GetSystemMetrics(SM_CXSIZEFRAME) + GetSystemMetrics(SM_CXPADDEDBORDER));
        const double fits = SDL_min((double)(room.w - frame) / *w, (double)(room.h - frame - GetSystemMetrics(SM_CYCAPTION)) / *h);
        if (fits > 0.0 && fits < 1.0)
        {
            *w = (int)(*w * fits) & ~1;
            *h = (int)(*h * fits) & ~1;
            mc_log("a window of %dx%d does not fit this screen (%dx%d without the taskbar): %dx%d", WantedW, WantedH, room.w, room.h, *w, *h);
        }
    }
    return 0;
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
           mode.w, mode.h, mode.refresh_rate, WantedW ? "in a window" : "full screen");

    // hitam, bukan apa-apa yang tertinggal dalam memori GPU, sampai skrin muat (halaman UI) keluar
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    SDL_GL_SwapWindow(Window);
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(Window, &w, &h);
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

static void McPresent()
{
    mc_pc_ui_draw(windowSize[0], windowSize[1]);
    mc_pc_picture_frame(windowSize[0], windowSize[1]);
    SDL_GL_SwapWindow(Window);
    mc_pc_frame();
}

static void McAppLeft()
{
}

static void McAppBack()
{
}

static void McGraphicsLost()
{
    mc_log("the graphics device was lost (driver restarted?)");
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
        mc_samp_leave();
        mc_pc_exit(0);
    }
    if (event->type != SDL_WINDOWEVENT)
        return 1;
    if (event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
        mc_pc_ui_size(event->window.data1, event->window.data2);
    else if (event->window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
        mc_pc_ui_focus();
    return 1;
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
