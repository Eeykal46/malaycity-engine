// C++, platform/ios/platform/SDL_ios.cpp, iOS arm64. Sebahagian daripada OSWrapperIOS.cpp (unity build).
// Yang khusus iOS dalam lapisan SDL: paparan UIKit (framebuffer bukan 0), kadar skrin ProMotion, sesi latar belakang, dan main():
// launcher Swift dulu, kemudian enjin. Selebihnya dikongsi semua platform: platform/shared/oswrapper.
// Kitar hayat: thread GL diparkir sebelum app ke latar belakang (iOS bunuh app yang guna GL di latar belakang).
#include <SDL_syswm.h>

#include "mc_ios_system.h"
#include "mc_ios_ui.h"

// <MalayCity.app>/assets/, dengan '/' di hujung: fail APK GTA yang dibundle
static char AppAssetPath[512];

// Kadar paparan (S20, had FPS). Skrin iPhone Pro 120 Hz (Info.plist CADisableMinimumFrameDurationOnPhone), yang lain 60 Hz.
// DisplayInterval: minta kadar skrin 1 / n dari yang tertinggi, supaya skrin 120 Hz tak dibiar laju bila game 60 FPS (bateri,
// suhu). SDL sendiri minta 120 Hz sentiasa. Dari thread UI sahaja.
static void DisplayInterval(void *interval)
{
    SDL_iPhoneSetAnimationCallback(Window, (int)(intptr_t)interval, [](void *) {}, NULL);
}

static int McScreenHz()
{
    SDL_DisplayMode mode;
    return SDL_GetDesktopDisplayMode(0, &mode) == 0 && mode.refresh_rate > 0 ? mode.refresh_rate : 60;
}

static Uint32 McWindowFlags(int *, int *)
{
    return SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS;
}

// Present biasa SDL sahaja (presentRenderbuffer:). Build 154 cuba presentRenderbuffer:afterMinimumDuration: supaya 60 FPS atas skrin
// 120 Hz sekata: dalam rakaman user (23 Dis 2026) gambar GTA hilang (hitam) mulai frame pertama yang guna panggilan tu, sedangkan
// skrin muat dengan present biasa nampak. Jangan guna balik tanpa ujian telefon.
// *paced = 1: vsync sendiri menahan frame pada had tu (skrin 60 Hz + had 60). Selain tu jadual FrameClock yang menahan.
extern "C" int mc_samp_platform_set_fps(int limit, int *paced)
{
    const int hz = McScreenHz();
    const bool even = limit >= hz || hz % limit == 0;
    if (hz > 60)
        mc_ios_on_main_thread(DisplayInterval, (void *)(intptr_t)(even && limit < hz ? hz / limit : 1));
    *paced = limit >= hz;
    return hz;
}

static void McWindowReady()
{
    if (McScreenHz() > 60)
        DisplayInterval((void *)2);  // GTA asal tanpa SA-MP: 60 Hz cukup
    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if (SDL_GetWindowWMInfo(Window, &info) && info.subsystem == SDL_SYSWM_UIKIT)
    {
        ViewFramebuffer = info.info.uikit.framebuffer;
        ViewColorbuffer = info.info.uikit.colorbuffer;
        // WebView lutsinar mcui atas paparan GL (MCUiOverlay.swift); sentuhan lalu ke game kecuali kawasan UI. SA-MP OFF: skrin muat sahaja
        mc_ui_install((void *)info.info.uikit.window);
    }
    GLint fb = 0, rb = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fb);
    glGetIntegerv(GL_RENDERBUFFER_BINDING, &rb);
    mc_log("SDL GL view: framebuffer %u, color renderbuffer %u (currently bound: %d, %d)", ViewFramebuffer,
           ViewColorbuffer, fb, rb);
}

static void McMakeCurrent()
{
    SDL_GL_MakeCurrent(Window, Context);
}

static void McPresent()
{
    SDL_GL_SwapWindow(Window);
}

static void McAppLeft()
{
    mc_ios_background_time(mc_samp_active() != 0);  // sambungan server terus dijawab ~30 s
}

static void McGraphicsLost()  // iOS tak pernah buang konteks EAGL
{
}

static void McAppBack()
{
    mc_ios_background_time(false);
}

static const char *McBuildInfo(int index)
{
    switch (index)
    {
    case 0: return "Apple";
    case 1: return "iOS";
    default: return mc_sys_model();
    }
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

// main (SDL_main: SDL panggil dari UIApplicationMain selepas app siap dilancar, pada main thread)
int main(int argc, char *argv[])
{
    char home[400];
    if (!mc_ios_home_folder(home, sizeof(home)))
        return 1;
    char path[512];
    snprintf(path, sizeof(path), "%s/Documents", home);
    mkdir(path, 0755);
    mc_log_start(path);

    char app[400];
    if (!mc_ios_folder_app(app, sizeof(app)))
        snprintf(app, sizeof(app), ".");
    snprintf(AppAssetPath, sizeof(AppAssetPath), "%s/assets/", app);
    mc_log("APK files: %s", AppAssetPath);

    // Launcher dulu, macam LauncherActivity Android sebelum activity game: muat turun data, nama, PLAY. Kalau data
    // masih tak lengkap selepas PLAY, beritahu pemain dan kembali ke launcher.
    for (;;)
    {
        if (!mc_launcher_run())
        {
            mc_log("launcher could not be opened");
            return 1;
        }
        const char *missing = PrepareData(AppAssetPath);
        if (!missing)
            break;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MALAYCITY", missing, NULL);
    }
    return RunEngine(argv);
}
