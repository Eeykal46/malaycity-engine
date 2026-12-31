// C++17, platform/pc/cpp/mc_pc_microphone.cpp, Windows (PC). Mikrofon voice chat dan pembesar suara untuk ujian mikrofon launcher (tab Voice),
// lewat SDL2 (mc_microphone.h). Android: Microphone.java, iOS: MCMicrophone.swift.
//
// Windows tak bertanya kepada app desktop; suisnya dalam Settings > Privacy > Microphone.
#include "mc_microphone.h"
#include "mc_pc.h"
#include "mc_system.h"

#include <SDL.h>

#include <algorithm>
#include <mutex>
#include <string>
#include <utility>

namespace
{
constexpr int Rate = 48000, Tail = Rate * 3 / 20;  // Tail: senyap di hujung rakaman, selama bunyi masih dalam peranti

std::mutex Lock;  // SDL_InitSubSystem dan Chosen: launcher menyenaraikan mikrofon semasa thread mikrofon membuka satu
std::string Chosen;
SDL_AudioDeviceID Device, Speaker;
int Length;

bool sound()  // launcher: bunyi SDL dibuka kali pertama diperlukan, dan kekal untuk game
{
    std::lock_guard<std::mutex> hold(Lock);
    if (SDL_WasInit(SDL_INIT_AUDIO) || SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
        return true;
    mc_log("no sound system: %s", SDL_GetError());
    return false;
}

SDL_AudioSpec voice_format()
{
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq = Rate;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 2048;
    return want;
}

void SDLCALL recorded(void *, Uint8 *stream, int length)
{
    mc_microphone_samples((const short *)stream, length / (int)sizeof(short));
}

void look_for(void *wanted, const char *name)
{
    auto &search = *(std::pair<std::string, bool> *)wanted;
    search.second = search.second || search.first == name;
}

bool connected(const std::string &name)
{
    std::pair<std::string, bool> search(name, false);
    mc_pc_microphones(look_for, &search);
    return search.second;
}
}  // namespace

extern "C" void mc_pc_microphones(void (*found)(void *user, const char *name), void *user)
{
    if (!sound())
        return;
    for (int i = 0, n = SDL_GetNumAudioDevices(1); i < n; ++i)
        if (const char *name = SDL_GetAudioDeviceName(i, 1))
            found(user, name);
}

extern "C" void mc_pc_microphone_choose(const char *name)
{
    std::lock_guard<std::mutex> hold(Lock);
    Chosen = name ? name : "";
}

extern "C" int mc_microphone_present(void)
{
    return SDL_WasInit(SDL_INIT_AUDIO) && SDL_GetNumAudioDevices(1) != 0;
}

extern "C" int mc_microphone_permission(void)
{
    return mc_microphone_present() ? MC_MICROPHONE_ALLOWED : MC_MICROPHONE_NONE;
}

extern "C" void mc_microphone_ask(void)
{
}

extern "C" int mc_microphone_device_open(void)
{
    if (!sound())
        return 0;
    std::string name;
    {
        std::lock_guard<std::mutex> hold(Lock);
        name = Chosen;
    }
    if (!name.empty() && !connected(name))
    {
        mc_log("microphone: \"%s\" is not connected, using the default one", name.c_str());
        name.clear();
    }
    SDL_AudioSpec want = voice_format(), have;
    want.callback = recorded;
    Device = SDL_OpenAudioDevice(name.empty() ? nullptr : name.c_str(), 1, &want, &have, 0);
    if (!Device)
    {
        mc_log("microphone: could not be opened: %s", SDL_GetError());
        return 0;
    }
    SDL_PauseAudioDevice(Device, 0);
    mc_log("microphone: open, %s, %s, %d Hz, %d samples at a time", SDL_GetCurrentAudioDriver(), name.empty() ? "default device" : name.c_str(),
           have.freq, have.samples);
    return 1;
}

extern "C" void mc_microphone_device_close(void)
{
    if (Device)
        SDL_CloseAudioDevice(Device);
    Device = 0;
}

extern "C" int mc_microphone_playback_start(const short *samples, int count)
{
    const SDL_AudioSpec want = voice_format();
    Speaker = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    if (!Speaker)
    {
        mc_log("launcher: the recording cannot be played: %s", SDL_GetError());
        return 0;
    }
    static const short silence[Tail] = {};
    Length = count;
    SDL_QueueAudio(Speaker, samples, (Uint32)count * sizeof(short));
    SDL_QueueAudio(Speaker, silence, sizeof(silence));
    SDL_PauseAudioDevice(Speaker, 0);
    return 1;
}

extern "C" int mc_microphone_playback_position(void)
{
    return std::max(Length - (int)(SDL_GetQueuedAudioSize(Speaker) / sizeof(short)), 0);
}

extern "C" void mc_microphone_playback_stop(void)
{
    if (Speaker)
        SDL_CloseAudioDevice(Speaker);
    Speaker = 0;
}
