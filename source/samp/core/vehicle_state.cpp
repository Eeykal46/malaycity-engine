// C++, source/samp/core/vehicle_state.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S7a keadaan kenderaan (vehicle_state.h). Ditulis semula dari client Android lama (net/netrpc.cpp VehicleParamsEx /
// DamageVehicle, net/scriptrpc.cpp ScrSetVehicleParams / ScrSetVehicleNumberPlate / ScrLinkVehicleToInterior,
// net/vehiclepool.cpp CVehiclePool::Process / NotifyVehicleDeath, net/localplayer.cpp UpdateVehicleDamage /
// ResetVehicleDamageTracking) tanpa kod GTA. Format disemak dengan open.mp (Shared/NetCode/vehicle.hpp
// SetVehicleParams, SetVehicleDamageStatus, VehicleDeath, SetVehiclePlate, LinkVehicleToInterior).
#include "vehicle_state.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "vehicles.h"

#include <cctype>
#include <cstring>

namespace mcsamp
{
namespace
{
constexpr uint32_t WreckRemoveMs = 15000;  // R5: bangkai dibuang 15 s selepas musnah (CVehiclePool::Process)
constexpr uint32_t DamageCheckMs = 100;    // client lama: semak kerosakan setiap hantar sync pemandu
constexpr uint32_t DotCheckMs = 300;       // titik radar kenderaan kosong (R5 semak setiap frame)
constexpr uint32_t GroundCheckMs = 200;    // tanah di bawah kenderaan kosong

struct CarState
{
    int8_t engine = -1, lights = -1;  // params: -1 belum ditetap (dipakai setiap frame, R5)
    bool objective = false;           // params objektif (penanda dipasang oleh process)
    bool objective_shown = false;
    bool dot = false;                 // titik radar kenderaan kosong
    uint32_t dot_checked = 0;
    uint32_t ground_checked = 0;
    int8_t proofs = -1;               // kebal sekarang: -1 belum dipasang, 0 tak, 1 kebal
    bool dead_seen = false;           // mati / tenggelam sudah diurus
    bool wrecked = false;             // musnah: bangkai dibuang selepas WreckRemoveMs
    uint32_t wrecked_at = 0;
};
CarState Cars[MaxVehicles];

// RPC 106 keluar: kenderaan yang kita pandu + kerosakan terakhir (client lama m_DamageVehicleUpdating)
uint16_t DamageId = NoVehicle;
game::VehicleDamage DamageLast;
// Kerosakan yang server tahu: dari server, atau yang kita hantar. Kereta yang rosak (atau pintunya terbuka) semasa tiada pemandu di sini
// diberitahu sebaik sahaja kita memandunya
struct KnownDamage
{
    bool set = false;
    game::VehicleDamage d;
};
KnownDamage Known[MaxVehicles];
uint32_t DamageCheckTime;
unsigned DamageSent, DeathLogs;
uint16_t LastDriven = NoVehicle;  // kenderaan terakhir kita pandu: hanya itu yang kita lapor mati
uint16_t Driving = NoVehicle;     // frame lepas
uint16_t ProofsLogId = NoVehicle;  // log kebal pemandu kita (sekali setiap tukar)

bool valid_id(uint16_t id)
{
    return id > 0 && id < MaxVehicles;
}

void known_damage(uint16_t id)
{
    Known[id].set = game::vehicle_damage(id, Known[id].d);
}

bool same_damage(const game::VehicleDamage &a, const game::VehicleDamage &b)
{
    return a.panels == b.panels && a.doors == b.doors && a.lights == b.lights && a.tyres == b.tyres;
}

const char *param_text(uint8_t v)  // 0 / 1 dipakai, lain (255 = belum ditetap) diabaikan macam R5
{
    return v == 0 ? "0" : v == 1 ? "1" : "-";
}

// ---------------------------------------------------------------- RPC server -> client

// 24: u16 id, u8 x16: enjin, lampu, penggera, kunci pintu, bonet, but, objektif, siren, pintu pemandu / penumpang /
// belakang kiri / belakang kanan (1 buka), tingkap pemandu / penumpang / belakang kiri / belakang kanan (0 buka,
// 1 tutup). 255 = belum ditetap, tak diubah (client lama VehicleParamsEx: nilai > 1 diabaikan)
void rpc_params(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t p[16];
    if (!bs.Read(id))
        return;
    for (uint8_t &v : p)
        if (!bs.Read(v))
            return;
    if (!valid_id(id))
        return;
    const bool created = vehicle_created(id);
    if (vehicle_log_ok(id))
        mc_samp_log("SetVehicleParams id %u: engine %s, lights %s, alarm %s, locked %s, bonnet %s, boot %s, objective %s, "
                    "siren %s, doors %s/%s/%s/%s, windows %s/%s/%s/%s%s",
                    (unsigned)id, param_text(p[0]), param_text(p[1]), param_text(p[2]), param_text(p[3]), param_text(p[4]),
                    param_text(p[5]), param_text(p[6]), param_text(p[7]), param_text(p[8]), param_text(p[9]),
                    param_text(p[10]), param_text(p[11]), param_text(p[12]), param_text(p[13]), param_text(p[14]),
                    param_text(p[15]), created ? "" : vehicle_streamed(id) ? ": not created yet" : ": not streamed");
    if (!vehicle_streamed(id))
        return;
    CarState &s = Cars[id];
    if (p[0] <= 1)
        s.engine = (int8_t)p[0];
    if (p[1] <= 1)
        s.lights = (int8_t)p[1];
    if (p[6] <= 1)
        s.objective = p[6] == 1;
    if (!created)
        return;  // enjin / lampu / objektif disimpan, dipakai bila dicipta (keretapi S8)
    if (p[2] <= 1)
    {
        game::vehicle_siren(id, p[2] == 1);  // SA-MP PC: penggera 0 / 1 turut menukar siren (siren sendiri p[7] menang)
        game::vehicle_alarm(id, p[2] == 1);
    }
    if (p[3] <= 1)
        game::vehicle_lock(id, p[3] == 1);
    if (p[4] <= 1)
        game::vehicle_door(id, 0, p[4] == 1);  // bonet
    if (p[5] <= 1)
        game::vehicle_door(id, 1, p[5] == 1);  // but
    if (p[7] <= 1)
        game::vehicle_siren(id, p[7] == 1);
    for (uint8_t i = 0; i < 4; ++i)
        if (p[8 + i] <= 1)
            game::vehicle_door(id, (uint8_t)(2 + i), p[8 + i] == 1);
    for (uint8_t i = 0; i < 4; ++i)
        if (p[12 + i] <= 1)
            game::vehicle_window(id, i, p[12 + i] == 0);  // 0 = buka (turun)
}

// 161 (versi lama SetVehicleParamsForPlayer): u16 id, u8 objektif, u8 kunci pintu (client lama ScrSetVehicleParams)
void rpc_params_old(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t objective = 0, locked = 0;
    if (!bs.Read(id) || !bs.Read(objective) || !bs.Read(locked) || !valid_id(id))
        return;
    const bool created = vehicle_created(id);
    mc_samp_log("SetVehicleParamsForPlayer (old) id %u: objective %u, locked %u%s", (unsigned)id, (unsigned)objective,
                (unsigned)locked, created ? "" : ": not created");
    if (!created)
        return;
    if (objective)  // client lama AssignSpecialParamsToVehicle: 0 tak buang penanda
        Cars[id].objective = true;
    game::vehicle_lock(id, locked != 0);
}

// 106: u16 id, u32 panel, u32 pintu, u8 lampu, u8 tayar (open.mp SetVehicleDamageStatus; StreamIn 164 susun pintu
// dulu, di sini panel dulu)
void rpc_damage(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    game::VehicleDamage d;
    if (!bs.Read(id) || !bs.Read(d.panels) || !bs.Read(d.doors) || !bs.Read(d.lights) || !bs.Read(d.tyres) ||
        !valid_id(id))
        return;
    const bool created = vehicle_created(id);
    if (vehicle_log_ok(id))
        mc_samp_log("SetVehicleDamageStatus id %u: panels %08X, doors %08X, lights %02X, tyres %02X%s", (unsigned)id,
                    (unsigned)d.panels, (unsigned)d.doors, (unsigned)d.lights, (unsigned)d.tyres,
                    created ? "" : ": not streamed");
    if (!created)
        return;
    game::vehicle_set_damage(id, d, false);  // client lama DamageVehicle: kerosakan dulu (mungkin Fix), lepas tu tayar
    known_damage(id);
    if (id == DamageId)
        game::vehicle_damage(id, DamageLast);  // kenderaan kita: status server jadi garis dasar, tak dipantul balik
}

// 123: u16 id, u8 panjang, aksara (client lama ScrSetVehicleNumberPlate + SetPlateText: tanpa kod warna {RRGGBB},
// huruf besar, 8 aksara pertama; kosong = abaikan)
void rpc_plate(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t length = 0;
    char raw[33] = {};
    if (!bs.Read(id) || !bs.Read(length) || length > 32 || (length && !bs.Read(raw, length)) || !valid_id(id))
        return;
    raw[length] = 0;
    char plate[9] = {};
    int n = 0;
    for (const char *c = raw; *c && n < 8;)
    {
        if (c[0] == '{' && strlen(c) >= 8 && c[7] == '}' && isxdigit((unsigned char)c[1]) &&
            isxdigit((unsigned char)c[2]) && isxdigit((unsigned char)c[3]) && isxdigit((unsigned char)c[4]) &&
            isxdigit((unsigned char)c[5]) && isxdigit((unsigned char)c[6]))
        {
            c += 8;
            continue;
        }
        plate[n++] = (char)toupper((unsigned char)*c++);
    }
    const bool created = vehicle_created(id);
    mc_samp_log("SetVehicleNumberPlate id %u: \"%s\" -> \"%s\"%s", (unsigned)id, raw, plate,
                !n ? ": empty, ignored" : created ? "" : ": not streamed");
    if (n && created)
        game::vehicle_plate(id, plate);
}

// 65: u16 id, u8 interior (client lama ScrLinkVehicleToInterior)
void rpc_interior(RPCParameters *r)
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t interior = 0;
    if (!bs.Read(id) || !bs.Read(interior) || !valid_id(id))
        return;
    const bool created = vehicle_created(id);
    mc_samp_log("LinkVehicleToInterior id %u interior %u%s", (unsigned)id, (unsigned)interior,
                created ? "" : ": not streamed");
    if (created)
        game::vehicle_interior(id, interior);
}

// ---------------------------------------------------------------- client -> server

// RPC 136 u16 id (OnVehicleDeath). SA-MP PC 0.3.7: hanya pemain yang terakhir memandu kenderaan tu melapor, sekali. Client
// Android lama lapor kenderaan sesiapa sahaja dalam strim, jadi server boleh dapat pembunuh yang salah.
void vehicle_died(uint16_t id, bool sunk)
{
    const bool mine = id == LastDriven;
    if (mine)
    {
        RakNet::BitStream bs;
        bs.Write(id);
        send_rpc(&RPC_VehicleDestroyed, bs, RELIABLE_SEQUENCED);
        LastDriven = NoVehicle;
    }
    if (++DeathLogs <= 50 || DeathLogs % 50 == 0)
        mc_samp_log("vehicle %u %s: %s", (unsigned)id, sunk ? "sank in water" : "destroyed (health 0)",
                    mine ? "RPC 136 sent" : "not the last one we drove, no RPC 136");
}

// Pemandu sahaja (open.mp terima RPC 106 dari pemandu kenderaan dia): hantar bila panel / pintu / lampu / tayar berubah
void damage_out(uint32_t now, uint16_t driving)
{
    if (driving == NoVehicle || !vehicle_created(driving))
    {
        DamageId = NoVehicle;
        return;
    }
    if (driving == DamageId && now - DamageCheckTime < DamageCheckMs)
        return;
    DamageCheckTime = now;
    game::VehicleDamage d;
    if (!game::vehicle_damage(driving, d))
    {
        DamageId = NoVehicle;  // bukan kereta / motosikal (heli, bot ...): tiada status kerosakan SA-MP
        return;
    }
    if (driving != DamageId)
    {
        DamageId = driving;
        DamageLast = Known[driving].set ? Known[driving].d : d;
    }
    if (same_damage(d, DamageLast))
        return;
    DamageLast = d;
    known_damage(driving);
    RakNet::BitStream bs;
    bs.Write(driving);
    bs.Write(d.panels);
    bs.Write(d.doors);
    bs.Write(d.lights);
    bs.Write(d.tyres);
    send_rpc(&RPC_DamageVehicle, bs, RELIABLE_ORDERED);
    if (++DamageSent <= 50 || DamageSent % 50 == 0)
        mc_samp_log("vehicle %u damage changed (panels %08X, doors %08X, lights %02X, tyres %02X): RPC 106 sent",
                    (unsigned)driving, (unsigned)d.panels, (unsigned)d.doors, (unsigned)d.lights, (unsigned)d.tyres);
}
}  // namespace

void register_vehicle_state_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_VehicleParamsEx, rpc_params);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrVehicleParams, rpc_params_old);
    k->RegisterAsRemoteProcedureCall(&RPC_DamageVehicle, rpc_damage);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrNumberPlate, rpc_plate);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrLinkVehicle, rpc_interior);
}

void vehicle_state_created(uint16_t id, const game::VehicleDamage &damage)
{
    if (!valid_id(id))
        return;
    Cars[id] = CarState();
    // client lama CVehiclePool::New: kerosakan + tayar StreamIn dipakai terus
    if (damage.panels || damage.doors || damage.lights || damage.tyres)
        game::vehicle_set_damage(id, damage, true);
    known_damage(id);
}

void vehicle_state_destroyed(uint16_t id)
{
    if (!valid_id(id))
        return;
    Cars[id] = CarState();
    if (id == DamageId)
        DamageId = NoVehicle;
}

// Client R5 CVehiclePool::Process setiap frame, setiap kenderaan wujud: kebal kecuali dipandu kita, mati + bangkai
// dibuang 15 s kemudian, tenggelam (RPC 136 sekali bila kita pemandu terakhir), enjin + lampu ikut params, penanda objektif
void vehicle_state_process(uint32_t now)
{
    const bool manual = settings().manual_engine_lights;
    const uint16_t driving = vehicles_local_driven();
    if (driving != ProofsLogId)
    {
        if (ProofsLogId != NoVehicle && vehicle_created(ProofsLogId))
            mc_samp_log("vehicle %u: invulnerable again (not driven by us)", (unsigned)ProofsLogId);
        if (driving != NoVehicle)
            mc_samp_log("vehicle %u: we drive it, it can be damaged (invulnerable off)", (unsigned)driving);
        ProofsLogId = driving;
    }
    if (driving != NoVehicle && driving != Driving)
        LastDriven = driving;
    Driving = driving;
    for (int i = 1; i < MaxVehicles; ++i)
    {
        const uint16_t id = (uint16_t)i;
        if (!vehicle_created(id))
            continue;
        CarState &s = Cars[id];
        if (now - s.ground_checked >= GroundCheckMs)
        {
            s.ground_checked = now;
            game::vehicle_ground(id);
        }
        if (s.wrecked)
        {
            if (now - s.wrecked_at >= WreckRemoveMs)
                vehicle_remove_wreck(id);  // Cars[id] direset (vehicle_state_destroyed)
            else
                game::vehicle_dead(id);  // kereta yang kehabisan nyawa di atas bumbungnya baru meletup sekarang: bangkai yang sama di semua skrin
            continue;
        }
        const int8_t proofs = id == driving ? 0 : 1;
        if (s.proofs != proofs)
        {
            game::vehicle_proofs(id, proofs == 1);
            s.proofs = proofs;
        }
        const int dead = game::vehicle_dead(id);
        if (dead)
        {
            if (s.dot)
                game::vehicle_dot(id, false);
            s.dot = false;
            if (!s.dead_seen || id == LastDriven)  // PC: sekali setiap kali kita jadi pemandu terakhir
            {
                s.dead_seen = true;
                vehicle_died(id, dead == 2);
            }
            if (dead == 1)
            {
                s.wrecked = true;
                s.wrecked_at = now;
            }
            continue;  // tenggelam: kekal sehingga server respawn (R5)
        }
        s.dead_seen = false;  // server angkat dia keluar dari air: tenggelam lagi = lapor lagi
        if (id == driving)
            LastDriven = id;
        game::vehicle_engine_lights(id, s.engine, s.lights, manual);
        if (s.objective != s.objective_shown)
        {
            game::vehicle_objective(id, s.objective);  // buang blip lama kenderaan ni (termasuk titik)
            s.objective_shown = s.objective;
            s.dot = false;
        }
        if (now - s.dot_checked >= DotCheckMs)
        {
            s.dot_checked = now;
            const bool want = !s.objective && game::vehicle_empty_near(id);
            if (want != s.dot)
                s.dot = game::vehicle_dot(id, want) && want;
        }
    }
    damage_out(now, driving);
}

void vehicle_state_disconnected()
{
    for (CarState &s : Cars)
        s = CarState();
    DamageId = ProofsLogId = LastDriven = Driving = NoVehicle;
    DamageCheckTime = 0;
    DamageSent = DeathLogs = 0;
}
}  // namespace mcsamp
