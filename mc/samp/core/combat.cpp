// mc/samp/core/combat.cpp - S9 senjata + mati: RPC 79 CreateExplosion, RPC 104 EnableStuntBonusForPlayer (S9a); peluru
// 206 hantar + terima, rosak RPC 115 (Give / TakeDamage), friendly fire (S9b).
// Rujukan: client lama net/scriptrpc.cpp ScrCreateExplosion (22 Okt: jenis 0..13 sahaja, NaN diabaikan; 19 Nov: R5
// hantar jejari sebagai double ke deskriptor "fffii" = goncang kamera dapat 32 bit bawah double, nilai biasa = 0) dan
// ScrEnableStuntBonus (CGame::EnableStuntBonus kosong di mobile). S9b: client lama net/localplayer.cpp
// SendBulletSyncData (UNRELIABLE_SEQUENCED, senjata 0 bila pemain yang kena < 1 m), SendGiveDamageEvent /
// SendTakeDamageEvent (rosak x 0.33, RELIABLE_ORDERED), game/hooks.cpp MC_SameTeam (pasukan sama = tiada rosak, NO_TEAM
// 255 = tiada pasukan), net/remoteplayer.cpp StoreBulletSyncData (offset > 300 diabaikan). Format: open.mp NetCode
// (PlayerBulletSync 206: u8 jenis, u16 id, vec3 asal, vec3 kena, vec3 offset, u8 senjata; server -> client didahului
// u16 id penembak; OnPlayerGiveTakeDamage 115: bit ambil, u16 id, f32 rosak, u32 senjata, u32 bahagian badan 3..9).
#include "combat.h"

#include "game.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "remote_players.h"
#include "vehicles.h"

#include "PacketEnumerations.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace mcsamp
{
namespace
{
unsigned ExplosionLogs = 0;

// R5: jejari (float) jadi double, 32 bit bawahnya dibaca sebagai float goncang kamera (2.0, 5.0, 10.0 ... = 0)
float r5_camera_shake(float radius)
{
    const double d = (double)radius;
    uint64_t bits = 0;
    std::memcpy(&bits, &d, sizeof(bits));
    const uint32_t low = (uint32_t)(bits & 0xFFFFFFFFull);
    float shake = 0.0f;
    std::memcpy(&shake, &low, sizeof(shake));
    if (!std::isfinite(shake) || shake < 0.0f)
        return 0.0f;
    return shake > 10.0f ? 10.0f : shake;
}

void rpc_explosion(RPCParameters *r)  // 79
{
    READ_RPC(r);
    float x = 0.0f, y = 0.0f, z = 0.0f, radius = 0.0f;
    uint32_t type = 0;
    if (!bs.Read(x) || !bs.Read(y) || !bs.Read(z) || !bs.Read(type) || !bs.Read(radius))
        return;
    if (type > 13 || !world_position(x, y, z) || !std::isfinite(radius))
    {
        mc_samp_log("CreateExplosion ignored: type %u, invalid (like the old client)", (unsigned)type);
        return;
    }
    const float shake = r5_camera_shake(radius);
    game::explosion(x, y, z, type, shake);
    if (++ExplosionLogs <= 40 || ExplosionLogs % 100 == 0)
        mc_samp_log("CreateExplosion type %u at (%.2f, %.2f, %.2f), radius %.1f (camera shake %.3f)", (unsigned)type, x,
                    y, z, radius, shake);
}

void rpc_stunt_bonus(RPCParameters *r)  // 104
{
    READ_RPC(r);
    bool enable = false;
    if (!bs.Read(enable))
        return;
    // S9k B4: R5 CGame::EnableStuntBonus (global $709 skrip SA-MP; client lama: kosong)
    const bool set = game::stunt_bonus(enable);
    mc_samp_log("EnableStuntBonusForPlayer: %s (%s)", enable ? "on" : "off",
                set ? "SA-MP script global $709 set" : "main.scm has no SA-MP stunt global, not changed");
}

// ---- S9b
constexpr uint8_t NoTeam = 255;             // NO_TEAM
constexpr uint16_t NoPlayer = 0xFFFF;       // INVALID_PLAYER_ID
constexpr uint32_t WeaponKnife = 4;
constexpr float MaxOffset = 300.0f;         // client lama StoreBulletSyncData
constexpr float WorldLimit = 20000.0f;      // open.mp: asal tembakan luar dunia ditolak

uint8_t LocalTeam = NoTeam;
uint32_t BulletsSent = 0, BulletsReceived = 0, Damages = 0;
unsigned SendLogs = 0, ReceiveLogs = 0, MeLogs = 0, DamageLogs = 0, FriendlyLogs = 0, BadLogs = 0;

const char *hit_name(uint8_t type)
{
    switch (type)
    {
    case 0:
        return "nothing";
    case 1:
        return "player";
    case 2:
        return "vehicle";
    case 3:
        return "object";
    case 4:
        return "player object";
    default:
        return "?";
    }
}

bool finite_bullet(const Bullet &b)
{
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(b.origin[i]) || !std::isfinite(b.hit[i]) || !std::isfinite(b.offset[i]))
            return false;
    return true;
}

bool inside(const float v[3], float limit)
{
    return std::fabs(v[0]) <= limit && std::fabs(v[1]) <= limit && std::fabs(v[2]) <= limit;
}

// client lama MC_SameTeam: pasukan sama (bukan NO_TEAM) = tiada rosak antara dua pemain tu
bool same_team(uint16_t other)
{
    return other < MaxPlayers && LocalTeam != NoTeam && remote_team(other) == LocalTeam;
}

void write_bullet(RakNet::BitStream &bs, const Bullet &b)
{
    bs.Write(b.type);
    bs.Write(b.id);
    for (int i = 0; i < 3; ++i)
        bs.Write(b.origin[i]);
    for (int i = 0; i < 3; ++i)
        bs.Write(b.hit[i]);
    for (int i = 0; i < 3; ++i)
        bs.Write(b.offset[i]);
    bs.Write(b.weapon);
}

bool read_bullet(RakNet::BitStream &bs, Bullet &b)
{
    if (!bs.Read(b.type) || !bs.Read(b.id))
        return false;
    for (int i = 0; i < 3; ++i)
        if (!bs.Read(b.origin[i]))
            return false;
    for (int i = 0; i < 3; ++i)
        if (!bs.Read(b.hit[i]))
            return false;
    for (int i = 0; i < 3; ++i)
        if (!bs.Read(b.offset[i]))
            return false;
    return bs.Read(b.weapon);
}

// "player NAME (id N)", "vehicle N", "the world" (jenis 0 kena sesuatu), "nothing" (offset 0: tak kena apa-apa)
void target_text(const Bullet &b, char *out, size_t size)
{
    if (b.type == 1 && b.id < MaxPlayers)
    {
        char name[64];
        remote_name(b.id, name, sizeof(name));
        snprintf(out, size, "player %s (id %u)", name, (unsigned)b.id);
    }
    else if (b.type != 0)
        snprintf(out, size, "%s %u%s", hit_name(b.type), (unsigned)b.id, b.type >= 3 ? " (objects: S12)" : "");
    else
        snprintf(out, size, "%s",
                 b.offset[0] == 0.0f && b.offset[1] == 0.0f && b.offset[2] == 0.0f ? "nothing" : "the world");
}

// 206 dari server: peluru pemain lain (open.mp hantar ke pemain yang ada penembak dalam strim, kecuali penembak)
void packet_bullet(Packet *p)
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0;
    uint16_t shooter = 0;
    Bullet b;
    if (!bs.Read(packet) || !bs.Read(shooter) || !read_bullet(bs, b))
        return;
    const uint16_t me = settings().my_id;
    if (shooter >= MaxPlayers || shooter == me || b.type > 4 || !finite_bullet(b) || !inside(b.origin, WorldLimit) ||
        !inside(b.hit, WorldLimit) || (b.type != 0 && !inside(b.offset, MaxOffset)))
    {
        if (++BadLogs <= 10)
            mc_samp_log("bullet sync from id %u ignored: invalid data (type %u, weapon %u)", (unsigned)shooter,
                        (unsigned)b.type, (unsigned)b.weapon);
        return;
    }
    ++BulletsReceived;
    const bool spawned = local_player_spawned();
    const bool team = same_team(shooter);
    const uint16_t car = vehicles_local_driven();
    const bool on_me = b.type == 1 && b.id == me;
    const bool in_car = b.type == 2 && b.id != NoVehicle &&
                        (b.id == car || vehicles_local_passenger_seat(b.id) != 0);
    const bool hurt_me = spawned && !team && (on_me || in_car);  // untuk log; rosak sebenar = GTA + pintu #38
    // EnableVehicleFriendlyFire (InitGame): kenderaan rakan sepasukan tak boleh dirosakkan
    const bool car_blocked = combat_vehicle_blocked(shooter);
    const bool hurt_vehicle = spawned && b.type == 2 && car != NoVehicle && b.id == car && !car_blocked;
    // S9e: ped penembak tembak semula peluru GTA (garis lalu titik kena dia); sebelum spawn ped kita tak boleh kena
    const bool shown = game::remote_bullet(shooter, b, spawned, !car_blocked);

    const bool mine = on_me || in_car;
    if (!(mine ? ++MeLogs <= 200 : (++ReceiveLogs <= 30 || BulletsReceived % 100 == 0)))
        return;
    char name[64], target[80], result[96];
    remote_name(shooter, name, sizeof(name));
    target_text(b, target, sizeof(target));
    if (on_me && hurt_me)
        snprintf(result, sizeof(result), "hit me (damage)");
    else if (on_me && team)
        snprintf(result, sizeof(result), "hit me: same team %u, no damage (friendly fire)", (unsigned)LocalTeam);
    else if (on_me)
        snprintf(result, sizeof(result), "hit me: not spawned, no damage");
    else if (in_car)
        snprintf(result, sizeof(result), "hit my vehicle %u%s", (unsigned)b.id,
                 hurt_vehicle  ? " (vehicle damage)"
                 : car_blocked ? " (same team, vehicle friendly fire: no damage)"
                 : team        ? " (same team: I am not hurt)"
                               : "");
    else
        snprintf(result, sizeof(result), "hit %s", target);
    mc_samp_log("bullet from %s (id %u): weapon %u, %s at (%.2f, %.2f, %.2f)%s", name, (unsigned)shooter,
                (unsigned)b.weapon, result, b.hit[0], b.hit[1], b.hit[2], shown ? "" : " (shooter not streamed: not shown)");
}
}  // namespace

void register_combat_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrCreateExplosion, rpc_explosion);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrEnableStuntBonus, rpc_stunt_bonus);
}

bool combat_packet(Packet *p)
{
    if (!p || !p->length || p->data[0] != ID_BULLET_SYNC)
        return false;
    packet_bullet(p);
    return true;
}

void combat_reset()
{
    LocalTeam = NoTeam;
    BulletsSent = BulletsReceived = Damages = 0;
    SendLogs = ReceiveLogs = MeLogs = DamageLogs = FriendlyLogs = BadLogs = 0;
}

// jenis bahagian ped GTA (ePedPieceTypes) = bahagian badan SA-MP untuk 3..9 (badan, pinggang, lengan kiri / kanan,
// kaki kiri / kanan, kepala). 0..2 sfera kolisi ringkas (kaki, tengah, kepala) dan lain-lain (jatuh, letupan) ditukar:
// open.mp tolak RPC 115 di luar 3..9 (client lama hantar mentah = rosak itu hilang di server).
uint32_t samp_body_part(uint32_t piece)
{
    if (piece >= 3 && piece <= 9)
        return piece;
    if (piece == 2)
        return 9;
    if (piece == 0)
        return 7;
    return 3;
}

void combat_local_team(uint8_t team, const char *from)
{
    if (team == LocalTeam)
        return;
    mc_samp_log("my team: %u -> %u (%s)%s", (unsigned)LocalTeam, (unsigned)team, from,
                team == NoTeam ? " = NO_TEAM, everyone can hurt me" : ": players in this team cannot hurt each other");
    LocalTeam = team;
}

void combat_local_bullet(const Bullet &b)
{
    if (state() != State::Connected || !client() || !local_player_spawned() || b.type > 4 || !finite_bullet(b))
        return;
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_BULLET_SYNC);
    write_bullet(bs, b);
    client()->Send(&bs, HIGH_PRIORITY, UNRELIABLE_SEQUENCED, 0);
    ++BulletsSent;
    if (++SendLogs > 30 && BulletsSent % 100 != 0)
        return;
    char target[80];
    target_text(b, target, sizeof(target));
    mc_samp_log("bullet sync sent (packet 206) #%u: weapon %u, hit %s at (%.2f, %.2f, %.2f), offset (%.2f, %.2f, %.2f)",
                BulletsSent, (unsigned)b.weapon, target, b.hit[0], b.hit[1], b.hit[2], b.offset[0], b.offset[1],
                b.offset[2]);
}

bool combat_vehicle_blocked(uint16_t other)
{
    return same_team(other) && settings().vehicle_friendly_fire != 0;
}

bool combat_local_damage(bool taking, uint16_t other, float amount, uint32_t weapon, uint32_t bodypart)
{
    // rosak 0 (contoh detik lemas pertama): GTA tak tolak apa-apa, tiada RPC. Kecuali pisau: bunuh dari belakang = 0.0 masa
    // mula, 1833.33 masa habis (SA-MP PC); sistem rosak server (weapon-config) kenal tikaman tu dari 0.0
    const bool stab = amount == 0.0f && weapon == WeaponKnife;
    if (state() != State::Connected || !local_player_spawned() || !std::isfinite(amount) || (amount <= 0.0f && !stab))
        return false;
    if (other >= MaxPlayers || other == settings().my_id)
        other = NoPlayer;  // rosak sendiri (letupan sendiri, jatuh, lemas): tiada penyerang
    if (!taking && other == NoPlayer)
        return false;
    char name[64] = "no player";
    if (other != NoPlayer)
        remote_name(other, name, sizeof(name));
    const uint32_t part = samp_body_part(bodypart);
    RakNet::BitStream bs;
    bs.Write(taking);
    bs.Write(other);
    bs.Write(amount);
    bs.Write(weapon);
    bs.Write(part);
    send_rpc(&RPC_PlayerGiveTakeDamage, bs, RELIABLE_ORDERED);
    ++Damages;
    // Rakan sepasukan: SA-MP 0.3.7 lapor dulu (OnPlayerGiveDamage / OnPlayerTakeDamage tetap dipanggil, server dengan
    // sistem rosak sendiri bergantung pada ni), lepas tu rosak dibatalkan dalam game
    if (same_team(other))
    {
        if (++FriendlyLogs <= 40)
            mc_samp_log("friendly fire: %s (id %u) is in my team %u, no damage %s (weapon %u, %.2f, RPC 115 sent)", name,
                        (unsigned)other, (unsigned)LocalTeam, taking ? "to me" : "given", (unsigned)weapon, amount);
        return true;
    }
    // Bot server (ConnectNPC): dilapor sahaja, badan dia tak bertindak balas (SA-MP PC + client Android lama)
    const bool npc = !taking && player(other).npc;
    if (++DamageLogs <= 60 || Damages % 100 == 0)
        mc_samp_log("%s %s (id %u): %.2f, weapon %u, body part %u (RPC 115 sent)%s", taking ? "TakeDamage from" : "GiveDamage to",
                    name, (unsigned)other, amount, (unsigned)weapon, (unsigned)part,
                    npc ? ", NPC: no reaction in the game like SA-MP" : "");
    return npc;
}
}  // namespace mcsamp
