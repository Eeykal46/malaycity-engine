// C++, mc/samp/core/vehicles.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6a kenderaan (vehicles.h). Ditulis semula dari client Android lama (net/netrpc.cpp WorldVehicleAdd / Remove,
// net/vehiclepool.cpp, net/scriptrpc.cpp ScrPutPlayerInVehicle / ScrRemovePlayerFromVehicle / ScrSetVehiclePos /
// ScrSetVehicleZAngle / ScrSetVehicleVelocity / ScrSetVehicleHealth, net/localplayer.cpp SendInCarFullSyncData /
// SendPassengerFullSyncData / MaybeSendEnterVehicle / MaybeSendExitVehicle) tanpa kod GTA. Format disemak dengan
// open.mp (Shared/NetCode/vehicle.hpp StreamInVehicle, PlayerVehicleSync, PlayerPassengerSync, EnterVehicle,
// ExitVehicle, PutPlayerInVehicle ...).
#include "vehicles.h"

#include "game.h"
#include "keys.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "remote_players.h"

#include "PacketEnumerations.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>

namespace mcsamp
{
namespace
{
struct Vehicle
{
    bool streamed = false;  // server kata kenderaan ni dalam strim kita
    bool created = false;   // kenderaan GTA wujud (keretapi: belum, S8)
    int32_t model = 0;
};
Vehicle Vehicles[MaxVehicles];
unsigned StreamLogs, RemoteLogs;

// ---- pemain sendiri
bool InVehicle;
uint16_t CurrentId = NoVehicle;
uint8_t CurrentSeat;
bool CurrentDriver;
bool WasEntering;
uint16_t EnterId = NoVehicle;
bool WasExiting;
uint32_t ServerRemoveTime;  // RPC 71: keluar sebab server, bukan butang pemain (SA-MP PC: tiada RPC 154)
bool ServerRemovePending;
bool HasInCar, HasPassenger;
uint8_t LastInCar[63], LastPassenger[24];  // bait paket terakhir (tanpa ID paket) untuk banding
uint32_t LastInCarTime, LastPassengerTime;
unsigned InCarSent, PassengerSent;
constexpr uint32_t KeepAlive = 500;  // client lama: hantar juga 500 ms sekali walaupun sama

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

bool valid_id(uint16_t id)
{
    return id > 0 && id < MaxVehicles;
}

bool finite3(float a, float b, float c)
{
    return std::isfinite(a) && std::isfinite(b) && std::isfinite(c);
}

// keretapi + gerabak + trem: SA-MP cipta satu set (lokomotif + 3 gerabak, laluan landasan) = S8
bool train_model(int32_t m)
{
    return m == 449 || m == 537 || m == 538 || m == 569 || m == 570 || m == 590;
}

void destroy(uint16_t id)
{
    Vehicle &v = Vehicles[id];
    if (v.created)
        game::vehicle_destroy(id);
    v = Vehicle();
}

// ---------------------------------------------------------------- RPC server -> client

// 164: u16 id, u32 model, vec3, f32 sudut, u8 warna 1, u8 warna 2, f32 nyawa, u8 interior, u32 pintu, u32 panel,
// u8 lampu, u8 tayar, u8 siren, u8 x14 komponen, u8 paintjob, i32 x2 warna badan
void rpc_stream_in(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint32_t model = 0;
    game::VehicleSpawn v;
    if (!bs.Read(id) || !bs.Read(model) || !bs.Read(v.x) || !bs.Read(v.y) || !bs.Read(v.z) || !bs.Read(v.angle) ||
        !bs.Read(v.color1) || !bs.Read(v.color2) || !bs.Read(v.health) || !bs.Read(v.interior))
        return;
    // kerosakan (S7), siren (S8), komponen + paintjob (S8): dibaca untuk log sahaja
    uint32_t door = 0, panel = 0;
    uint8_t light = 0, tyre = 0, siren = 0, mods[14] = {}, paintjob = 0;
    bs.Read(door);
    bs.Read(panel);
    bs.Read(light);
    bs.Read(tyre);
    bs.Read(siren);
    unsigned mod_count = 0;
    for (uint8_t &m : mods)
        if (bs.Read(m) && m)
            ++mod_count;
    bs.Read(paintjob);
    if (!valid_id(id) || model < 400 || model > 611 || !finite3(v.x, v.y, v.z) || !std::isfinite(v.angle) ||
        std::fabs(v.x) > 20000.0f || std::fabs(v.y) > 20000.0f || std::fabs(v.z) > 20000.0f)
    {
        mc_samp_log("StreamInVehicle id %u model %u: invalid, ignored", (unsigned)id, (unsigned)model);
        return;
    }
    if (!std::isfinite(v.health))
        v.health = 1000.0f;
    if (Vehicles[id].streamed)
        destroy(id);  // client lama CVehiclePool::New: id sama = buang yang lama dulu
    v.id = id;
    v.model = (int32_t)model;
    Vehicle &e = Vehicles[id];
    e.streamed = true;
    e.model = v.model;
    if (train_model(v.model))
    {
        mc_samp_log("StreamInVehicle id %u model %d: train, not created yet (S8)", (unsigned)id, (int)v.model);
        return;
    }
    e.created = game::vehicle_create(v);
    ++StreamLogs;
    if (!e.created)
        mc_samp_log("StreamInVehicle id %u model %d: could not be created", (unsigned)id, (int)v.model);
    else if (StreamLogs <= 60 || StreamLogs % 100 == 0)
        mc_samp_log("StreamInVehicle id %u model %d at (%.1f, %.1f, %.1f) angle %.0f, colors %u/%u, health %.0f, "
                    "interior %u%s%s",
                    (unsigned)id, (int)v.model, v.x, v.y, v.z, v.angle, (unsigned)v.color1, (unsigned)v.color2,
                    v.health, (unsigned)v.interior, (door | panel | light | tyre) ? ", damage (S7)" : "",
                    mod_count || paintjob || siren ? ", mods / paintjob / siren (S8)" : "");
}

void rpc_stream_out(RPCParameters *r)  // 165: u16 id
{
    READ_RPC(r);
    uint16_t id = 0;
    if (!bs.Read(id) || !valid_id(id) || !Vehicles[id].streamed)
        return;
    destroy(id);
    if (StreamLogs <= 60 || StreamLogs % 100 == 0)
        mc_samp_log("StreamOutVehicle id %u", (unsigned)id);
}

void rpc_position(RPCParameters *r)  // 159: u16 id, vec3
{
    READ_RPC(r);
    uint16_t id = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!bs.Read(id) || !bs.Read(x) || !bs.Read(y) || !bs.Read(z) || !valid_id(id) || !finite3(x, y, z))
        return;
    if (Vehicles[id].created)
        game::vehicle_position(id, x, y, z);
    mc_samp_log("SetVehiclePos id %u (%.2f, %.2f, %.2f)%s", (unsigned)id, x, y, z,
                Vehicles[id].created ? "" : ": not streamed");
}

void rpc_zangle(RPCParameters *r)  // 160: u16 id, f32 darjah
{
    READ_RPC(r);
    uint16_t id = 0;
    float angle = 0.0f;
    if (!bs.Read(id) || !bs.Read(angle) || !valid_id(id) || !std::isfinite(angle))
        return;
    if (Vehicles[id].created)
        game::vehicle_zangle(id, angle);
    mc_samp_log("SetVehicleZAngle id %u %.1f%s", (unsigned)id, angle, Vehicles[id].created ? "" : ": not streamed");
}

void rpc_health(RPCParameters *r)  // 147: u16 id, f32
{
    READ_RPC(r);
    uint16_t id = 0;
    float health = 0.0f;
    if (!bs.Read(id) || !bs.Read(health) || !valid_id(id) || !std::isfinite(health))
        return;
    if (Vehicles[id].created)
        game::vehicle_health(id, health);
    mc_samp_log("SetVehicleHealth id %u %.1f%s", (unsigned)id, health, Vehicles[id].created ? "" : ": not streamed");
}

void rpc_velocity(RPCParameters *r)  // 91: u8 jenis, vec3 (kenderaan yang pemain sendiri naiki)
{
    READ_RPC(r);
    uint8_t type = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!bs.Read(type) || !bs.Read(x) || !bs.Read(y) || !bs.Read(z) || type > 1 || !finite3(x, y, z))
        return;
    game::local_vehicle_velocity(type, x, y, z);
    mc_samp_log("SetVehicle%sVelocity (%.3f, %.3f, %.3f)", type ? "Angular" : "", x, y, z);
}

void rpc_put_in(RPCParameters *r)  // 70: u16 kenderaan, u8 kerusi
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t seat = 0;
    if (!bs.Read(id) || !bs.Read(seat) || !valid_id(id))
        return;
    if (!Vehicles[id].created)
    {
        mc_samp_log("PutPlayerInVehicle %u seat %u: vehicle not streamed", (unsigned)id, (unsigned)seat);
        return;
    }
    const bool ok = seat <= 7 && game::put_in_vehicle(id, seat);
    mc_samp_log("PutPlayerInVehicle %u seat %u%s", (unsigned)id, (unsigned)seat, ok ? "" : ": seat not usable");
}

void rpc_remove_from(RPCParameters *r)  // 71: tiada data
{
    (void)r;
    ServerRemoveTime = now_ms();
    ServerRemovePending = true;
    game::remove_from_vehicle();
    mc_samp_log("RemovePlayerFromVehicle");
}

// 26 server -> client: pemain lain mula naik (u16 pemain, u16 kenderaan, u8 penumpang). Animasi = S6b.
void rpc_enter(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t player_id = 0, id = 0;
    uint8_t passenger = 0;
    if (!bs.Read(player_id) || !bs.Read(id) || !bs.Read(passenger))
        return;
    if (++RemoteLogs <= 40)
        mc_samp_log("player %u enters vehicle %u as %s (S6b: animation)", (unsigned)player_id, (unsigned)id,
                    passenger ? "passenger" : "driver");
}

void rpc_exit(RPCParameters *r)  // 154 server -> client: u16 pemain, u16 kenderaan
{
    READ_RPC(r);
    uint16_t player_id = 0, id = 0;
    if (!bs.Read(player_id) || !bs.Read(id))
        return;
    if (++RemoteLogs <= 40)
        mc_samp_log("player %u exits vehicle %u (S6b: animation)", (unsigned)player_id, (unsigned)id);
}

// ---------------------------------------------------------------- pemain sendiri

void send_enter(uint16_t id, bool passenger)  // client lama SendEnterVehicleNotification
{
    RakNet::BitStream bs;
    bs.Write(id);
    bs.Write((uint8_t)(passenger ? 1 : 0));
    send_rpc(&RPC_EnterVehicle, bs, RELIABLE_SEQUENCED);
    mc_samp_log("enter vehicle %u as %s: RPC 26 sent", (unsigned)id, passenger ? "passenger" : "driver");
}

void send_exit(uint16_t id)  // client lama SendExitVehicleNotification
{
    RakNet::BitStream bs;
    bs.Write(id);
    send_rpc(&RPC_ExitVehicle, bs, RELIABLE_SEQUENCED);
    mc_samp_log("exit vehicle %u: RPC 154 sent", (unsigned)id);
}

uint32_t send_rate(int32_t rate)  // macam on-foot: kadar server + bilangan pemain dalam strim
{
    const ServerSettings &t = settings();
    return t.lan_mode ? 15u : (uint32_t)std::max<int32_t>(15, rate) + (uint32_t)remote_streamed_count();
}

// 200: [u16 kenderaan][u16 lr][u16 ud][u16 kekunci][f32 w x y z][vec3 kedudukan][vec3 laju][f32 nyawa kenderaan]
// [u8 nyawa][u8 perisai][u8 senjata | kekunci tambahan << 6][u8 siren][u8 gear][u16 treler][f32 laju keretapi /
// condong motosikal / u32 tujahan Hydra] (client lama INCAR_SYNC_DATA, 63 bait)
void send_incar(uint32_t now, uint16_t id)
{
    game::InCar d;
    if (!game::local_incar(d) || !finite3(d.x, d.y, d.z) || !finite3(d.vx, d.vy, d.vz) ||
        !std::isfinite(d.qw) || !finite3(d.qx, d.qy, d.qz) || !std::isfinite(d.car_health))
        return;  // client lama: jangan hantar NaN
    keys_fill(d.keys, d.weapon);  // panel kekunci S5b
    if (!std::isfinite(d.lean))
        d.lean = 0.0f;
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_VEHICLE_SYNC);
    bs.Write(id);
    bs.Write(d.lr);
    bs.Write(d.ud);
    bs.Write(d.keys);
    bs.Write(d.qw);
    bs.Write(d.qx);
    bs.Write(d.qy);
    bs.Write(d.qz);
    bs.Write(d.x);
    bs.Write(d.y);
    bs.Write(d.z);
    bs.Write(d.vx);
    bs.Write(d.vy);
    bs.Write(d.vz);
    bs.Write(d.car_health);
    bs.Write(d.health);
    bs.Write(d.armour);
    bs.Write(d.weapon);
    bs.Write(d.siren);
    bs.Write(d.landing_gear);
    bs.Write(NoVehicle);  // treler = S7
    bs.Write(d.lean);
    const uint8_t *data = bs.GetData() + 1;
    const bool keys_changed = !HasInCar || memcmp(data + 2, LastInCar + 2, 6) != 0;
    if (!keys_changed && now - LastInCarTime < send_rate(settings().incar_rate))
        return;
    if (HasInCar && !keys_changed && memcmp(data, LastInCar, sizeof(LastInCar)) == 0 && now - LastInCarTime < KeepAlive)
        return;
    client()->Send(&bs, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 0);
    memcpy(LastInCar, data, sizeof(LastInCar));
    HasInCar = true;
    LastInCarTime = now;
    if (++InCarSent == 1 || InCarSent % 500 == 0)
        mc_samp_log("in-car sync sent (packet 200): vehicle %u at (%.2f, %.2f, %.2f), speed %.1f km/h, health %.0f",
                    (unsigned)id, d.x, d.y, d.z, std::sqrt(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) * 180.0f,
                    d.car_health);
}

// 211: [u16 kenderaan][u8 kerusi 6 bit | drive-by bit 6 | bergari bit 7][u8 senjata | kekunci tambahan << 6][u8 nyawa]
// [u8 perisai][u16 lr][u16 ud][u16 kekunci][vec3] (client lama PASSENGER_SYNC_DATA, 24 bait)
void send_passenger(uint32_t now, uint16_t id, uint8_t seat)
{
    game::Passenger d;
    if (!game::local_passenger(d) || !finite3(d.x, d.y, d.z))
        return;
    keys_fill(d.keys, d.weapon);
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_PASSENGER_SYNC);
    bs.Write(id);
    bs.Write((uint8_t)(seat & 0x3F));  // drive-by + bergari dalam kenderaan = S8
    bs.Write(d.weapon);
    bs.Write(d.health);
    bs.Write(d.armour);
    bs.Write(d.lr);
    bs.Write(d.ud);
    bs.Write(d.keys);
    bs.Write(d.x);
    bs.Write(d.y);
    bs.Write(d.z);
    const uint8_t *data = bs.GetData() + 1;
    const bool keys_changed = !HasPassenger || memcmp(data + 6, LastPassenger + 6, 6) != 0;
    if (!keys_changed && now - LastPassengerTime < send_rate(settings().incar_rate))
        return;
    if (HasPassenger && !keys_changed && memcmp(data, LastPassenger, sizeof(LastPassenger)) == 0 &&
        now - LastPassengerTime < KeepAlive)
        return;
    client()->Send(&bs, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 1);
    memcpy(LastPassenger, data, sizeof(LastPassenger));
    HasPassenger = true;
    LastPassengerTime = now;
    if (++PassengerSent == 1 || PassengerSent % 500 == 0)
        mc_samp_log("passenger sync sent (packet 211): vehicle %u seat %u at (%.2f, %.2f, %.2f)", (unsigned)id,
                    (unsigned)seat, d.x, d.y, d.z);
}

void reset_local()
{
    InVehicle = false;
    CurrentId = EnterId = NoVehicle;
    CurrentSeat = 0;
    CurrentDriver = false;
    WasEntering = WasExiting = false;
    ServerRemovePending = false;
    HasInCar = HasPassenger = false;
    LastInCarTime = LastPassengerTime = 0;
}
}  // namespace

void register_vehicle_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_WorldVehicleAdd, rpc_stream_in);
    k->RegisterAsRemoteProcedureCall(&RPC_WorldVehicleRemove, rpc_stream_out);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetVehiclePos, rpc_position);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetVehicleZAngle, rpc_zangle);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetVehicleHealth, rpc_health);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetVehicleVelocity, rpc_velocity);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrPutPlayerInVehicle, rpc_put_in);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrRemovePlayerFromVehicle, rpc_remove_from);
    k->RegisterAsRemoteProcedureCall(&RPC_EnterVehicle, rpc_enter);
    k->RegisterAsRemoteProcedureCall(&RPC_ExitVehicle, rpc_exit);
}

void vehicles_connected()
{
    reset_local();
}

void vehicles_disconnected()
{
    for (int i = 1; i < MaxVehicles; ++i)
        if (Vehicles[i].streamed)
            destroy((uint16_t)i);
    reset_local();
    StreamLogs = RemoteLogs = 0;
}

bool vehicle_streamed(uint16_t id)
{
    return valid_id(id) && Vehicles[id].streamed;
}

bool vehicles_local_driver()
{
    return InVehicle && CurrentDriver && CurrentId != NoVehicle;
}

bool vehicles_local_process(uint32_t now)
{
    game::LocalVehicle v;
    if (!game::local_vehicle(v))
        return false;
    // masuk: task masuk kenderaan baru bermula (butang kereta GTA) = RPC 26 (client lama MaybeSendEnterVehicle).
    // PutPlayerInVehicle masuk terus tanpa task = tiada RPC 26, macam SA-MP PC.
    if (v.entering && (!WasEntering || v.enter_id != EnterId) && vehicle_streamed(v.enter_id))
        send_enter(v.enter_id, v.enter_passenger);
    WasEntering = v.entering;
    EnterId = v.entering ? v.enter_id : NoVehicle;
    // keluar: task keluar bermula = RPC 154 (client lama MaybeSendExitVehicle); keluar sebab RemovePlayerFromVehicle
    // tiada RPC 154 (SA-MP PC hantar dari butang keluar pemain sahaja)
    if (v.exiting && !WasExiting && v.in_vehicle && vehicle_streamed(v.id))
    {
        if (ServerRemovePending && now - ServerRemoveTime < 3000)
            mc_samp_log("exit vehicle %u by RemovePlayerFromVehicle: no RPC 154 (like SA-MP PC)", (unsigned)v.id);
        else
            send_exit(v.id);
        ServerRemovePending = false;
    }
    WasExiting = v.exiting;
    if (!v.in_vehicle)
    {
        if (InVehicle)
        {
            mc_samp_log("on foot again (left vehicle %u)", (unsigned)CurrentId);
            InVehicle = false;
            CurrentId = NoVehicle;
            HasInCar = HasPassenger = false;
        }
        return false;
    }
    if (!InVehicle || v.id != CurrentId || v.seat != CurrentSeat || v.driver != CurrentDriver)
    {
        if (v.id == NoVehicle)
            mc_samp_log("in a vehicle that is not from the server: no vehicle sync");
        else if (v.driver)
            mc_samp_log("in vehicle %u (model %d) as driver", (unsigned)v.id, (int)Vehicles[v.id].model);
        else
            mc_samp_log("in vehicle %u (model %d) as passenger, seat %u", (unsigned)v.id, (int)Vehicles[v.id].model,
                        (unsigned)v.seat);
        InVehicle = true;
        CurrentId = v.id;
        CurrentSeat = v.seat;
        CurrentDriver = v.driver;
        HasInCar = HasPassenger = false;
    }
    if (v.id == NoVehicle || !vehicle_streamed(v.id))
        return true;
    if (v.driver)
        send_incar(now, v.id);
    else
        send_passenger(now, v.id, v.seat);
    return true;
}
}  // namespace mcsamp
