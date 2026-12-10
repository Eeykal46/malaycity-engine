// C++, mc/samp/core/samp_core.cpp, semua platform.
// Teras client SA-MP tanpa kod GTA: suis ON/OFF, log [SAMP], senarai fail SAMP/, baris gilir mesej UI mcui.
// Rangkaian (RakNet, RPC): network.cpp.
#include "samp_core.h"

#include "local_player.h"
#include "network.h"

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>

namespace
{
std::atomic<int> Active{0};
char PlayerName[32];

struct UiMessage
{
    std::string ev, args;
};
std::mutex UiLock;
std::deque<UiMessage> UiQueue;
const size_t UiQueueMax = 256;

// Fail yang client Android lama alih ke SAMP/ (hooks.cpp, NvFOpen). name_only: banding nama fail tanpa folder.
struct Redirect
{
    const char *from;
    const char *to;
    bool name_only;
};
const Redirect RedirectList[] = {
    {"mainv1.scm", "SAMP/main.scm", true},
    {"scriptv1.img", "SAMP/script.img", true},
    {"data/peds.ide", "SAMP/peds.ide", false},
    {"data/vehicles.ide", "SAMP/vehicles.ide", false},
    {"data/gta.dat", "SAMP/gta.dat", false},
    {"data/handling.cfg", "SAMP/handling.cfg", false},
    {"data/weapon.dat", "SAMP/weapon.dat", false},
};
}  // namespace

extern "C" void mc_samp_log(const char *fmt, ...)
{
    char line[512] = "[SAMP] ";
    const size_t prefix_len = strlen(line);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line + prefix_len, sizeof(line) - prefix_len, fmt, ap);
    va_end(ap);
    mc_samp_platform_log(line);
}

extern "C" void mc_samp_setup(int active, const char *name)
{
    Active.store(active ? 1 : 0);
    snprintf(PlayerName, sizeof(PlayerName), "%s", name ? name : "");
    mc_samp_log("SA-MP client MALAYCITY phase %s: switch %s%s, player name \"%s\"", MC_SAMP_PHASE, active ? "ON" : "OFF",
                active ? "" : " (original GTA, no SA-MP)", PlayerName);
}

extern "C" int mc_samp_active(void)
{
    return Active.load(std::memory_order_relaxed);
}

extern "C" int mc_samp_data_first(void)
{
    return mc_samp_active();
}

extern "C" int mc_samp_redirect_file(const char *name, char *out, size_t size)
{
    if (!mc_samp_active() || !name || !out || size == 0)
        return 0;

    char key[256];
    size_t n = strlen(name);
    if (n >= sizeof(key))
        return 0;
    for (size_t i = 0; i <= n; i++)
    {
        char c = name[i];
        if (c == '\\')
            c = '/';
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        key[i] = c;
    }
    const char *start = key;
    while (start[0] == '.' && start[1] == '/')
        start += 2;
    while (start[0] == '/')
        start++;
    const char *slash = strrchr(start, '/');
    const char *file_name = slash ? slash + 1 : start;

    for (const Redirect &a : RedirectList)
    {
        if (strcmp(a.name_only ? file_name : start, a.from) != 0)
            continue;
        if (strlen(a.to) >= size)
            return 0;
        strcpy(out, a.to);
        return 1;
    }
    return 0;
}

extern "C" void mc_ui_receive(const char *ev, const char *args)
{
    if (!ev || !mc_samp_active())
        return;
    std::lock_guard<std::mutex> key(UiLock);
    if (UiQueue.size() >= UiQueueMax)
        UiQueue.pop_front();
    UiQueue.push_back(UiMessage{ev, args ? args : "[]"});
}

namespace mcsamp
{
const char *player_name()
{
    return PlayerName;
}

void send_ui_state()
{
    // kad "Menyambung ke server..." (host:port + status) atau pulau bilangan pemain bila tersambung (network.cpp)
    ui_state();
}

void process_ui()
{
    std::deque<UiMessage> line;
    {
        std::lock_guard<std::mutex> key(UiLock);
        if (UiQueue.empty())
            return;
        line.swap(UiQueue);
    }
    for (const UiMessage &m : line)
    {
        if (m.ev == "ready")
        {
            mc_samp_log("mcui ready (transparent WebView), sending state: %s", state_name(state()));
            send_ui_state();
        }
        else if (m.ev == "sb_open" || m.ev == "sb_close")
            scoreboard(m.ev == "sb_open");  // senarai pemain + skor/ping (RPC 155) bila papan skor terbuka
        else if (m.ev == "sp_prev")
            local_player_button(SpawnButton::Prev);  // skrin pilih kelas (S2)
        else if (m.ev == "sp_next")
            local_player_button(SpawnButton::Next);
        else if (m.ev == "sp_spawn")
            local_player_button(SpawnButton::Spawn);
        else
            mc_samp_log("mcui: %s %s (no handler yet in phase %s)", m.ev.c_str(), m.args.c_str(), MC_SAMP_PHASE);
    }
}
}  // namespace mcsamp
