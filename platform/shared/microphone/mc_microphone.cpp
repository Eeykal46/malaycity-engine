// C++, platform/shared/microphone/mc_microphone.cpp, semua platform. Lihat mc_microphone.h.
#include "mc_microphone.h"

#include "mc_system.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

namespace
{
using Clock = std::chrono::steady_clock;

constexpr size_t Rate = 48000, Limit = Rate / 2;       // sampel menunggu dibaca, paling banyak 0.5 s
constexpr auto Silent = std::chrono::milliseconds(2500);  // terbuka selama ni tanpa satu sampel pun = peranti rosak

struct Microphone
{
    std::mutex lock;
    std::condition_variable changed;
    bool thread = false;
    bool wanted = false;  // yang diminta
    bool open = false;    // yang sebenar
    bool opening = false;
    bool failed = false;  // percubaan sekarang gagal: tunggu start seterusnya
    std::vector<short> waiting;
    Clock::time_point asked, heard;
    size_t samples = 0;   // sejak dibuka
    int peak = 0;
};
Microphone &M = *new Microphone;  // tak pernah dimusnahkan: thread peranti boleh hidup sampai proses tamat

long long milliseconds(Clock::duration d)
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(d).count();
}

void report_closed()  // M.lock dipegang
{
    const double seconds = (double)M.samples / (double)Rate;
    if (M.samples && !M.peak)
        mc_log("microphone: closed, %.1f s recorded but only silence came (another app may be using it)", seconds);
    else
        mc_log("microphone: closed, %.1f s recorded, loudest %d%%", seconds, M.peak * 100 / 32768);
}

void run()
{
    std::unique_lock<std::mutex> hold(M.lock);
    for (;;)
    {
        M.changed.wait(hold, [] { return M.wanted ? !M.open && !M.failed : M.open; });
        if (M.wanted)
        {
            M.samples = 0;
            M.peak = 0;
            M.opening = true;
            hold.unlock();
            const bool ok = mc_microphone_device_open() != 0;
            hold.lock();
            M.opening = false;
            M.open = ok;
            M.failed = !ok;
            M.heard = Clock::now();
        }
        else
        {
            hold.unlock();
            mc_microphone_device_close();
            hold.lock();
            M.open = false;
            report_closed();
        }
    }
}
}  // namespace

extern "C" int mc_microphone_start(void)
{
    std::lock_guard<std::mutex> hold(M.lock);
    if (!M.thread)
    {
        M.thread = true;
        std::thread(run).detach();
    }
    if (!M.wanted)
    {
        M.wanted = true;
        M.failed = false;
        M.asked = M.heard = Clock::now();
        M.waiting.clear();
        M.changed.notify_one();
    }
    return 1;
}

extern "C" int mc_microphone_read(short *samples, int most)
{
    std::lock_guard<std::mutex> hold(M.lock);
    if (!M.wanted || M.failed)
        return -1;
    if (M.open && Clock::now() - M.heard > Silent)
    {
        mc_log("microphone: open but no sound came for %lld ms", milliseconds(Silent));
        M.failed = true;
        return -1;
    }
    const size_t n = std::min(M.waiting.size(), (size_t)std::max(most, 0));
    std::copy_n(M.waiting.begin(), n, samples);
    M.waiting.erase(M.waiting.begin(), M.waiting.begin() + (std::ptrdiff_t)n);
    return (int)n;
}

extern "C" void mc_microphone_stop(void)
{
    std::lock_guard<std::mutex> hold(M.lock);
    if (!M.wanted)
        return;
    M.wanted = false;
    M.waiting.clear();
    M.changed.notify_one();
}

extern "C" int mc_microphone_closed(void)
{
    std::lock_guard<std::mutex> hold(M.lock);
    return !M.wanted && !M.open && !M.opening;
}

extern "C" void mc_microphone_samples(const short *samples, int count)
{
    if (count <= 0)
        return;
    std::lock_guard<std::mutex> hold(M.lock);
    if (!M.wanted)
        return;
    M.heard = Clock::now();
    if (!M.samples)
        mc_log("microphone: first sound %lld ms after it was asked for", milliseconds(M.heard - M.asked));
    M.samples += (size_t)count;
    for (int i = 0; i < count; ++i)
        M.peak = std::max(M.peak, samples[i] < 0 ? -(int)samples[i] : (int)samples[i]);
    if (M.waiting.size() + (size_t)count > Limit)
        M.waiting.clear();  // pembaca tersekat: suara lama tak berguna
    M.waiting.insert(M.waiting.end(), samples, samples + std::min((size_t)count, Limit));
}
