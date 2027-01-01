// C++, source/samp/core/spectate.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S16b spectate (spectate.h). Ikut client SA-MP PC 0.3.7 + client Android lama (CLocalPlayer::ToggleSpectating,
// ProcessSpectating, SpectatePlayer, SpectateVehicle); format disemak dengan open.mp (Shared/NetCode/core.hpp).
// - 124 hidup: tiada sync 207 / 200 / 211 / 209, hanya 212 (kayu bedik, kekunci, kedudukan kamera) + aim 203 selepasnya.
//   Badan sendiri disimpan 20 m atas kamera, nyawa 100, HUD disorok. Tanpa sasaran: kamera (50, 50, 50) -> (60, 60, 50).
// - 126 / 127: sasaran mesti ada dalam strim; pemain mati, keluar strim atau kenderaan hilang = tiada sasaran semula.
// - 124 mati (atau pemain yang ditonton keluar server): spawn terus, atau pilih kelas bila ForceClassSelection.
// Lain dari PC, supaya hasil tak bergantung pada paket mana jatuh dalam frame mana (frame telefon lebih panjang):
// - sasaran dibuang + dicipta semula dalam satu frame (dia spawn semula): kamera dipasang pada yang baru; PC terlepas pandang
//   dan kameranya kembali ke badan sendiri yang disimpan di atas (kamera memanjat ke langit);
// - 158 (SetPlayerCameraLookAt) dalam frame sama dengan 124 dikekalkan; PC menindihnya dengan pandangan (50, 50, 50);
// - 81 (AttachCameraToObject) sesudah pandangan kosong itu dipapar = kamera bebas semula; PC tersekat ke satu arah.
#include "spectate.h"

#include "camera.h"
#include "game.h"
#include "keys.h"
#include "local_player.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "remote_players.h"
#include "special_action.h"
#include "surfing.h"
#include "sync_rate.h"
#include "vehicles.h"
#include "weapons.h"

#include "PacketEnumerations.h"

#include <cmath>
#include <cstdio>

namespace mcsamp
{
namespace
{
enum class Target : uint8_t
{
    None,
    Player,
    Vehicle,
};

constexpr uint8_t ModeFixed = 2, ModeSide = 3;  // SPECTATE_MODE_FIXED / SIDE (1 = NORMAL)
constexpr float EmptyView[3] = {50.0f, 50.0f, 50.0f}, EmptyLook[3] = {60.0f, 60.0f, 50.0f};  // PC: tiada sasaran

bool On;       // m_bIsSpectating
bool Begun;    // badan sendiri sudah disimpan, keadaan jalan kaki / kenderaan ditutup
Target Kind = Target::None;
uint16_t Id;
uint8_t Mode;
bool Applied;  // m_bSpectateProcessed: kamera sudah pada sasaran
bool Showing;  // kamera sedang ikut sasaran (belum diambil kamera skrip lain)
bool Empty;    // yang dipapar = pandangan kosong (50, 50, 50) kita
uint32_t LastSync, LastAim;
bool HasSync;
game::SpectatorInput Sent;
unsigned KeyLogs;
char Status[48];

const char *mode_name(uint8_t mode)
{
    return mode == ModeFixed ? "fixed" : mode == ModeSide ? "side" : "normal";
}

void set_target(Target kind, uint16_t id, uint8_t mode)
{
    Kind = kind;
    Id = id;
    Mode = mode;
    Applied = Showing = false;
}

void stop(const char *why)
{
    On = false;
    HasSync = false;
    Begun = Empty = false;
    set_target(Target::None, 0, 0);
    game::spectate_end();
    mc_samp_log("spectating off: %s", why);
}

// ToggleSpectating(FALSE) PC: spawn terus atau pilih kelas
void leave(const char *why)
{
    stop(why);
    local_player_after_spectating();
}

void rpc_toggle(RPCParameters *r)  // 124: u32 hidup
{
    READ_RPC(r);
    uint32_t on = 0;
    if (!bs.Read(on))
        return;
    if (!on)
    {
        if (On)
            leave("TogglePlayerSpectating 0");
        else
            mc_samp_log("TogglePlayerSpectating 0: not spectating");
        return;
    }
    mc_samp_log("TogglePlayerSpectating 1%s", On ? " (already spectating, target cleared)" : "");
    On = true;
    set_target(Target::None, 0, 0);
}

void rpc_player(RPCParameters *r)  // 126: u16 pemain, u8 mod
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t mode = 1;
    if (!bs.Read(id))
        return;
    bs.Read(mode);
    char name[64];
    remote_name(id, name, sizeof(name));
    const char *const why = id >= MaxPlayers || !remote_streamed(id) ? "not streamed in" : remote_dead(id) ? "dead" : nullptr;
    if (!why)
        set_target(Target::Player, id, mode);
    mc_samp_log("PlayerSpectatePlayer %s (id %u), %s view%s%s", name, (unsigned)id, mode_name(mode),
                why ? " ignored: player is " : "", why ? why : "");
}

void rpc_vehicle(RPCParameters *r)  // 127: u16 kenderaan, u8 mod
{
    READ_RPC(r);
    uint16_t id = 0;
    uint8_t mode = 1;
    if (!bs.Read(id))
        return;
    bs.Read(mode);
    const bool ok = vehicle_created(id);
    if (ok)
        set_target(Target::Vehicle, id, mode);
    mc_samp_log("PlayerSpectateVehicle %u, %s view%s", (unsigned)id, mode_name(mode),
                ok ? "" : " ignored: vehicle is not streamed in");
}

void begin(uint32_t now)
{
    Begun = true;
    surf_local_reset("spectating");
    special_action_stop("spectating");
    keys_not_on_foot();
    game::spectate_frame(true);   // keluar dari kenderaan
    vehicles_local_process(now);  // keadaan "dalam kenderaan" ditutup tanpa RPC 154, macam PC
}

void send_sync(uint32_t now)
{
    game::SpectatorInput in;
    if (!game::spectator_input(in) || !std::isfinite(in.pos[0] + in.pos[1] + in.pos[2]))
        return;
    uint8_t extra = 0;
    keys_fill(in.keys, extra);  // panel kekunci: F, ALT, 2 (212 tiada tempat untuk Y / N / H, sama PC)
    const uint32_t rate = local_player_send_rate();
    const bool changed = !HasSync || in.keys != Sent.keys ||
                         stick_jumped((uint16_t)Sent.lr, (uint16_t)Sent.ud, (uint16_t)in.lr, (uint16_t)in.ud);
    if (!changed && now - LastSync <= rate)
        return;
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_SPECTATOR_SYNC);
    bs.Write((uint16_t)in.lr);
    bs.Write((uint16_t)in.ud);
    bs.Write(in.keys);
    bs.Write(in.pos[0]);
    bs.Write(in.pos[1]);
    bs.Write(in.pos[2]);
    send_packet(bs, UNRELIABLE, 1);
    if (!HasSync)
        mc_samp_log("spectator sync: first packet 212 sent, camera (%.1f, %.1f, %.1f), rate %u ms", in.pos[0], in.pos[1],
                    in.pos[2], (unsigned)rate);
    else if (in.keys != Sent.keys && ++KeyLogs <= 40)
        mc_samp_log("spectator sync: keys %u -> %u", (unsigned)Sent.keys, (unsigned)in.keys);
    Sent = in;
    HasSync = true;
    LastSync = now;
    if (now - LastAim > 2 * rate)
    {
        LastAim = now;
        weapons_send_aim_now(now);  // PC: 203 hanya sebaik selepas 212 (GetPlayerCameraPos / Mode di server)
    }
}

void check_target()
{
    float pos[3];
    const float centre[3] = {0.0f, 0.0f, 0.0f};
    const char *why = nullptr;
    if (Kind == Target::Player)
        why = !remote_streamed(Id) || !game::remote_head(Id, pos) ? "streamed out" : remote_dead(Id) ? "died" : nullptr;
    else if (Kind == Target::Vehicle && (!vehicle_created(Id) || !game::vehicle_point(Id, centre, pos)))
        why = "streamed out";
    if (!why)
        return;
    mc_samp_log("spectated %s %u %s: no target", Kind == Target::Player ? "player" : "vehicle", (unsigned)Id, why);
    set_target(Target::None, 0, 0);
}

void apply_view()
{
    camera_detach("spectating");
    Empty = Kind == Target::None;
    switch (Kind)
    {
    case Target::None:
        game::camera_position(EmptyView[0], EmptyView[1], EmptyView[2]);
        game::camera_look_at(EmptyLook[0], EmptyLook[1], EmptyLook[2], 2);
        Applied = true;
        break;
    case Target::Player:
        Applied = Showing = game::camera_on_player(Id, Mode);
        break;
    case Target::Vehicle:
        Applied = Showing = game::camera_on_vehicle(Id, Mode);
        break;
    }
}
}  // namespace

void register_spectate_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrTogglePlayerSpectating, rpc_toggle);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrPlayerSpectatePlayer, rpc_player);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrPlayerSpectateVehicle, rpc_vehicle);
}

bool spectating()
{
    return On;
}

void spectate_process(uint32_t now, bool body)
{
    if (!On)
        return;
    if (!Begun && body)
        begin(now);
    game::spectate_frame(body);
    send_sync(now);
    check_target();
    if (!Applied)
        apply_view();
}

void spectate_view_lost()
{
    Applied = false;
}

void spectate_view_taken()
{
    Applied = true;
    Showing = false;
}

void spectate_view_attached()
{
    Applied = true;
    Showing = false;
    if (On && Empty)
        game::camera_behind();  // kamera jalan kaki GTA: seretan skrin pusing pandangan, kedudukan ikut objek
    Empty = false;
}

void spectate_view_placed()
{
    Empty = Showing = false;
    if (Kind == Target::None)
        Applied = true;
}

void spectate_player_quit(uint16_t id)
{
    if (On && Kind == Target::Player && Id == id)
        leave("the spectated player left the server");
}

void spectate_player_removed(uint16_t id)
{
    if (Showing && Kind == Target::Player && Id == id)
        Applied = Showing = false;
}

void spectate_vehicle_removed(uint16_t id)
{
    if (Showing && Kind == Target::Vehicle && Id == id)
        Applied = Showing = false;
}

void spectate_stop(const char *why)
{
    if (On)
        stop(why);
}

void spectate_reset()
{
    spectate_stop("not connected");
    Applied = false;
    LastSync = LastAim = 0;
    KeyLogs = 0;
}

const char *spectate_status()
{
    if (!On)
        Status[0] = 0;
    else if (Kind == Target::None)
        snprintf(Status, sizeof(Status), "spectating");
    else
        snprintf(Status, sizeof(Status), "spectating %s %u", Kind == Target::Player ? "player" : "vehicle", (unsigned)Id);
    return Status;
}
}  // namespace mcsamp
