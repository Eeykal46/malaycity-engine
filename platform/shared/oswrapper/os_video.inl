// C++, platform/shared/oswrapper/os_video.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Tetingkap SDL + konteks GLES2, konteks antara thread, present, semakan gambar dan baris status setiap 5 saat dalam log.

// Masa paling lama tunggu thread GL lepaskan konteks sebelum app ke latar belakang
#define MC_PARK_GL_MS 2000

bool DoInitGraphics = true;

static SDL_Window *Window;
static SDL_GLContext Context;
// Framebuffer + renderbuffer warna paparan. Android dan PC: 0 (framebuffer 0 ialah skrin). iOS: FBO SDL sendiri, diisi oleh
// McWindowReady (SDL_ios.cpp) - di sana renderbuffer warna MESTI terikat bila SDL_GL_SwapWindow dipanggil (presentRenderbuffer, lihat
// SDL_syswm.h "colorbuffer"). Game Android (RQES2Texture.cpp RQ_Command_rqTargetCreate) ikat renderbuffer render
// target dan tak pulangkan, sebab di Android EGL tak kisah. Tanpa ikat semula: iOS present renderbuffer yang salah,
// GL_INVALID_OPERATION (0x502) setiap frame dan skrin hitam walaupun game jalan 60 FPS (uji iPhone 8 Dis 2026).
static GLuint ViewFramebuffer, ViewColorbuffer;

static SDL_atomic_t InBackground;
static SDL_atomic_t ThreadsWithContext;
static thread_local bool HasContext;

// Tetingkap + konteks. Kedalaman 24 + stensil 8 dulu (semua iPhone, hampir semua Android); GPU lama yang tiada: 16 + 8, kemudian 16.
static bool CreateWindowAndContext(int w, int h)
{
    static const int depths[][2] = {{24, 8}, {16, 8}, {16, 0}};
    for (unsigned int i = 0; i < SDL_arraysize(depths); i++)
    {
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, depths[i][0]);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, depths[i][1]);
        Window = SDL_CreateWindow("MALAYCITY", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, w, h,
                                  SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_BORDERLESS |
                                      SDL_WINDOW_ALLOW_HIGHDPI);
        if (Window && (Context = SDL_GL_CreateContext(Window)))
            return true;
        mc_log("GLES2 window/context failed (depth %d, stencil %d): %s", depths[i][0], depths[i][1], SDL_GetError());
        if (Window)
            SDL_DestroyWindow(Window);
        Window = NULL;
    }
    return false;
}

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
    SDL_GL_SetAttribute(SDL_GL_RETAINED_BACKING, 0);  // game lukis semula seluruh skrin setiap frame

    SDL_DisplayMode mode;
    int w = 1280, h = 720;
    if (SDL_GetDesktopDisplayMode(0, &mode) == 0)
    {
        w = SDL_max(mode.w, mode.h);  // landskap
        h = SDL_min(mode.w, mode.h);
    }
    if (!CreateWindowAndContext(w, h))
    {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MALAYCITY", "Couldn't start OpenGL ES 2.", NULL);
        exit(1);
    }
    McWindowReady();
    // saiz dalam piksel sebenar (skrin Retina): renderer dan koordinat sentuhan guna saiz yang sama
    SDL_GL_GetDrawableSize(Window, &windowSize[0], &windowSize[1]);
    mc_log("screen %dx%d pixels (%dx%d points)", windowSize[0], windowSize[1], w, h);
    SDL_GL_MakeCurrent(Window, NULL);
    return true;
}

static SDL_atomic_t GLInfoLogged;

static void LogGLInfo()
{
    if (!SDL_AtomicCAS(&GLInfoLogged, 0, 1))
        return;
    const char *extensions = (const char *)glGetString(GL_EXTENSIONS);
    mc_log("GL: %s | %s | %s", (const char *)glGetString(GL_VENDOR), (const char *)glGetString(GL_RENDERER),
           (const char *)glGetString(GL_VERSION));
    mc_log("GL extensions: %s", extensions ? extensions : "(none)");
    if (!extensions)
        extensions = "";
    // TextureDatabaseRuntime::Load pilih format tekstur ikut sambungan ni: PVR dulu, kemudian DXT (GPU ATC: ditukar dari DXT), kemudian ETC
    const char *format = strstr(extensions, "GL_IMG_texture_compression_pvrtc") ? "pvr"
                         : strstr(extensions, "GL_EXT_texture_compression_dxt1") ||
                                 strstr(extensions, "GL_EXT_texture_compression_s3tc") ||
                                 strstr(extensions, "GL_AMD_compressed_ATC_texture")
                             ? "dxt"
                             : "etc";
    char file[64];
    snprintf(file, sizeof(file), "texdb/gta3/gta3.%s.dat", format);
    mc_log("GL texture format of the game: %s (%s %s)", format, file, mc_files_data(file) ? "present" : "MISSING from the data!");
}

void NVEventEGLMakeCurrent()
{
    McMakeCurrent();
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
        mc_log("first frame displayed");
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
    mc_log("status: %.1f FPS, frame %u, picture: %s, memory %u MB (free %u MB), touches %d, GL error %#x, rebinds %u, "
               "audio: %s",
               frames * 1000.0f / (now - last), totalFrames, picture, mc_sys_memory_mb(), mc_sys_memory_free_mb(),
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
    McPresent();
    if (diag)
    {
        mc_log("swap %u: framebuffer %d (view %u), renderbuffer %d (view %u)%s, GL error frame %#x, "
                   "after present %#x",
                   swaps, fb, ViewFramebuffer, rb, ViewColorbuffer, rebind ? " rebound" : "", frameError,
                   glGetError());
        diagSwaps++;
        if (rebind)
            diagRebinds++;
    }
    LogStatus();
}
