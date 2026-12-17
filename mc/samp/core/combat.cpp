// mc/samp/core/combat.cpp - S9 senjata + mati: RPC 79 CreateExplosion, RPC 104 EnableStuntBonusForPlayer (S9a).
// Rujukan: client lama net/scriptrpc.cpp ScrCreateExplosion (22 Okt: jenis 0..13 sahaja, NaN diabaikan; 19 Nov: R5
// hantar jejari sebagai double ke deskriptor "fffii" = goncang kamera dapat 32 bit bawah double, nilai biasa = 0) dan
// ScrEnableStuntBonus (CGame::EnableStuntBonus kosong di mobile). Format: open.mp NetCode (CreateExplosion: vec3, u32
// jenis, f32 jejari; ToggleStuntBonus: bool).
#include "combat.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"

#include <cmath>
#include <cstdint>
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
    if (type > 13 || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || !std::isfinite(radius))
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
    mc_samp_log("EnableStuntBonusForPlayer: %s (no effect on mobile, like the old client)", enable ? "on" : "off");
}
}  // namespace

void register_combat_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrCreateExplosion, rpc_explosion);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrEnableStuntBonus, rpc_stunt_bonus);
}
}  // namespace mcsamp
