// C++, mc/samp/core/map_markers.cpp, semua platform (tiada kod GTA)
// S14b checkpoint + S14c ikon peta + klik peta (map_markers.h). Rujukan (baca sahaja): open.mp NetCode checkpoint.hpp +
// core.hpp SetPlayerMapIcon / RemovePlayerMapIcon / OnPlayerClickMap, R5 dashr9230/sa-mp game/game.cpp
// SetCheckpointInformation / SetRaceCheckpointInformation / UpdateCheckpoints / CreateRadarMarkerIcon + net/netgame.cpp
// SetMapIcon / DisableMapIcon, client Android lama game/game.cpp + radarcolors.cpp (warna 1005 = 0xAA0000FF) +
// net/scriptrpc.cpp ScrSetPlayerMapIcon + game/hooks.cpp CRadar__SetCoordBlip_hook ("CODEWAY"), SA-MP PC 0.3.7-R5 klik
// peta: z = CWorld::FindGroundZForCoord + 2.0, RELIABLE (nota ghosty2004/sa-engine docs/re session-misc.md 119).
#include "map_markers.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"

#include <cmath>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr int IconSlots = 100;       // MAX_MAP_ICONS
constexpr int CashIcon = 52;
constexpr int LastRaceType = 8;
constexpr int RetryFrames = 60;
constexpr unsigned MaxLogs = 40;
constexpr uint32_t CheckpointColor = 0xAA0000FF;  // warna radar SA-MP 1005

struct Marker  // penanda radar GTA yang dicuba lagi bila 250 slot radar penuh
{
    bool used = false;
    float pos[3] = {};
    int sprite = 0;
    uint32_t rgba = 0;
    int scale = 0;
    bool short_range = false, contact = false;
    int handle = -1;
};

Marker Icons[IconSlots], CheckpointMarker, RaceMarker;
float CheckpointSize;
int RaceHandle = -1;
int RetryIn;
bool FullLogged;
unsigned CheckpointLogs, IconLogs, IgnoreLogs, ClickLogs;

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

bool finite3(const float v[3])
{
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

bool read3(RakNet::BitStream &bs, float v[3])
{
    return bs.Read(v[0]) && bs.Read(v[1]) && bs.Read(v[2]);
}

void show(Marker &m)
{
    m.handle = game::radar_icon_create(m.pos, m.sprite, m.rgba, m.scale, m.short_range, m.contact);
    if (m.handle == -1 && !FullLogged)
    {
        FullLogged = true;
        mc_samp_log("radar: no free slot for a server marker, tried again every second");
    }
}

void hide(Marker &m)
{
    if (m.handle != -1)
        game::radar_icon_destroy(m.handle);
    m = Marker();
}

void retry(Marker &m)
{
    if (m.used && m.handle == -1)
        show(m);
}

void place_checkpoint_marker(Marker &m, const float pos[3])
{
    // R5: ADD_SHORT_RANGE_SPRITE_BLIP_FOR_COORD ikon 0, warna 1005, saiz 3 (petak: nampak di tepi radar walaupun jauh)
    hide(m);
    m.used = true;
    memcpy(m.pos, pos, sizeof(m.pos));
    m.rgba = CheckpointColor;
    m.scale = 3;
    m.short_range = true;
    show(m);
}

void remove_race_checkpoint()
{
    if (RaceHandle != -1)
        game::race_checkpoint_destroy(RaceHandle);
    RaceHandle = -1;
    hide(RaceMarker);
}

// Ikon yang ada tekstur + nama dalam petunjuk peta GTA. 1, 2, 4, 56 tiada nama (peta crash, wiki SetPlayerMapIcon),
// > 63 tiada langsung.
bool icon_supported(int sprite)
{
    return sprite <= 63 && sprite != 1 && sprite != 2 && sprite != 4 && sprite != 56;
}

// ---- RPC server -> client

void rpc_set_checkpoint(RPCParameters *r)  // 107
{
    READ_RPC(r);
    float pos[3] = {}, size = 0.0f;
    if (!read3(bs, pos) || !bs.Read(size) || !finite3(pos) || !std::isfinite(size))
    {
        if (log_ok(IgnoreLogs, "map marker ignored"))
            mc_samp_log("SetCheckpoint ignored: short packet or not a number");
        return;
    }
    place_checkpoint_marker(CheckpointMarker, pos);
    CheckpointSize = size;
    if (log_ok(CheckpointLogs, "checkpoint"))
        mc_samp_log("SetCheckpoint: at (%.2f, %.2f, %.2f) size %.2f", pos[0], pos[1], pos[2], size);
}

void rpc_disable_checkpoint(RPCParameters *)  // 37
{
    if (log_ok(CheckpointLogs, "checkpoint"))
        mc_samp_log("DisableCheckpoint%s", CheckpointMarker.used ? "" : ": no checkpoint was set");
    hide(CheckpointMarker);
}

void rpc_set_race_checkpoint(RPCParameters *r)  // 38
{
    READ_RPC(r);
    uint8_t type = 0;
    float pos[3] = {}, next[3] = {}, size = 0.0f;
    if (!bs.Read(type) || !read3(bs, pos) || !read3(bs, next) || !bs.Read(size) || !finite3(pos) ||
        !std::isfinite(size) || type > LastRaceType)
    {
        if (log_ok(IgnoreLogs, "map marker ignored"))
            mc_samp_log("SetRaceCheckpoint ignored: type %u (0-8), short packet or not a number", (unsigned)type);
        return;
    }
    if (!finite3(next))
        memcpy(next, pos, sizeof(next));
    remove_race_checkpoint();
    place_checkpoint_marker(RaceMarker, pos);
    RaceHandle = game::race_checkpoint_create(type, pos, next, size);
    if (log_ok(CheckpointLogs, "checkpoint"))
        mc_samp_log("SetRaceCheckpoint: type %u at (%.2f, %.2f, %.2f), next (%.2f, %.2f, %.2f), size %.2f",
                    (unsigned)type, pos[0], pos[1], pos[2], next[0], next[1], next[2], size);
}

void rpc_disable_race_checkpoint(RPCParameters *)  // 39
{
    if (log_ok(CheckpointLogs, "checkpoint"))
        mc_samp_log("DisableRaceCheckpoint%s", RaceMarker.used ? "" : ": no race checkpoint was set");
    remove_race_checkpoint();
}

void rpc_set_map_icon(RPCParameters *r)  // 56
{
    static const char *const Styles[] = {"local", "global", "local + checkpoint", "global + checkpoint"};
    READ_RPC(r);
    uint8_t slot = 0xFF, sprite = 0, style = 0;
    float pos[3] = {};
    uint32_t color = 0;
    const bool ok = bs.Read(slot) && read3(bs, pos) && bs.Read(sprite) && bs.Read(color);
    if (ok)
        bs.Read(style);  // tiada dalam server lama: 0
    if (!ok || slot >= IconSlots || !finite3(pos))
    {
        if (log_ok(IgnoreLogs, "map marker ignored"))
            mc_samp_log("SetPlayerMapIcon ignored: slot %u (%s)", (unsigned)slot,
                        !ok ? "short packet" : slot >= IconSlots ? "slots are 0-99" : "position not a number");
        return;
    }
    const bool supported = icon_supported(sprite);
    Marker &m = Icons[slot];
    const bool replaced = m.used;
    hide(m);
    m.used = true;
    memcpy(m.pos, pos, sizeof(m.pos));
    m.sprite = supported ? sprite : CashIcon;  // client lama
    if (sprite == 0)
    {
        // R5 CreateRadarMarkerIcon: warna < 1004 = warna pemain id tu saiz 2, 1004-1006 = warna SA-MP, lain = RGBA; saiz 3
        m.scale = color < 1004 ? 2 : 3;
        m.rgba = color < 1004    ? player_color((int)color)
                 : color == 1004 ? 0x89A4C440u
                 : color == 1005 ? CheckpointColor
                 : color == 1006 ? 0xE2C063FFu
                                 : color;
    }
    m.short_range = style != 1 && style != 3;
    m.contact = style == 2 || style == 3;
    show(m);
    if (log_ok(IconLogs, "SetPlayerMapIcon"))
        mc_samp_log("SetPlayerMapIcon: slot %u icon %u%s at (%.2f, %.2f, %.2f) color %08X, %s%s%s", (unsigned)slot,
                    (unsigned)sprite, supported ? "" : " (not in GTA's map legend, cash icon 52 instead)", pos[0],
                    pos[1], pos[2], (unsigned)color, style < 4 ? Styles[style] : Styles[0],
                    replaced ? " (replaces the old one)" : "", m.handle == -1 ? ", radar full" : "");
}

void rpc_remove_map_icon(RPCParameters *r)  // 144
{
    READ_RPC(r);
    uint8_t slot = 0xFF;
    if (!bs.Read(slot) || slot >= IconSlots || !Icons[slot].used)
        return;  // skrip biasa buang semua 100 slot masa pemain masuk
    hide(Icons[slot]);
    if (log_ok(IconLogs, "SetPlayerMapIcon"))
        mc_samp_log("RemovePlayerMapIcon: slot %u", (unsigned)slot);
}
}  // namespace

void register_map_marker_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_SetCheckpoint, rpc_set_checkpoint);
    k->RegisterAsRemoteProcedureCall(&RPC_DisableCheckpoint, rpc_disable_checkpoint);
    k->RegisterAsRemoteProcedureCall(&RPC_SetRaceCheckpoint, rpc_set_race_checkpoint);
    k->RegisterAsRemoteProcedureCall(&RPC_DisableRaceCheckpoint, rpc_disable_race_checkpoint);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetMapIcon, rpc_set_map_icon);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrDisableMapIcon, rpc_remove_map_icon);
}

void map_markers_process()
{
    if (CheckpointMarker.used)
        game::checkpoint_draw(CheckpointMarker.pos, CheckpointSize);
    if (++RetryIn < RetryFrames)
        return;
    RetryIn = 0;
    retry(CheckpointMarker);
    retry(RaceMarker);
    for (Marker &m : Icons)
        retry(m);
}

void map_markers_reset()
{
    const size_t icons = map_icons();
    if (icons || CheckpointMarker.used || RaceMarker.used)
        mc_samp_log("map markers: checkpoint, race checkpoint and %u icons removed (disconnected or server restarting)",
                    (unsigned)icons);
    hide(CheckpointMarker);
    remove_race_checkpoint();
    for (Marker &m : Icons)
        hide(m);
    FullLogged = false;
    CheckpointLogs = IconLogs = IgnoreLogs = ClickLogs = 0;
}

size_t map_icons()
{
    size_t n = 0;
    for (const Marker &m : Icons)
        n += m.used;
    return n;
}

void map_clicked(float x, float y)
{
    if (state() != State::Connected || !std::isfinite(x) || !std::isfinite(y))
        return;
    const float z = game::ground_height(x, y) + 2.0f;
    RakNet::BitStream bs;
    bs.Write(x);
    bs.Write(y);
    bs.Write(z);
    const bool sent = send_rpc(&RPC_MapMarker, bs, RELIABLE);
    if (log_ok(ClickLogs, "ClickMap"))
        mc_samp_log("ClickMap: waypoint placed at (%.2f, %.2f, %.2f): RPC 119 %s", x, y, z, sent ? "sent" : "NOT sent");
}
}  // namespace mcsamp
