// C++17, tools/audio_out_check/sound_device_check.cpp, Linux (CI gta_code.yml). Pembesar suara dicucuk dan dicabut semasa game berjalan:
// OpenAL Soft game + platform/shared/openal/alc_sdl.c yang SEBENAR. Yang palsu cuma peranti SDL di bawahnya (di sini), dengan perangai SDL
// 2.32 di Windows: peranti yang dicabut terus memanggil callback, senyap. run.sh bina + jalankan, sekali lagi dengan ThreadSanitizer.
#include "mc_audio.h"

#include <SDL.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern "C"
{
    typedef struct ALCdevice_struct ALCdevice;
    typedef struct ALCcontext_struct ALCcontext;
    ALCdevice *alcOpenDevice(const char *name);
    ALCcontext *alcCreateContext(ALCdevice *device, const int *attrlist);
    char alcMakeContextCurrent(ALCcontext *context);
    void alcDestroyContext(ALCcontext *context);
    char alcCloseDevice(ALCdevice *device);
    void alGenSources(int n, unsigned *sources);
    void alGenBuffers(int n, unsigned *buffers);
    void alDeleteSources(int n, const unsigned *sources);
    void alDeleteBuffers(int n, const unsigned *buffers);
    void alBufferData(unsigned buffer, int format, const void *data, int size, int freq);
    void alSourcei(unsigned source, int param, int value);
    void alSourcePlay(unsigned source);
    void alGetSourcei(unsigned source, int param, int *value);
    void alGetSourcef(unsigned source, int param, float *value);
    void PauseOpenSLES(ALCdevice *device, int value);
}

using Clock = std::chrono::steady_clock;

static int Failed;

static void check(const char *what, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    Failed += !ok;
}

static void wait_ms(int ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

template <class Test> static bool soon(Test test, int ms = 2000)
{
    const auto end = Clock::now() + std::chrono::milliseconds(ms);
    while (!test())
    {
        if (Clock::now() > end)
            return false;
        wait_ms(5);
    }
    return true;
}

// ---- PC palsu

namespace pc
{
struct Output
{
    SDL_AudioSpec spec;
    std::mutex lock;  // SDL: callback tak berjalan semasa jeda berubah
    bool paused = true, connected = true, closing = false;
    int crossings = 0, peak = 0;
    bool above = false;
    std::thread thread;
};
std::mutex Lock;
std::map<SDL_AudioDeviceID, std::shared_ptr<Output>> Open;
SDL_AudioDeviceID Next = 2;
std::atomic<int> Outputs, Opened, Closed, SlowOpen;
std::atomic<bool> Refuses;

void run(std::shared_ptr<Output> o)
{
    std::vector<short> room(o->spec.size / sizeof(short));
    auto at = Clock::now();
    for (;;)
    {
        at += std::chrono::microseconds(1000000LL * o->spec.samples / o->spec.freq);
        std::this_thread::sleep_until(at);
        std::lock_guard<std::mutex> hold(o->lock);
        if (o->closing)
            return;
        if (o->paused)
            continue;
        o->spec.callback(o->spec.userdata, (Uint8 *)room.data(), (int)o->spec.size);
        for (size_t i = 0; o->connected && i < room.size(); i += 2)
        {
            o->peak = std::max(o->peak, std::abs((int)room[i]));
            if (o->above ? room[i] < -200 : room[i] > 200)
            {
                o->crossings += !o->above;
                o->above = !o->above;
            }
        }
    }
}

std::shared_ptr<Output> now()
{
    std::lock_guard<std::mutex> hold(Lock);
    return Open.empty() ? nullptr : Open.rbegin()->second;
}

int open_count()
{
    std::lock_guard<std::mutex> hold(Lock);
    return (int)Open.size();
}

struct Heard
{
    int hz, peak;
};
Heard listen(int ms)
{
    const auto o = now();
    if (!o)
        return {0, 0};
    const auto start = Clock::now();
    {
        std::lock_guard<std::mutex> hold(o->lock);
        o->crossings = o->peak = 0;
    }
    wait_ms(ms);
    std::lock_guard<std::mutex> hold(o->lock);
    return {(int)std::lround(o->crossings / std::chrono::duration<double>(Clock::now() - start).count()), o->peak};
}

void plug_in()
{
    ++Outputs;
    mc_audio_outputs_changed(0);
}

void pull_out()  // peranti terakhir: SDL tak jumpa pengganti, jadi REMOVED dengan nombor peranti yang sedang dibuka
{
    SDL_AudioDeviceID id = 0;
    --Outputs;
    {
        std::lock_guard<std::mutex> hold(Lock);
        if (!Open.empty())
        {
            id = Open.rbegin()->first;
            std::lock_guard<std::mutex> device(Open.rbegin()->second->lock);
            Open.rbegin()->second->connected = false;
        }
    }
    mc_audio_outputs_changed(id);
}
}  // namespace pc

static thread_local std::string Error;

extern "C"
{
    int SDL_AtomicSet(SDL_atomic_t *a, int v) { return __atomic_exchange_n(&a->value, v, __ATOMIC_SEQ_CST); }
    int SDL_AtomicGet(SDL_atomic_t *a) { return __atomic_load_n(&a->value, __ATOMIC_SEQ_CST); }
    int SDL_AtomicAdd(SDL_atomic_t *a, int v) { return __atomic_fetch_add(&a->value, v, __ATOMIC_SEQ_CST); }
    SDL_bool SDL_AtomicCAS(SDL_atomic_t *a, int old, int now)
    {
        return __atomic_compare_exchange_n(&a->value, &old, now, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST) ? SDL_TRUE : SDL_FALSE;
    }
    void *SDL_AtomicSetPtr(void **a, void *v) { return __atomic_exchange_n(a, v, __ATOMIC_SEQ_CST); }
    void *SDL_AtomicGetPtr(void **a) { return __atomic_load_n(a, __ATOMIC_SEQ_CST); }
    SDL_mutex *SDL_CreateMutex(void) { return (SDL_mutex *)new std::recursive_mutex; }
    int SDL_LockMutex(SDL_mutex *m) { return ((std::recursive_mutex *)m)->lock(), 0; }
    int SDL_UnlockMutex(SDL_mutex *m) { return ((std::recursive_mutex *)m)->unlock(), 0; }
    SDL_Thread *SDL_CreateThread(SDL_ThreadFunction run, const char *, void *data)
    {
        return (SDL_Thread *)new std::thread([=] { run(data); });
    }
    void SDL_WaitThread(SDL_Thread *thread, int *)
    {
        ((std::thread *)thread)->join();
        delete (std::thread *)thread;
    }
    void SDL_DetachThread(SDL_Thread *thread)
    {
        ((std::thread *)thread)->detach();
        delete (std::thread *)thread;
    }
    Uint64 SDL_GetTicks64(void) { return (Uint64)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch()).count(); }
    void SDL_Delay(Uint32 ms) { wait_ms((int)ms); }
    void *SDL_memset(void *to, int c, size_t n) { return memset(to, c, n); }
    int SDL_SetError(const char *format, ...)
    {
        char text[256];
        va_list args;
        va_start(args, format);
        vsnprintf(text, sizeof(text), format, args);
        va_end(args);
        Error = text;
        return -1;
    }
    const char *SDL_GetError(void) { return Error.c_str(); }
    Uint32 SDL_WasInit(Uint32 flags) { return flags; }
    int SDL_InitSubSystem(Uint32) { return 0; }
    const char *SDL_GetCurrentAudioDriver(void) { return "check"; }
    int SDL_GetNumAudioDevices(int capture) { return capture ? 0 : (int)pc::Outputs; }

    SDL_AudioDeviceID SDL_OpenAudioDevice(const char *, int, const SDL_AudioSpec *want, SDL_AudioSpec *have, int)
    {
        wait_ms(pc::SlowOpen);
        if (!pc::Outputs || pc::Refuses)
            return SDL_SetError("the device is busy"), 0;
        auto o = std::make_shared<pc::Output>();
        o->spec = *want;
        o->spec.size = (Uint32)want->samples * want->channels * sizeof(short);
        if (have)
            *have = o->spec;
        std::lock_guard<std::mutex> hold(pc::Lock);
        o->thread = std::thread(pc::run, o);
        pc::Open[pc::Next] = o;
        ++pc::Opened;
        return pc::Next++;
    }

    void SDL_CloseAudioDevice(SDL_AudioDeviceID id)
    {
        std::shared_ptr<pc::Output> o;
        {
            std::lock_guard<std::mutex> hold(pc::Lock);
            o = pc::Open.at(id);
            pc::Open.erase(id);
        }
        {
            std::lock_guard<std::mutex> hold(o->lock);
            o->closing = true;
        }
        o->thread.join();
        ++pc::Closed;
    }

    void SDL_PauseAudioDevice(SDL_AudioDeviceID id, int pause)
    {
        std::shared_ptr<pc::Output> o;
        {
            std::lock_guard<std::mutex> hold(pc::Lock);
            o = pc::Open.at(id);
        }
        std::lock_guard<std::mutex> hold(o->lock);
        o->paused = pause != 0;
    }

    SDL_AudioStatus SDL_GetAudioDeviceStatus(SDL_AudioDeviceID) { return SDL_AUDIO_PLAYING; }

    void mc_audio_log(const char *text)
    {
        if (!strstr(text, "AL lib"))
            printf("    %s\n", text);
    }
    void mc_audio_device_opened(void) {}
}

// ---- game

// Voice chat SA-MP bercampur di hujung setiap panggilan: tempat melihat kalau thread senyap dan peranti baru berjalan serentak
static std::atomic<int> Mixing, Together, Mixes;

static void voice(short *, int, int)
{
    if (++Mixing > 1)
        ++Together;
    ++Mixes;
    std::this_thread::sleep_for(std::chrono::microseconds(300));
    --Mixing;
}

static ALCdevice *Device;
static ALCcontext *Context;

static void start_game()
{
    Device = alcOpenDevice(nullptr);
    const int attributes[] = {0x1007, 22050, 0};
    Context = Device ? alcCreateContext(Device, attributes) : nullptr;
    if (!Context)
    {
        printf("FAIL OpenAL did not start\n");
        exit(1);
    }
    alcMakeContextCurrent(Context);
}

static void end_game()
{
    alcMakeContextCurrent(nullptr);
    alcDestroyContext(Context);
    alcCloseDevice(Device);
}

struct Tone
{
    unsigned source = 0, buffer = 0;
    Tone(double seconds, bool again = false)
    {
        std::vector<short> pcm((size_t)(44100 * seconds));
        for (size_t i = 0; i < pcm.size(); ++i)
            pcm[i] = (short)(std::sin(2.0 * M_PI * 500 * (double)i / 44100) * 16000);
        alGenBuffers(1, &buffer);
        alBufferData(buffer, 0x1101, pcm.data(), (int)(pcm.size() * sizeof(short)), 44100);
        alGenSources(1, &source);
        alSourcei(source, 0x1009, (int)buffer);
        alSourcei(source, 0x1007, again);
        alSourcePlay(source);
    }
    ~Tone()
    {
        alDeleteSources(1, &source);
        alDeleteBuffers(1, &buffer);
    }
    bool playing() const
    {
        int state = 0;
        alGetSourcei(source, 0x1010, &state);
        return state == 0x1012;
    }
    double at() const
    {
        float seconds = 0;
        alGetSourcef(source, 0x1024, &seconds);
        return seconds;
    }
};

static double moved(const Tone &t, int ms)
{
    const double from = t.at();
    wait_ms(ms);
    return t.at() - from;
}

static std::string status()
{
    char text[128];
    mc_audio_status(text, sizeof(text));
    return text;
}

static bool sounds(int ms = 300)
{
    const pc::Heard h = pc::listen(ms);
    return std::abs(h.hz - 500) < 60 && h.peak > 3000;
}

int main()
{
    setvbuf(stdout, nullptr, _IOLBF, 0);
    mc_audio_status(nullptr, 0);
    mc_audio_outputs_changed(0);  // sebelum game mula: tiada apa
    mc_audio_setup();
    mc_audio_set_mixer(voice);

    printf("--- the PC has no speakers\n");
    start_game();
    {
        const auto start = Clock::now();
        Tone t(0.4);
        const bool ended = soon([&] { return !t.playing(); }, 1500);
        const double took = std::chrono::duration<double>(Clock::now() - start).count();
        printf("    a sound of 0.40 s took %.2f s\n", took);
        check("a sound ends in its own time, nothing waits for it", ended && took > 0.2 && took < 0.9);  // mesin CI yang sibuk: 2 kali campur (0.09 s) lebih awal
        check("the log says why nothing is heard", status().find("no sound output") == 0);
        check("no device was opened", pc::Opened == 0);
    }

    printf("--- a headset is plugged in\n");
    {
        Tone t(30.0);
        wait_ms(100);
        const double before = t.at();
        pc::plug_in();
        check("it is opened by itself", soon([] { return pc::open_count() == 1; }));
        check("the sound that was playing is heard", sounds());
        const double after = t.at();
        check("and it went on, it did not start again", after > before + 0.2 && after < before + 1.5);
        check("the log says it plays", status().find("playing") == 0);

        pc::plug_in();
        mc_audio_outputs_changed(0);
        mc_audio_outputs_changed(77);  // peranti lain (mikrofon launcher) hilang
        wait_ms(150);
        check("a second one changes nothing: Windows chooses, SDL follows", pc::Opened == 1 && pc::Closed == 0 && sounds());
        --pc::Outputs;

        printf("--- the headset is pulled out\n");
        pc::pull_out();
        check("it is closed", soon([] { return pc::open_count() == 0; }));
        const double silent = moved(t, 400);
        printf("    0.40 s without it: the sound moved %.2f s\n", silent);
        check("the sound goes on in its own time", silent > 0.25 && silent < 0.65);

        printf("--- the game is paused without a headset, one is plugged in, the game goes on\n");
        PauseOpenSLES(Device, 1);
        wait_ms(80);
        check("paused: nothing moves", moved(t, 200) < 0.01);
        pc::plug_in();
        check("the headset is opened", soon([] { return pc::open_count() == 1; }));
        wait_ms(80);
        check("still paused", moved(t, 200) < 0.01 && pc::listen(100).peak == 0);
        PauseOpenSLES(Device, 0);
        check("heard after the pause", sounds());

        printf("--- the headset is in use by another program\n");
        pc::pull_out();
        soon([] { return pc::open_count() == 0; });
        pc::Refuses = true;
        pc::plug_in();
        wait_ms(200);
        const double busy = moved(t, 300);
        check("not opened, and the sound goes on in silence", pc::open_count() == 0 && busy > 0.15 && busy < 0.55);
        pc::Refuses = false;
        mc_audio_outputs_changed(0);
        check("the next time it is", soon([] { return pc::open_count() == 1; }) && sounds());

        printf("--- opening takes half a second\n");
        pc::pull_out();
        soon([] { return pc::open_count() == 0; });
        pc::SlowOpen = 500;
        pc::plug_in();
        const auto asked = Clock::now();
        PauseOpenSLES(Device, 1);
        PauseOpenSLES(Device, 0);
        check("the game does not wait for it", Clock::now() - asked < std::chrono::milliseconds(200));
        const double slow = moved(t, 300);
        check("the sound goes on meanwhile", pc::open_count() == 0 && slow > 0.15 && slow < 0.55);
        check("and is heard then", soon([] { return pc::open_count() == 1; }) && sounds());
        pc::SlowOpen = 0;
    }

    printf("--- plugged in and out 40 times while the game plays sounds\n");
    {
        std::atomic<bool> done{false};
        std::thread hand([&] {
            for (int i = 0; i < 40; ++i)
            {
                if (pc::Outputs)
                    pc::pull_out();
                else
                    pc::plug_in();
                wait_ms(i % 7 * 5);
            }
            done = true;
        });
        while (!done)
        {
            Tone t(0.05);
            wait_ms(10);
        }
        hand.join();
        if (!pc::Outputs)
            pc::plug_in();
        else
            mc_audio_outputs_changed(0);
        Tone t(5.0, true);
        check("the last one that stayed is the only one open", soon([] { return pc::open_count() == 1; }) && (wait_ms(200), pc::open_count() == 1));
        check("and it sounds", sounds());
    }

    printf("--- the game ends while a headset is being opened\n");
    pc::pull_out();
    soon([] { return pc::open_count() == 0; });
    pc::SlowOpen = 300;
    pc::plug_in();
    wait_ms(50);
    end_game();
    wait_ms(500);
    check("nothing stays open", pc::open_count() == 0);
    pc::SlowOpen = 0;
    start_game();
    {
        Tone t(2.0);
        check("the next start plays at once", pc::open_count() == 1 && sounds());
    }
    end_game();
    check("closed with the game", pc::open_count() == 0 && pc::Opened == pc::Closed);
    check("never two devices mixing at the same time", Mixes > 100 && !Together);
    printf("%d failed\n", Failed);
    return Failed ? 1 : 0;
}
