// C++17, platform/shared/loading/mc_loading.cpp, semua platform.
// Peratus muat GTA -> skrin muat MALAYCITY dalam lapisan UI (mc/ui/mcui/loading.js). Dipanggil thread game sahaja, kecuali
// mc_loading_begin (thread utama, sebelum thread game wujud).
#include "mc_loading.h"

#include "mc_samp.h"
#include "mc_system.h"

#include <chrono>
#include <cstdio>

namespace
{
using Clock = std::chrono::steady_clock;

const int KEEP_ALIVE_MS = 400;  // GTA masih menukar penimbal sekerap ni: barisan arahan grafik tak menimbun sepanjang muatan

bool Shown;     // skrin muat sedang dipapar
bool Counting;  // GTA dah mula mengira muatan ni
int Percent;    // peratus terakhir yang dihantar
Clock::time_point Started, Drawn;

double seconds(Clock::time_point since)
{
    return std::chrono::duration<double>(Clock::now() - since).count();
}

void send()
{
    char json[48];
    snprintf(json, sizeof(json), "{\"p\":%.2f,\"samp\":%d}", Percent / 100.0, mc_samp_active() ? 1 : 0);
    mc_ui_send("ld", json);
}

void show()
{
    Shown = true;
    Counting = false;
    Percent = 0;
    Started = Drawn = Clock::now();
    send();
}

void hide(const char *json)
{
    Shown = Counting = false;
    mc_ui_send("ld", json);
}
}  // namespace

extern "C" void mc_loading_begin(void)
{
    show();
}

extern "C" int mc_loading_progress(float percent)
{
    if (!Shown)
        show();
    if (!Counting)
    {
        Counting = true;
        Started = Clock::now();
    }
    const int now = percent > 0 ? (percent < 100 ? (int)percent : 100) : 0;
    if (now > Percent)
    {
        if (now / 10 > Percent / 10)
            mc_log("loading screen: %d%% after %.1f s", now / 10 * 10, seconds(Started));
        Percent = now;
        send();
    }
    if (seconds(Drawn) * 1000 < KEEP_ALIVE_MS)
        return 1;
    Drawn = Clock::now();
    return 0;
}

extern "C" int mc_loading_own(void)
{
    return Shown;
}

extern "C" void mc_loading_end(void)
{
    if (!Shown || !Counting)
        return;
    const int samp = mc_samp_active();
    mc_log("loading screen: game loaded in %.1f s (last percentage %d)%s", seconds(Started), Percent, samp ? ", waiting for the server" : "");
    hide(samp ? "{\"wait\":1}" : "{\"off\":1}");
}

extern "C" void mc_loading_menu(void)
{
    if (Shown && !Counting)
        hide("{\"off\":1}");
}
