// C++, source/samp/core/frame_limit.cpp, semua platform (tiada kod GTA)
#include "frame_limit.h"

#include "client_settings.h"
#include "mc_samp.h"

#include <chrono>
#include <thread>

namespace mcsamp
{
namespace
{
int Limit;
bool Paced;  // skrin sendiri menahan frame pada had tu (vsync)

int64_t now_us()
{
    return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
}  // namespace

int64_t FrameClock::wait(int64_t now, double rate)
{
    const int64_t period = (int64_t)(1000000.0 / rate);
    // frame pertama, lambat lebih satu frame (muat, app dijeda), had baru, atau jam melompat: jadual mula semula dari sekarang
    if (now - due_ > period || due_ - now > period)
        due_ = now;
    if (now < due_)
        return due_ - now;
    due_ += period;
    return 0;
}

void frame_limit_wait()
{
    static FrameClock clock;
    const int limit = client_settings().fps_limit;
    if (limit != Limit)
    {
        Limit = limit;
        int paced = 0;
        const int screen = mc_samp_platform_set_fps(limit, &paced);
        Paced = paced != 0;
        mc_samp_log("FPS limit %d, screen %d Hz%s", limit, screen, Paced ? ", the screen sets the pace" : "");
    }
    // skrin yang tentukan rentak: jadual sendiri 5% lebih laju, jadi ia cuma jaga had kalau skrin tak menahan
    const double rate = Paced ? limit * 1.05 : limit;
    while (const int64_t left = clock.wait(now_us(), rate))
        std::this_thread::sleep_for(std::chrono::microseconds(left));
}
}  // namespace mcsamp
