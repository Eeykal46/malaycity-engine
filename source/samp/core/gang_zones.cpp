// C++, source/samp/core/gang_zones.cpp, semua platform (tiada kod GTA)
// S15a zon geng (gang_zones.h). Rujukan (baca sahaja): open.mp NetCode gangzone.hpp (warna ABGR = bait R G B A), nota PC
// ghosty2004/sa-engine docs/re world-entities.md "Gang zones" (1024 slot, papar = ganti zon lama, kelip satu fasa 500 ms),
// R5 dashr9230/sa-mp net/gangzonepool.cpp, client Android lama net/gangzonepool.cpp (NaN diabaikan).
#include "gang_zones.h"

#include "mc_samp.h"
#include "network_internal.h"
#include "numbers.h"

#include <algorithm>

namespace mcsamp
{
namespace
{
constexpr uint16_t ZoneSlots = 1024;  // MAX_GANG_ZONES
constexpr uint32_t FlashMs = 500;
constexpr unsigned MaxLogs = 40;

std::map<uint16_t, GangZone> Zones;
unsigned Logs, IgnoreLogs;

bool log_ok(unsigned &count, const char *what)
{
    if (count < MaxLogs)
    {
        count++;
        return true;
    }
    if (count == MaxLogs)
    {
        count++;
        mc_samp_log("%s: more than %u messages this session, not logged any more", what, MaxLogs);
    }
    return false;
}

// bait dalam paket: R, G, B, A (CRGBA GTA)
bool read_color(RakNet::BitStream &bs, uint32_t &rgba)
{
    uint8_t c[4] = {};
    for (uint8_t &v : c)
        if (!bs.Read(v))
            return false;
    rgba = (uint32_t)c[0] << 24 | (uint32_t)c[1] << 16 | (uint32_t)c[2] << 8 | c[3];
    return true;
}

// Zon yang sedang dipapar untuk 121 / 85, atau NULL
GangZone *read_shown_zone(RakNet::BitStream &bs, uint16_t &id, const char *what)
{
    id = 0xFFFF;
    const bool ok = bs.Read(id);
    const auto it = Zones.find(id);
    if (ok && it != Zones.end())
        return &it->second;
    if (log_ok(IgnoreLogs, "gang zone ignored"))
        mc_samp_log("%s: zone %u is not shown, ignored", what, (unsigned)id);
    return nullptr;
}

// ---- RPC server -> client

void rpc_show(RPCParameters *r)  // 108
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    GangZone z;
    if (!bs.Read(id) || !bs.Read(z.x0) || !bs.Read(z.y0) || !bs.Read(z.x1) || !bs.Read(z.y1) || !read_color(bs, z.color) ||
        id >= ZoneSlots || !world_axis(z.x0) || !world_axis(z.y0) || !world_axis(z.x1) || !world_axis(z.y1))
    {
        if (log_ok(IgnoreLogs, "gang zone ignored"))
            mc_samp_log("GangZoneShow ignored: zone %u (0-1023), short packet or not a number", (unsigned)id);
        return;
    }
    if (z.x0 > z.x1)
        std::swap(z.x0, z.x1);
    if (z.y0 > z.y1)
        std::swap(z.y0, z.y1);
    z.flash = z.color;
    const bool replaced = Zones.count(id) != 0;
    Zones[id] = z;
    if (log_ok(Logs, "gang zones"))
        mc_samp_log("GangZoneShow: zone %u (%.1f, %.1f) to (%.1f, %.1f) color %08X%s", (unsigned)id, z.x0, z.y0, z.x1,
                    z.y1, (unsigned)z.color, replaced ? " (replaces the old one)" : "");
}

void rpc_hide(RPCParameters *r)  // 120
{
    READ_RPC(r);
    uint16_t id = 0xFFFF;
    if (!bs.Read(id) || Zones.erase(id) == 0)
        return;  // skrip biasa sorok semua zon masa pemain masuk
    if (log_ok(Logs, "gang zones"))
        mc_samp_log("GangZoneHide: zone %u, %u left", (unsigned)id, (unsigned)Zones.size());
}

void rpc_flash(RPCParameters *r)  // 121
{
    READ_RPC(r);
    uint16_t id;
    uint32_t color = 0;
    GangZone *z = read_shown_zone(bs, id, "GangZoneFlash");
    if (!z || !read_color(bs, color))
        return;
    z->flash = color;
    if (log_ok(Logs, "gang zones"))
        mc_samp_log("GangZoneFlash: zone %u between %08X and %08X", (unsigned)id, (unsigned)z->color, (unsigned)color);
}

void rpc_stop_flash(RPCParameters *r)  // 85
{
    READ_RPC(r);
    uint16_t id;
    GangZone *z = read_shown_zone(bs, id, "GangZoneStopFlash");
    if (!z)
        return;
    z->flash = z->color;
    if (log_ok(Logs, "gang zones"))
        mc_samp_log("GangZoneStopFlash: zone %u stays %08X", (unsigned)id, (unsigned)z->color);
}

// Sutherland-Hodgman, satu sisi: titik dengan side * p[axis] <= 1 disimpan. Titik potong diletak tepat di sisi.
constexpr int ClipRoom = 24;  // 4 titik, 4 sisi: paling banyak 19 walaupun nombor bundar buat poligon tak cembung
int clip_side(const float (*in)[2], int n, int axis, float side, float (*out)[2])
{
    int m = 0;
    for (int i = 0; i < n; ++i)
    {
        const float *p = in[i], *q = in[i + 1 < n ? i + 1 : 0];
        const float dp = side * p[axis] - 1.0f, dq = side * q[axis] - 1.0f;
        if (dp <= 0.0f)
        {
            out[m][0] = p[0];
            out[m][1] = p[1];
            ++m;
        }
        if ((dp < 0.0f && dq > 0.0f) || (dp > 0.0f && dq < 0.0f))
        {
            out[m][axis] = side;
            out[m][1 - axis] = p[1 - axis] + (q[1 - axis] - p[1 - axis]) * (dp / (dp - dq));
            ++m;
        }
    }
    return m;
}
}  // namespace

void register_gang_zone_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrAddGangZone, rpc_show);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrRemoveGangZone, rpc_hide);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrFlashGangZone, rpc_flash);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrStopFlashGangZone, rpc_stop_flash);
}

void gang_zones_reset()
{
    if (!Zones.empty())
        mc_samp_log("gang zones: %u removed (disconnected or server restarting)", (unsigned)Zones.size());
    Zones.clear();
    Logs = IgnoreLogs = 0;
}

const std::map<uint16_t, GangZone> &gang_zones()
{
    return Zones;
}

bool gang_zones_flash_on(uint32_t ms)
{
    return (ms / FlashMs & 1) != 0;
}

int clip_to_radar(const float corner[4][2], float out[8][2])
{
    float a[ClipRoom][2], b[ClipRoom][2];
    int n = clip_side(corner, 4, 0, 1.0f, a);
    n = clip_side(a, n, 0, -1.0f, b);
    n = clip_side(b, n, 1, 1.0f, a);
    n = clip_side(a, n, 1, -1.0f, b);
    if (n < 3)
        return 0;
    n = std::min(n, 8);
    for (int i = 0; i < n; ++i)
    {
        out[i][0] = b[i][0];
        out[i][1] = b[i][1];
    }
    return n;
}
}  // namespace mcsamp
