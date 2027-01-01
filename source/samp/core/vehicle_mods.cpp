// C++, source/samp/core/vehicle_mods.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S8a mod kenderaan (vehicle_mods.h). Ditulis semula dari client Android lama (net/netrpc.cpp WorldVehicleAdd tuning +
// ScmEvent, game/events.cpp ProcessIncommingEvent, game/vehicle.cpp AddComponent / SetPaintJob / SetColor, net/
// scriptrpc.cpp ScrRemoveComponent, game/hooks.cpp McSendScmEvent) dan client SA-MP 0.3.DL R5 (events.cpp
// GameProcessIncomingEvent / GameProcessOutgoingEvent, CVehicle::UpdateColor, CVehiclePool::Create) tanpa kod GTA.
// Format disemak dengan open.mp (Shared/NetCode/core.hpp SCMEvent, vehicle.hpp StreamInVehicle +
// RemoveVehicleComponent; Server/Components/Vehicles vehicles_impl.hpp PlayerSCMEventHandler).
#include "vehicle_mods.h"

#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "vehicles.h"

#include <algorithm>
#include <cmath>

namespace mcsamp
{
namespace
{
// Jenis event RPC 96 (SA-MP events.cpp EVENT_TYPE_*)
constexpr uint32_t EventPaintjob = 1, EventComponent = 2, EventColour = 3, EventModShop = 4;

struct CarMods
{
    bool colour_set = false;   // R5 m_bColorChanged: warna server dikekalkan setiap frame
    uint8_t c1 = 0, c2 = 0;
    bool in_mod_shop = false;  // R5 m_bInModShop: pemandu kita dalam bengkel mod, warna tak dikekalkan
};
CarMods Cars[MaxVehicles];

// Kita penumpang yang dibawa masuk ke bengkel mod (mod_shop_of_driver): kawalan mati sampai pemandu keluar. Server boleh
// mengeluarkan dia atau kita dari kereta di dalam: event keluar tak pernah sampai.
struct ShopRide
{
    uint16_t vehicle = 0;  // 0 = tiada
    uint16_t driver = 0;
    uint8_t interior = 0;
    unsigned interior_orders = 0;
    float door[3] = {};
    uint32_t lost = 0;  // pemandunya tiada sejak
} Ride;
constexpr uint32_t RideLost = 1000;  // ms

// Dia baru duduk di stereng di pintu bengkel: event masuk sampai sebelum sync pertamanya sebagai pemandu. Disimpan sampai sync tu datang
struct ShopNews
{
    uint16_t vehicle = 0;  // 0 = tiada
    uint16_t driver = 0;
    uint32_t shop = 0;
    float door[3] = {};  // sync pertama pemandu tu sudah dari dalam bengkel
    uint32_t since = 0;
} News;
constexpr uint32_t NewsLimit = 2000;  // ms
constexpr float StillInside = 15.0f;  // m dari kereta: server tak memindahkan kita
unsigned ModLogs, EventLogs, SentLogs;

bool valid_id(uint16_t id)
{
    return id > 0 && id < MaxVehicles;
}

bool log_ok(unsigned &count)
{
    return ++count <= 200 || count % 100 == 0;
}

const char *name_of(uint16_t id)
{
    const char *n = id < MaxPlayers ? player(id).name : "";
    return n[0] ? n : "?";
}

const char *shop_name(uint32_t shop)  // a2 event 4 = interior bengkel (carmod1: select_interior 1 / 2 / 3)
{
    return shop == 1 ? "Transfender" : shop == 2 ? "Loco Low Co" : shop == 3 ? "Wheel Arch Angels" : "mod shop";
}

// R5 CVehicle::SetColor: warna GTA ditukar + jadi warna server yang dikekalkan (UpdateColor)
void set_colours(uint16_t id, uint8_t c1, uint8_t c2)
{
    CarMods &m = Cars[id];
    m.colour_set = true;
    m.c1 = c1;
    m.c2 = c2;
    game::vehicle_colours(id, c1, c2);
}

// R5 CVehicle::AddComponent (kereta sahaja, model komponen dimuat dulu). Komponen yang tak sah untuk model diabaikan:
// GTA crash bila komponen salah dipasang (client lama MC_IsValidComponentForModel, jadual open.mp).
void add_component(uint16_t id, uint32_t component, const char *from)
{
    const int32_t model = vehicle_model(id);
    const char *result = "added";
    if (!valid_component(model, (int32_t)component))
        result = "not valid for this model, ignored";
    else if (!game::vehicle_add_component(id, (uint16_t)component))
        result = "not added (not a car, or the component model could not be loaded)";
    if (log_ok(ModLogs))
        mc_samp_log("vehicle %u (model %d): component %u %s (%s)", (unsigned)id, (int)model, (unsigned)component,
                    result, from);
}

// R5 CVehicle::SetPaintjob: kereta sahaja, 0..3 (3 = buang, paintjob 3 tiada pada model GTA); lain (255 dari -1)
// diabaikan macam R5 + client lama
void set_paintjob(uint16_t id, uint32_t paintjob, const char *from)
{
    const uint8_t p = (uint8_t)paintjob;
    if (p <= 3)
        game::vehicle_paintjob(id, p);
    if (log_ok(ModLogs))
        mc_samp_log("vehicle %u: paintjob %d %s (%s)", (unsigned)id, (int)(int32_t)paintjob,
                    p <= 3 ? (p == 3 ? "(removed)" : "set") : "ignored (not 0..3)", from);
}

// Event 4 dari pemain lain (R5 GameProcessIncomingEvent case 4, client lama sama): dia pemandu kenderaan ni dan kita
// penumpang kenderaan yang sama = kita ikut masuk interior bengkel tanpa kawalan, keluar = interior 0 + kawalan semula
void mod_shop_of_driver(uint16_t player_id, uint16_t id, bool enter, uint32_t shop)
{
    const bool seated = player_id < MaxPlayers && vehicle_created(id) && vehicles_local_passenger_seat(id) != 0;
    const bool passenger = seated && vehicles_remote_drives(player_id, id);
    News = ShopNews();
    if (enter && seated && !passenger)
    {
        News.vehicle = id;
        News.driver = player_id;
        News.shop = shop;
        game::VehicleInfo car;
        if (game::vehicle_info(id, car))
            std::copy(car.pos, car.pos + 3, News.door);
    }
    if (passenger)
    {
        const uint8_t interior = enter ? (uint8_t)shop : 0;
        Ride = ShopRide();
        game::VehicleInfo car;
        if (enter && game::vehicle_info(id, car))
            std::copy(car.pos, car.pos + 3, Ride.door);
        game::vehicle_interior(id, interior);
        game::interior(interior);
        game::set_controllable(!enter);
        if (enter)
        {
            Ride.vehicle = id;
            Ride.driver = player_id;
            Ride.interior = interior;
            Ride.interior_orders = game::interior_orders();
        }
    }
    if (log_ok(EventLogs))
        mc_samp_log("mod shop: %s (id %u) %s %s with vehicle %u%s", name_of(player_id), (unsigned)player_id,
                    enter ? "enters" : "leaves", enter ? shop_name(shop) : "the mod shop", (unsigned)id,
                    passenger ? (enter ? ", we are a passenger: interior of the shop, controls off"
                                       : ", we are a passenger: interior 0, controls on")
                              : "");
}

// ---------------------------------------------------------------- RPC server -> client

// 96: u16 pemain (65535 = server), u32 jenis, u32 kenderaan, u32 arg1, u32 arg2 (open.mp SCMEvent::write). R5 + client
// lama abai event sebelum spawn pertama (kenderaan GTA belum wujud dalam client asal); di sini kenderaan dicipta terus
// masa StreamIn, jadi event dipakai bila-bila (kereta yang dimod masa pilih kelas tak jadi stok).
void rpc_scm_event(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t player_id = 0;
    uint32_t type = 0, vehicle = 0, a1 = 0, a2 = 0;
    if (!bs.Read(player_id) || !bs.Read(type) || !bs.Read(vehicle) || !bs.Read(a1) || !bs.Read(a2))
        return;
    // client lama UJI41: u32 dipotong jadi u16 dulu = kenderaan lain (65541 -> 5)
    if (vehicle == 0 || vehicle >= MaxVehicles)
        return;
    const uint16_t id = (uint16_t)vehicle;
    const bool created = vehicle_created(id);
    switch (type)
    {
    case EventPaintjob:
        if (created)
            set_paintjob(id, a1, "ScmEvent");
        break;
    case EventComponent:
        if (created)
            add_component(id, a1, "ScmEvent");
        break;
    case EventColour:
        if (created)
        {
            set_colours(id, (uint8_t)a1, (uint8_t)a2);
            if (log_ok(ModLogs))
                mc_samp_log("vehicle %u: colors %u/%u (ScmEvent)", (unsigned)id, (unsigned)(uint8_t)a1,
                            (unsigned)(uint8_t)a2);
        }
        break;
    case EventModShop:
        mod_shop_of_driver(player_id, id, a1 != 0, a2);
        return;
    default:
        if (log_ok(EventLogs))
            mc_samp_log("ScmEvent type %u for vehicle %u ignored", (unsigned)type, (unsigned)id);
        return;
    }
    if (!created && log_ok(EventLogs))
        mc_samp_log("ScmEvent type %u: vehicle %u not streamed, ignored", (unsigned)type, (unsigned)id);
}

void ride_process(uint32_t now)
{
    if (!Ride.vehicle)
        return;
    const bool seated = vehicles_local_passenger_seat(Ride.vehicle) != 0;
    if (seated && vehicles_remote_drives(Ride.driver, Ride.vehicle))
    {
        Ride.lost = 0;
        return;
    }
    if (!Ride.lost)
        Ride.lost = now ? now : 1;
    if (game::ped_dead() || (seated && (uint32_t)(now - Ride.lost) < RideLost))
        return;
    const ShopRide r = Ride;
    Ride = ShopRide();
    if (!local_player_frozen())
        game::set_controllable(true);
    if (!seated && vehicles_local_driven() != r.vehicle && game::interior() == r.interior &&
        game::interior_orders() == r.interior_orders)
    {
        game::Place me;
        game::VehicleInfo car;
        game::interior(0);
        if (game::local_place(me) && game::vehicle_info(r.vehicle, car) &&
            std::hypot(std::hypot(me.x - car.pos[0], me.y - car.pos[1]), me.z - car.pos[2]) < StillInside)
            game::set_position(r.door[0], r.door[1], r.door[2]);
    }
    if (log_ok(EventLogs))
        mc_samp_log("mod shop: %s, controls on", seated ? "the driver is gone" : "the server took us out of the vehicle");
}

void news_process(uint32_t now)
{
    if (!News.vehicle)
        return;
    if (!News.since)
        News.since = now ? now : 1;
    const ShopNews n = News;
    if (vehicles_remote_drives(n.driver, n.vehicle))
    {
        mod_shop_of_driver(n.driver, n.vehicle, true, n.shop);
        if (Ride.vehicle)
            std::copy(n.door, n.door + 3, Ride.door);
    }
    else if (now - n.since > NewsLimit)
        News = ShopNews();
}

// 57: u16 kenderaan, u16 komponen (open.mp RemoveVehicleComponent; R5 ScrMoveVehicleComponent -> RemoveComponent)
void rpc_remove_component(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0, component = 0;
    if (!bs.Read(id) || !bs.Read(component) || !valid_id(id))
        return;
    const bool created = vehicle_created(id);
    const bool ok = created && component >= 1000 && component <= 1193;
    if (ok)
        game::vehicle_remove_component(id, component);
    if (log_ok(ModLogs))
        mc_samp_log("RemoveVehicleComponent: vehicle %u component %u %s", (unsigned)id, (unsigned)component,
                    ok ? "removed" : created ? "ignored (not a component)" : "ignored (vehicle not streamed)");
}
}  // namespace

void register_vehicle_mods_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScmEvent, rpc_scm_event);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrRemoveComponent, rpc_remove_component);
}

// R5 ScrWorldVehicleAdd + CVehiclePool::Create: bait warna (bila bukan kedua-dua -1) = SetColor, kereta: komponen
// (slot + 999) + paintjob (nilai - 1), kemudian warna badan (bila bukan kedua-dua -1) = SetColor
void vehicle_mods_created(uint16_t id, const VehicleModsSpawn &m)
{
    if (!valid_id(id))
        return;
    Cars[id] = CarMods();
    if (m.color1 != 0xFF || m.color2 != 0xFF)
        set_colours(id, m.color1, m.color2);
    unsigned count = 0;
    for (uint8_t slot : m.mods)
        if (slot)
        {
            add_component(id, (uint32_t)slot + 999, "StreamIn");
            ++count;
        }
    if (m.paintjob)
        set_paintjob(id, (uint32_t)(m.paintjob - 1), "StreamIn");
    if (m.body1 != -1 || m.body2 != -1)
        set_colours(id, (uint8_t)m.body1, (uint8_t)m.body2);
    if ((count || m.paintjob || m.siren || m.body1 != -1 || m.body2 != -1) && log_ok(ModLogs))
        mc_samp_log("StreamInVehicle id %u mods: %u components, paintjob %d, body colors %d/%d, siren %d", (unsigned)id,
                    count, (int)m.paintjob - 1, (int)m.body1, (int)m.body2, m.siren ? 1 : 0);
}

void vehicle_mods_destroyed(uint16_t id)
{
    if (valid_id(id))
        Cars[id] = CarMods();
}

// R5 CVehiclePool::Process -> CVehicle::UpdateColor setiap frame: warna server ditulis semula bila GTA ubah (Pay 'n'
// Spray, skrip), kecuali kenderaan yang kita pandu dalam bengkel mod (pemain boleh cuba warna)
void vehicle_mods_process(uint32_t now)
{
    ride_process(now);
    news_process(now);
    const uint16_t ended = game::mod_shop_process(local_player_frozen());
    if (valid_id(ended))
    {
        Cars[ended].in_mod_shop = false;
        if (log_ok(EventLogs))
            mc_samp_log("mod shop: we are no longer the driver of vehicle %u, the shop is closed", (unsigned)ended);
    }
    for (int i = 1; i < MaxVehicles; ++i)
    {
        const CarMods &m = Cars[i];
        if (m.colour_set && !m.in_mod_shop && vehicle_created((uint16_t)i))
            game::vehicle_colours((uint16_t)i, m.c1, m.c2);
    }
}

void vehicle_mods_disconnected()
{
    for (CarMods &m : Cars)
        m = CarMods();
    Ride = ShopRide();
    News = ShopNews();
    ModLogs = EventLogs = SentLogs = 0;
}

// R5 GameProcessOutgoingEvent: jenis 1..4 sahaja, kenderaan SA-MP; RPC 96 u32 kenderaan, u32 arg1, u32 arg2, u32
// jenis (open.mp SCMEvent::read). Kebolehpercayaan RELIABLE_ORDERED macam client Android lama (R5 SEQUENCED boleh
// buang event lama yang sampai lewat dalam satu siri bengkel). Selepas hantar: warna (3) jadi warna server sendiri,
// keluar bengkel (4, a1 0) = warna GTA sekarang dikekalkan, masuk = warna tak dikekalkan semasa dalam bengkel.
void vehicle_mods_script_event(uint32_t type, uint16_t id, uint32_t a1, uint32_t a2)
{
    if (type < EventPaintjob || type > EventModShop || !valid_id(id) || !vehicle_created(id))
        return;
    RakNet::BitStream bs;
    bs.Write((uint32_t)id);
    bs.Write(a1);
    bs.Write(a2);
    bs.Write(type);
    const bool sent = send_rpc(&RPC_ScmEvent, bs, RELIABLE_ORDERED);
    CarMods &m = Cars[id];
    if (type == EventColour)
        set_colours(id, (uint8_t)a1, (uint8_t)a2);
    else if (type == EventModShop)
    {
        if (a1)
            m.in_mod_shop = true;
        else
        {
            uint8_t c1 = 0, c2 = 0;
            if (game::vehicle_get_colours(id, c1, c2))
                set_colours(id, c1, c2);
            m.in_mod_shop = false;
        }
    }
    if (!log_ok(SentLogs))
        return;
    const char *rpc = sent ? "RPC 96 sent" : "not sent (no connection)";
    switch (type)
    {
    case EventPaintjob:
        mc_samp_log("mod shop event: vehicle %u paintjob %d, %s", (unsigned)id, (int)(int32_t)a1, rpc);
        break;
    case EventComponent:
        mc_samp_log("mod shop event: vehicle %u component %u, %s", (unsigned)id, (unsigned)a1, rpc);
        break;
    case EventColour:
        mc_samp_log("mod shop event: vehicle %u colors %u/%u, %s", (unsigned)id, (unsigned)a1, (unsigned)a2, rpc);
        break;
    default:
        if (a1)
            mc_samp_log("mod shop event: vehicle %u enters %s (interior %u), %s", (unsigned)id, shop_name(a2),
                        (unsigned)a2, rpc);
        else
            mc_samp_log("mod shop event: vehicle %u leaves the mod shop, %s", (unsigned)id, rpc);
        break;
    }
}
}  // namespace mcsamp
