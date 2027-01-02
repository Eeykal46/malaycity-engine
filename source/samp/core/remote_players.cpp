// C++, source/samp/core/remote_players.cpp, semua platform (tiada kod GTA)
// S3 pemain lain. Rujukan: client lama net/netgame.cpp (Packet_PlayerSync, Packet_MarkersSync), net/scriptrpc.cpp
// (WorldPlayerAdd/Remove, SetPlayerName/Color/Team, ShowNameTag), open.mp NetCode core.hpp (format bait).
// Ped pemain lain = boneka jambatan game (game.h remote_*): kedudukan + laju dari sync, tiada CPad / hook.
#include "remote_players.h"
#include "player_objects.h"

#include "nametags.h"

#include "client_settings.h"
#include "combat.h"
#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "numbers.h"
#include "player_state.h"
#include "special_action.h"
#include "spectate.h"
#include "text.h"
#include "vehicles.h"
#include "vehicle_weapons.h"
#include "weapons.h"

#include "PacketEnumerations.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace mcsamp
{
namespace
{
// RPC 48 tiada dalam senarai SAMPRPC vendor. Server 0.3.7 (samp-server, open.mp) TAK hantar RPC ni: dunia maya cuma
// di server (pemain lain StreamOut / StreamIn). Client lama: "RPC_SetPlayerVirtualWorld - 03DL only". Disimpan untuk
// server 0.3.DL, log sahaja.
int RPC_SetPlayerVirtualWorld = 48;

struct Remote
{
    bool streamed = false;
    bool dead = false;      // S16b: RPC 166, sampai StreamIn semula
    bool show_tag = true;   // ShowPlayerNameTagForPlayer
    uint8_t team = 255;
    int32_t skin = 0;
    OnFoot last;
    uint16_t pressed = 0;   // kekunci dalam mana-mana paket sejak frame lepas
    bool has_sync = false;
    uint32_t sync_count = 0;
    bool marker = false;    // blip luar strim (208) sedang ditunjuk
    uint16_t surf = 0;      // S8c: kenderaan yang ditumpang dalam sync terakhir (log bila berubah)
    uint32_t synced_at = 0;  // S19a: StreamIn atau sync terakhir (207 / 200 / 211)
    bool moving = false;
    bool idle = false;
};

Remote Remotes[MaxPlayers];
int32_t World = 0;          // dunia maya pemain sendiri (RPC 48)
uint32_t MarkerLogs = 0;
uint32_t SurfLogs = 0;
uint32_t IdleLogs = 0;
constexpr uint32_t IdleMs = 3000, IdleMovingMs = 1500;  // SA-MP PC
constexpr uint32_t SilentMs = 1000;
constexpr uint16_t KeyFire = 4, KeySecondary = 16;

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch()).count();
}

bool valid_id(unsigned id)
{
    return id < (unsigned)MaxPlayers && id != settings().my_id;
}

bool finite3(float a, float b, float c)
{
    return std::isfinite(a) && std::isfinite(b) && std::isfinite(c);
}

void name_of(uint16_t id, char *out, size_t size)
{
    ascii_gta(player(id).name, out, size);
    if (!out[0] && size > 1)
        snprintf(out, size, "?");  // RPC sampai sebelum ServerJoin pemain tu
}

// health/armour sync dari server: satu bait, 4 bit atas health, 4 bit bawah armour (0xF = 100, n * 7)
uint8_t nibble_value(uint8_t v)
{
    return v == 0xF ? 100 : (uint8_t)(v * 7);
}

void destroy(uint16_t id)
{
    Remote &r = Remotes[id];
    if (r.streamed)
    {
        game::remote_destroy(id);
        spectate_player_removed(id);  // S16b: kamera yang ikut dia dipasang semula pada ped baru
        remote_state_stream_out(id);  // S5: animasi yang menunggu pustaka untuk ped ni dibatal
        remote_special_reset(id);     // S5b: aksi + animasi sync pemain ni dilupakan
        remote_weapon_reset(id);      // S5c: senjata + aim dipakai semula pada ped baru
        remote_vehicle_weapons_reset(id);  // S9g
    }
    vehicles_remote_reset(id);        // S6b: keadaan kenderaan pemain ni
    player_objects_clear(id);         // S12c: objek tulang (server hantar semula bila stream masuk)
    const bool marker = r.marker;
    r = Remote();
    if (marker)
        game::remote_marker(id, false, 0.0f, 0.0f, 0.0f, 0);
}

// ---------------------------------------------------------------- RPC server -> client

void rpc_stream_in(RPCParameters *r)  // 32
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t team = 255, style = 4;
    uint32_t skin = 0, color = 0;
    float x = 0, y = 0, z = 0, angle = 0;
    if (!bs.Read(id) || !bs.Read(team) || !bs.Read(skin) || !bs.Read(x) || !bs.Read(y) || !bs.Read(z) ||
        !bs.Read(angle) || !bs.Read(color) || !bs.Read(style))
        return;
    // S5: skil senjata 11 jenis (u16, 0.3.7; client lama wUnkData). Tiada (server lama) = 0.
    uint16_t skills[11] = {};
    for (uint16_t &s : skills)
        if (!bs.Read(s))
            s = 0;
    if (!valid_id(id) || !world_position(x, y, z) || !angle_value(angle))
    {
        mc_samp_log("StreamIn: invalid data (id %u), ignored", (unsigned)id);
        return;
    }
    if (Remotes[id].streamed)
        destroy(id);
    Remote &rem = Remotes[id];
    if (rem.marker)
    {
        // blip koordinat luar strim (208) diganti blip ikut ped
        game::remote_marker(id, false, 0.0f, 0.0f, 0.0f, 0);
        rem.marker = false;
    }
    rem.streamed = true;
    rem.team = team;
    rem.skin = (int32_t)skin;
    rem.last = OnFoot();
    rem.last.x = x;
    rem.last.y = y;
    rem.last.z = z;
    remote_synced(id, false);  // dia tengah jeda: ikon keluar 3 saat selepas ni (PC: terus, sampai sync pertama)
    Player *p = player_slot(id);
    if (p && color)
        p->color = color;  // PC: 0 = warna yang sedia ada dikekalkan
    RemoteInfo info;
    info.id = id;
    info.skin = (int32_t)skin;
    info.x = x;
    info.y = y;
    info.z = z;
    info.angle = angle;
    info.color = player_color(id);
    info.team = team;
    info.fighting_style = style;
    const bool ok = game::remote_create(info);
    if (ok)
        remote_state_stream_in(id, skills, style);  // S5: skil disimpan, gaya lawan pada ped
    char name[64];
    name_of(id, name, sizeof(name));
    mc_samp_log("StreamIn: %s (id %u) skin %u at (%.2f, %.2f, %.2f) angle %.1f, team %u, color %08X, fighting style %u, "
                "pistol skill %u%s", name, (unsigned)id, (unsigned)skin, x, y, z, angle, (unsigned)team, (unsigned)color,
                (unsigned)style, (unsigned)skills[0], ok ? "" : " (ped NOT created)");
}

// S9a: RPC 166 WorldPlayerDeath (client lama netrpc WorldPlayerDeath -> CRemotePlayer::HandleDeath: SetDead, keadaan
// WASTED, data sync dibuang). open.mp hantar ke semua kecuali yang mati; mayat kekal sampai strim semula masa spawn.
void rpc_player_death(RPCParameters *r)  // 166
{
    READ_RPC(r);
    uint16_t id = 0;
    if (!bs.Read(id) || !valid_id(id))
        return;
    char name[64];
    name_of(id, name, sizeof(name));
    remote_weapon_reset(id);
    remote_vehicle_weapons_reset(id);  // S9g
    Remotes[id].dead = Remotes[id].streamed;
    const bool shown = game::remote_die(id);
    vehicles_remote_died(id);
    mc_samp_log("WorldPlayerDeath: %s (id %u) died%s", name, (unsigned)id,
                shown ? ", death animation" : " (no ped: not streamed)");
}

void rpc_stream_out(RPCParameters *r)  // 163
{
    READ_RPC(r);
    uint16_t id = 0;
    if (!bs.Read(id) || !valid_id(id))
        return;
    char name[64];
    name_of(id, name, sizeof(name));
    mc_samp_log("StreamOut: %s (id %u), %u on-foot syncs received", name, (unsigned)id, (unsigned)Remotes[id].sync_count);
    destroy(id);
}

void rpc_set_name(RPCParameters *r)  // 11: u16 id, u8 panjang + nama, u8 berjaya
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t length = 0, success = 0;
    if (!bs.Read(id) || !bs.Read(length) || length == 0 || length > MaxPlayerName)
        return;
    char name[MaxPlayerName + 1] = {};
    if (!bs.Read(name, length))
        return;
    bs.Read(success);
    Player *p = player_slot(id);
    if (!p)
        return;
    if (!success && id != settings().my_id)
        return;  // PC: berjaya 0 = nama pemain lain tak ditukar (hanya nama sendiri)
    char old[64], fresh[64];
    ascii_gta(p->name, old, sizeof(old));
    ascii_gta(name, fresh, sizeof(fresh));
    memcpy(p->name, name, sizeof(p->name));
    p->name[MaxPlayerName] = 0;
    mc_samp_log("SetPlayerName: id %u \"%s\" -> \"%s\"%s", (unsigned)id, old, fresh,
                id == settings().my_id ? " (self)" : "");
}

void rpc_set_color(RPCParameters *r)  // 72: u16 id, u32 RGBA
{
    READ_RPC(r);
    uint16_t id = 0;
    uint32_t color = 0;
    if (!bs.Read(id) || !bs.Read(color))
        return;
    Player *p = player_slot(id);
    if (!p)
        return;
    p->color = color;
    char name[64];
    name_of(id, name, sizeof(name));
    mc_samp_log("SetPlayerColor: %s (id %u) %08X", name, (unsigned)id, (unsigned)color);
    if (id < MaxPlayers && (Remotes[id].streamed || Remotes[id].marker))
        game::remote_color(id, player_color(id));  // blip luar strim pun terus bertukar (PC: jadual warna)
}

void rpc_show_tag(RPCParameters *r)  // 80: u16 id, u8 tunjuk
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t show = 1;
    if (!bs.Read(id) || !bs.Read(show) || id >= MaxPlayers)
        return;
    Remotes[id].show_tag = show != 0;
    char name[64];
    name_of(id, name, sizeof(name));
    mc_samp_log("ShowPlayerNameTagForPlayer: %s (id %u) %s", name, (unsigned)id, show ? "shown" : "hidden");
}

void rpc_set_team(RPCParameters *r)  // 69: u16 id, u8 pasukan
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t team = 255;
    if (!bs.Read(id) || !bs.Read(team) || id >= MaxPlayers)
        return;
    Remotes[id].team = team;
    char name[64];
    name_of(id, name, sizeof(name));
    mc_samp_log("SetPlayerTeam: %s (id %u) team %u", name, (unsigned)id, (unsigned)team);
    if (id == settings().my_id)
        combat_local_team(team, "SetPlayerTeam");  // S9b: open.mp hantar RPC 69 ke pemain tu juga (friendly fire)
}

void rpc_set_world(RPCParameters *r)  // 48: i32 dunia maya pemain sendiri
{
    READ_RPC(r);
    int32_t w = 0;
    if (!bs.Read(w))
        return;
    World = w;
    mc_samp_log("SetPlayerVirtualWorld: %d", (int)w);
}

// ---------------------------------------------------------------- paket

void packet_onfoot(Packet *p)  // 207 server -> client
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0;
    uint16_t id = 0;
    bs.Read(packet);
    if (!bs.Read(id) || !valid_id(id) || !Remotes[id].streamed)
        return;
    OnFoot d;
    bool has = false;
    bs.Read(has);
    if (has)
        bs.Read(d.lr);
    has = false;
    bs.Read(has);
    if (has)
        bs.Read(d.ud);
    bs.Read(d.keys);
    bs.Read(d.x);
    bs.Read(d.y);
    bs.Read(d.z);
    bs.ReadNormQuat(d.qw, d.qx, d.qy, d.qz);
    uint8_t hp = 0;
    bs.Read(hp);
    d.health = nibble_value(hp >> 4);
    d.armour = nibble_value(hp & 0x0F);
    bs.Read(d.weapon);
    bs.Read(d.special_action);
    bs.ReadVector(d.vx, d.vy, d.vz);
    has = false;
    bs.Read(has);
    if (has)
    {
        bs.Read(d.surf_id);
        bs.Read(d.sx);
        bs.Read(d.sy);
        bs.Read(d.sz);
    }
    has = false;
    if (bs.Read(has) && has)
        bs.Read(d.animation);
    if (!finite3(d.x, d.y, d.z) || !speed_value(d.vx, d.vy, d.vz) || !std::isfinite(d.qw) || std::fabs(d.x) > 20000.0f ||
        std::fabs(d.y) > 20000.0f || std::fabs(d.z) > 20000.0f)
        return;  // data rosak dibuang (client lama MC_PosOk / MC_VelOk)
    if (Remotes[id].dead)
    {
        game::remote_body(id, d);
        return;
    }
    vehicles_remote_onfoot(id, d);  // S6b: dalam kenderaan di sini = keluar (R5)
    remote_synced(id, d.vx != 0.0f || d.vy != 0.0f || d.vz != 0.0f);
    Remote &r = Remotes[id];
    r.last = d;
    r.pressed |= d.keys;
    r.has_sync = true;
    if (++r.sync_count == 1)
    {
        char name[64];
        name_of(id, name, sizeof(name));
        mc_samp_log("on-foot sync from %s (id %u): pos (%.2f, %.2f, %.2f), health %u, armour %u, weapon %u", name,
                    (unsigned)id, d.x, d.y, d.z, (unsigned)d.health, (unsigned)d.armour, (unsigned)(d.weapon & 0x3F));
    }
    if (d.surf_id != r.surf)
    {
        // S8c: pemain ni mula / henti menumpang (jambatan letak ped di matriks kenderaan x offset setiap frame)
        if (++SurfLogs <= 40 || SurfLogs % 50 == 0)
        {
            char name[64];
            name_of(id, name, sizeof(name));
            if (d.surf_id == 0)
                mc_samp_log("%s (id %u) stopped surfing (%s %u)", name, (unsigned)id,
                            r.surf < MaxVehicles ? "vehicle" : "object",
                            (unsigned)(r.surf < MaxVehicles ? r.surf : r.surf - MaxVehicles));
            else if (d.surf_id < MaxVehicles)
                mc_samp_log("%s (id %u) surfing on vehicle %u, offset (%.2f, %.2f, %.2f)", name, (unsigned)id,
                            (unsigned)d.surf_id, d.sx, d.sy, d.sz);
            else
                mc_samp_log("%s (id %u) surfing on object %u, offset (%.2f, %.2f, %.2f)", name, (unsigned)id,
                            (unsigned)(d.surf_id - MaxVehicles), d.sx, d.sy, d.sz);
        }
        r.surf = d.surf_id;
    }
    game::remote_onfoot(id, d);
}

void packet_markers(Packet *p)  // 208: u32 bilangan, setiap satu: u16 id, bit ada, [i16 x y z]
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0;
    uint32_t count = 0;
    bs.Read(packet);
    if (!bs.Read(count) || count > (uint32_t)MaxPlayers)
        return;
    unsigned shown = 0;
    for (uint32_t i = 0; i < count; ++i)
    {
        uint16_t id = 0;
        bool active = false;
        int16_t x = 0, y = 0, z = 0;
        if (!bs.Read(id) || !bs.Read(active))
            break;
        if (active && (!bs.Read(x) || !bs.Read(y) || !bs.Read(z)))
            break;
        if (!valid_id(id))
            continue;
        Remote &r = Remotes[id];
        // pemain dalam strim sudah ada blip ikut ped (jambatan game); blip koordinat hanya bila luar strim
        const bool want = active && !r.streamed;
        if (want)
        {
            ++shown;
            game::remote_marker(id, true, x, y, z, player_color(id));  // tiada warna dari server = warna lalai SA-MP
        }
        else if (r.marker)
            game::remote_marker(id, false, 0.0f, 0.0f, 0.0f, 0);
        r.marker = want;
    }
    if (++MarkerLogs <= 2)
        mc_samp_log("MarkersSync: %u players, %u blips outside stream", (unsigned)count, shown);
}
// S19a: pemain yang berhenti hantar sync (jeda, tutup app, talian putus) ditanda sampai sync seterusnya
void idle_process(uint32_t now)
{
    for (int i = 0; i < MaxPlayers; ++i)
    {
        Remote &r = Remotes[i];
        const uint32_t quiet = now - r.synced_at;
        const bool idle = r.streamed && !r.dead && quiet > (r.moving ? IdleMovingMs : IdleMs);
        if (idle == r.idle)
            continue;
        r.idle = idle;
        if (!player(i).npc && (++IdleLogs <= 40 || IdleLogs % 100 == 0))
        {
            char name[64];
            name_of((uint16_t)i, name, sizeof(name));
            if (idle)
                mc_samp_log("%s (id %d) is idle: no sync for %.1f s", name, i, quiet / 1000.0f);
            else
                mc_samp_log("%s (id %d) is not idle any more", name, i);
        }
    }
}
}  // namespace

void register_remote_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_WorldPlayerAdd, rpc_stream_in);
    k->RegisterAsRemoteProcedureCall(&RPC_WorldPlayerDeath, rpc_player_death);  // S9a
    k->RegisterAsRemoteProcedureCall(&RPC_WorldPlayerRemove, rpc_stream_out);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerName, rpc_set_name);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerColor, rpc_set_color);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrShowNameTag, rpc_show_tag);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetPlayerTeam, rpc_set_team);
    k->RegisterAsRemoteProcedureCall(&RPC_SetPlayerVirtualWorld, rpc_set_world);
}

bool remote_players_packet(Packet *p)
{
    if (!p || !p->length)
        return false;
    switch (p->data[0])
    {
    case ID_PLAYER_SYNC:
        packet_onfoot(p);
        return true;
    case ID_MARKERS_SYNC:
        packet_markers(p);
        return true;
    default:
        return false;
    }
}

void remote_players_process()
{
    const uint32_t now = now_ms();
    idle_process(now);
    // S5b: special action + animasi dari sync 207 dulu (task GTA), baru gerak ped ikut kedudukan sync
    for (int i = 0; i < MaxPlayers; ++i)
    {
        Remote &r = Remotes[i];
        // S6b: dalam kenderaan = sync 207 terakhir sudah lama; aksi + senjata atas kaki tunggu sync 207 baru
        if (r.streamed && r.has_sync && !vehicles_remote_in_vehicle((uint16_t)i))
        {
            OnFoot d = r.last;
            // Talian tersekat, lalu beberapa paket sampai serentak: butang yang ditekan DAN dilepas antaranya tetap nampak satu
            // frame. Tiada paket lebih sesaat (yang berdiri pun hantar 500 ms sekali): dia tak lagi menembak
            d.keys |= r.pressed;
            if (now - r.synced_at > SilentMs)
                d.keys &= (uint16_t)~(KeyFire | KeySecondary);
            remote_special_process((uint16_t)i, d.special_action, d.animation);
            remote_weapon_process((uint16_t)i, d);  // S5c: senjata di tangan, bidik, tembak (visual)
        }
        else if (r.streamed)
            vehicles_remote_seat_due((uint16_t)i);
        r.pressed = 0;
    }
    game::remote_process();
}

void remote_players_reset()
{
    unsigned n = 0;
    for (int i = 0; i < MaxPlayers; ++i)
    {
        if (Remotes[i].streamed || Remotes[i].marker)
        {
            ++n;
            destroy((uint16_t)i);
        }
        Remotes[i] = Remote();
    }
    World = 0;
    MarkerLogs = 0;
    if (n)
        mc_samp_log("other players: %u removed (disconnect / gmx)", n);
}

void remote_player_quit(uint16_t id)
{
    if (id < MaxPlayers && (Remotes[id].streamed || Remotes[id].marker))
        destroy(id);
}

int remote_streamed_count()
{
    int n = 0;
    for (const Remote &r : Remotes)
        n += r.streamed ? 1 : 0;
    return n;
}

bool remote_streamed(uint16_t id)
{
    return id < MaxPlayers && Remotes[id].streamed;
}

bool remote_dead(uint16_t id)
{
    return id < MaxPlayers && Remotes[id].dead;
}

void remote_synced(uint16_t id, bool moving)
{
    if (id >= MaxPlayers)
        return;
    Remotes[id].synced_at = now_ms();
    Remotes[id].moving = moving;
}

bool remote_idle(uint16_t id)
{
    return id < MaxPlayers && Remotes[id].idle;
}

void remote_health_sync(uint16_t id, uint8_t health, uint8_t armour)
{
    if (id >= MaxPlayers || !Remotes[id].streamed)
        return;
    Remotes[id].last.health = health;
    Remotes[id].last.armour = armour;
}

void remote_skin_rpc(uint16_t id, int32_t skin)
{
    if (id >= MaxPlayers)
        return;
    Remotes[id].skin = skin;
    if (Remotes[id].streamed)
        game::remote_skin(id, skin);
}

TagInfo remote_tag(uint16_t id)
{
    TagInfo t;
    if (id >= MaxPlayers || !Remotes[id].streamed)
        return t;
    const Remote &r = Remotes[id];
    t.show = r.show_tag && settings().show_nametags;
    t.health = r.has_sync ? (float)r.last.health : 100.0f;
    t.armour = r.has_sync ? (float)r.last.armour : 0.0f;
    return t;
}

int32_t virtual_world()
{
    return World;
}

// nametags.h: data nametag satu pemain lain untuk jambatan game
bool nametag_of(uint16_t id, Nametag &tag)
{
    if (!remote_streamed(id))
        return false;
    const TagInfo t = remote_tag(id);
    if (!t.show)
        return false;
    const Player &p = player(id);
    if (p.npc)
        return false;  // bot server (ConnectNPC) tiada nametag (SA-MP PC + client Android lama)
    char name[MaxPlayerName + 1];
    int n = 0;
    for (const char *c = p.name; *c && n < MaxPlayerName; ++c)
        name[n++] = (unsigned char)*c >= 32 && *c != 127 ? *c : '?';
    name[n] = 0;
    snprintf(tag.text, sizeof(tag.text), "%s (%u)", n ? name : "?", (unsigned)id);
    tag.rgba = player_color(id) | 0xFF;  // alfa warna pemain (blip) tak sorok nama; 0 = warna lalai SA-MP ikut id
    tag.health = t.health;
    tag.armour = t.armour;
    tag.idle = Remotes[id].idle && client_settings().nametag_status;
    return true;
}
void remote_name(uint16_t id, char *out, size_t size)
{
    name_of(id, out, size);
}

uint8_t remote_team(uint16_t id)
{
    return id < MaxPlayers ? Remotes[id].team : (uint8_t)255;
}

}  // namespace mcsamp
