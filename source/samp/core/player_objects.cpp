// C++, source/samp/core/player_objects.cpp, semua platform.
// S12c objek pada tulang pemain (player_objects.h). Rujukan (baca sahaja):
// - open.mp NetCode object.hpp SetPlayerAttachedObject (u16, u32, bit, [u32 model, u32 tulang, vec3 x 3, u32 x 2]) +
//   Server Components/Objects (broadcastToStreamed termasuk pemain sendiri; onPlayerStreamIn hantar semula semua slot);
// - R5 dashr9230/sa-mp net/scriptrpc.cpp ScrSetPlayerAttachedObject (pemain sendiri / lain, buang = RemoveAttachedObject)
//   + game/playerped.cpp (10 slot);
// - client Android lama game/playerped.cpp AttachObject (tulang 1..18 sahaja, lain diabaikan dan objek lama di slot tu
//   kekal = R5 CPed::AddAccessory; offset / putaran / skala bukan nombor = 0 / 0 / 1) + net/scriptrpc.cpp
//   GetInternalBoneIDFromSampID (kiri / kanan lengan atas dibetulkan 22 Okt ikut ConvertPedNode2BoneTag).
#include "player_objects.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"

#include <cmath>
#include <map>

namespace mcsamp
{
namespace
{
constexpr int32_t QuestionMark = 18631;
constexpr unsigned MaxLogs = 60;

// kunci = pemain x 16 + slot (turutan pemain, slot)
std::map<uint32_t, PlayerObject> Slots;
uint32_t Version;
unsigned Logs;

bool log_ok()
{
    if (Logs < MaxLogs)
    {
        Logs++;
        return true;
    }
    if (Logs == MaxLogs)
    {
        Logs++;
        mc_samp_log("SetPlayerAttachedObject: more than %u messages this session, not logged any more", MaxLogs);
    }
    return false;
}

bool finite3(const float v[3])
{
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}

void rpc_attached_object(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t player = 0xFFFF;
    uint32_t slot = 0;
    bool create = false;
    if (!bs.Read(player) || !bs.Read(slot) || !bs.Read(create))
        return;
    const bool me = player == settings().my_id;
    if (slot >= (uint32_t)PlayerObjectSlots)
    {
        if (log_ok())
            mc_samp_log("SetPlayerAttachedObject ignored: player %u slot %u (SA-MP slots 0-9)", (unsigned)player,
                        (unsigned)slot);
        return;
    }
    const uint32_t key = (uint32_t)player * 16u + slot;
    if (!create)
    {
        const bool had = Slots.erase(key) != 0;
        game::player_object_changed(player, (int)slot);
        if (log_ok())
            mc_samp_log("SetPlayerAttachedObject: player %u%s slot %u removed%s", (unsigned)player, me ? " (you)" : "",
                        (unsigned)slot, had ? "" : " (was empty)");
        return;
    }
    int32_t model = 0;
    uint32_t bone = 0;
    PlayerObject o;
    if (!bs.Read(model) || !bs.Read(bone) || !bs.Read(o.offset[0]) || !bs.Read(o.offset[1]) || !bs.Read(o.offset[2]) ||
        !bs.Read(o.rot[0]) || !bs.Read(o.rot[1]) || !bs.Read(o.rot[2]) || !bs.Read(o.scale[0]) || !bs.Read(o.scale[1]) ||
        !bs.Read(o.scale[2]) || !bs.Read(o.color[0]) || !bs.Read(o.color[1]))
        return;
    // R5 CPed::AddAccessory / client lama: tulang luar 1..18 = abai, objek lama di slot tu kekal
    const int gta_bone = bone <= 18 ? samp_bone_to_gta((int)bone) : 0;
    if (!gta_bone)
    {
        if (log_ok())
            mc_samp_log("SetPlayerAttachedObject ignored: player %u slot %u, bone %u (SA-MP bones 1-18), old object kept",
                        (unsigned)player, (unsigned)slot, (unsigned)bone);
        return;
    }
    if (!finite3(o.offset))
        o.offset[0] = o.offset[1] = o.offset[2] = 0.0f;
    if (!finite3(o.rot))
        o.rot[0] = o.rot[1] = o.rot[2] = 0.0f;
    if (!finite3(o.scale))
        o.scale[0] = o.scale[1] = o.scale[2] = 1.0f;
    o.model = model;
    o.server_model = model;
    const int kind = game::object_model_kind(model);
    if (kind != 1)
    {
        // client lama: CObject tanpa maklumat model = 18631; model ped / kenderaan bukan objek (macam S12a)
        o.model = game::object_model_kind(QuestionMark) == 1 ? QuestionMark : -1;
        if (log_ok())
            mc_samp_log("SetPlayerAttachedObject: player %u slot %u model %d %s, %s", (unsigned)player, (unsigned)slot,
                        (int)model, kind == 2 ? "is a ped / vehicle model" : "has no model info",
                        o.model < 0 ? "question mark 18631 missing too, not shown" : "question mark 18631 instead (like SA-MP)");
        if (o.model < 0)
            return;
    }
    o.bone = (int)bone;
    o.gta_bone = gta_bone;
    o.version = ++Version;
    Slots[key] = o;
    game::player_object_changed(player, (int)slot);
    if (log_ok())
    {
        mc_samp_log("SetPlayerAttachedObject: player %u%s slot %u: model %d on bone %u (%s, GTA bone %d), offset (%.2f, "
                    "%.2f, %.2f), rot (%.1f, %.1f, %.1f), scale (%.2f, %.2f, %.2f)",
                    (unsigned)player, me ? " (you)" : "", (unsigned)slot, (int)o.model, (unsigned)bone,
                    samp_bone_name((int)bone), gta_bone, o.offset[0], o.offset[1], o.offset[2], o.rot[0], o.rot[1],
                    o.rot[2], o.scale[0], o.scale[1], o.scale[2]);
        if (o.color[0] || o.color[1])
            mc_samp_log("SetPlayerAttachedObject: player %u slot %u: material colours 0x%08X / 0x%08X (ABGR) on materials "
                        "0 / 1",
                        (unsigned)player, (unsigned)slot, (unsigned)o.color[0], (unsigned)o.color[1]);
    }
}
}  // namespace

int samp_bone_to_gta(int bone)
{
    // SA-MP 1 tulang belakang, 2 kepala, 3 / 4 lengan atas kiri / kanan, 5 / 6 tangan, 7 / 8 paha, 9 / 10 kaki,
    // 11 betis kanan, 12 betis kiri, 13 / 14 lengan bawah kiri / kanan, 15 / 16 bahu kiri / kanan, 17 leher, 18 rahang
    static const int Gta[19] = {0, 3, 5, 32, 22, 34, 24, 41, 51, 43, 53, 52, 42, 33, 23, 31, 21, 4, 8};
    return bone >= 1 && bone <= 18 ? Gta[bone] : 0;
}

const char *samp_bone_name(int bone)
{
    static const char *const Names[19] = {"none",         "spine",         "head",           "left upper arm",
                                          "right upper arm", "left hand",  "right hand",     "left thigh",
                                          "right thigh",  "left foot",     "right foot",     "right calf",
                                          "left calf",    "left forearm",  "right forearm",  "left shoulder",
                                          "right shoulder", "neck",        "jaw"};
    return bone >= 1 && bone <= 18 ? Names[bone] : Names[0];
}

void register_player_object_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerAttachedObject, rpc_attached_object);
}

size_t player_objects_list(PlayerObjectRef *out, size_t max)
{
    size_t n = 0;
    for (const auto &e : Slots)
    {
        if (n >= max)
            break;
        out[n].player = (uint16_t)(e.first / 16u);
        out[n].slot = (int)(e.first % 16u);
        out[n].object = &e.second;
        n++;
    }
    return n;
}

size_t player_objects_count()
{
    return Slots.size();
}

PlayerObject *player_object_slot(uint16_t player, int slot)
{
    if (slot < 0 || slot >= PlayerObjectSlots)
        return nullptr;
    const auto it = Slots.find((uint32_t)player * 16u + (uint32_t)slot);
    return it == Slots.end() ? nullptr : &it->second;
}

void player_objects_clear(uint16_t player)
{
    bool any = false;
    for (int s = 0; s < PlayerObjectSlots; s++)
    {
        if (Slots.erase((uint32_t)player * 16u + (uint32_t)s))
        {
            any = true;
            game::player_object_changed(player, s);
        }
    }
    if (any && log_ok())
        mc_samp_log("SetPlayerAttachedObject: player %u objects removed (left the stream)", (unsigned)player);
}

void player_objects_reset()
{
    const size_t n = Slots.size();
    std::map<uint32_t, PlayerObject> old;
    old.swap(Slots);  // kosong dulu, baru beritahu jambatan (slot dah tiada)
    for (const auto &e : old)
        game::player_object_changed((uint16_t)(e.first / 16u), (int)(e.first % 16u));
    Logs = 0;
    if (n)
        mc_samp_log("SetPlayerAttachedObject: %u objects removed (disconnect / gmx)", (unsigned)n);
}
}  // namespace mcsamp
