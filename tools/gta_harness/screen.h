// C++, tools/gta_harness/screen.h, Linux x86_64 (perlu libgles-dev, libegl-dev dan Mesa; run.sh memautnya untuk draw_check dan texture_check).
// RenderWare GTA yang SEBENAR atas OpenGL ES yang sebenar (Mesa, tanpa kad grafik), dengan thread lukisan sendiri macam dalam game.
#pragma once
#include "RWMBR/SDK/rq/RenderQueue.h"
#include "RWMBR/SDK/src/plcore/badevice.h"
#include "Code/skeleton/platform.h"

#include <cstdio>
#include <pthread.h>
#include <unistd.h>

// EGL dan OpenGL ES, ditulis sendiri: header lama dalam source GTA (thirdparty/nvidia-tegra) mengganti yang sistem
extern "C"
{
void *eglGetProcAddress(const char *);
unsigned eglInitialize(void *, int *, int *);
unsigned eglBindAPI(unsigned);
unsigned eglChooseConfig(void *, const int *, void **, int, int *);
void *eglCreateContext(void *, void *, void *, const int *);
void *eglCreatePbufferSurface(void *, void *, const int *);
unsigned eglMakeCurrent(void *, void *, void *, void *);
const unsigned char *glGetString(unsigned);
void glReadPixels(int, int, int, int, unsigned, unsigned, void *);
unsigned glGetError();
}

RwBool PluginAttach();
extern RenderQueue *renderQueue;

namespace
{
constexpr int Size = 256;
int Failed;
void *Display, *Surface, *Context;
}  // namespace

// ---- thread lukisan, macam dalam game (RenderQueue.cpp GraphicsThread): arahan dilukis di thread lain, bila-bila
extern "C" int IsAndroidPaused;
extern "C" volatile int Here;
int IsAndroidPaused;
volatile int Here;
struct Wait
{
    pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
    pthread_cond_t c = PTHREAD_COND_INITIALIZER;
    int n = 0;
};
void *OS_MutexCreate(const char *)
{
    return new pthread_mutex_t(PTHREAD_MUTEX_INITIALIZER);
}
void OS_MutexObtain(void *m)
{
    pthread_mutex_lock((pthread_mutex_t *)m);
}
void OS_MutexRelease(void *m)
{
    pthread_mutex_unlock((pthread_mutex_t *)m);
}
void *OS_SemaphoreCreate()
{
    return new Wait();
}
void OS_SemaphorePost(void *s)
{
    Wait *w = (Wait *)s;
    pthread_mutex_lock(&w->m);
    w->n++;
    pthread_cond_signal(&w->c);
    pthread_mutex_unlock(&w->m);
}
void OS_SemaphoreWait(void *s)
{
    Wait *w = (Wait *)s;
    pthread_mutex_lock(&w->m);
    while (!w->n)
        pthread_cond_wait(&w->c, &w->m);
    w->n--;
    pthread_mutex_unlock(&w->m);
}
void OS_ThreadSleep(int us)
{
    usleep(us);
}
void OS_ThreadMakeCurrent()
{
    Here = eglMakeCurrent(Display, Surface, Surface, Context);
}
void OS_ThreadUnmakeCurrent()
{
    eglMakeCurrent(Display, NULL, NULL, NULL);
    Here = 0;
}
enum OSThreadPriority : unsigned;
void *OS_ThreadLaunch(unsigned int (*f)(void *), void *data, unsigned int, const char *, int, OSThreadPriority)
{
    pthread_t t;
    pthread_create(&t, NULL, (void *(*)(void *))f, data);
    return (void *)t;
}

namespace
{

void check(bool ok, const char *what)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

bool open_screen()
{
    typedef void *(*GetDisplay)(unsigned, void *, const int *);
    const GetDisplay get = (GetDisplay)eglGetProcAddress("eglGetPlatformDisplayEXT");
    void *d = get ? get(0x31DD /* EGL_PLATFORM_SURFACELESS_MESA */, NULL, NULL) : NULL, *c = NULL;
    int n = 0;
    if (!d || !eglInitialize(d, NULL, NULL) || !eglBindAPI(0x30A0 /* OpenGL ES */))
        return false;
    // jenis ES2, pbuffer, 8 bit setiap warna, kedalaman 24
    const int want[] = {0x3040, 4, 0x3033, 1, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3025, 24, 0x3038};
    const int version[] = {0x3098, 2, 0x3038}, size[] = {0x3057, Size, 0x3056, Size, 0x3038};
    if (!eglChooseConfig(d, want, &c, 1, &n) || !n)
        return false;
    void *k = eglCreateContext(d, c, NULL, version), *s = eglCreatePbufferSurface(d, c, size);
    Display = d, Surface = s, Context = k;
    return eglMakeCurrent(d, s, s, k);
}

// false = tiada OpenGL ES di mesin ni
bool start_engine()
{
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!open_screen())
    {
        printf("FAIL no OpenGL ES here (apt: libgles-dev libegl-dev libgl1-mesa-dri)\n");
        return false;
    }
    printf("%s, %s\n", glGetString(0x1F01), glGetString(0x1F02));
    RenderQueue::Initialize();
    check(RwEngineInit(psGetMemoryFunctions(), 0, 4 << 20), "RwEngineInit");
    check(PluginAttach(), "all plugins of the game attached");
    RwEngineOpenParams params = {};
    check(RwEngineOpen(&params), "RwEngineOpen");
    check(RwEngineStart(), "RwEngineStart");
    return true;
}
}  // namespace
