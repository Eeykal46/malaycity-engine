// C++, source/samp/core/world_bounds.cpp, semua platform (tiada kod GTA)
// S15c sempadan dunia (world_bounds.h). Rujukan (baca sahaja): open.mp NetCode core.hpp SetWorldBounds, R5 dashr9230/sa-mp
// game/entity.cpp EnforceWorldBoundries + net/localplayer.cpp, nota PC ghosty2004/sa-engine docs/phase3 m8b-notes.md +
// fixa-notes.md (susunan semakan, laju, lompat, teks), client Android lama net/localplayer.cpp McEnforceWorldBounds
// (mesej paling kerap setiap 250 ms).
#include "world_bounds.h"

#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"

#include <chrono>

namespace mcsamp
{
namespace
{
// Ejaan asal SA-MP
constexpr const char *Warning = "Stay within the ~r~world boundries";
constexpr int32_t WarningTime = 1000;
constexpr int WarningStyle = 5;
constexpr uint32_t WarnEveryMs = 250;
constexpr uint32_t NewVisitMs = 2000;  // lebih lama dari ni tanpa tolakan = masuk log semula
constexpr unsigned MaxLogs = 20;

WorldBounds Bounds;
uint32_t PushedAt, WarnedAt;
unsigned Logs;

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

void rpc_set_world_bounds(RPCParameters *r)  // 17
{
    READ_RPC(r);
    WorldBounds b;
    if (!bs.Read(b.max_x) || !bs.Read(b.min_x) || !bs.Read(b.max_y) || !bs.Read(b.min_y))
        return;
    Bounds = b;
    if (Logs++ < MaxLogs)
        mc_samp_log("SetPlayerWorldBounds: x %.1f to %.1f, y %.1f to %.1f", b.min_x, b.max_x, b.min_y, b.max_y);
}
}  // namespace

void register_world_bounds_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetWorldBounds, rpc_set_world_bounds);
}

void world_bounds_reset()
{
    Bounds = WorldBounds();
    Logs = 0;
}

bool world_bounds_push(const WorldBounds &b, const float pos[3], float speed[3])
{
    const float inside_x = pos[0] > b.max_x ? -1.0f : pos[0] < b.min_x ? 1.0f : 0.0f;
    const float inside_y = pos[1] > b.max_y ? -1.0f : pos[1] < b.min_y ? 1.0f : 0.0f;
    if (inside_x == 0.0f && inside_y == 0.0f)
        return false;
    const int axis = inside_x != 0.0f ? 0 : 1;  // x dulu; y bila x dah balik ke dalam
    if (speed[axis] != 0.0f)
    {
        speed[axis] = 0.2f * (axis == 0 ? inside_x : inside_y);
        speed[2] = 0.1f;
    }
    return true;
}

void world_bounds_process()
{
    game::BoundsBody body;
    if (state() != State::Connected || !local_player_spawned() || game::interior() != 0 || !game::local_bounds_body(body) ||
        !world_bounds_push(Bounds, body.pos, body.speed))
        return;
    game::local_bounds_push(body.speed);
    const uint32_t now = now_ms();
    if (now - PushedAt > NewVisitMs && Logs++ < MaxLogs)
        mc_samp_log("world bounds: %s at (%.1f, %.1f) is outside, pushed back", body.vehicle ? "driven vehicle" : "player",
                    body.pos[0], body.pos[1]);
    PushedAt = now;
    if (now - WarnedAt >= WarnEveryMs)
    {
        WarnedAt = now;
        game::game_text(Warning, WarningTime, WarningStyle);
    }
}
}  // namespace mcsamp
