// C++17, platform/pc/launcher/microphone_test.cpp, PC. Lihat microphone_test.h.
#include "microphone_test.h"

#include "mc_microphone.h"
#include "mc_system.h"

#include <SDL.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <thread>

namespace mcpc
{
namespace
{
using Clock = std::chrono::steady_clock;

const size_t Rate = 48000, Listen = Rate * 4;
const auto Step = std::chrono::milliseconds(50);
const auto Patience = std::chrono::seconds(8);  // peranti yang tak pernah memberi bunyi
const double Quietest = -48.0;                  // dB: bar kosong

bool sound()
{
    if (SDL_WasInit(SDL_INIT_AUDIO) || SDL_InitSubSystem(SDL_INIT_AUDIO) == 0)
        return true;
    mc_log("launcher: no sound system: %s", SDL_GetError());
    return false;
}

int level(const short *samples, size_t count)
{
    int peak = 0;
    for (size_t i = 0; i < count; ++i)
        peak = std::max(peak, std::abs((int)samples[i]));
    return peak ? (int)std::lround(std::clamp((20.0 * std::log10(peak / 32768.0) - Quietest) / -Quietest, 0.0, 1.0) * 100.0) : 0;
}

void play(const std::vector<short> &voice, const std::atomic<bool> &stop, const std::function<void(bool, int)> &report)
{
    SDL_AudioSpec want;
    SDL_zero(want);
    want.freq = (int)Rate;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 2048;
    const SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    if (!device)
    {
        mc_log("launcher: the recording cannot be played: %s", SDL_GetError());
        return;
    }
    SDL_QueueAudio(device, voice.data(), (Uint32)(voice.size() * sizeof(short)));
    SDL_PauseAudioDevice(device, 0);
    for (size_t left; !stop && (left = SDL_GetQueuedAudioSize(device) / sizeof(short)) != 0;)
    {
        const size_t at = voice.size() - left;
        report(true, level(&voice[at], std::min(left, Rate / 20)));
        std::this_thread::sleep_for(Step);
    }
    if (!stop)
        std::this_thread::sleep_for(Step * 3);  // yang sudah dalam peranti
    SDL_CloseAudioDevice(device);
}
}  // namespace

std::vector<std::string> microphones()
{
    std::vector<std::string> names;
    if (sound())
        for (int i = 0, n = SDL_GetNumAudioDevices(1); i < n; ++i)
            if (const char *name = SDL_GetAudioDeviceName(i, 1))
                names.push_back(name);
    return names;
}

bool test_microphone(int volume, const std::atomic<bool> &stop, const std::function<void(bool, int)> &report)
{
    if (!sound())
        return false;
    std::vector<short> voice, part(Rate / 2);
    voice.reserve(Listen);
    bool good = true;
    mc_microphone_start();
    for (auto heard = Clock::now(); !stop && voice.size() < Listen;)
    {
        std::this_thread::sleep_for(Step);
        const int n = mc_microphone_read(part.data(), (int)part.size());
        if (n < 0 || (n == 0 && Clock::now() - heard > Patience))
        {
            good = false;
            break;
        }
        if (n == 0)
            continue;
        heard = Clock::now();
        for (int i = 0; i < n; ++i)
            part[(size_t)i] = (short)std::clamp(part[(size_t)i] * volume / 100, -32768, 32767);
        report(false, level(part.data(), (size_t)n));
        voice.insert(voice.end(), part.begin(), part.begin() + n);
    }
    mc_microphone_stop();
    if (good && !stop)
        play(voice, stop, report);
    return good;
}
}  // namespace mcpc
