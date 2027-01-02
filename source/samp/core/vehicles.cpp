// C++, source/samp/core/vehicles.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S6a kenderaan (vehicles.h). Ditulis semula dari client Android lama (net/netrpc.cpp WorldVehicleAdd / Remove,
// net/vehiclepool.cpp, net/scriptrpc.cpp ScrPutPlayerInVehicle / ScrRemovePlayerFromVehicle / ScrSetVehiclePos /
// ScrSetVehicleZAngle / ScrSetVehicleVelocity / ScrSetVehicleHealth, net/localplayer.cpp SendInCarFullSyncData /
// SendPassengerFullSyncData / MaybeSendEnterVehicle / MaybeSendExitVehicle) tanpa kod GTA. Format disemak dengan
// open.mp (Shared/NetCode/vehicle.hpp StreamInVehicle, PlayerVehicleSync, PlayerPassengerSync, EnterVehicle,
// ExitVehicle, PutPlayerInVehicle ...).
// S8e keretapi ikut client R5 (net/vehiclepool.cpp ProcessWaitingList, net/netrpc.cpp ScrWorldVehicleAdd /
// ScrWorldVehicleRemove, net/localplayer.cpp EnterVehicle + kamera keretapi, game/hooks.cpp keluar keretapi): server
// strim lokomotif sahaja (open.mp: "Trains carriages are created/destroyed by client"), client cipta 3 gerabak id + 1..3.
// Client Android lama terlepas gerabak (blok dikomen), jadi gerabak tiada id di situ.
#include "vehicles.h"

#include "game.h"
#include "keys.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "remote_players.h"
#include "special_action.h"
#include "spectate.h"
#include "surfing.h"
#include "sync_rate.h"
#include "vehicle_mods.h"
#include "vehicle_state.h"
#include "vehicle_sync.h"
#include "vehicle_weapons.h"
#include "weapons.h"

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
    bool streamed = false;  // server kata kenderaan ni dalam strim kita (gerabak: lokomotif dalam strim, S8e)
    bool created = false;   // kenderaan GTA wujud
    int32_t model = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;  // StreamIn (S19b /dl)
    // SetVehiclePos (159) sampai: paket pemandunya yang dihantar sebelum dia sendiri terima RPC tu masih dari tempat lama
    bool moved = false;
    uint32_t moved_at = 0;
    float moved_to[3] = {}, moved_from[3] = {};
    unsigned logs = 0;  // vehicle_log_ok
};
Vehicle Vehicles[MaxVehicles];
unsigned StreamLogs;
unsigned TrainLogs;

// ---- pemain sendiri
bool InVehicle;
uint16_t CurrentId = NoVehicle;
uint8_t CurrentSeat;
bool CurrentDriver;
uint32_t SatDownTime;  // kita mula duduk di kerusi ni
bool WasEntering;
uint16_t EnterId = NoVehicle;
bool EnterPassenger;
bool WasExiting;
bool OrderedOut;  // animasi turun kerana RemovePlayerFromVehicle sedang berjalan
uint32_t ServerRemoveTime;  // RPC 71: keluar sebab server, bukan butang pemain (SA-MP PC: tiada RPC 154)
bool ServerRemovePending;
bool HasInCar, HasPassenger;
uint8_t LastInCar[63], LastPassenger[24];  // bait paket terakhir (tanpa ID paket) untuk banding
uint32_t LastInCarTime, LastPassengerTime;
SyncClock InCarClock, PassengerClock;
Repeat InCarRepeat, PassengerRepeat;
unsigned InCarSent, PassengerSent;
constexpr uint32_t KeepAlive = 500;  // client lama: hantar juga 500 ms sekali walaupun sama
uint32_t LastTurretAim = 0;            // S9h: aim 203 terakhir sebagai pemandu kenderaan turret
uint16_t TurretAimLogged = 0xFFFF;     // S9h: kenderaan turret yang sudah dilog (sekali setiap kenderaan)
// S8e pemain sendiri dalam keretapi: kamera belakang keretapi sejak RPC 26 (R5 g_localTrainCameraTick, pulih 5 s
// kemudian kalau tak dalam kenderaan), bahagian keretapi yang diduduki (pulih kamera bila keluar, fixes.inc
// FIX_TrainExit), laju landasan pertama yang dihantar (log)
uint32_t TrainCameraTime;
bool CurrentTrain;
bool TrainMovingLogged;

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

float distance(const float a[3], float x, float y, float z)
{
    return std::sqrt((a[0] - x) * (a[0] - x) + (a[1] - y) * (a[1] - y) + (a[2] - z) * (a[2] - z));
}

constexpr float MovedFar = 3.0f;           // m: SetVehiclePos yang lebih dekat tak perlu ditunggu
constexpr uint32_t MovedWait = 1500;       // ms: pemandu mesti sudah terima RPC yang sama
constexpr uint32_t DriverFreshMs = 500;    // sync 200 selama ni = pemandu tu masih menghantar

// S8e keretapi: lokomotif 537 (Freight) / 538 (Brown Streak) dengan 3 gerabak 569 / 570 (id lokomotif + 1..3, dicipta
// client), trem 449 seorang. 590 (gerabak kotak) tiada dalam keretapi SA-MP: gerabak seorang tak dicipta (CTrain tanpa
// keretapi tiada nod landasan, GTA baca nod rawak).
bool train_model(int32_t m)
{
    return m == 449 || m == 537 || m == 538 || m == 569 || m == 570 || m == 590;
}

bool locomotive_model(int32_t m)
{
    return m == 537 || m == 538;
}

bool carriage_model(int32_t m)
{
    return m == 569 || m == 570 || m == 590;
}

void destroy(uint16_t id)
{
    Vehicle &v = Vehicles[id];
    const bool locomotive = locomotive_model(v.model);
    vehicle_state_destroyed(id);  // S7a: params / kebal / mati direset (server hantar semula selepas StreamIn)
    vehicle_sync_destroyed(id);   // S7b: had kadar sync 209
    vehicle_mods_destroyed(id);   // S8a: warna server, dalam bengkel mod
    surf_vehicle_destroyed(id);   // S8c: kenderaan yang ditumpang dibuang (R5 ClearSurfingState)
    if (v.created)
        game::vehicle_destroy(id);  // S8e lokomotif: jambatan buang seluruh keretapi GTA (gerabak juga)
    spectate_vehicle_removed(id);     // S16b: kamera yang ikut kenderaan ni dipasang semula pada yang baru
    v = Vehicle();
    // S8e client R5 ScrWorldVehicleRemove: lokomotif dibuang = id + 1..3 juga (gerabak tiada StreamOut dari server)
    if (locomotive)
        for (uint16_t k = 1; k <= 3; ++k)
        {
            const uint16_t c = (uint16_t)(id + k);
            if (valid_id(c) && Vehicles[c].streamed && carriage_model(Vehicles[c].model))
                destroy(c);
        }
}

// S8e client R5 CVehiclePool::ProcessWaitingList / ScrWorldVehicleAdd: lokomotif 537 / 538 = 3 gerabak 569 / 570 id
// + 1..3 dengan entri StreamIn yang sama (warna, nyawa, interior, kerosakan); komponen / paintjob / warna badan untuk
// lokomotif sahaja. Gerabak = CTrain di belakang bahagian yang dicipta sebelumnya (R5 g_vehicleTrainCursor).
void create_carriages(uint16_t id, const game::VehicleSpawn &v, const game::VehicleDamage &damage)
{
    const int32_t model = v.model == 537 ? 569 : 570;
    uint16_t ahead = id;
    unsigned made = 0;
    for (uint16_t k = 1; k <= 3; ++k)
    {
        const uint16_t c = (uint16_t)(id + k);
        if (!valid_id(c))
            break;
        if (Vehicles[c].streamed)
            destroy(c);  // R5 Create: "vehicle %u was not deleted" = yang lama dibuang dulu
        Vehicle &e = Vehicles[c];
        e.streamed = true;
        e.model = model;
        e.x = v.x;
        e.y = v.y;
        e.z = v.z;
        e.created = ahead != NoVehicle && game::train_carriage(ahead, c);
        if (!e.created)
        {
            ahead = NoVehicle;  // R5: kursor kosong = gerabak seterusnya juga gagal
            continue;
        }
        game::vehicle_health(c, v.health);
        if (v.interior)
            game::vehicle_interior(c, v.interior);
        vehicle_state_created(c, damage);
        VehicleModsSpawn mods;
        mods.color1 = v.color1;
        mods.color2 = v.color2;
        vehicle_mods_created(c, mods);
        ahead = c;
        ++made;
    }
    if (++TrainLogs <= 40 || TrainLogs % 50 == 0)
        mc_samp_log("train %u (model %d): carriages %u %u %u (model %d) created by the client with the locomotive, like "
                    "SA-MP 0.3.7 (%u of 3)",
                    (unsigned)id, (int)v.model, (unsigned)(id + 1), (unsigned)(id + 2), (unsigned)(id + 3), (int)model,
                    made);
}

// S8e: StreamIn gerabak dari server (open.mp PutPlayerInVehicle ke gerabak yang server anggap belum strim) = gerabak
// yang dicipta bersama lokomotif dikekalkan. Tanpa lokomotif: tak dicipta (client R5 "Warning: bad train carriages").
void stream_in_carriage(uint16_t id, int32_t model)
{
    Vehicle &e = Vehicles[id];
    if (e.streamed && e.created && e.model == model)
    {
        mc_samp_log("StreamInVehicle id %u model %d: train carriage already created with its locomotive, kept",
                    (unsigned)id, (int)model);
        return;
    }
    if (e.streamed)
        destroy(id);
    e.streamed = true;
    e.model = model;
    mc_samp_log("StreamInVehicle id %u model %d: train carriage without its locomotive here, not created", (unsigned)id,
                (int)model);
}

bool driver_sends(uint16_t vehicle);  // pemain lain memandunya dan sync 200 dia masih sampai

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
    // kerosakan (S7a: dipakai lepas dicipta), siren + komponen + paintjob + warna badan (S8a vehicle_mods.cpp)
    game::VehicleDamage damage;
    VehicleModsSpawn mods;
    uint8_t siren = 0;
    bs.Read(damage.doors);  // 164: pintu dulu, panel kemudian (106 terbalik)
    bs.Read(damage.panels);
    bs.Read(damage.lights);
    bs.Read(damage.tyres);
    bs.Read(siren);
    for (uint8_t &m : mods.mods)
        bs.Read(m);
    bs.Read(mods.paintjob);
    bs.Read(mods.body1);
    bs.Read(mods.body2);
    if (!valid_id(id) || model < 400 || model > 611 || !finite3(v.x, v.y, v.z) || !angle_value(v.angle) ||
        std::fabs(v.x) > 20000.0f || std::fabs(v.y) > 20000.0f || std::fabs(v.z) > 20000.0f)
    {
        mc_samp_log("StreamInVehicle id %u model %u: invalid, ignored", (unsigned)id, (unsigned)model);
        return;
    }
    if (!health_value(v.health))
        v.health = 1000.0f;
    if (carriage_model((int32_t)model))
    {
        stream_in_carriage(id, (int32_t)model);  // S8e
        return;
    }
    if (Vehicles[id].streamed)
        destroy(id);  // client lama CVehiclePool::New: id sama = buang yang lama dulu
    v.id = id;
    v.model = (int32_t)model;
    v.siren = siren != 0;
    mods.color1 = v.color1;
    mods.color2 = v.color2;
    mods.siren = v.siren;
    Vehicle &e = Vehicles[id];
    e.streamed = true;
    e.model = v.model;
    e.x = v.x;
    e.y = v.y;
    e.z = v.z;
    e.created = game::vehicle_create(v);  // S8e: 449 / 537 / 538 = keretapi GTA di landasan terdekat
    ++StreamLogs;
    if (!e.created)
        mc_samp_log("StreamInVehicle id %u model %d: could not be created", (unsigned)id, (int)v.model);
    else if (StreamLogs <= 60 || StreamLogs % 100 == 0)
        mc_samp_log("StreamInVehicle id %u model %d at (%.1f, %.1f, %.1f) angle %.0f, colors %u/%u, health %.0f, "
                    "interior %u",
                    (unsigned)id, (int)v.model, v.x, v.y, v.z, v.angle, (unsigned)v.color1, (unsigned)v.color2,
                    v.health, (unsigned)v.interior);
    if (e.created && (damage.panels | damage.doors | damage.lights | damage.tyres))
        mc_samp_log("StreamInVehicle id %u damage: panels %08X, doors %08X, lights %02X, tyres %02X", (unsigned)id,
                    (unsigned)damage.panels, (unsigned)damage.doors, (unsigned)damage.lights, (unsigned)damage.tyres);
    if (e.created)
    {
        vehicle_state_created(id, damage);  // S7a: kerosakan StreamIn + keadaan baru
        vehicle_mods_created(id, mods);     // S8a: warna, komponen, paintjob, warna badan
    }
    if (e.created && locomotive_model(v.model))
        create_carriages(id, v, damage);  // S8e
    else if (e.created && v.model == 449 && (++TrainLogs <= 40 || TrainLogs % 50 == 0))
        mc_samp_log("train %u (model 449): tram created on the nearest track, no carriages", (unsigned)id);
}

void rpc_stream_out(RPCParameters *r)  // 165: u16 id
{
    READ_RPC(r);
    uint16_t id = 0;
    if (!bs.Read(id) || !valid_id(id) || !Vehicles[id].streamed)
        return;
    const bool locomotive = locomotive_model(Vehicles[id].model);
    destroy(id);
    if (locomotive)
        mc_samp_log("StreamOutVehicle id %u: train removed with its carriages %u-%u", (unsigned)id,
                    (unsigned)(id + 1), (unsigned)(id + 3));
    else if (StreamLogs <= 60 || StreamLogs % 100 == 0)
        mc_samp_log("StreamOutVehicle id %u", (unsigned)id);
}

void rpc_position(RPCParameters *r)  // 159: u16 id, vec3
{
    READ_RPC(r);
    uint16_t id = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!bs.Read(id) || !bs.Read(x) || !bs.Read(y) || !bs.Read(z) || !valid_id(id) || !world_position(x, y, z))
        return;
    Vehicle &v = Vehicles[id];
    game::VehicleInfo now;
    v.moved = false;
    if (v.created && game::vehicle_info(id, now))
    {
        v.moved = distance(now.pos, x, y, z) > MovedFar;
        v.moved_at = now_ms();
        const float to[3] = {x, y, z};
        std::copy(to, to + 3, v.moved_to);
        std::copy(now.pos, now.pos + 3, v.moved_from);
    }
    vehicle_sync_moved(id);
    if (v.created)
        game::vehicle_position(id, x, y, z);
    if (vehicle_log_ok(id))
        mc_samp_log("SetVehiclePos id %u (%.2f, %.2f, %.2f)%s", (unsigned)id, x, y, z, v.created ? "" : ": not streamed");
}

void rpc_zangle(RPCParameters *r)  // 160: u16 id, f32 darjah
{
    READ_RPC(r);
    uint16_t id = 0;
    float angle = 0.0f;
    if (!bs.Read(id) || !bs.Read(angle) || !valid_id(id) || !angle_value(angle))
        return;
    // Pemandu lain terima RPC yang sama dan sync dia bawa sudut tu sekejap lagi. Dipakai terus di sini = kenderaan berpusing,
    // dipusing balik oleh paket lamanya, kemudian berpusing sekali lagi (log telefon 24 Dis 2026: kereta terbang UIF, RPC ni 20
    // kali sesaat). Baru dipindah server (mula lumba): paket lamanya memang diabaikan, jadi sudutnya terus dipakai
    const bool driven = !Vehicles[id].moved && driver_sends(id);
    vehicle_sync_moved(id);
    if (Vehicles[id].created && !driven)
        game::vehicle_zangle(id, angle);
    if (vehicle_log_ok(id))
        mc_samp_log("SetVehicleZAngle id %u %.1f%s", (unsigned)id, angle,
                    !Vehicles[id].created ? ": not streamed" : driven ? ": comes with the sync of its driver" : "");
}

void rpc_health(RPCParameters *r)  // 147: u16 id, f32
{
    READ_RPC(r);
    uint16_t id = 0;
    float health = 0.0f;
    if (!bs.Read(id) || !bs.Read(health) || !valid_id(id) || !health_value(health))
        return;
    if (Vehicles[id].created)
        game::vehicle_health(id, health);
    if (vehicle_log_ok(id))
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
    if (ok && train_model(Vehicles[id].model))
    {
        // S8e client R5 CPed::PutIntoVehicle: pemain sendiri masuk bahagian keretapi = kamera belakang keretapi
        game::train_camera(id);
        mc_samp_log("train %u: camera behind the train (GTA would switch to its cinematic train camera)", (unsigned)id);
    }
}

void rpc_remove_from(RPCParameters *r)  // 71: tiada data
{
    (void)r;
    ServerRemoveTime = now_ms();
    ServerRemovePending = true;
    game::remove_from_vehicle();
    mc_samp_log("RemovePlayerFromVehicle");
}

// ---------------------------------------------------------------- S6b pemain lain dalam kenderaan
// Ikut client R5 / client Android lama CRemotePlayer: StoreInCarFullSyncData (ped belum dalam kenderaan = masuk terus,
// kenderaan lain = keluar dulu), StorePassengerFullSyncData (kerusi mesti wujud: fixes.inc FIX_OnPlayerEnterVehicle),
// StoreOnFootFullSyncData (dalam kenderaan + bukan aksi masuk / keluar = keluar terus), EnterVehicle / ExitVehicle
// (RPC 26 / 154 = task GTA dengan animasi). Tambahan di sini: animasi masuk / keluar dibiar habis dulu (tempoh tunggu)
// sebelum sync memaksa ped masuk / keluar terus.
enum RemoteState : uint8_t
{
    OnFootState = 0,
    DriverState,
    PassengerState,
};

struct RemoteCar
{
    uint8_t state = OnFootState;  // sync terakhir: 207 atas kaki, 200 pemandu, 211 penumpang
    uint32_t incar_ms = 0;        // sync 200 terakhir
    uint16_t vehicle = NoVehicle;
    uint8_t seat = 0;
    bool enter_wait = false;      // RPC 26: animasi masuk bermula
    uint16_t enter_vehicle = NoVehicle;
    uint32_t enter_ms = 0;
    uint32_t sat_ms = 0;          // sync kenderaan pertama selepas RPC 26: dia sudah duduk di telefonnya, 0 = belum
    uint16_t next_vehicle = NoVehicle;  // RPC 26 sampai semasa dia masih duduk / sedang turun di sini: dia naik selepas itu
    bool next_passenger = false;
    uint32_t next_ms = 0;
    bool exit_wait = false;       // RPC 154: animasi keluar bermula
    uint32_t exit_ms = 0;
    bool rode = false;            // 200 / 211 sudah sampai sejak kali terakhir dia masuk
    bool has_keys = false;        // kekunci paket terakhir dia (207, 200 atau 211), walaupun kenderaannya belum distrim di sini
    uint16_t keys = 0;
    bool jumped = false;          // dia melompat keluar: diberi sekali (beberapa 207 boleh sampai dalam satu frame)
    uint32_t early_ms = 0;        // dia duduk di sini, tapi 207 dia masih berkata "sedang masuk": sejak bila
    uint32_t incar_count = 0, passenger_count = 0;
    uint16_t trailer = 0;         // S7b: treler dalam sync 200 terakhir (0 = tiada)
    unsigned logs = 0;
    bool put_failed = false;      // log "tak boleh" sekali sahaja sehingga berjaya
    bool train_moving = false;    // S8e: log laju landasan keretapi pemain ni sekali bila mula bergerak
    uint32_t hydra = 0;           // S9i: sudut muncung Hydra terakhir (u32 medan condong, log bila berubah)
    unsigned hydra_logs = 0;
    // GTA letak penumpang di kerusi kosong pertama bila pintu kerusi tu tiada (bas, kerusi 4+ gerabak keretapi 5
    // kerusi): kerusi lain dalam kenderaan ni diterima, tak dipindah setiap paket
    uint16_t any_seat_vehicle = NoVehicle;
    uint16_t seated = NoVehicle;  // ped dia duduk dalam kenderaan ni pada paket lepas
    uint16_t pulled_vehicle = NoVehicle;
    uint32_t pulled_ms = 0;       // ped dia ditarik keluar oleh orang yang merampas kenderaan tu
    uint32_t died_ms = 0;         // RPC 166
};
RemoteCar RemoteCars[MaxPlayers];
constexpr uint32_t EnterWait = 3000;  // ms: animasi masuk (jalan ke pintu + duduk) sebelum sync paksa masuk terus
constexpr uint32_t EnterLate = 400;   // ms: sync kenderaan secepat ni selepas RPC 26 = kedua-duanya lama tertangguh (app di latar)
constexpr uint32_t ExitWait = 2500;   // ms: animasi keluar habis di sini, sync kenderaan pemain tu masih sampai
constexpr uint32_t ExitLate = 400;    // ms: 207 "sudah di luar" secepat ni selepas RPC 154 = kedua-duanya lama tertangguh (app di latar)
constexpr uint32_t EarlySeat = 2500;  // ms: dia duduk di sini lebih awal (di telefon dia pintu dihalang orang)
constexpr uint32_t PulledWait = 1500;  // ms: ditarik keluar di sini, client dia sendiri belum sampai situ
constexpr uint32_t NextEnter = 5000;   // ms: RPC 26 yang sampai semasa dia masih di dalam di sini
constexpr uint8_t SpecialEnterVehicle = 3, SpecialExitVehicle = 4;
// Kekunci bit 15: tiada butang SA-MP yang memakainya. Bila server mengeluarkan seseorang (RemovePlayerFromVehicle) SA-MP tidak memberitahu
// pemain lain: animasi turunnya nampak di skrinnya sahaja, di skrin lain dia duduk 2 saat lagi dan tiba-tiba berdiri di luar. Client kita
// menulis bit ni dalam 200 / 211 selagi animasi tu berjalan. OnPlayerExitVehicle tetap tak dipanggil, macam SA-MP PC
constexpr uint16_t LeavesByOrder = 0x8000;

bool driver_sends(uint16_t vehicle)
{
    const uint32_t now = now_ms();
    for (const RemoteCar &r : RemoteCars)
        if (r.state == DriverState && r.vehicle == vehicle && now - r.incar_ms < DriverFreshMs)
            return true;
    return false;
}

const char *name_of(uint16_t id)
{
    const char *n = player(id).name;
    return n[0] ? n : "?";
}

bool remote_log_ok(RemoteCar &r)
{
    return ++r.logs <= 40 || r.logs % 50 == 0;
}

uint8_t nibble_value(uint8_t v)  // nyawa / perisai sync server: 4 bit, 0xF = 100, lain n * 7
{
    return v == 0xF ? 100 : (uint8_t)(v * 7);
}

bool remote_ok(uint16_t id)  // yang mati: badannya mungkin masih di kerusi, tetapi paket lewatnya tak menggerakkan kenderaan lagi
{
    return id < MaxPlayers && id != settings().my_id && remote_streamed(id) && !remote_dead(id);
}

// R5 StoreInCarFullSyncData / StorePassengerFullSyncData: ped mesti duduk di kerusi sync
// S9k A7 (R5 CRemotePlayer::StateChange): pemain lain dari atas kaki terus jadi pemandu kenderaan yang kita pandu = kita
// dirampas: keluar serta-merta 1 m atas kedudukan sendiri (RemoveFromVehicleAndPutAt) + "Car Jacked!" (R5 game text
// merah 1 s; di sini notis pulau English). Sebelum seat_remote: kerusi pemandu kosong dulu, baru ped dia duduk.
// Dua orang naik ke kerusi yang sama dalam saat yang sama: server tak memberitahu siapa yang menang, dan di setiap telefon orang yang lain
// itu berdiri di luar. Yang nombornya lebih kecil kekal
constexpr uint32_t TogetherMs = 1000;

void carjack_check(uint16_t id, uint16_t vehicle)
{
    game::LocalVehicle lv;
    if (!game::local_vehicle(lv) || !lv.in_vehicle || !lv.driver || lv.id != vehicle)
        return;
    if (settings().my_id < id && InVehicle && CurrentId == vehicle && now_ms() - SatDownTime < TogetherMs)
    {
        mc_samp_log("%s (id %u) and we got in vehicle %u as driver at the same moment: we stay", name_of(id), (unsigned)id, (unsigned)vehicle);
        return;
    }
    const bool out = game::local_jacked();
    mc_samp_log("car jacked by %s (id %u): vehicle %u, %s", name_of(id), (unsigned)id, (unsigned)vehicle,
                out ? "out of the vehicle 1 m above (like SA-MP)" : "already out");
    if (out)
        local_player_notice("err", "Car jacked!");
}

void seat_remote(uint16_t id, RemoteCar &r, uint16_t vehicle, uint8_t seat, uint32_t now)
{
    game::RemoteSeat s;
    r.jumped = false;
    if (!game::remote_seat(id, s))
        return;  // ped tiada (paket lewat selepas StreamOut / skin gagal dimuat)
    if (s.in_vehicle && s.vehicle == vehicle &&
        (s.seat == seat || (seat != 0 && s.seat != 0 && r.any_seat_vehicle == vehicle)))
    {
        r.enter_wait = false;
        r.put_failed = false;
        r.seated = vehicle;
        return;
    }
    if (s.in_vehicle)
    {
        if (s.exiting)
            return;  // animasi keluar (RPC 154) masih jalan: biar habis
        r.seated = NoVehicle;
        // kenderaan / kerusi lain (R5: RemoveFromVehicleAndPutAt, kemudian masuk)
        game::remote_remove_from_vehicle(id);
        if (remote_log_ok(r))
            mc_samp_log("%s (id %u) moved from vehicle %u seat %u to vehicle %u seat %u", name_of(id), (unsigned)id,
                        (unsigned)s.vehicle, (unsigned)s.seat, (unsigned)vehicle, (unsigned)seat);
    }
    else
    {
        // animasi masuk (RPC 26) ke kenderaan ni masih jalan: tunggu sekejap
        if (r.enter_wait && s.entering && s.enter_vehicle == vehicle)
        {
            if (!r.sat_ms)
                r.sat_ms = now ? now : 1;
            if (r.sat_ms - r.enter_ms > EnterLate && now - r.enter_ms < EnterWait && !s.far_away)
                return;
        }
        // animasi keluar (RPC 154) sudah habis di sini tapi client pemain tu belum (sync kenderaan masih sampai)
        if (r.exit_wait && now - r.exit_ms < ExitWait)
            return;
        // GTA tarik dia keluar (kita atau pemain lain merampas kenderaan ni): 200 dia masih sampai selagi client dia belum
        // tarik dia juga. Diletak balik sekarang = dia "melompat" masuk semula sekejap
        if (r.seated == vehicle)
        {
            r.seated = NoVehicle;
            r.pulled_vehicle = vehicle;
            r.pulled_ms = now;
        }
        if (r.pulled_vehicle == vehicle && now - r.pulled_ms < PulledWait)
            return;
        r.pulled_vehicle = NoVehicle;
    }
    const bool ok = game::remote_put_in_vehicle(id, vehicle, seat);
    r.any_seat_vehicle = NoVehicle;
    if (ok && seat != 0 && game::remote_seat(id, s) && s.in_vehicle && s.vehicle == vehicle && s.seat != seat &&
        s.seat != 0)
    {
        r.any_seat_vehicle = vehicle;
        mc_samp_log("%s (id %u): GTA seated them in passenger seat %u of vehicle %u, not seat %u (no door for that "
                    "seat): kept",
                    name_of(id), (unsigned)id, (unsigned)s.seat, (unsigned)vehicle, (unsigned)seat);
    }
    if (ok)
    {
        r.enter_wait = false;
        r.exit_wait = false;
        r.put_failed = false;
        remote_special_reset(id);  // S5b: aksi + animasi atas kaki bermula semula bila keluar nanti
        remote_weapon_reset(id);   // S5c: senjata + bidik atas kaki sama
        if (vehicle_train_part(vehicle) || remote_log_ok(r))  // S8e: keretapi sentiasa dilog (jarang)
        {
            if (seat == 0)
                mc_samp_log("%s (id %u) put in vehicle %u (model %d) as driver (sync 200)", name_of(id), (unsigned)id,
                            (unsigned)vehicle, (int)Vehicles[vehicle].model);
            else
                mc_samp_log("%s (id %u) put in vehicle %u (model %d) as passenger, seat %u (sync 211)", name_of(id),
                            (unsigned)id, (unsigned)vehicle, (int)Vehicles[vehicle].model, (unsigned)seat);
        }
    }
    else if (!r.put_failed)
    {
        r.put_failed = true;
        mc_samp_log("%s (id %u): vehicle %u seat %u not usable here (seat taken / missing), waiting", name_of(id),
                    (unsigned)id, (unsigned)vehicle, (unsigned)seat);
    }
}

// Paketnya berkata dia sedang turun atas arahan server (bit LeavesByOrder): animasi turun yang sama di sini
void leaves_by_order(uint16_t id, RemoteCar &r)
{
    game::RemoteSeat s;
    const uint32_t now = now_ms();
    if ((r.exit_wait && now - r.exit_ms < ExitWait) || !game::remote_seat(id, s) || !s.in_vehicle || s.exiting)
        return;
    game::remote_exit_vehicle(id);
    r.exit_wait = true;
    r.exit_ms = now;
    if (remote_log_ok(r))
        mc_samp_log("%s (id %u) is taken out of vehicle %u by the server: exit animation", name_of(id), (unsigned)id, (unsigned)s.vehicle);
}

// 200 server -> client: [u16 pemain][u16 kenderaan][u16 lr][u16 ud][u16 kekunci][quaternion mampat w x y z]
// [vec3 kedudukan][vektor mampat laju][u16 nyawa kenderaan][u8 nyawa << 4 | perisai][u8 senjata | kekunci tambahan
// << 6][bit siren][bit gear][bit ada + u32 condong / laju keretapi / Hydra][bit ada + u16 treler] (open.mp
// PlayerVehicleSync::write, client lama Packet_VehicleSync)
void packet_incar(Packet *p)
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0;
    uint16_t id = 0, vehicle = 0;
    bs.Read(packet);
    if (!bs.Read(id) || !bs.Read(vehicle))
        return;
    game::InCar d;
    bs.Read(d.lr);
    bs.Read(d.ud);
    bs.Read(d.keys);
    bs.ReadNormQuat(d.qw, d.qx, d.qy, d.qz);
    bs.Read(d.x);
    bs.Read(d.y);
    bs.Read(d.z);
    bs.ReadVector(d.vx, d.vy, d.vz);
    uint16_t car_health = 0;
    bs.Read(car_health);
    d.car_health = (float)car_health;
    uint8_t hp = 0;
    bs.Read(hp);
    d.health = nibble_value(hp >> 4);
    d.armour = nibble_value(hp & 0x0F);
    bs.Read(d.weapon);
    bool flag = false;
    bs.Read(flag);
    d.siren = flag ? 1 : 0;
    flag = false;
    bs.Read(flag);
    d.landing_gear = flag ? 1 : 0;
    flag = false;
    if (bs.Read(flag) && flag)
    {
        uint32_t raw = 0;  // condong motosikal / laju keretapi (f32) atau sudut Hydra (u32), bait sama
        bs.Read(raw);
        memcpy(&d.lean, &raw, sizeof(d.lean));
    }
    if (!std::isfinite(d.lean) || std::fabs(d.lean) > 1000000.0f)
        d.lean = 0.0f;  // client lama: bit Hydra boleh nampak NaN sebagai float
    uint16_t trailer = 0;  // S7b: bit ada + u16 treler (server hantar bila dia kenal treler tu)
    flag = false;
    if (bs.Read(flag) && flag)
        bs.Read(trailer);
    // Dia meletup bersama keretanya, dan paket terakhirnya tiba selepas berita matinya
    if (id < MaxPlayers && remote_dead(id) && now_ms() - RemoteCars[id].died_ms < 1000 && valid_id(vehicle) && Vehicles[vehicle].created && d.car_health <= 0.0f)
        game::vehicle_health(vehicle, 0.0f);
    if (!remote_ok(id) || !valid_id(vehicle) || !finite3(d.x, d.y, d.z) || !finite3(d.vx, d.vy, d.vz) ||
        !std::isfinite(d.qw) || !finite3(d.qx, d.qy, d.qz) || std::fabs(d.x) > 20000.0f || std::fabs(d.y) > 20000.0f ||
        std::fabs(d.z) > 20000.0f)
        return;  // client lama MC_QuatOk / MC_PosOk / MC_VelOk: data rosak dibuang
    speed_value(d.vx, d.vy, d.vz);
    const bool leaves = (d.keys & LeavesByOrder) != 0;
    d.keys &= (uint16_t)~LeavesByOrder;
    RemoteCar &r = RemoteCars[id];
    const uint16_t keys_before = r.has_keys ? r.keys : d.keys;
    r.keys = d.keys;
    r.has_keys = true;
    r.incar_ms = now_ms();
    const bool fresh = r.state != DriverState || r.vehicle != vehicle;
    const bool from_foot = r.state == OnFootState;  // S9k A7: R5 StateChange ONFOOT -> DRIVER
    r.state = DriverState;
    r.rode = true;
    r.vehicle = vehicle;
    r.seat = 0;
    r.trailer = trailer;
    remote_health_sync(id, d.health, d.armour);  // nametag
    remote_synced(id, d.vx != 0.0f || d.vy != 0.0f || d.vz != 0.0f);
    if (++r.incar_count == 1 || fresh)
    {
        r.train_moving = false;
        if (remote_log_ok(r))
            mc_samp_log("in-car sync from %s (id %u): vehicle %u at (%.2f, %.2f, %.2f), speed %.1f km/h, health %.0f",
                        name_of(id), (unsigned)id, (unsigned)vehicle, d.x, d.y, d.z,
                        std::sqrt(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) * 180.0f, d.car_health);
    }
    // S8e: medan "train speed" = laju landasan keretapi (lokomotif / trem pemain tu; client R5 UpdateTrain)
    const int32_t model = Vehicles[vehicle].model;
    if ((locomotive_model(model) || model == 449) && !r.train_moving && std::fabs(d.lean) > 0.001f)
    {
        r.train_moving = true;  // sekali setiap kali mula pandu keretapi ni: tak ikut had log pemain
        mc_samp_log("in-car sync from %s (id %u): train %u moving, train speed %.3f", name_of(id), (unsigned)id,
                    (unsigned)vehicle, d.lean);
    }
    // S9i: Hydra = medan sama ialah u32 sudut muncung (16 bit bawah sekarang, 16 bit atas sebelum; R5 + client lama
    // GetHydraThrusters / SetHydraThrusters), jambatan pusing muncung Hydra pemain tu
    if (model == 520)
    {
        uint32_t raw = 0;
        memcpy(&raw, &d.lean, sizeof(raw));
        if (raw != r.hydra && (++r.hydra_logs <= 20 || r.hydra_logs % 100 == 0))
            mc_samp_log("Hydra nozzles of %s (id %u): vehicle %u angle %u (previous %u, 5000 = straight down)",
                        name_of(id), (unsigned)id, (unsigned)vehicle, (unsigned)(raw & 0xFFFF), (unsigned)(raw >> 16));
        r.hydra = raw;
    }
    if (!Vehicles[vehicle].created)
        return;  // kenderaan belum StreamIn di sini
    if (from_foot)
        carjack_check(id, vehicle);  // S9k A7
    seat_remote(id, r, vehicle, 0, now_ms());
    if (leaves)
        leaves_by_order(id, r);
    if (!vehicle_sync_outdated(vehicle, d.x, d.y, d.z))
        game::remote_incar(id, vehicle, d);
    remote_weapon_driver(id, d.weapon & 0x3F, d.keys);  // S9d: senjata pemandu + drive-by (LOOK_LEFT / RIGHT + FIRE)
    remote_vehicle_weapons(id, vehicle, Vehicles[vehicle].model, d.keys, keys_before);  // S9g: senjata kenderaan udara
    vehicle_sync_remote_trailer(id, vehicle, trailer);  // S7b: sambung / lepas treler ikut sync
}

// Kerusi penumpang: yang mengalah beralih ke kerusi kosong, atau turun
void share_seat(uint16_t id, uint16_t vehicle, uint8_t seat)
{
    constexpr uint32_t Sure = 500, Gap = 1500, Leaving = 4000;  // ms: dia memang duduk di situ, bukan paket lewat; jarak dua paketnya; kita turun
    static uint16_t With = MaxPlayers;
    static uint32_t Since, Last, GoneAt;
    if (!InVehicle || CurrentDriver || CurrentId != vehicle || CurrentSeat != seat || settings().my_id < id)
        return;
    const uint32_t now = now_ms();
    if (GoneAt && now - GoneAt < Leaving)
        return;
    if (With != id || now - Last > Gap)
    {
        With = id;
        Since = now;
    }
    Last = now;
    if (now - Since < Sure)
        return;
    With = MaxPlayers;
    game::LocalVehicle at;
    for (uint8_t other = 1; other <= 7; ++other)
        if (other != seat && game::put_in_vehicle(vehicle, other) && game::local_vehicle(at) && at.in_vehicle && at.seat != seat)
        {
            mc_samp_log("%s (id %u) sits in our seat %u of vehicle %u too: we move to seat %u", name_of(id), (unsigned)id, (unsigned)seat, (unsigned)vehicle, (unsigned)at.seat);
            return;
        }
    GoneAt = now;
    game::remove_from_vehicle();
    mc_samp_log("%s (id %u) sits in our seat %u of vehicle %u too and it is full: we get out", name_of(id), (unsigned)id, (unsigned)seat, (unsigned)vehicle);
}

// 211 server -> client: [u16 pemain][u16 kenderaan][u8 kerusi 6 bit | drive-by bit 6 | bergari bit 7][u8 senjata |
// kekunci tambahan << 6][u8 nyawa][u8 perisai][u16 lr][u16 ud][u16 kekunci][vec3] (open.mp PlayerPassengerSync::write,
// client lama PASSENGER_SYNC_DATA)
void packet_passenger(Packet *p)
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0, flags = 0;
    uint16_t id = 0, vehicle = 0;
    game::Passenger d;
    bs.Read(packet);
    if (!bs.Read(id) || !bs.Read(vehicle) || !bs.Read(flags) || !bs.Read(d.weapon) || !bs.Read(d.health) ||
        !bs.Read(d.armour) || !bs.Read(d.lr) || !bs.Read(d.ud) || !bs.Read(d.keys) || !bs.Read(d.x) ||
        !bs.Read(d.y) || !bs.Read(d.z))
        return;
    const uint8_t seat = flags & 0x3F;  // bit 6 drive-by = S8d, bit 7 bergari = S8b (di bawah)
    if (!remote_ok(id) || !valid_id(vehicle) || seat == 0 || seat > 7 || !world_position(d.x, d.y, d.z))
        return;
    const bool leaves = (d.keys & LeavesByOrder) != 0;
    d.keys &= (uint16_t)~LeavesByOrder;
    RemoteCar &r = RemoteCars[id];
    const bool fresh = r.state != PassengerState || r.vehicle != vehicle || r.seat != seat;
    r.keys = d.keys;
    r.has_keys = true;
    r.state = PassengerState;
    r.rode = true;
    r.vehicle = vehicle;
    r.seat = seat;
    r.trailer = 0;
    remote_health_sync(id, d.health, d.armour);
    remote_synced(id, false);
    remote_special_passenger(id, (flags & 0x80) != 0);  // S8b: pose gari ikut bit 7 (client lama 19 Nov)
    // S8d: senjata penumpang + drive-by (bit 6, bukan bergari; client lama 22 Okt) ke titik aim 203, FIRE = kesan
    remote_weapon_passenger(id, d.weapon & 0x3F, (flags & 0x40) != 0 && (flags & 0x80) == 0, (d.keys & 4) != 0);
    if (++r.passenger_count == 1 || fresh)
    {
        if (remote_log_ok(r))
            mc_samp_log("passenger sync from %s (id %u): vehicle %u seat %u", name_of(id), (unsigned)id,
                        (unsigned)vehicle, (unsigned)seat);
    }
    if (!Vehicles[vehicle].created)
        return;
    share_seat(id, vehicle, seat);
    seat_remote(id, r, vehicle, seat, now_ms());
    if (leaves)
        leaves_by_order(id, r);
    game::remote_passenger(id, d);
}

void start_enter(uint16_t player_id, RemoteCar &c, uint16_t id, bool passenger)
{
    c.next_vehicle = NoVehicle;
    const bool ok = game::remote_enter_vehicle(player_id, id, passenger);
    if (ok)
    {
        // Jambatan lepaskan senjatanya supaya dia boleh naik. Sync seterusnya beri semula: tanpa ni dia yang memegang SMG tak pernah
        // nampak menembak lagi, dari kereta atau selepas turun
        remote_weapon_reset(player_id);
        c.enter_wait = true;
        c.rode = false;
        c.enter_vehicle = id;
        c.enter_ms = now_ms();
        c.sat_ms = 0;
    }
    if (remote_log_ok(c))
        mc_samp_log("%s (id %u) enters vehicle %u (model %d) as %s: %s", name_of(player_id), (unsigned)player_id,
                    (unsigned)id, (int)Vehicles[id].model, passenger ? "passenger" : "driver",
                    ok ? "enter animation" : "not possible here");
}

// 26 server -> client: pemain lain mula naik (u16 pemain, u16 kenderaan, u8 penumpang). R5 CRemotePlayer::EnterVehicle:
// ped atas kaki = task masuk GTA (jalan ke pintu, buka, duduk)
void rpc_enter(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t player_id = 0, id = 0;
    uint8_t passenger = 0;
    if (!bs.Read(player_id) || !bs.Read(id) || !bs.Read(passenger))
        return;
    if (!remote_ok(player_id) || !valid_id(id))
        return;
    RemoteCar &c = RemoteCars[player_id];
    if (!Vehicles[id].created)
    {
        if (remote_log_ok(c))
            mc_samp_log("%s (id %u) enters vehicle %u: vehicle not streamed", name_of(player_id),
                        (unsigned)player_id, (unsigned)id);
        return;
    }
    game::RemoteSeat s;
    if (game::remote_seat(player_id, s) && s.in_vehicle)
    {
        c.next_vehicle = id;
        c.next_passenger = passenger != 0;
        c.next_ms = now_ms();
        if (remote_log_ok(c))
            mc_samp_log("%s (id %u) enters vehicle %u: still in vehicle %u here", name_of(player_id),
                        (unsigned)player_id, (unsigned)id, (unsigned)s.vehicle);
        return;
    }
    start_enter(player_id, c, id, passenger != 0);
}

// Dia sudah di luar di sini, dan paketnya berkata dia sedang naik: RPC 26 yang sampai terlalu awal dipakai sekarang
void enter_after_leaving(uint16_t id, RemoteCar &r, const OnFoot &d)
{
    if (r.next_vehicle == NoVehicle || d.special_action != SpecialEnterVehicle)
        return;
    if (now_ms() - r.next_ms < NextEnter && Vehicles[r.next_vehicle].created)
        start_enter(id, r, r.next_vehicle, r.next_passenger);
    r.next_vehicle = NoVehicle;
}

// 154 server -> client: u16 pemain, u16 kenderaan. R5 CRemotePlayer::ExitVehicle: ped dalam kenderaan = task keluar
void rpc_exit(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t player_id = 0, id = 0;
    if (!bs.Read(player_id) || !bs.Read(id))
        return;
    if (!remote_ok(player_id))
        return;
    RemoteCar &c = RemoteCars[player_id];
    game::RemoteSeat s;
    if (!game::remote_seat(player_id, s) || !s.in_vehicle)
    {
        if (remote_log_ok(c))
            mc_samp_log("%s (id %u) exits vehicle %u: not in a vehicle here", name_of(player_id), (unsigned)player_id,
                        (unsigned)id);
        return;
    }
    // Dari kenderaan yang laju dia melompat serta-merta. Animasi turun biasa menunggu kenderaan itu perlahan dahulu
    c.jumped = game::remote_jump_out(player_id, true);
    if (!c.jumped)
        game::remote_exit_vehicle(player_id);
    c.exit_wait = true;
    c.exit_ms = now_ms();
    if (remote_log_ok(c))
        mc_samp_log("%s (id %u) exits vehicle %u: %s", name_of(player_id), (unsigned)player_id, (unsigned)s.vehicle,
                    c.jumped ? "jumps out while it moves" : "exit animation");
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

bool rc_model(int32_t m)  // client lama CVehicle::IsRCVehicle
{
    return m == 441 || m == 464 || m == 465 || m == 501 || m == 564 || m == 594;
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

// [u16 lr][u16 ud][u16 kekunci] dalam paket 200 / 211: perlu dihantar terus, bukan tunggu kadar (sync_rate.h)
bool controls_changed(const uint8_t *data, const uint8_t *last)
{
    uint16_t a[3], b[3];
    memcpy(a, last, sizeof(a));
    memcpy(b, data, sizeof(b));
    return a[2] != b[2] || stick_jumped(a[0], a[1], b[0], b[1]);
}

// 200: [u16 kenderaan][u16 lr][u16 ud][u16 kekunci][f32 w x y z][vec3 kedudukan][vec3 laju][f32 nyawa kenderaan]
// [u8 nyawa][u8 perisai][u8 senjata | kekunci tambahan << 6][u8 siren][u8 gear][u16 treler][f32 laju keretapi /
// condong motosikal / u32 tujahan Hydra] (client lama INCAR_SYNC_DATA, 63 bait)
void send_incar(uint32_t now, uint16_t id, bool stopped = false)
{
    game::InCar d;
    if (!game::local_incar(d) || !finite3(d.x, d.y, d.z) || !finite3(d.vx, d.vy, d.vz) ||
        !std::isfinite(d.qw) || !finite3(d.qx, d.qy, d.qz) || !std::isfinite(d.car_health))
        return;  // client lama: jangan hantar NaN
    keys_fill(d.keys, d.weapon);  // panel kekunci S5b
    d.keys = (uint16_t)((d.keys & ~LeavesByOrder) | (OrderedOut ? LeavesByOrder : 0));
    if (!std::isfinite(d.lean))
        d.lean = 0.0f;
    if (stopped)
    {
        d.lr = d.ud = d.keys = 0;
        d.weapon &= 0x3F;
        d.vx = d.vy = d.vz = 0.0f;
        if (train_model(Vehicles[id].model))
            d.lean = 0.0f;  // laju landasan
        HasInCar = false;   // dihantar walaupun belum masanya
    }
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
    const uint16_t trailer = vehicle_sync_local_trailer(id);  // S7b: 0 = tiada (open.mp lepas treler di server)
    bs.Write(trailer);
    bs.Write(d.lean);
    const uint8_t *data = bs.GetData() + 1;
    const bool keys_changed = !HasInCar || controls_changed(data + 2, LastInCar + 2);
    if (!keys_changed && !InCarClock.due(now))
        return;
    const bool changed = !HasInCar || memcmp(data, LastInCar, sizeof(LastInCar)) != 0;
    if (!changed && !InCarRepeat.wanted() && now - LastInCarTime < KeepAlive)
        return;
    InCarRepeat.sent(changed);
    // saluran 1 macam 207, 211 dan 203 (SA-MP PC): satu turutan, jadi 200 lama yang sampai lewat selepas 207 pertama dibuang;
    // dulu saluran lain = server nampak kita masuk semula ke kenderaan sekejap
    send_packet(bs, UNRELIABLE_SEQUENCED, 1);
    memcpy(LastInCar, data, sizeof(LastInCar));
    HasInCar = true;
    LastInCarTime = now;
    InCarClock.sent(now, send_rate(settings().incar_rate));
    if (!TrainMovingLogged && std::fabs(d.lean) > 0.001f &&
        (locomotive_model(Vehicles[id].model) || Vehicles[id].model == 449))
    {
        TrainMovingLogged = true;  // S8e: laju landasan (CTrain::LinearSpeed) dalam medan "train speed"
        mc_samp_log("train %u moving: train speed %.3f sent in the in-car sync (packet 200)", (unsigned)id, d.lean);
    }
    if (trailer)
        vehicle_sync_send_trailer(id, trailer);  // S7b: sync 210 selepas 200 (client lama SendTrailerData)
    if (++InCarSent == 1 || InCarSent % 500 == 0)
        mc_samp_log("in-car sync sent (packet 200): vehicle %u at (%.2f, %.2f, %.2f), speed %.1f km/h, health %.0f",
                    (unsigned)id, d.x, d.y, d.z, std::sqrt(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz) * 180.0f,
                    d.car_health);
}

// 211: [u16 kenderaan][u8 kerusi 6 bit | drive-by bit 6 | bergari bit 7][u8 senjata | kekunci tambahan << 6][u8 nyawa]
// [u8 perisai][u16 lr][u16 ud][u16 kekunci][vec3] (client lama PASSENGER_SYNC_DATA, 24 bait)
bool LastCuffedBit = false;  // S8b: log bila bit 7 berubah

// S8d drive-by penumpang pemain sendiri: H = mula / henti. SA-MP PC (samp.dll 0.3.7-R5 CPed::EnablePassengerDrivebyMode): semua
// senjata yang task GTA boleh tembak (pistol, senapang patah, SMG, senapang, minigun), payung terjun di tangan = tangan kosong, dan
// berhenti sendiri bila tangan kosong atau peluru habis. Bergari = tiada. Bit 6 sync 211 ikut task GTA sebenar
unsigned DriveByPresses = 0;
bool DriveByOn = false;
bool DriveByLeft = false;    // task drive-by pernah bermula dan mod bidiknya belum ditamatkan
unsigned DriveByStarts = 0;  // task itu bermula pada bingkai berikutnya
bool LastDriveByBit = false;

bool driveby_update(uint8_t weapon, bool pressed)
{
    bool on = game::local_driveby();
    const bool cuffed = special_local_cuffed(), armed = weapon != 0 && game::local_driveby_armed();
    if (on && (!armed || cuffed))
    {
        game::local_driveby_stop();
        mc_samp_log("drive-by off (%s)", cuffed ? "cuffed" : "no weapon or no ammo");
        on = false;
    }
    else if (on && pressed)
    {
        game::local_driveby_stop();
        mc_samp_log("drive-by off (H)");
        on = false;
    }
    else if (pressed)
    {
        if (cuffed)
            mc_samp_log("H: no drive-by while cuffed");
        else if (weapon == 46)
            game::armed_weapon(0);
        else if (!armed)
            mc_samp_log("H: drive-by needs a gun with ammo (weapon %u)", (unsigned)weapon);
        else if (game::local_driveby_start())
        {
            DriveByLeft = true;
            ++DriveByStarts;
            mc_samp_log("drive-by on (H, weapon %u)", (unsigned)weapon);
        }
        else
            mc_samp_log("H: drive-by not possible from this seat");
    }
    return on;
}

void send_passenger(uint32_t now, uint16_t id, uint8_t seat)
{
    game::Passenger d;
    if (!game::local_passenger(d) || !finite3(d.x, d.y, d.z))
        return;
    keys_fill(d.keys, d.weapon);
    d.keys = (uint16_t)((d.keys & ~LeavesByOrder) | (OrderedOut ? LeavesByOrder : 0));
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_PASSENGER_SYNC);
    bs.Write(id);
    const bool cuffed = special_local_cuffed();
    if (cuffed != LastCuffedBit)
    {
        mc_samp_log("passenger sync: cuffed bit %s (packet 211 bit 7)", cuffed ? "on" : "off");
        LastCuffedBit = cuffed;
    }
    const bool driveby = DriveByOn;
    if (driveby != LastDriveByBit)
    {
        mc_samp_log("passenger sync: drive-by bit %s (packet 211 bit 6)", driveby ? "on" : "off");
        LastDriveByBit = driveby;
    }
    // S8b: bit 7 bergari (client lama 19 Nov); S8d: bit 6 drive-by (client lama 22 Okt)
    bs.Write((uint8_t)((seat & 0x3F) | (driveby ? 0x40 : 0) | (cuffed ? 0x80 : 0)));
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
    const bool keys_changed = !HasPassenger || controls_changed(data + 6, LastPassenger + 6);
    if (!keys_changed && !PassengerClock.due(now))
        return;
    const bool changed = !HasPassenger || memcmp(data, LastPassenger, sizeof(LastPassenger)) != 0;
    if (!changed && !PassengerRepeat.wanted() && now - LastPassengerTime < KeepAlive)
        return;
    PassengerRepeat.sent(changed);
    send_packet(bs, UNRELIABLE_SEQUENCED, 1);
    memcpy(LastPassenger, data, sizeof(LastPassenger));
    HasPassenger = true;
    LastPassengerTime = now;
    PassengerClock.sent(now, send_rate(settings().incar_rate));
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
    WasEntering = WasExiting = OrderedOut = false;
    ServerRemovePending = false;
    HasInCar = HasPassenger = false;
    LastInCarTime = LastPassengerTime = 0;
    InCarClock.reset();
    PassengerClock.reset();
    InCarRepeat.reset();
    PassengerRepeat.reset();
    TrainCameraTime = 0;
    CurrentTrain = TrainMovingLogged = false;
}
}  // namespace

void vehicles_local_enter_notify(uint16_t id, bool passenger)
{
    send_enter(id, passenger);
    if (vehicle_created(id) && train_model(Vehicles[id].model))
    {
        // S8e client R5 CLocalPlayer::EnterVehicle: bahagian keretapi = kamera belakang keretapi (POINT_CAMERA_AT_CAR mod
        // 3 potong), dipulih 5 s kemudian kalau naik gagal (vehicles_local_process)
        game::train_camera(id);
        TrainCameraTime = now_ms() | 1u;
        mc_samp_log("train %u: camera behind the train while entering (GTA would switch to its cinematic train camera)",
                    (unsigned)id);
    }
}

bool vehicle_train_part(uint16_t id)
{
    return valid_id(id) && Vehicles[id].streamed && train_model(Vehicles[id].model);
}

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
    StreamLogs = 0;
    for (RemoteCar &r : RemoteCars)
        r = RemoteCar();
}

bool vehicle_log_ok(uint16_t id)
{
    if (!valid_id(id))
        return true;
    const unsigned n = ++Vehicles[id].logs;
    return n <= 20 || n % 50 == 0;
}

bool vehicle_sync_outdated(uint16_t id, float x, float y, float z)
{
    if (!valid_id(id) || !Vehicles[id].moved)
        return false;
    Vehicle &v = Vehicles[id];
    if (now_ms() - v.moved_at < MovedWait && distance(v.moved_from, x, y, z) < distance(v.moved_to, x, y, z))
    {
        const float at[3] = {x, y, z};
        std::copy(at, at + 3, v.moved_from);  // dia masih memandu di tempat lama
        return true;
    }
    v.moved = false;
    return false;
}

bool vehicle_streamed(uint16_t id)
{
    return valid_id(id) && Vehicles[id].streamed;
}

bool vehicle_created(uint16_t id)
{
    return valid_id(id) && Vehicles[id].created;
}

int vehicles_count(int &models)
{
    bool seen[212] = {};
    int n = 0;
    models = 0;
    for (const Vehicle &v : Vehicles)
    {
        if (!v.created)
            continue;
        ++n;
        const unsigned kind = (unsigned)v.model - 400;
        if (kind < sizeof(seen) && !seen[kind])
        {
            seen[kind] = true;
            ++models;
        }
    }
    return n;
}

uint32_t vehicles_local_send_rate()
{
    return send_rate(settings().incar_rate);
}

uint16_t vehicles_local_driven()
{
    return InVehicle && CurrentDriver && vehicle_created(CurrentId) && !game::ped_dead() ? CurrentId : NoVehicle;
}

int32_t vehicle_model(uint16_t id)
{
    return valid_id(id) ? Vehicles[id].model : 0;
}

void vehicle_stream_position(uint16_t id, float pos[3])
{
    const Vehicle v = valid_id(id) ? Vehicles[id] : Vehicle();
    pos[0] = v.x;
    pos[1] = v.y;
    pos[2] = v.z;
}

uint8_t vehicles_local_passenger_seat(uint16_t vehicle)
{
    return InVehicle && !CurrentDriver && CurrentId == vehicle && vehicle != NoVehicle ? CurrentSeat : 0;
}

uint8_t vehicles_remote_passenger_seat(uint16_t vehicle)
{
    uint8_t lowest = 0;
    for (uint16_t i = 0; i < MaxPlayers; ++i)
    {
        const RemoteCar &r = RemoteCars[i];
        if (r.state == PassengerState && r.vehicle == vehicle && remote_ok(i) && (!lowest || r.seat < lowest))
            lowest = r.seat;
    }
    return lowest;
}

bool vehicles_remote_drives(uint16_t player_id, uint16_t vehicle)
{
    return player_id < MaxPlayers && RemoteCars[player_id].state == DriverState && RemoteCars[player_id].vehicle == vehicle;
}

uint16_t vehicles_remote_trailer(uint16_t player_id, uint16_t &cab)
{
    cab = NoVehicle;
    if (player_id >= MaxPlayers || RemoteCars[player_id].state != DriverState)
        return 0;
    cab = RemoteCars[player_id].vehicle;
    return RemoteCars[player_id].trailer;
}

void vehicle_remove_wreck(uint16_t id)
{
    if (!vehicle_created(id))
        return;
    // R5 CVehiclePool::Process: Delete(id) 15 s selepas musnah. Server kekal anggap dalam strim; respawn nanti =
    // StreamOut (diabaikan, slot kosong) + StreamIn baru.
    destroy(id);
    mc_samp_log("vehicle %u wreck removed (15 s after it was destroyed)", (unsigned)id);
}

bool vehicles_packet(Packet *p)
{
    if (!p || !p->length)
        return false;
    switch (p->data[0])
    {
    case ID_VEHICLE_SYNC:
        packet_incar(p);
        return true;
    case ID_PASSENGER_SYNC:
        packet_passenger(p);
        return true;
    default:
        return vehicle_sync_packet(p);  // S7b: 209 + 210
    }
}

void vehicles_remote_onfoot(uint16_t id, const OnFoot &d)
{
    if (id >= MaxPlayers)
        return;
    RemoteCar &r = RemoteCars[id];
    r.keys = d.keys;
    r.has_keys = true;
    r.state = OnFootState;
    r.vehicle = r.seated = r.pulled_vehicle = NoVehicle;
    r.seat = 0;
    game::RemoteSeat s;
    if (!game::remote_seat(id, s) || !s.in_vehicle)
    {
        r.early_ms = 0;
        enter_after_leaving(id, r, d);
        return;
    }
    const uint32_t now = now_ms();
    // R5: sedang masuk / keluar kenderaan (aksi khas) = ped kekal. Aksi 3 selepas dia sudah menunggang = ghost mode open.mp
    // (server tulis aksi tu dalam setiap 207 dia): dia sudah keluar
    if (d.special_action == SpecialEnterVehicle && !r.rode)
    {
        if (!r.early_ms)
            r.early_ms = now ? now : 1;
        if (now - r.early_ms < EarlySeat)
            return;
        // Dia masih berjalan ke pintu di telefon dia (orang lain berdiri di situ): dia belum masuk, jadi dia tak duduk di sini
    }
    r.early_ms = 0;
    if (d.special_action == SpecialExitVehicle)
    {
        // Dia sudah di luar walaupun kenderaan masih laju = dia melompat. Task GTA ped kita tunggu kenderaan perlahan dulu
        if (!r.jumped && game::remote_jump_out(id))
        {
            r.jumped = r.exit_wait = true;
            r.exit_ms = now;
            if (remote_log_ok(r))
                mc_samp_log("%s (id %u) jumps out of vehicle %u while it moves", name_of(id), (unsigned)id,
                            (unsigned)s.vehicle);
        }
        return;
    }
    // animasi keluar RPC 154 di sini dibiar habis, tapi ada had: GTA boleh tunggu pintu / kenderaan perlahan selama-lamanya. Turun
    // dari kenderaan makan masa sesaat lebih di telefon dia juga, jadi kalau 207 pertamanya sampai serentak, dia sudah lama di luar
    // (yang melompat sudah di luar dalam 0.1 s)
    if (s.exiting && r.exit_wait && now - r.exit_ms < ExitWait && (r.jumped || now - r.exit_ms > ExitLate))
        return;
    game::remote_remove_from_vehicle(id, &d);
    r.exit_wait = false;
    r.enter_wait = false;
    if (remote_log_ok(r))
        mc_samp_log("%s (id %u) on foot again (sync 207): out of vehicle %u", name_of(id), (unsigned)id,
                    (unsigned)s.vehicle);
    enter_after_leaving(id, r, d);
}

bool vehicles_remote_in_vehicle(uint16_t id)
{
    return id < MaxPlayers && RemoteCars[id].state != OnFootState;
}

void vehicles_remote_seat_due(uint16_t id)
{
    RemoteCar &r = RemoteCars[id];
    const uint32_t now = now_ms();
    if (r.enter_wait && r.sat_ms && r.state != OnFootState && !r.put_failed && now - r.enter_ms >= EnterWait)
        seat_remote(id, r, r.vehicle, r.seat, now);
}

void vehicles_remote_reset(uint16_t id)
{
    if (id < MaxPlayers)
        RemoteCars[id] = RemoteCar();
}

void vehicles_remote_died(uint16_t id)
{
    vehicles_remote_reset(id);
    if (id < MaxPlayers)
        RemoteCars[id].died_ms = now_ms();
}

bool vehicles_local_driveby()
{
    return DriveByOn;
}

bool vehicles_local_driver()
{
    return InVehicle && CurrentDriver && CurrentId != NoVehicle;
}

void vehicles_local_last_sync(uint32_t now)
{
    if (!InVehicle || !CurrentDriver || CurrentId == NoVehicle || !vehicle_streamed(CurrentId))
        return;
    HasInCar = false;  // dihantar walaupun sama / belum sampai kadar
    send_incar(now, CurrentId);
    mc_samp_log("last in-car sync of vehicle %u before death (like SA-MP PC)", (unsigned)CurrentId);
}

bool vehicles_local_app_left(uint32_t now)
{
    if (!InVehicle)
        return false;
    if (CurrentId == NoVehicle || !vehicle_streamed(CurrentId))
        return true;
    if (CurrentDriver)
        send_incar(now, CurrentId, true);
    else
    {
        HasPassenger = false;  // dihantar walaupun sama / belum masanya
        send_passenger(now, CurrentId, CurrentSeat);
    }
    return true;
}

static bool local_vehicle_frame(uint32_t now)
{
    // S8d: tekanan H sejak bingkai lepas (dipakai hanya bila penumpang; tekanan atas kaki / pemandu dibuang)
    const unsigned h = key_presses("h");
    const bool h_pressed = h != DriveByPresses;
    DriveByPresses = h;
    DriveByOn = false;
    game::LocalVehicle v;
    if (!game::local_vehicle(v))
        return false;
    // masuk: task masuk kenderaan baru bermula (butang kereta GTA) = RPC 26 (client lama MaybeSendEnterVehicle).
    // PutPlayerInVehicle masuk terus tanpa task = tiada RPC 26, macam SA-MP PC.
    // Dalam perjalanan ke kerusi penumpang dia menekan butang memandu (atau sebaliknya): perintah baru, macam SA-MP PC
    if (v.entering && (!WasEntering || v.enter_id != EnterId || v.enter_passenger != EnterPassenger) && vehicle_streamed(v.enter_id))
        vehicles_local_enter_notify(v.enter_id, v.enter_passenger);
    WasEntering = v.entering;
    EnterId = v.entering ? v.enter_id : NoVehicle;
    EnterPassenger = v.enter_passenger;
    // keluar: task keluar bermula = RPC 154 (client lama MaybeSendExitVehicle); keluar sebab RemovePlayerFromVehicle
    // tiada RPC 154 (SA-MP PC hantar dari butang keluar pemain sahaja)
    if (v.exiting && !WasExiting && v.in_vehicle && vehicle_streamed(v.id))
    {
        if (vehicle_train_part(v.id))
        {
            // S8e client R5 hook task keluar: bahagian keretapi = lompat keluar 2.5 m (WarpFromVehicle), tiada RPC 154.
            // Server nampak keluar dari sync atas kaki (OnPlayerStateChange, tiada OnPlayerExitVehicle macam SA-MP).
            const bool warped = game::local_train_exit();
            mc_samp_log("exit train %u: %s (no RPC 154, like SA-MP)", (unsigned)v.id,
                        warped ? "jumped out 2.5 m beside it" : "already out");
        }
        else if (rc_model(Vehicles[v.id].model))
            mc_samp_log("exit RC vehicle %u: no RPC 154 (like SA-MP PC)", (unsigned)v.id);
        else if (ServerRemovePending && now - ServerRemoveTime < 3000)
        {
            OrderedOut = true;
            mc_samp_log("exit vehicle %u by RemovePlayerFromVehicle: no RPC 154 (like SA-MP PC)", (unsigned)v.id);
        }
        else
            send_exit(v.id);
        ServerRemovePending = false;
    }
    WasExiting = v.exiting;
    OrderedOut = OrderedOut && v.exiting && v.in_vehicle;
    if (!v.in_vehicle)
    {
        if (InVehicle)
        {
            mc_samp_log("on foot again (left vehicle %u)", (unsigned)CurrentId);
            if (CurrentTrain)
            {
                // S8e fixes.inc FIX_TrainExit / client lama 22 Okt: kamera keretapi dipulih ke belakang pemain sekali
                TrainCameraTime = 0;
                game::camera_behind();
                mc_samp_log("left train %u: camera behind the player again", (unsigned)CurrentId);
            }
            InVehicle = false;
            CurrentId = NoVehicle;
            CurrentTrain = false;
            HasInCar = HasPassenger = false;
        }
        // S8e client R5: kamera keretapi dipulih kalau 5 s selepas mula naik masih tak dalam kenderaan (naik gagal)
        if (TrainCameraTime && now - TrainCameraTime > 5000 && !v.entering)
        {
            TrainCameraTime = 0;
            game::camera_behind();
            mc_samp_log("train camera restored: still not in the train 5 s after entering began");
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
        // S8e: dari keretapi terus ke kenderaan lain (PutPlayerInVehicle) = kamera biasa semula
        const bool train = vehicle_train_part(v.id);
        if (CurrentTrain && !train)
        {
            game::camera_behind();
            mc_samp_log("left train %u for vehicle %u: camera behind the player again", (unsigned)CurrentId,
                        (unsigned)v.id);
        }
        if (train)
            TrainCameraTime = 0;  // dalam keretapi: kamera keretapi kekal, dipulih bila keluar
        CurrentTrain = train;
        TrainMovingLogged = false;
        InVehicle = true;
        CurrentId = v.id;
        CurrentSeat = v.seat;
        CurrentDriver = v.driver;
        SatDownTime = now;
        HasInCar = HasPassenger = false;
    }
    if (v.id == NoVehicle || !vehicle_streamed(v.id))
        return true;
    if (v.driver)
    {
        send_incar(now, v.id);
        // S9h: Rhino / RC Tiger / bomba / SWAT (R5 CVehicle::HasTurret): aim 203 setiap kitaran sync 200, arah turret di
        // skrin orang lain = depan kamera kita (TankControl / FireTruckControl mereka); kenderaan lain 500 ms
        // (weapons_send)
        if (vehicle_has_turret(Vehicles[v.id].model) && now - LastTurretAim >= send_rate(settings().incar_rate))
        {
            LastTurretAim = now;
            weapons_send_aim_now(now);
            if (TurretAimLogged != v.id)
            {
                TurretAimLogged = v.id;
                mc_samp_log("turret vehicle %u (model %d): aim sync (packet 203) with every in-car sync cycle (%u ms)",
                            (unsigned)v.id, (int)Vehicles[v.id].model, (unsigned)send_rate(settings().incar_rate));
            }
        }
    }
    else
    {
        game::Passenger pd;
        DriveByOn = driveby_update(game::local_passenger(pd) ? (uint8_t)(pd.weapon & 0x3F) : 0, h_pressed);
        send_passenger(now, v.id, v.seat);
    }
    return true;
}

bool vehicles_local_process(uint32_t now)
{
    const unsigned starts = DriveByStarts;
    const bool in_vehicle = local_vehicle_frame(now);
    DriveByLeft = DriveByLeft || DriveByOn;
    if (DriveByLeft && !DriveByOn && starts == DriveByStarts)
    {
        DriveByLeft = false;
        game::local_driveby_ended();
    }
    return in_vehicle;
}
}  // namespace mcsamp
