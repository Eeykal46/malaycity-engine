// C++, source/samp/core/sync_report.cpp, semua platform (tiada kod GTA). Lihat sync_report.h.
#include "sync_report.h"

#include "mc_samp.h"

#include <algorithm>
#include <cstdio>

namespace mcsamp
{
SyncMeter SyncOnFoot, SyncDriving;

namespace
{
constexpr uint32_t EveryMs = 10000;
constexpr uint8_t First = 200;
constexpr int Kinds = 13;  // 200 .. 212
constexpr uint32_t AsleepMs = 2000;  // tak dipanggil selama ni: app di latar, senyap tu bukan salah rangkaian

unsigned Received[Kinds], Sent[Kinds];
uint32_t LastPacket, LongestSilence, Since, LastRun;

void counts(const unsigned (&n)[Kinds], char *out, size_t size)
{
    size_t used = 0;
    out[0] = 0;
    for (int i = 0; i < Kinds; ++i)
        if (n[i] && used < size)
            used += (size_t)snprintf(out + used, size - used, "%s%d x%u", used ? ", " : "", First + i, n[i]);
    if (!used)
        snprintf(out, size, "nothing");
}

void start(uint32_t now)
{
    SyncOnFoot = SyncDriving = SyncMeter();
    std::fill(Received, Received + Kinds, 0u);
    std::fill(Sent, Sent + Kinds, 0u);
    LongestSilence = 0;
    Since = now;
}

void meter(const SyncMeter &m, const char *what, char *out, size_t size)
{
    if (!m.frames)
        snprintf(out, size, "%s: nobody", what);
    else
        snprintf(out, size, "%s: %u players, %.2f m off on average, %.2f m at most (id %u), %u jumps", what, m.players(),
                 m.total / m.frames, m.most, (unsigned)m.most_id, m.jumps);
}
}  // namespace

void sync_report_received(uint8_t packet, uint32_t now)
{
    if (packet < First || packet >= First + Kinds)
        return;
    ++Received[packet - First];
    if (LastPacket && now - LastRun < AsleepMs)
        LongestSilence = std::max(LongestSilence, now - LastPacket);
    LastPacket = now ? now : 1;
}

void sync_report_sent(uint8_t packet)
{
    if (packet >= First && packet < First + Kinds)
        ++Sent[packet - First];
}

void sync_report_process(uint32_t now)
{
    LastRun = now;
    if (!Since)
        start(now ? now : 1);
    if (now - Since < EveryMs)
        return;
    if (SyncOnFoot.frames || SyncDriving.frames)
    {
        char foot[128], cars[128], in[160], out[160];
        meter(SyncOnFoot, "on foot", foot, sizeof(foot));
        meter(SyncDriving, "driving", cars, sizeof(cars));
        counts(Received, in, sizeof(in));
        counts(Sent, out, sizeof(out));
        mc_samp_log("sync, last 10 s: %s; %s; received %s, longest silence %u ms; sent %s", foot, cars, in,
                    (unsigned)LongestSilence, out);
    }
    start(now);
}

void sync_report_reset()
{
    LastPacket = 0;
    start(0);
    Since = 0;
}
}  // namespace mcsamp
