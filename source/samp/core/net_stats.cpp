// C++, source/samp/core/net_stats.cpp, semua platform. Lihat net_stats.h.
#include "net_stats.h"

#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "objects.h"
#include "remote_players.h"
#include "vehicles.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <string>

namespace mcsamp
{
namespace
{
constexpr uint32_t Every = 500;    // ms antara dua bacaan
constexpr unsigned Second = 2;     // bacaan: angka kelajuan dan FPS ikut sesaat yang lepas
constexpr unsigned LossOver = 20;  // bacaan: paket hilang ikut 10 s yang lepas, kalau tidak satu paket pun nampak macam separuh hilang

struct Reading
{
    uint32_t time = 0, frames = 0;
    Traffic traffic;
};
Reading Readings[LossOver + 1];
constexpr unsigned Kept = sizeof(Readings) / sizeof(*Readings);
unsigned Count;
uint32_t Frames;
bool Shown, KeepPing;

struct Point  // satu titik graf: antara dua bacaan
{
    double fps = 0, down = 0, up = 0;
    int ping = -1;
};
Point Points[120];  // 60 saat
constexpr unsigned Length = sizeof(Points) / sizeof(*Points);
unsigned PointCount;

const Reading &before(unsigned n)  // n bacaan sebelum yang terakhir, atau yang paling lama
{
    return Readings[(Count - 1 - std::min({n, Count - 1, Kept - 1})) % Kept];
}

uint32_t bits(const Reading &from, uint32_t Traffic::*counter)  // sejak bacaan tu
{
    return before(0).traffic.*counter - from.traffic.*counter;
}

Point since(const Reading &from)
{
    const Reading &now = before(0);
    const double seconds = std::max<uint32_t>(now.time - from.time, 1) / 1000.0;
    Point p;
    p.fps = (now.frames - from.frames) / seconds;
    p.down = bits(from, &Traffic::received) / 8192.0 / seconds;
    p.up = bits(from, &Traffic::sent) / 8192.0 / seconds;
    p.ping = now.traffic.ping;
    return p;
}

std::string graphs()
{
    std::string line[4];
    for (unsigned n = std::min(PointCount, Length), i = PointCount - n; i != PointCount; ++i)
    {
        const Point &p = Points[i % Length];
        const double values[4] = {p.fps, (double)p.ping, p.down, p.up};
        for (int k = 0; k < 4; ++k)
        {
            char text[24];
            snprintf(text, sizeof(text), "%s%.*f", line[k].empty() ? "" : ",", k < 2 ? 0 : 1, values[k]);
            line[k] += text;
        }
    }
    return "[[" + line[0] + "],[" + line[1] + "],[" + line[2] + "],[" + line[3] + "]]";
}

void send()
{
    const Reading &oldest = before(LossOver);
    const Point second = since(before(Second));
    const uint32_t sent = bits(oldest, &Traffic::sent);
    const double loss = sent ? std::min(100.0, 100.0 * bits(oldest, &Traffic::resent) / sent) : 0.0;
    int models = 0;
    const int vehicles = vehicles_count(models);
    const bool driving = vehicles_local_driver();
    const game::MemoryUse memory = game::memory_use();
    char json[320];
    snprintf(json, sizeof(json),
             "{\"fps\":%d,\"ping\":%d,\"loss\":%.1f,\"down\":%.1f,\"up\":%.1f,\"near\":%d,\"veh\":%d,\"vmod\":%d,\"obj\":%u,\"lag\":%d,\"rate\":%u,"
             "\"car\":%d,\"st\":%u,\"sm\":%u,\"mem\":%u,\"h\":",
             (int)(second.fps + 0.5), second.ping, loss, second.down, second.up, remote_streamed_count(), vehicles, models,
             (unsigned)objects_count(), (int)settings().lag_compensation,
             (unsigned)(driving ? vehicles_local_send_rate() : local_player_send_rate()), driving, (unsigned)memory.models,
             (unsigned)memory.models_limit, (unsigned)memory.game);
    mc_ui_send("stats", (json + graphs() + "}").c_str());
}
}  // namespace

void net_stats_show(bool on)
{
    if (on == Shown)
        return;
    Shown = on;
    if (!on)
        mc_ui_send("stats", "null");
    else if (Count)
        send();
}

void net_stats_keep_ping(bool on)
{
    KeepPing = on;
}

void net_stats_process()
{
    const uint32_t now = (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    ++Frames;
    if (Count && now - before(0).time < Every)
        return;
    Reading r;
    r.time = now;
    r.frames = Frames;
    r.traffic = network_traffic();
    if (Count && before(0).traffic.since != r.traffic.since)
        for (Reading &old : Readings)  // sambungan lain: kaunter RakNet bermula dari kosong
            old.traffic = r.traffic;
    Readings[Count++ % Kept] = r;
    if (Count > 1)
        Points[PointCount++ % Length] = since(before(1));
    if (KeepPing && Count % Second == 0)
        network_ping();
    if (Shown)
        send();
}
}  // namespace mcsamp
