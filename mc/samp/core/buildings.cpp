// C++, mc/samp/core/buildings.cpp, semua platform (tiada kod GTA)
// S12f RemoveBuildingForPlayer (buildings.h). Rujukan (baca sahaja): client Android lama samp/net/scriptrpc.cpp
// ScrRemoveBuilding + game/util.cpp RemoveBuilding (senarai, entri sama, had 1000, occluder 500 m), open.mp NetCode
// core.hpp RemoveBuildingForPlayer (u32 model, vec3, float) + player_impl.hpp removeDefaultObjects.
#include "buildings.h"

#include "game.h"
#include "mc_samp.h"
#include "network_internal.h"

#include <cmath>
#include <vector>

namespace mcsamp
{
namespace
{
constexpr size_t MaxRemovals = 1000;  // wiki SA-MP "limit of around 1000" (client lama sama)
constexpr unsigned MaxLogs = 40;      // server peta besar hantar ratusan

struct Removal
{
    int32_t model;
    float pos[3];
    float radius;
};
std::vector<Removal> Removals;
unsigned Logs, Duplicates, Ignored, Full;
int HiddenTotal;

void rpc_remove_building(RPCParameters *r)
{
    READ_RPC(r);
    uint32_t model = 0;
    float pos[3] = {}, radius = 0.0f;
    if (!(bs.Read(model) && bs.Read(pos[0]) && bs.Read(pos[1]) && bs.Read(pos[2]) && bs.Read(radius)))
    {
        if (Ignored++ < MaxLogs)
            mc_samp_log("RemoveBuildingForPlayer ignored: short packet");
        return;
    }
    const int32_t m = (int32_t)model;  // 0xFFFFFFFF = -1 (semua model dalam jejari)
    // client lama: jejari NaN / negatif + kedudukan bukan nombor = abai
    if (!(radius >= 0.0f) || !std::isfinite(radius) || !std::isfinite(pos[0]) || !std::isfinite(pos[1]) ||
        !std::isfinite(pos[2]))
    {
        if (Ignored++ < MaxLogs)
            mc_samp_log("RemoveBuildingForPlayer ignored: model %d, radius or position is not a valid number", (int)m);
        return;
    }
    for (const Removal &e : Removals)
        if (e.model == m && e.radius == radius && e.pos[0] == pos[0] && e.pos[1] == pos[1] && e.pos[2] == pos[2])
        {
            // client lama: entri sama tak ditambah (server panggil semula setiap OnPlayerConnect / gmx)
            if (Duplicates++ < MaxLogs)
                mc_samp_log("RemoveBuildingForPlayer: model %d at (%.2f, %.2f, %.2f) radius %.2f already removed",
                            (int)m, pos[0], pos[1], pos[2], radius);
            return;
        }
    if (Removals.size() >= MaxRemovals)
    {
        if (Full++ < MaxLogs)
            mc_samp_log("RemoveBuildingForPlayer: model %d ignored, %u removals already (limit like SA-MP)", (int)m,
                        (unsigned)MaxRemovals);
        return;
    }
    Removals.push_back({m, {pos[0], pos[1], pos[2]}, radius});
    const int hidden = game::building_remove(m, pos, radius);
    HiddenTotal += hidden;
    if (Logs++ < MaxLogs)
        mc_samp_log("RemoveBuildingForPlayer: model %d%s at (%.2f, %.2f, %.2f) radius %.2f, %d world entities hidden "
                    "now (%u removals)",
                    (int)m, m == -1 ? " (all models)" : "", pos[0], pos[1], pos[2], radius, hidden,
                    (unsigned)Removals.size());
    else if (Logs == MaxLogs + 1)
        mc_samp_log("RemoveBuildingForPlayer: more than %u removals, not logged one by one any more", MaxLogs);
}
}  // namespace

void register_building_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrRemoveBuilding, rpc_remove_building);
}

void buildings_disconnected(bool game_mode_restart)
{
    if (Removals.empty())
        return;
    if (game_mode_restart)
    {
        mc_samp_log("RemoveBuildingForPlayer: %u removals kept over gmx (like SA-MP, the server sends them again)",
                    (unsigned)Removals.size());
        return;
    }
    game::buildings_restore();
    mc_samp_log("RemoveBuildingForPlayer: disconnected, %u removals undone (buildings shown again)",
                (unsigned)Removals.size());
    Removals.clear();
    Logs = Duplicates = Ignored = Full = 0;
    HiddenTotal = 0;
}

size_t buildings_removed()
{
    return Removals.size();
}
}  // namespace mcsamp
