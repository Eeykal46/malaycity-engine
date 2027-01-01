// C++, platform/shared/oswrapper/os_events.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Acara SDL jadi NVEvent yang ANDMain.cpp proses, dan kitar hayat app: thread GL diparkir sebelum app ke latar belakang (iOS bunuh
// app yang guna GL di latar belakang, Android ambil balik surface tetingkap).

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

// Kitar hayat. Pemerhati ni dipanggil terus dalam SDL_PumpEvents (thread utama game, dalam NVEventGetNextEvent), semasa
// UIKit / activity Android beritahu app nak tidak aktif. Kesan NV_EVENT_PAUSE ANDMain dibuat di sini, bukan dibaris: thread GL mesti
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
            mc_log("GL thread did not release the context within %d ms", MC_PARK_GL_MS);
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
        mc_loading_left();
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
        McAppLeft();
        mc_log("app moved to background");
        break;
    case SDL_APP_DIDENTERFOREGROUND:
        McAppBack();
        SDL_AtomicSet(&InBackground, 0);
        QueueEvent(NV_EVENT_RESUME);
        mc_audio_outputs_changed(0);
        mc_log("app back in foreground");
        break;
    case SDL_APP_LOWMEMORY:
        QueueEvent(NV_EVENT_LOMEM);
        mc_log("low memory warning");
        break;
    case SDL_APP_TERMINATING:
        QueueEvent(NV_EVENT_QUIT);
        break;
    }
    return 1;
}

// Skrin sentiasa hidup: OS_ScreenSetWakeLock dipanggil dari thread game, SDL mesti diubah dari thread utama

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
#ifndef MC_MOUSE  // PC: SDL_pc.cpp, dan game mengikutnya sendiri antara dua frame (source/graphics/window_size.cpp)
    case SDL_WINDOWEVENT:
        if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)
        {
            ev->m_type = NV_EVENT_WINDOW_SIZE;
            SDL_GL_GetDrawableSize(Window, &ev->m_data.m_size.m_w, &ev->m_data.m_size.m_h);
            mc_log("screen size changed: %dx%d", ev->m_data.m_size.m_w, ev->m_data.m_size.m_h);
            return true;
        }
        return false;
#endif
    case SDL_RENDER_DEVICE_RESET:
        McGraphicsLost();
        return false;
    case SDL_KEYDOWN:
    case SDL_KEYUP:
        SendKey(event.key);
        return false;
    case SDL_FINGERDOWN:
    case SDL_FINGERMOTION:
    case SDL_FINGERUP:
        return TouchEvent(event.type, event.tfinger, ev);
#ifdef MC_MOUSE
    case SDL_TEXTINPUT:
        mc_pc_ui_text(event.text.text);
        return false;
    case SDL_MOUSEMOTION:
    case SDL_MOUSEBUTTONDOWN:
    case SDL_MOUSEBUTTONUP:
    case SDL_MOUSEWHEEL:
        MouseEvent(event);
        return false;
#endif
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
    ReleaseKeys();
#ifdef MC_MOUSE
    UpdateInputMode();
    McWindowFollow();
#endif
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
