// C++17, platform/shared/microphone/mc_microphone_test.cpp, semua platform. Lihat mc_microphone.h.
#include "mc_microphone.h"

#include "mc_system.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <mutex>
#include <thread>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;

constexpr int Rate = 48000, Listen = Rate * 4;
constexpr auto Step = std::chrono::milliseconds(50);
constexpr auto Patience = std::chrono::seconds(8);  // peranti yang tak pernah memberi bunyi
constexpr auto Closing = std::chrono::seconds(3);   // menutup mikrofon: telefon tukar balik sesi audio
constexpr auto Late = std::chrono::seconds(2);      // pembesar suara yang lambat atau tersekat
constexpr double Quietest = -48.0;                  // dB: bar kosong

std::mutex &Turn = *new std::mutex;  // dipegang oleh ujian yang sedang jalan; tak pernah dimusnahkan (thread boleh hidup sampai proses tamat)
std::atomic<unsigned> Latest{0};     // nombor ujian yang dikehendaki: yang lain berhenti

int level(const short *samples, int count)
{
    int peak = 0;
    for (int i = 0; i < count; ++i)
        peak = std::max(peak, std::abs((int)samples[i]));
    return peak ? (int)std::lround(std::clamp((20.0 * std::log10(peak / 32768.0) - Quietest) / -Quietest, 0.0, 1.0) * 100.0) : 0;
}

struct Test
{
    unsigned number;
    int volume;
    mc_microphone_test_report report;
    void *user;

    bool stopped() const { return Latest != number; }

    bool listen(std::vector<short> &voice) const  // false = mikrofon tak dapat dibuka
    {
        std::vector<short> part((size_t)Rate / 2);
        voice.reserve((size_t)Listen + part.size());
        mc_microphone_start();
        bool good = true;
        for (auto heard = Clock::now(); !stopped() && voice.size() < (size_t)Listen;)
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
            report(user, MC_MICROPHONE_TEST_LISTENING, level(part.data(), n));
            voice.insert(voice.end(), part.begin(), part.begin() + n);
        }
        mc_microphone_stop();
        return good;
    }

    void play(const std::vector<short> &voice) const
    {
        // fon kepala balik ke bunyi stereo penuh hanya selepas mikrofon ditutup
        for (const auto limit = Clock::now() + Closing; !stopped() && !mc_microphone_closed() && Clock::now() < limit;)
            std::this_thread::sleep_for(Step / 5);
        const int count = (int)voice.size();
        if (stopped() || !mc_microphone_playback_start(voice.data(), count))
            return;
        const auto limit = Clock::now() + std::chrono::milliseconds(count * 1000LL / Rate) + Late;
        for (int at; !stopped() && (at = std::max(mc_microphone_playback_position(), 0)) < count && Clock::now() < limit;)
        {
            report(user, MC_MICROPHONE_TEST_PLAYING, level(&voice[(size_t)at], std::min(count - at, Rate / 20)));
            std::this_thread::sleep_for(Step);
        }
        mc_microphone_playback_stop();
    }

    void run() const
    {
        std::vector<short> voice;
        const bool good = listen(voice);
        if (good && !stopped())
            play(voice);
        report(user, good ? MC_MICROPHONE_TEST_OFF : MC_MICROPHONE_TEST_FAILED, 0);
    }
};
}  // namespace

extern "C" void mc_microphone_test_start(int volume, mc_microphone_test_report report, void *user)
{
    const Test test = {++Latest, std::clamp(volume, 0, 200), report, user};
    std::thread([test] {
        std::lock_guard<std::mutex> hold(Turn);
        if (!test.stopped())
            test.run();
    }).detach();
}

extern "C" void mc_microphone_test_stop(int wait)
{
    ++Latest;
    if (wait)
        std::lock_guard<std::mutex> hold(Turn);
}
