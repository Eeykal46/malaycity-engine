// C++, mc/samp/core/pickups.cpp, semua platform (tiada kod GTA)
// S14a pickup (pickups.h). Rujukan (baca sahaja): open.mp NetCode pickup.hpp + Server Components/Pickups (strim ikut
// jarak, id client 0-4095), SA-MP PC 0.3.7-R5: hook 0x4579C6 (sebaik CPickup::Update dapati pemain menyentuh, sebelum
// semakan senjata / nyawa penuh) hantar 131 bila kiraan pickup tu 0, kiraan jadi 15 dan turun satu setiap 7 frame (nota
// ghosty2004/sa-engine docs/re world-entities.md; wiki pickup types: "every few seconds"), client Android lama
// net/pickuppool.cpp (id sama dicipta semula, jenis 14 lewat IS_PICKUP_COLLECTED) + game/game.cpp CreatePickup (model
// tiada = tanda soal 18631).
#include "pickups.h"

#include "game.h"
#include "mc_samp.h"
#include "network_internal.h"

#include <chrono>
#include <cmath>
#include <map>

namespace mcsamp
{
namespace
{
constexpr int32_t QuestionMark = 18631;
constexpr int32_t TypeHidden = 0;    // wiki SA-MP: jenis 0 tak dipaparkan
constexpr int32_t TypeVehicle = 14;  // hanya dengan kenderaan (GTA PICKUP_FLOATINGPACKAGE_FLOATING)
constexpr uint32_t RepeatMs = 2100;  // PC: 15 x 7 frame pada had asal 50 fps; masa, supaya sama di semua peranti
constexpr int RetryFrames = 60;
constexpr unsigned MaxLogs = 40;

struct Pickup
{
    int32_t model, type;
    float pos[3];
    int handle;            // pickup GTA, -1 = tiada
    bool waiting;          // GTA penuh masa dicipta: dicuba lagi
    bool reported;         // 131 pernah dihantar, pada reported_at
    uint32_t reported_at;
};
std::map<int32_t, Pickup> Pickups;
std::map<int, int32_t> ByHandle;
int Waiting, RetryIn;
unsigned CreateLogs, DestroyLogs, TouchLogs, IgnoreLogs;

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

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

bool create(int32_t id, Pickup &p)
{
    p.handle = game::pickup_create(p.model, p.type, p.pos);
    if (p.handle != -1)
        ByHandle[p.handle] = id;
    return p.handle != -1;
}

void remove(std::map<int32_t, Pickup>::iterator it)
{
    Pickup &p = it->second;
    if (p.handle != -1)
    {
        ByHandle.erase(p.handle);
        game::pickup_destroy(p.handle);
    }
    Waiting -= p.waiting;
    Pickups.erase(it);
}

void send_picked_up(int32_t id, const Pickup &p)
{
    RakNet::BitStream bs;
    bs.Write(id);
    const bool sent = send_rpc(&RPC_PickedUpPickup, bs, RELIABLE_ORDERED);
    if (log_ok(TouchLogs, "PickUpPickup"))
        mc_samp_log("PickUpPickup: id %d (model %d, type %d): RPC 131 %s", (int)id, (int)p.model, (int)p.type,
                    sent ? "sent" : "NOT sent");
}

void rpc_create_pickup(RPCParameters *r)  // 95
{
    READ_RPC(r);
    int32_t id = -1;
    Pickup p = Pickup();
    p.handle = -1;
    const bool ok = bs.Read(id) && bs.Read(p.model) && bs.Read(p.type) && bs.Read(p.pos[0]) && bs.Read(p.pos[1]) &&
                    bs.Read(p.pos[2]);
    if (!ok || id < 0 || id >= PickupIds || !std::isfinite(p.pos[0]) || !std::isfinite(p.pos[1]) ||
        !std::isfinite(p.pos[2]))
    {
        if (log_ok(IgnoreLogs, "CreatePickup ignored"))
            mc_samp_log("CreatePickup ignored: id %d (%s)", (int)id,
                        !ok ? "short packet" : id < 0 || id >= PickupIds ? "ids are 0-4095" : "position not a number");
        return;
    }
    p.type &= 0xFF;  // GTA simpan jenis dalam satu bait: 256 = 0 = slot "kosong" yang masih ada objek
    const auto old = Pickups.find(id);
    if (old != Pickups.end())
        remove(old);  // id sama: yang lama diganti (client lama; server hantar semula bila model / kedudukan berubah)
    const int32_t model = p.model;
    if (game::object_model_kind(model) != 1)
        p.model = game::object_model_kind(QuestionMark) == 1 ? QuestionMark : -1;
    const char *state = "";
    if (p.model < 0)
        state = ", no model info, not shown";
    else if (p.type == TypeHidden)
        state = ", type 0 is not shown (like SA-MP)";
    else if (!create(id, p))
    {
        p.waiting = true;
        Waiting++;
        state = ", GTA has no free pickup slot, waiting";
    }
    Pickups[id] = p;
    if (log_ok(CreateLogs, "CreatePickup"))
        mc_samp_log("CreatePickup: id %d model %d%s type %d at (%.2f, %.2f, %.2f)%s", (int)id, (int)model,
                    p.model != model && p.model >= 0 ? " (missing, question mark 18631 instead)" : "", (int)p.type,
                    p.pos[0], p.pos[1], p.pos[2], state);
}

void rpc_destroy_pickup(RPCParameters *r)  // 63
{
    READ_RPC(r);
    int32_t id = -1;
    if (!bs.Read(id))
        return;
    const auto it = Pickups.find(id);
    const bool known = it != Pickups.end();
    if (known)
        remove(it);
    if (log_ok(DestroyLogs, "DestroyPickup"))
        mc_samp_log("DestroyPickup: id %d%s (%u pickups left)", (int)id, known ? "" : " does not exist",
                    (unsigned)Pickups.size());
}
}  // namespace

void register_pickup_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_Pickup, rpc_create_pickup);
    k->RegisterAsRemoteProcedureCall(&RPC_DestroyPickup, rpc_destroy_pickup);
}

void pickups_process()
{
    const bool retry = Waiting > 0 && --RetryIn <= 0;
    if (retry)
        RetryIn = RetryFrames;
    for (auto &e : Pickups)
    {
        Pickup &p = e.second;
        // jenis 14: GTA ambil sendiri bila kenderaan pemain menyentuhnya, kemudian buang (PC tanya setiap frame)
        if (p.type == TypeVehicle && p.handle != -1 && game::pickup_collected(p.handle))
            send_picked_up(e.first, p);
        if (retry && p.waiting && create(e.first, p))
        {
            p.waiting = false;
            Waiting--;
        }
    }
}

void pickups_reset()
{
    if (!Pickups.empty())
        mc_samp_log("pickups: %u removed (disconnected or server restarting)", (unsigned)Pickups.size());
    while (!Pickups.empty())
        remove(Pickups.begin());
    ByHandle.clear();
    Waiting = RetryIn = 0;
    CreateLogs = DestroyLogs = TouchLogs = IgnoreLogs = 0;
}

size_t pickups_count()
{
    return Pickups.size();
}

void pickup_touched(int handle)
{
    const auto h = ByHandle.find(handle);
    if (h == ByHandle.end())
        return;  // pickup GTA sendiri (tiada dalam mod SA-MP)
    Pickup &p = Pickups[h->second];
    const uint32_t now = now_ms();
    if (p.reported && now - p.reported_at < RepeatMs)
        return;
    p.reported = true;
    p.reported_at = now;
    send_picked_up(h->second, p);
}
}  // namespace mcsamp
