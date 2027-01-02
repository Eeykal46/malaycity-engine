// C++, source/samp/core/vehicle_sync.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S7b sync kenderaan tambahan (vehicle_sync.h). Ditulis semula dari client Android lama (net/localplayer.cpp
// ProcessUnoccupiedSync / SendUnoccupiedData / SendTrailerData, net/remoteplayer.cpp StoreUnoccupiedSyncData /
// StoreTrailerFullSyncData + treler dalam sync 200, net/vehiclepool.cpp had kadar 209, net/scriptrpc.cpp
// ScrAttachTrailerToVehicle / ScrDetachTrailerFromVehicle / ScrMcDisableRemoteVehicleCollisions) tanpa kod GTA. Format
// disemak dengan open.mp (Shared/NetCode/vehicle.hpp PlayerUnoccupiedSync, PlayerTrailerSync, AttachTrailer,
// DetachTrailer; core.hpp DisableRemoteVehicleCollisions) dan semakan server (player_pool.hpp: paksi 209 mesti unit +
// ortogonal hingga 0.000001, laju pusing -1..1, treler 210 mesti sama dengan treler dalam sync 200 terakhir).
#include "vehicle_sync.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "remote_players.h"
#include "vehicles.h"

#include "PacketEnumerations.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <initializer_list>
#include <unordered_map>

namespace mcsamp
{
namespace
{
int RPC_DisableRemoteVehicleCollisions = 167;  // tiada dalam SAMPRPC vendor (open.mp NetCode core.hpp)
constexpr uint32_t UnoccupiedEveryMs = 100;    // R5: setiap kenderaan 100 ms sekali
constexpr int UnoccupiedPerFrame = 3;          // R5: maks 3 kenderaan sebingkai
constexpr float UnoccupiedRange = 90.0f;       // R5: kenderaan dalam 90 m pemain sendiri sahaja
constexpr float RestSpeed = 5.0f;              // km/h: 209 terakhir selaju ni = kenderaan tu berhenti di situ
constexpr uint32_t RestAfter = 200, RestUntil = 1500;  // ms selepas 209 terakhir
constexpr float RestNear = 3.0f, RestSlow = 10.0f;     // m, km/h: dari sini ia ditarik ke tempat tu
constexpr uint32_t LeavesUntil = 3000;                 // ms: animasi turun pemandunya di skrin kita

uint32_t LastCheck[MaxVehicles];   // semakan 209 terakhir kita untuk kenderaan ni
uint32_t LastRemote[MaxVehicles];  // sync 209 pemain lain terakhir (R5 MarkRemoteUndriven: jangan berebut)
unsigned TrailerSent;
unsigned TrailerLogs[MaxPlayers];

// Penghantar 209 berhenti bila kenderaan tu pegun di telefonnya, sedangkan di sini setiap paket cuma menolaknya 6% ke tempat
// tu: kereta yang ditinggalkan berbeza sampai 0.7 m antara telefon. Yang ini dibawa ke tempat terakhirnya
struct Rest
{
    float x, y, z, heading;
    uint32_t ms;
    bool near = false;  // sudah perlahan dan dekat; sebelum itu ia masih mengejar tempat tu (lag, atau app ditinggalkan sekejap)
};
std::unordered_map<uint16_t, Rest> Resting;

// Tempat sebuah kenderaan kosong yang semua telefon tahu: yang terakhir disebut dalam 209, atau tempat ia berdiri kalau tiada berita. Peluru yang
// terlepas, badan dan kereta boleh menolaknya di satu skrin sahaja, dan telefon yang menyebut tempatnya ialah yang paling dekat dengannya
struct Place
{
    bool known = false;
    float x = 0.0f, y = 0.0f, heading = 0.0f;
    uint32_t still_ms = 0;  // berdiri diam sejak bila, 0 = bergerak
    uint8_t returned = 0;   // berapa kali sudah dibawa balik sejak 209 terakhir
};
Place Places[MaxVehicles];

float heading_of(const game::Unoccupied &d)
{
    return std::atan2(-d.fx, d.fy);
}

void place_told(uint16_t id, const game::Unoccupied &d)
{
    Places[id] = Place();
    Places[id].known = true;
    Places[id].x = d.x;
    Places[id].y = d.y;
    Places[id].heading = heading_of(d);
}

// Log 209 ikut kenderaan: setiap kali sync kenderaan tu bermula semula (senyap lebih 1 s) 3 baris pertama dilog,
// lepas tu setiap 100. Had seluruh (20 pertama) dulu sorok kenderaan kedua bila kenderaan pertama banyak sync.
struct BurstLog
{
    uint32_t last = 0;
    unsigned count = 0;
};
BurstLog SentLog[MaxVehicles], ReceivedLog[MaxVehicles];

bool burst_log(BurstLog &b, uint32_t now)
{
    if (!b.count || now - b.last > 1000)
        b.count = 0;
    b.last = now;
    return ++b.count <= 3 || b.count % 100 == 0;
}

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

bool position_ok(float x, float y, float z)
{
    return finite3(x, y, z) && std::fabs(x) < 20000.0f && std::fabs(y) < 20000.0f && std::fabs(z) < 20000.0f;
}

const char *name_of(uint16_t id)
{
    const char *n = player(id).name;
    return n[0] ? n : "?";
}

bool remote_ok(uint16_t id)  // yang mati tak menghantar apa-apa: kenderaan di sebelah mayatnya dihantar oleh orang hidup yang paling dekat
{
    return id < MaxPlayers && id != settings().my_id && remote_streamed(id) && !remote_dead(id);
}

bool log_ok(unsigned &count)
{
    return ++count <= 20 || count % 100 == 0;
}

// treler sebenar atau trak tunda (client R5 StoreTrailerFullSyncData: IsATrailer / IsATowTruck)
bool trailer_model(int32_t m)
{
    return m == 435 || m == 450 || m == 584 || m == 591 || m == 606 || m == 607 || m == 608 || m == 610 || m == 611;
}

// Paksi kanan + hadapan jadi unit dan ortogonal (Gram-Schmidt dalam double). Format lama x10000 (client mobile lama,
// SA-MP 0.2) dibahagi dulu macam client Android lama MC_DecodeUnocAxis. open.mp tolak 209 bila panjang paksi atau
// titik silang lari lebih 0.000001.
bool orthonormal(game::Unoccupied &d)
{
    double r[3] = {d.rx, d.ry, d.rz}, f[3] = {d.fx, d.fy, d.fz};
    for (double *v : {r, f})
    {
        double l2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
        if (!std::isfinite(l2))
            return false;
        if (l2 > 4.0)
        {
            for (int i = 0; i < 3; ++i)
                v[i] /= 10000.0;
            l2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
        }
        if (l2 < 0.000001)
            return false;
        const double n = std::sqrt(l2);
        for (int i = 0; i < 3; ++i)
            v[i] /= n;
    }
    const double dot = r[0] * f[0] + r[1] * f[1] + r[2] * f[2];
    for (int i = 0; i < 3; ++i)
        f[i] -= dot * r[i];
    const double n = std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (n < 0.001)
        return false;  // paksi selari: matriks rosak
    for (int i = 0; i < 3; ++i)
        f[i] /= n;
    d.rx = (float)r[0];
    d.ry = (float)r[1];
    d.rz = (float)r[2];
    d.fx = (float)f[0];
    d.fy = (float)f[1];
    d.fz = (float)f[2];
    return true;
}

float speed_kmh(float x, float y, float z)
{
    return std::sqrt(x * x + y * y + z * z) * 180.0f;
}

// ---------------------------------------------------------------- 209 kenderaan tanpa pemandu

// pemain sendiri paling dekat dengan kenderaan antara pemain dalam strim (R5; server open.mp semak sama untuk kerusi 0)
bool nearest(const game::UnoccupiedState &s)
{
    for (uint16_t p = 0; p < MaxPlayers; ++p)
    {
        if (!remote_ok(p))
            continue;
        const float d = game::remote_distance(p, s.d.x, s.d.y, s.d.z);
        if (d >= 0.0f && d < s.distance)
            return false;
    }
    return true;
}

// 209: [u16 kenderaan][u8 kerusi][vec3 kanan][vec3 hadapan][vec3 kedudukan][vec3 laju][vec3 laju pusing][f32 nyawa]
// (client lama UNOCCUPIED_SYNC_DATA 67 bait, open.mp PlayerUnoccupiedSync::read)
void send_unoccupied(uint16_t id, uint8_t seat, game::Unoccupied d)
{
    if (!client() || !orthonormal(d) || !position_ok(d.x, d.y, d.z) || !finite3(d.vx, d.vy, d.vz) ||
        !finite3(d.tx, d.ty, d.tz) || !std::isfinite(d.health))
        return;  // client lama: jangan hantar NaN
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_UNOCCUPIED_SYNC);
    bs.Write(id);
    bs.Write(seat);
    bs.Write(d.rx);
    bs.Write(d.ry);
    bs.Write(d.rz);
    bs.Write(d.fx);
    bs.Write(d.fy);
    bs.Write(d.fz);
    bs.Write(d.x);
    bs.Write(d.y);
    bs.Write(d.z);
    bs.Write(d.vx);
    bs.Write(d.vy);
    bs.Write(d.vz);
    bs.Write(d.tx);
    bs.Write(d.ty);
    bs.Write(d.tz);
    bs.Write(d.health);
    send_packet(bs, UNRELIABLE_SEQUENCED, 1);  // saluran sync SA-MP PC
    place_told(id, d);
    if (burst_log(SentLog[id], now_ms()))
        mc_samp_log("unoccupied sync sent (packet 209): vehicle %u seat %u at (%.2f, %.2f, %.2f), speed %.1f km/h",
                    (unsigned)id, (unsigned)seat, d.x, d.y, d.z, speed_kmh(d.vx, d.vy, d.vz));
}

// 209 server -> client: [u16 pemain][u16 kenderaan][u8 kerusi][... macam di atas]
void packet_unoccupied(Packet *p)
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0, seat = 0;
    uint16_t player_id = 0, id = 0;
    game::Unoccupied d;
    bs.Read(packet);
    if (!bs.Read(player_id) || !bs.Read(id) || !bs.Read(seat) || !bs.Read(d.rx) || !bs.Read(d.ry) || !bs.Read(d.rz) ||
        !bs.Read(d.fx) || !bs.Read(d.fy) || !bs.Read(d.fz) || !bs.Read(d.x) || !bs.Read(d.y) || !bs.Read(d.z) ||
        !bs.Read(d.vx) || !bs.Read(d.vy) || !bs.Read(d.vz) || !bs.Read(d.tx) || !bs.Read(d.ty) || !bs.Read(d.tz) ||
        !bs.Read(d.health))
        return;
    if (!remote_ok(player_id) || !vehicle_created(id) || vehicles_remote_drives(player_id, id) || vehicle_train_part(id))
        return;  // R5: pemain tu pemandu kenderaan ni (paket lewat) = abaikan; S8e keretapi ikut landasan, bukan 209
    if (!position_ok(d.x, d.y, d.z) || !speed_value(d.vx, d.vy, d.vz) || !turn_value(d.tx, d.ty, d.tz) || !orthonormal(d))
        return;  // client lama MC_PosOk / MC_VelOk / MC_VecOk
    game::UnoccupiedState s;
    if (!game::vehicle_unoccupied(id, s) || s.tow_driven || vehicle_sync_outdated(id, d.x, d.y, d.z))
        return;  // R5: ditarik kenderaan berpemandu = sync dia yang betul
    place_told(id, d);
    LastRemote[id] = now_ms();
    if (s.driver)
        return;  // R5. Pemandunya sudah turun di telefonnya, di sini belum habis: tempat kereta tu dipakai selepas itu
    game::vehicle_unoccupied_apply(id, d);
    if (speed_kmh(d.vx, d.vy, d.vz) < RestSpeed)
        Resting[id] = {d.x, d.y, d.z, heading_of(d), LastRemote[id]};
    else
        Resting.erase(id);
    if (burst_log(ReceivedLog[id], LastRemote[id]))
        mc_samp_log("unoccupied sync from %s (id %u): vehicle %u seat %u at (%.2f, %.2f, %.2f), speed %.1f km/h",
                    name_of(player_id), (unsigned)player_id, (unsigned)id, (unsigned)seat, d.x, d.y, d.z,
                    speed_kmh(d.vx, d.vy, d.vz));
}

// ---------------------------------------------------------------- treler

// sambung treler pada kenderaan pemain lain (sync 200 / 210): treler lain dilepas dulu
void link_trailer(uint16_t player_id, uint16_t cab, uint16_t trailer)
{
    if (game::vehicle_trailer(cab) == trailer)
        return;
    if (!trailer_model(vehicle_model(trailer)) && vehicle_model(cab) != 525)
        return;  // R5: bukan treler dan bukan trak tunda
    if (game::vehicle_trailer(cab) != NoVehicle)
        game::vehicle_detach_trailer(cab);
    const bool ok = game::vehicle_attach_trailer(cab, trailer);
    if (log_ok(TrailerLogs[player_id]))
        mc_samp_log("%s (id %u) tows trailer %u with vehicle %u: %s", name_of(player_id), (unsigned)player_id,
                    (unsigned)trailer, (unsigned)cab, ok ? "attached" : "GTA refused the tow link");
}

// 210 server -> client: [u16 pemain][u16 treler][vec3 kedudukan][f32 w x y z][vec3 laju][vec3 laju pusing]
// (open.mp PlayerTrailerSync::write, client lama TRAILER_SYNC_DATA)
void packet_trailer(Packet *p)
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0;
    uint16_t player_id = 0, trailer = 0;
    game::TrailerSync d;
    bs.Read(packet);
    if (!bs.Read(player_id) || !bs.Read(trailer) || !bs.Read(d.x) || !bs.Read(d.y) || !bs.Read(d.z) ||
        !bs.Read(d.qw) || !bs.Read(d.qx) || !bs.Read(d.qy) || !bs.Read(d.qz) || !bs.Read(d.vx) || !bs.Read(d.vy) ||
        !bs.Read(d.vz) || !bs.Read(d.tx) || !bs.Read(d.ty) || !bs.Read(d.tz))
        return;
    if (!remote_ok(player_id))
        return;
    uint16_t cab = NoVehicle;
    // R5: treler mesti sama dengan treler dalam sync 200 terakhir pemain tu (buang paket lewat)
    if (!trailer || vehicles_remote_trailer(player_id, cab) != trailer || !vehicle_created(cab) ||
        !vehicle_created(trailer) || cab == trailer)
        return;
    const float n = std::sqrt(d.qw * d.qw + d.qx * d.qx + d.qy * d.qy + d.qz * d.qz);
    if (!position_ok(d.x, d.y, d.z) || !speed_value(d.vx, d.vy, d.vz) || !turn_value(d.tx, d.ty, d.tz) || !std::isfinite(n) ||
        n < 0.1f || vehicle_sync_outdated(trailer, d.x, d.y, d.z))
        return;
    d.qw /= n;
    d.qx /= n;
    d.qy /= n;
    d.qz /= n;
    link_trailer(player_id, cab, trailer);
    if (game::vehicle_trailer(cab) != trailer)
        return;  // GTA tak sambung: treler tak diikut (macam R5)
    game::vehicle_trailer_apply(trailer, d);
    if (log_ok(TrailerLogs[player_id]))
        mc_samp_log("trailer sync from %s (id %u): trailer %u of vehicle %u at (%.2f, %.2f, %.2f), speed %.1f km/h",
                    name_of(player_id), (unsigned)player_id, (unsigned)trailer, (unsigned)cab, d.x, d.y, d.z,
                    speed_kmh(d.vx, d.vy, d.vz));
}

// ---------------------------------------------------------------- RPC server -> client

// 148: u16 treler, u16 kenderaan (client lama ScrAttachTrailerToVehicle + fixes.inc FIX_AttachTrailerToVehicle)
void rpc_attach(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t trailer = 0, cab = 0;
    if (!bs.Read(trailer) || !bs.Read(cab) || !valid_id(trailer) || !valid_id(cab))
        return;
    const char *result = "";
    if (trailer == cab)
        result = ": same vehicle, ignored";
    else if (!vehicle_created(trailer) || !vehicle_created(cab))
        result = ": not streamed";
    else if (game::vehicle_trailer(cab) == trailer)
        result = ": already attached";
    else
    {
        if (game::vehicle_trailer(cab) != NoVehicle)
            game::vehicle_detach_trailer(cab);
        if (!game::vehicle_attach_trailer(cab, trailer))
            result = ": GTA refused the tow link";
    }
    mc_samp_log("AttachTrailer: trailer %u to vehicle %u%s", (unsigned)trailer, (unsigned)cab, result);
}

// 149: u16 kenderaan (client lama ScrDetachTrailerFromVehicle)
void rpc_detach(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t cab = 0;
    if (!bs.Read(cab) || !valid_id(cab))
        return;
    const uint16_t trailer = vehicle_created(cab) ? game::vehicle_trailer(cab) : NoVehicle;
    if (trailer != NoVehicle)
        game::vehicle_detach_trailer(cab);
    if (trailer != NoVehicle)
        mc_samp_log("DetachTrailer: vehicle %u, trailer %u detached", (unsigned)cab, (unsigned)trailer);
    else
        mc_samp_log("DetachTrailer: vehicle %u: no trailer here", (unsigned)cab);
}

// 167: bit (client lama UJI81 ScrMcDisableRemoteVehicleCollisions, SA-MP PC CNetGame field_232)
void rpc_collisions(RPCParameters *r)
{
    READ_RPC(r);
    bool off = false;
    if (!bs.Read(off))
        return;
    game::vehicle_collisions(off);
    mc_samp_log("DisableRemoteVehicleCollisions %d: %s", off ? 1 : 0,
                off ? "vehicles with drivers pass through each other" : "vehicles collide again");
}
}  // namespace

void register_vehicle_sync_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrAttachTrailerToVehicle, rpc_attach);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrDetachTrailerFromVehicle, rpc_detach);
    k->RegisterAsRemoteProcedureCall(&RPC_DisableRemoteVehicleCollisions, rpc_collisions);
}

bool vehicle_sync_packet(Packet *p)
{
    if (!p || !p->length)
        return false;
    switch (p->data[0])
    {
    case ID_UNOCCUPIED_SYNC:
        packet_unoccupied(p);
        return true;
    case ID_TRAILER_SYNC:
        packet_trailer(p);
        return true;
    default:
        return false;
    }
}

// Client R5 CVehiclePool::Process + CLocalPlayer::ProcessUnoccupiedSync: kenderaan dalam 90 m tanpa pemandu, tak
// ditarik, sedang bergerak (laju bukan sifar); penumpang pemain pertama (kerusi paling kecil) yang hantar, kalau tiada
// penumpang pemain = pemain paling dekat. Setiap kenderaan 100 ms sekali, maks 3 sebingkai, langkau 100 ms selepas
// sync 209 pemain lain untuk kenderaan tu.
// Selagi penumpang pemain lain duduk di dalam kenderaan tanpa pemandu, telefon dialah yang menghantar 209, dan hanya bila kenderaan itu
// bergerak di situ. Kalau kita menolaknya dengan badan, ia bergerak di skrin kita sahaja (6 cm sesaat): ia dipegang di tempatnya
bool passenger_holds(uint16_t id)
{
    const uint8_t local = vehicles_local_passenger_seat(id), remote = vehicles_remote_passenger_seat(id);
    return remote && (!local || remote < local);
}

bool stands_there(const Rest &r, const game::Unoccupied &d)
{
    constexpr float Near = 0.05f, Turned = 0.03f;
    return std::hypot(r.x - d.x, r.y - d.y) < Near && std::fabs(std::remainder(r.heading - heading_of(d), 6.2831853f)) < Turned;
}

// Telefon inikah yang menyebut tempat kenderaan kosong ni? seat = kerusi kita di dalamnya, 0 = kita orang yang paling dekat
bool ours_to_tell(uint16_t id, const game::UnoccupiedState &s, uint8_t &seat)
{
    const uint8_t local = vehicles_local_passenger_seat(id), remote = vehicles_remote_passenger_seat(id);
    seat = local && (!remote || local < remote) ? local : 0;
    return seat || (!remote && nearest(s));
}

// Kenderaan kosong yang berdiri di tempat lain daripada yang semua orang tahu: kita yang paling dekat = tempat barunya disebut, kalau tidak ia
// dibawa balik
void check_place(uint16_t id, const game::UnoccupiedState &s, uint32_t now)
{
    constexpr float Still = 3.0f, Moved = 0.1f, Turned = 0.06f, Most = 3.0f;  // km/h, m, rad, m
    constexpr uint32_t StillFor = 500, Forgets = 5000;
    constexpr uint8_t Tries = 2;  // ditolak keluar lagi setiap kali (orang terbaring di bawahnya): dibiarkan
    Place &p = Places[id];
    if (speed_kmh(s.d.vx, s.d.vy, s.d.vz) > Still)
    {
        p.still_ms = 0;
        return;
    }
    if (!p.still_ms)
        p.still_ms = now ? now : 1;
    if (now - p.still_ms < StillFor)
        return;
    const float away = std::hypot(p.x - s.d.x, p.y - s.d.y), turned = std::fabs(std::remainder(p.heading - heading_of(s.d), 6.2831853f));
    if (p.known && away < Moved && turned < Turned)
    {
        if (now - p.still_ms > Forgets)
            p.returned = 0;
        return;
    }
    const Place told = p;
    place_told(id, s.d);
    uint8_t seat = 0;
    if (!told.known || away > Most)
        return;
    if (ours_to_tell(id, s, seat))
        send_unoccupied(id, seat, s.d);
    else if (told.returned < Tries)
    {
        Resting[id] = {told.x, told.y, s.d.z, told.heading, now - RestAfter, true};
        Places[id] = told;
        Places[id].still_ms = 0;
        ++Places[id].returned;
    }
}

void vehicle_sync_process(uint32_t now)
{
    for (auto it = Resting.begin(); it != Resting.end();)
    {
        game::UnoccupiedState s;
        Rest &r = it->second;
        const bool there = vehicle_created(it->first) && game::vehicle_unoccupied(it->first, s) && !s.driver && !s.towed;
        const bool held = there && passenger_holds(it->first);
        if (there && !r.near && speed_kmh(s.d.vx, s.d.vy, s.d.vz) < RestSlow && std::hypot(r.x - s.d.x, r.y - s.d.y) < RestNear)
        {
            r.near = true;
            r.ms = std::max(r.ms, now - RestAfter);
        }
        const uint32_t age = now - r.ms;
        const bool settled = there && r.near && age > RestAfter && !(held && stands_there(r, s.d)) &&
                             game::vehicle_settle(it->first, r.x, r.y, r.z, r.heading);
        if (!there || (!held && (age > RestUntil || settled)))
            it = Resting.erase(it);
        else
            ++it;
    }
    int sent = 0;
    for (int i = 1; i < MaxVehicles && sent < UnoccupiedPerFrame; ++i)
    {
        const uint16_t id = (uint16_t)i;
        if (!vehicle_created(id) || now - LastCheck[id] < UnoccupiedEveryMs || now - LastRemote[id] < UnoccupiedEveryMs ||
            vehicle_train_part(id) || Resting.count(id))
            continue;  // S8e: client R5 ProcessUnoccupiedSync langkau bahagian keretapi (IsTrainPart)
        LastCheck[id] = now;
        game::UnoccupiedState s;
        if (!game::vehicle_unoccupied(id, s) || s.driver || s.towed || s.distance < 0.0f || s.distance >= UnoccupiedRange)
        {
            if (!s.driver || now - LastRemote[id] > LeavesUntil)
                Places[id] = Place();
            continue;
        }
        if (now - LastRemote[id] > RestUntil && speed_kmh(s.d.vx, s.d.vy, s.d.vz) < RestSpeed && passenger_holds(id))
        {
            Resting[id] = {s.d.x, s.d.y, s.d.z, heading_of(s.d), now - RestAfter, true};
            continue;
        }
        check_place(id, s, now);
        uint8_t seat = 0;
        if (!s.moving || Resting.count(id) || !ours_to_tell(id, s, seat))
            continue;  // penumpang pemain lain atau pemain lain lebih dekat yang sync
        send_unoccupied(id, seat, s.d);
        ++sent;
    }
}

uint16_t vehicle_sync_local_trailer(uint16_t cab)
{
    const uint16_t trailer = game::vehicle_trailer(cab);
    return trailer != NoVehicle && vehicle_created(trailer) ? trailer : 0;  // 0 = tiada (open.mp lepas treler)
}

// 210: [u16 treler][vec3 kedudukan][f32 w x y z][vec3 laju][vec3 laju pusing] (client lama SendTrailerData, dihantar
// setiap kali sync 200 kenderaan penarik dihantar; selepas 200 supaya server sudah tahu treler tu)
void vehicle_sync_send_trailer(uint16_t cab, uint16_t trailer)
{
    game::TrailerSync d;
    if (!client() || !trailer || !game::vehicle_trailer_sync(trailer, d))
        return;
    if (!position_ok(d.x, d.y, d.z) || !finite3(d.vx, d.vy, d.vz) || !finite3(d.tx, d.ty, d.tz) ||
        !std::isfinite(d.qw) || !finite3(d.qx, d.qy, d.qz))
        return;
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_TRAILER_SYNC);
    bs.Write(trailer);
    bs.Write(d.x);
    bs.Write(d.y);
    bs.Write(d.z);
    bs.Write(d.qw);
    bs.Write(d.qx);
    bs.Write(d.qy);
    bs.Write(d.qz);
    bs.Write(d.vx);
    bs.Write(d.vy);
    bs.Write(d.vz);
    bs.Write(d.tx);
    bs.Write(d.ty);
    bs.Write(d.tz);
    send_packet(bs, UNRELIABLE_SEQUENCED, 1);  // saluran sync SA-MP PC
    if (++TrailerSent == 1 || TrailerSent % 200 == 0)
        mc_samp_log("trailer sync sent (packet 210): trailer %u of vehicle %u at (%.2f, %.2f, %.2f), speed %.1f km/h",
                    (unsigned)trailer, (unsigned)cab, d.x, d.y, d.z, speed_kmh(d.vx, d.vy, d.vz));
}

// Client R5 StoreInCarFullSyncData: sync 200 tanpa treler sedangkan kenderaan tu tarik treler di sini = lepas;
// dengan treler (server: "client attach sendiri sebab id treler dalam sync pemandu") = sambung
void vehicle_sync_remote_trailer(uint16_t player_id, uint16_t cab, uint16_t trailer)
{
    if (!vehicle_created(cab))
        return;
    if (!valid_id(trailer))
    {
        const uint16_t old = game::vehicle_trailer(cab);
        if (old == NoVehicle)
            return;
        game::vehicle_detach_trailer(cab);
        if (log_ok(TrailerLogs[player_id]))
            mc_samp_log("%s (id %u) no longer tows trailer %u with vehicle %u (sync 200): detached", name_of(player_id),
                        (unsigned)player_id, (unsigned)old, (unsigned)cab);
        return;
    }
    if (vehicle_created(trailer) && trailer != cab)
        link_trailer(player_id, cab, trailer);
}

void vehicle_sync_destroyed(uint16_t id)
{
    if (!valid_id(id))
        return;
    LastCheck[id] = 0;
    LastRemote[id] = 0;
    vehicle_sync_moved(id);
    SentLog[id] = BurstLog();
    ReceivedLog[id] = BurstLog();
}

void vehicle_sync_moved(uint16_t id)
{
    if (!valid_id(id))
        return;
    Resting.erase(id);
    Places[id] = Place();
}

void vehicle_sync_disconnected()
{
    Resting.clear();
    for (int i = 0; i < MaxVehicles; ++i)
    {
        LastCheck[i] = LastRemote[i] = 0;
        Places[i] = Place();
        SentLog[i] = ReceivedLog[i] = BurstLog();
    }
    for (int i = 0; i < MaxPlayers; ++i)
        TrailerLogs[i] = 0;
    TrailerSent = 0;
    game::vehicle_collisions(false);
}
}  // namespace mcsamp
