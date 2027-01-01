// C++, source/samp/core/weapons.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S5c aim + senjata (weapons.h). Ditulis semula dari client Android lama (net/localplayer.cpp SendAimSyncData +
// CheckWeapons ikut 0.3.7 R5, net/remoteplayer.cpp StoreAimFullSyncData, net/scriptrpc.cpp ScrGivePlayerWeapon /
// ScrResetPlayerWeapons / ScrSetArmedWeapon / ScrSetWeaponAmmo) tanpa kod GTA. Format disemak dengan open.mp
// (Shared/NetCode/core.hpp PlayerAimSync, PlayerWeaponsUpdate, GivePlayerWeapon, SetPlayerArmedWeapon, SetPlayerAmmo).
#include "weapons.h"
#include "vehicle_weapons.h"

#include "actors.h"
#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "player_state.h"
#include "vehicles.h"

#include "PacketEnumerations.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace mcsamp
{
namespace
{
// atas kaki: KEY_FIRE, KEY_SECONDARY_ATTACK (gaya khas tumbukan), KEY_JUMP, KEY_HANDBRAKE (bidik)
constexpr uint16_t KeyFire = 4, KeySecondary = 16, KeyJump = 32, KeyAim = 128;
constexpr uint16_t KeyLookRight = 64, KeyLookLeft = 256;  // S9d dalam kenderaan: KEY_LOOK_RIGHT, KEY_LOOK_LEFT
constexpr uint32_t ViewRate = 300;             // ms: 203 paling cepat bila hanya memandang ke arah lain
constexpr float ViewSame = 0.985f;             // cos 10 darjah
constexpr uint32_t AimFresh = 1000;            // ms: aim 203 pemain lain dianggap semasa
constexpr uint32_t AimKeyWait = 250;           // ms: aim 203 selama ni selepas kekunci bidik dilepas masih dari sebelum tu
constexpr uint32_t ThrowTap = 100;              // ms: ketukan paling singkat; tekan + lepas dalam paket yang sampai serentak
constexpr float AimDistance = 50.0f;           // titik bidik = kamera + depan x 50 m
constexpr uint16_t NoTarget = 0xFFFF;
constexpr uint8_t SpecialNone = 0, SpecialDuck = 1, SpecialEnterVehicle = 3;
constexpr uint8_t WeaponDetonator = 40, WeaponChainsaw = 9, WeaponRifle = 33, WeaponRocketHs = 36, WeaponCamera = 43;
constexpr uint8_t WeaponReloading = 3;  // SA-MP WEAPONSTATE_RELOADING (0 tiada peluru, 1 peluru terakhir, 2 lebih)
constexpr uint32_t MeleeStance = 2000;  // ms: kuda-kuda tumbuk GTA kekal selepas serangan terakhir (CTaskSimpleFight)

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

// ---- pemain sendiri: paket 203 + 204
uint8_t LastAimPacket[31];
float SentFront[3];  // bait aim terakhir dihantar (tanpa ID paket) untuk banding
bool AimSent;
uint32_t LastAimTime, LastAimKeep;
bool WasBusy;  // bidik / drive-by dalam frame lepas
uint8_t LastAimMode = 0xFF;
unsigned AimSentCount, AimModeLogs;
uint8_t LastSlotType[13];
uint32_t LastSlotAmmo[13];
uint16_t LastTarget = NoTarget, LastTargetActor = NoTarget;
uint32_t LastWeaponsTime;
unsigned WeaponsSentCount;

// ---- pemain lain
struct RemoteAim
{
    bool has = false;
    uint32_t time = 0;
    uint8_t cam_mode = 0;
    float fx = 0.0f, fy = 0.0f, fz = 0.0f, px = 0.0f, py = 0.0f, pz = 0.0f, aim_z = 0.0f;
    uint8_t zoom_state = 0, aspect = 0;
};
struct RemoteGun
{
    bool known = false;  // senjata sudah dihantar ke game
    uint8_t weapon = 0;
    uint16_t skill = 0;
    bool aiming = false, firing = false;
    uint32_t aim_key_ms = 0;  // kali terakhir KEY_HANDBRAKE nampak ditekan, 0 = belum pernah
    bool driveby = false;  // S8d: penumpang sync 211 bit 6
    unsigned driveby_logs = 0;
    bool fire_down = false;  // S9d: KEY_FIRE dalam sync 207 terakhir (tekan baru = satu serangan jarak dekat)
    unsigned melee_count = 0, melee_logs = 0;
    bool style_down = false;             // KEY_SECONDARY_ATTACK dalam sync 207 terakhir
    uint32_t melee_time = 0;             // serangan terakhir: gaya khas tanpa bidik cuma semasa kuda-kuda
    bool cutting = false, block = false;  // gergaji dihidupkan terus, tangkis (bidik + lompat)
    uint8_t driver_side = 0;  // S9d: drive-by pemandu 0 tiada, 1 kiri, 2 kanan
    bool driver_firing = false;
    unsigned driver_logs = 0;
    // S9f: senjata baling / detonator / kawasan (KEY_FIRE dalam sync 207)
    bool throw_held = false;
    uint8_t throw_weapon = 0;
    uint32_t throw_press = 0;
    bool spray = false;
    uint8_t spray_weapon = 0;
    unsigned throws = 0, detonates = 0, sprays = 0, projectile_logs = 0;
    uint8_t last_mode = 0xFF;
    uint8_t weapon_state = 2;  // aim 203 terakhir: 3 isi semula, 2 lebih sebutir, 1 / 0 peluru dalam klip
    unsigned reloads = 0;
    unsigned aim_logs = 0, weapon_logs = 0, state_logs = 0;
};
RemoteAim Aims[MaxPlayers];
RemoteGun Guns[MaxPlayers];

bool finite3(float a, float b, float c)
{
    return std::isfinite(a) && std::isfinite(b) && std::isfinite(c);
}

// mod kamera bidik SA-MP (wiki GetPlayerCameraMode): 7 sniper, 8 roket, 34 senapang orang pertama, 46 kamera, 51 roket
// pencari haba, 53 bidik senjata lain
bool aiming_mode(uint8_t mode)
{
    return mode == 7 || mode == 8 || mode == 34 || mode == 46 || mode == 51 || mode == 53;
}

// Titik 50 m di silang bidik dia. Bidik orang ketiga (53 atas kaki, 55 dari kereta, 65 atas benda): silang GTA bukan di tengah
// skrin (0.53, 0.4), jadi arah senjata = depan kamera + sedikit ke kanan dan ke atas ikut FOV + nisbah skrin dia
// (CCamera::Find3rdPersonCamTargetVector; client PC pasang dua nilai tu sebelum GTA mengira untuk ped dia). Tanpa ni
// senjatanya menunjuk kira-kira 4 darjah terlalu rendah.
void crosshair(const RemoteAim &a, float out[3])
{
    float x = a.fx, y = a.fy, z = a.fz;
    const float flat = std::sqrt(x * x + y * y);
    if ((a.cam_mode == 53 || a.cam_mode == 55 || a.cam_mode == 65) && flat > 0.01f)
    {
        const float fov = 35.0f + 35.0f * (float)(a.zoom_state & 63) / 63.0f;
        const float ratio = 1.0f + (a.aspect ? (float)a.aspect / 255.0f : 1.0f / 3.0f);  // 0 = tak diisi: 4:3
        const float half = std::tan(fov * 0.5f * 3.14159265f / 180.0f);
        const float side = half * 0.06f, up = half * 0.2f / ratio;
        const float rx = y / flat, ry = -x / flat;  // kanan kamera; atas kamera = kanan x depan
        x += rx * side + ry * a.fz * up;
        y += ry * side - rx * a.fz * up;
        z += flat * up;
        const float len = std::sqrt(x * x + y * y + z * z);
        x /= len;
        y /= len;
        z /= len;
    }
    out[0] = a.px + x * AimDistance;
    out[1] = a.py + y * AimDistance;
    out[2] = a.pz + z * AimDistance;
}

const char *name_of(uint16_t id)
{
    const char *n = player(id).name;
    return n[0] ? n : "?";
}

// ---------------------------------------------------------------- RPC server -> client (semua dilog: jarang)

void rpc_give_weapon(RPCParameters *r)  // 22: u32 senjata, i32 peluru (negatif = tolak daripada senjata yang dah dipegang)
{
    READ_RPC(r);
    uint32_t weapon = 0;
    int32_t ammo = 0;
    if (!bs.Read(weapon) || !bs.Read(ammo))
        return;
    if (weapon == 0 || weapon > 46 || (weapon >= 19 && weapon <= 21))
    {
        mc_samp_log("GivePlayerWeapon %u: not a weapon, ignored", (unsigned)weapon);
        return;
    }
    if (ammo > 99999)
        ammo = 99999;  // had GTA CPed::GiveWeapon
    game::give_weapon((int32_t)weapon, ammo);
    mc_samp_log("GivePlayerWeapon %u ammo %d", (unsigned)weapon, (int)ammo);
}

void rpc_reset_weapons(RPCParameters *r)  // 21: tiada data
{
    (void)r;
    game::clear_weapons();
    mc_samp_log("ResetPlayerWeapons");
}

void rpc_armed_weapon(RPCParameters *r)  // 67: u32 senjata
{
    READ_RPC(r);
    uint32_t weapon = 0;
    if (!bs.Read(weapon) || weapon > 46)
        return;
    game::armed_weapon((int32_t)weapon);
    mc_samp_log("SetPlayerArmedWeapon %u", (unsigned)weapon);
}

void rpc_weapon_ammo(RPCParameters *r)  // 145: u8 senjata, u16 peluru
{
    READ_RPC(r);
    uint8_t weapon = 0;
    uint16_t ammo = 0;
    if (!bs.Read(weapon) || !bs.Read(ammo) || weapon > 46)
        return;
    game::weapon_ammo(weapon, ammo);
    mc_samp_log("SetPlayerAmmo weapon %u ammo %u", (unsigned)weapon, (unsigned)ammo);
}

// ---------------------------------------------------------------- 203 pemain sendiri

void send_aim(uint32_t now)
{
    game::Aim a;
    if (!game::local_aim(a) || !finite3(a.fx, a.fy, a.fz) || !finite3(a.px, a.py, a.pz) || !std::isfinite(a.aim_z))
        return;
    // open.mp buang aim yang arah depannya bukan vektor unit (|depan|^2 mesti 0..1.5)
    const float len = std::sqrt(a.fx * a.fx + a.fy * a.fy + a.fz * a.fz);
    if (len < 0.01f)
        return;
    // client lama (R5): zum = (FOV - 35) / 35 dihad 0..1 x 63 (6 bit), aspek = (nisbah - 1) dihad 0..1 x 255
    float zoom = std::isfinite(a.zoom) ? a.zoom : 0.0f;
    zoom = zoom < 0.0f ? 0.0f : zoom > 1.0f ? 1.0f : zoom;
    float aspect = std::isfinite(a.aspect) ? a.aspect - 1.0f : 0.0f;
    aspect = aspect < 0.0f ? 0.0f : aspect > 1.0f ? 1.0f : aspect;
    const uint8_t zoom_state = (uint8_t)(((uint8_t)(zoom * 63.0f) & 63) | ((a.weapon_state & 3) << 6));
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_AIM_SYNC);
    bs.Write(a.cam_mode);
    bs.Write(a.fx / len);
    bs.Write(a.fy / len);
    bs.Write(a.fz / len);
    bs.Write(a.px);
    bs.Write(a.py);
    bs.Write(a.pz);
    bs.Write(a.aim_z);
    bs.Write(zoom_state);
    bs.Write((uint8_t)(aspect * 255.0f));
    // client lama: hantar bila berubah atau setiap 500 ms (keepalive)
    const uint8_t *data = bs.GetData() + 1;
    const bool changed = !AimSent || memcmp(data, LastAimPacket, sizeof(LastAimPacket)) != 0;
    if (!changed && now - LastAimKeep < 500)
        return;
    send_packet(bs, UNRELIABLE_SEQUENCED, 1);
    SentFront[0] = a.fx / len;
    SentFront[1] = a.fy / len;
    SentFront[2] = a.fz / len;
    memcpy(LastAimPacket, data, sizeof(LastAimPacket));
    AimSent = true;
    LastAimKeep = now;
    ++AimSentCount;
    // log paket pertama + setiap kali mod kamera berubah (had 60)
    if (AimSentCount == 1 || (a.cam_mode != LastAimMode && ++AimModeLogs <= 60))
        mc_samp_log("aim sync sent (packet 203): camera mode %u%s, front (%.2f, %.2f, %.2f), weapon state %u",
                    (unsigned)a.cam_mode, aiming_mode(a.cam_mode) ? " (aiming)" : "", a.fx / len, a.fy / len,
                    a.fz / len, (unsigned)a.weapon_state);
    LastAimMode = a.cam_mode;
}

// Kepala kita di skrin orang lain (berjalan kaki, memandu, penumpang) ikut depan kamera dalam 203. Sekali sesaat = ia tertinggal sampai separuh
// pusingan bila kita memandang ke sisi
bool view_turned()
{
    game::Aim a;
    if (!game::local_aim(a) || !finite3(a.fx, a.fy, a.fz))
        return false;
    const float len = std::sqrt(a.fx * a.fx + a.fy * a.fy + a.fz * a.fz);
    return len > 0.01f && (a.fx * SentFront[0] + a.fy * SentFront[1] + a.fz * SentFront[2]) / len < ViewSame;
}

// ---------------------------------------------------------------- 204 pemain sendiri

void send_weapons(uint32_t now)
{
    const int32_t target = game::local_target();
    const uint16_t t = target >= 0 && target < MaxPlayers ? (uint16_t)target : NoTarget;
    const int32_t actor = game::local_target_actor();  // S18a
    const uint16_t ta = actor >= 0 && actor < ActorIds ? (uint16_t)actor : NoTarget;
    const bool target_changed = t != LastTarget || ta != LastTargetActor;
    if (!target_changed && now - LastWeaponsTime < 100)
        return;
    LastWeaponsTime = now;
    game::WeaponSlots w;
    if (!game::local_weapons(w))
        return;
    RakNet::BitStream bs;
    bs.Write((uint8_t)ID_WEAPONS_UPDATE);
    bs.Write(t);
    bs.Write(ta);
    bool changed = target_changed;
    unsigned slots = 0;
    for (uint8_t i = 0; i < 13; ++i)
    {
        if (LastSlotType[i] == w.type[i] && LastSlotAmmo[i] == w.ammo[i])
            continue;
        LastSlotType[i] = w.type[i];
        LastSlotAmmo[i] = w.ammo[i];
        bs.Write(i);
        bs.Write(w.type[i]);
        bs.Write((uint16_t)(w.ammo[i] > 0xFFFF ? 0xFFFF : w.ammo[i]));
        changed = true;
        ++slots;
    }
    if (!changed)
        return;
    LastTarget = t;
    LastTargetActor = ta;
    send_packet(bs, RELIABLE, 0);
    if (++WeaponsSentCount <= 80 || WeaponsSentCount % 100 == 0)
    {
        char list[200] = "";
        size_t len = 0;
        for (int i = 0; i < 13 && len + 24 < sizeof(list); ++i)
            if (w.type[i])
                len += (size_t)snprintf(list + len, sizeof(list) - len, " %d:%u/%u", i, (unsigned)w.type[i],
                                        (unsigned)w.ammo[i]);
        char aimed[32] = "";
        if (ta != NoTarget)
            snprintf(aimed, sizeof(aimed), ", target actor %u", (unsigned)ta);
        mc_samp_log("weapons update sent (packet 204): target player %d%s, %u slots changed, weapons%s",
                    t == NoTarget ? -1 : (int)t, aimed, slots, len ? list : " none");
    }
}

// ---------------------------------------------------------------- 203 pemain lain

void packet_aim(Packet *p)  // [203][u16 id][u8 mod][vec3 depan][vec3 kamera][f32 aimZ][u8 zum|keadaan][u8 aspek]
{
    RakNet::BitStream bs(p->data, p->length, false);
    uint8_t packet = 0;
    uint16_t id = 0;
    RemoteAim a;
    if (!bs.Read(packet) || !bs.Read(id) || !bs.Read(a.cam_mode) || !bs.Read(a.fx) || !bs.Read(a.fy) ||
        !bs.Read(a.fz) || !bs.Read(a.px) || !bs.Read(a.py) || !bs.Read(a.pz) || !bs.Read(a.aim_z) ||
        !bs.Read(a.zoom_state) || !bs.Read(a.aspect))
        return;
    if (id >= MaxPlayers || id == settings().my_id || !finite3(a.fx, a.fy, a.fz) || !finite3(a.px, a.py, a.pz) ||
        !std::isfinite(a.aim_z) || std::fabs(a.px) > 20000.0f || std::fabs(a.py) > 20000.0f ||
        std::fabs(a.pz) > 20000.0f)
        return;
    const float len = std::sqrt(a.fx * a.fx + a.fy * a.fy + a.fz * a.fz);
    if (len < 0.01f || len > 10.0f)
        return;
    a.fx /= len;
    a.fy /= len;
    a.fz /= len;
    a.has = true;
    a.time = now_ms();
    Aims[id] = a;
    remote_vehicle_weapons_aim(id, a.cam_mode, a.fx, a.fy, a.fz);  // S9h: arah turret pemandu Rhino / bomba / SWAT
    RemoteGun &g = Guns[id];
    // log paket pertama pemain ni + setiap kali mod kamera berubah (had 30 setiap pemain)
    if (a.cam_mode != g.last_mode && ++g.aim_logs <= 30)
        mc_samp_log("aim sync from %s (id %u): camera mode %u%s, front (%.2f, %.2f, %.2f), camera (%.1f, %.1f, %.1f)",
                    name_of(id), (unsigned)id, (unsigned)a.cam_mode, aiming_mode(a.cam_mode) ? " (aiming)" : "", a.fx,
                    a.fy, a.fz, a.px, a.py, a.pz);
    g.last_mode = a.cam_mode;
    // isi semula: paket "3" yang pertama sahaja (dihantar berulang selagi dia mengisi); lain setiap paket
    const uint8_t state = a.zoom_state >> 6;
    if (state != WeaponReloading || g.weapon_state != WeaponReloading)
    {
        if (state == WeaponReloading && (++g.reloads <= 5 || g.reloads % 100 == 0))
            mc_samp_log("%s (id %u) reloads weapon %u (#%u)", name_of(id), (unsigned)id, (unsigned)g.weapon,
                        g.reloads);
        game::remote_weapon_state(id, state);
    }
    g.weapon_state = state;
}
}  // namespace

void register_weapon_rpcs(RakClientInterface *k)
{
    k->RegisterAsRemoteProcedureCall(&RPC_ScrGivePlayerWeapon, rpc_give_weapon);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrResetPlayerWeapons, rpc_reset_weapons);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetArmedWeapon, rpc_armed_weapon);
    k->RegisterAsRemoteProcedureCall(&RPC_ScrSetWeaponAmmo, rpc_weapon_ammo);
}

void weapons_send(uint32_t now)
{
    // client R5 (CLocalPlayer::Process atas kaki): bidik / tembak = 100 ms (lag compensation mati, iaitu bukan 1 atau 2 dalam
    // InitGame: kadar senjata server, sebab mangsa kira kena dari bidikan ni),
    // lain 1000 ms; pemandu kenderaan 500 ms (client lama DRIVER CONDITIONS)
    const bool busy = game::local_aiming() || vehicles_local_driveby();  // S8d: drive-by = 100 ms (R5 SendPassengerData)
    const ServerSettings &t = settings();
    const uint32_t idle = vehicles_local_driver() ? 500u : 1000u;
    const uint32_t wait = now - LastAimTime;
    const uint32_t rate =
        !busy ? (wait >= ViewRate && wait < idle && view_turned() ? ViewRate : idle) : t.lag_compensation == 1 || t.lag_compensation == 2 ? 100u : (uint32_t)(t.weapon_rate > 0 ? t.weapon_rate : 30);
    if (!AimSent || busy != WasBusy || wait >= rate)
    {
        // purata ikut kadar (sync_rate.h); mula + berhenti bidik terus, supaya orang lain nampak pada masa yang sama
        LastAimTime = AimSent && busy == WasBusy && wait < 2 * rate ? LastAimTime + rate : now;
        WasBusy = busy;
        send_aim(now);
    }
    send_weapons(now);
}

void weapons_send_aim_now(uint32_t now)
{
    LastAimTime = now;
    send_aim(now);  // hantar bila berubah (atau 500 ms sekali, client lama)
}

bool remote_aim_front(uint16_t id, float front[3], uint32_t fresh_ms)
{
    if (id >= MaxPlayers || !Aims[id].has || (fresh_ms && now_ms() - Aims[id].time > fresh_ms))
        return false;
    front[0] = Aims[id].fx;
    front[1] = Aims[id].fy;
    front[2] = Aims[id].fz;
    return true;
}

bool weapons_packet(Packet *p)
{
    if (!p || !p->length || p->data[0] != ID_AIM_SYNC)
        return false;
    packet_aim(p);
    return true;
}

// Aksi 3 (masuk kenderaan) tanpa animasi masuk di sini = ghost mode open.mp: tangannya bebas (SA-MP PC ikut kekunci sahaja)
static bool hands_free(uint16_t id, uint8_t action)
{
    game::RemoteSeat s;
    if (action == SpecialEnterVehicle)
        return game::remote_seat(id, s) && !s.entering && !s.in_vehicle;
    return action == SpecialNone || action == SpecialDuck;
}

void remote_weapon_process(uint16_t id, const OnFoot &d)
{
    if (id >= MaxPlayers)
        return;
    RemoteGun &g = Guns[id];
    const uint8_t weapon = d.weapon & 0x3F;  // 2 bit atas = kekunci tambahan (S5b)
    const int skill_type = weapon_skill_type(weapon);
    const uint16_t skill = skill_type >= 0 ? remote_skill(id, skill_type) : 0;
    if (!g.known || g.weapon != weapon || g.skill != skill)
    {
        if ((!g.known || g.weapon != weapon) && ++g.weapon_logs <= 40)
            mc_samp_log("%s (id %u) holds weapon %u%s", name_of(id), (unsigned)id, (unsigned)weapon,
                        skill_type >= 0 && skill >= 999 ? " (skill 999)" : "");
        g.known = true;
        g.weapon = weapon;
        g.skill = skill;
        game::remote_weapon(id, weapon, skill);
    }
    const RemoteAim &a = Aims[id];
    const bool fresh = a.has && now_ms() - a.time < AimFresh;
    // bidik: senjata api, kekunci AIM (sync 207) atau mod kamera bidik dalam aim 203 baru; tiada special action lain
    const bool free_hands = hands_free(id, d.special_action);
    // Kekunci dilepaskan = berhenti bidik (client PC sama). Mod kamera dipakai untuk client yang tak hantar kekunci tu:
    // aim 203 terakhir sebelum dia lepas masih kata "bidik", dan yang seterusnya mungkin sesaat lagi
    const uint32_t t = now_ms();
    if (d.keys & KeyAim)
        g.aim_key_ms = t ? t : 1;
    const bool aim_camera = fresh && aiming_mode(a.cam_mode) &&
                            (!g.aim_key_ms || (int32_t)(a.time - g.aim_key_ms) > (int32_t)AimKeyWait);
    // PC: butang tembak tanpa butang bidik tetap menembak, lurus ke hadapan badan (pistol, SMG ... bukan yang berteropong)
    const bool targeting = (d.keys & KeyAim) || aim_camera;
    const bool camera = weapon == WeaponCamera;  // dia mengangkatnya ke muka, macam senjata berteropong
    const bool hip_fire = !targeting && (d.keys & KeyFire) && !(weapon >= WeaponRifle && weapon <= WeaponRocketHs) && !camera;
    // dengan jetpack dia masih menembak (senjata sebelah tangan sahaja, jambatan yang memilihnya)
    const bool aiming = (free_hands || d.special_action == game::special::Jetpack) && (weapon_is_firearm(weapon) || camera) && (targeting || hip_fire);
    const bool firing = aiming && (d.keys & KeyFire);
    // S9d (A1): tumbukan / senjata jarak dekat = KEY_FIRE baru ditekan (macam CPad::MeleeAttackJustDown pad pemain lain
    // di client SA-MP PC), satu serangan setiap tekan; ped dia serang dengan task tumbuk GTA
    const bool fire_down = (d.keys & KeyFire) != 0, melee = free_hands && weapon_is_melee(weapon);
    if (fire_down && !g.fire_down && melee)
    {
        ++g.melee_count;
        if (++g.melee_logs <= 40 || g.melee_count % 100 == 0)
            mc_samp_log("%s (id %u) melee attack #%u with weapon %u (KEY_FIRE pressed)", name_of(id), (unsigned)id,
                        g.melee_count, (unsigned)weapon);
        g.melee_time = now_ms();
        game::remote_melee(id, weapon, false, (d.keys & KeyAim) != 0);
    }
    // Audit: gaya khas (SetPlayerFightingStyle: tendangan, siku ...) = KEY_SECONDARY_ATTACK sambil bidik atau semasa
    // bertumbuk (CPad::MeleeAttackJustDown 2); gergaji memotong selagi KEY_FIRE ditahan; bidik + lompat = tangkis
    const bool style_down = (d.keys & KeySecondary) != 0;
    if (style_down && !g.style_down && melee &&
        ((d.keys & KeyAim) || (g.melee_count && now_ms() - g.melee_time < MeleeStance)))
    {
        ++g.melee_count;
        if (++g.melee_logs <= 40 || g.melee_count % 100 == 0)
            mc_samp_log("%s (id %u) melee attack #%u with weapon %u (fighting style move)", name_of(id), (unsigned)id,
                        g.melee_count, (unsigned)weapon);
        g.melee_time = now_ms();
        game::remote_melee(id, weapon, true, (d.keys & KeyAim) != 0);
    }
    g.style_down = style_down;
    const bool cutting = melee && fire_down && weapon == WeaponChainsaw;
    const bool block = melee && (d.keys & (KeyAim | KeyJump)) == (KeyAim | KeyJump);
    if (cutting != g.cutting || block != g.block)
    {
        if (block != g.block && ++g.melee_logs <= 40)
            mc_samp_log("%s (id %u) %s", name_of(id), (unsigned)id, block ? "blocks punches" : "stops blocking");
        g.cutting = cutting;
        g.block = block;
        game::remote_melee_hold(id, cutting, block);
    }
    // S9f (A5): SA-MP tiada sync projektil; client PC baling / letup / sembur untuk pemain lain ikut KEY_FIRE pad dia.
    // Baling: tekan = mula (tangan diangkat), lepas = baling (daya ikut lama tekan). Detonator: tekan baru = satchel dia
    // meletup. Senjata kawasan: tahan = sembur ke arah bidik.
    const bool throwing = free_hands && weapon_is_throwable(weapon) && (fire_down || (g.throw_held && t - g.throw_press < ThrowTap));
    if (throwing != g.throw_held)
    {
        if (throwing)
        {
            g.throw_weapon = weapon;
            g.throw_press = t;
            ++g.throws;
        }
        if (++g.projectile_logs <= 60 || g.throws % 100 == 0)
        {
            if (throwing)
                mc_samp_log("%s (id %u) throw #%u with weapon %u: KEY_FIRE pressed (arm up)", name_of(id),
                            (unsigned)id, g.throws, (unsigned)weapon);
            else
                mc_samp_log("%s (id %u) throw #%u with weapon %u: KEY_FIRE released after %u ms (throw)", name_of(id),
                            (unsigned)id, g.throws, (unsigned)g.throw_weapon, (unsigned)(t - g.throw_press));
        }
        g.throw_held = throwing;
        game::remote_throw(id, g.throw_weapon, throwing);
    }
    if (fire_down && !g.fire_down && free_hands && weapon == WeaponDetonator)
    {
        ++g.detonates;
        if (++g.projectile_logs <= 60 || g.detonates % 100 == 0)
            mc_samp_log("%s (id %u) detonator #%u (KEY_FIRE pressed): his satchel charges explode", name_of(id),
                        (unsigned)id, g.detonates);
        game::remote_detonate(id);
    }
    const bool spray = free_hands && fire_down && weapon_is_area(weapon);
    if (spray != g.spray)
    {
        if (spray)
        {
            g.spray_weapon = weapon;
            ++g.sprays;
        }
        if (++g.projectile_logs <= 60 || g.sprays % 100 == 0)
            mc_samp_log("%s (id %u) %s weapon %u (KEY_FIRE %s)", name_of(id), (unsigned)id,
                        spray ? "sprays" : "stops spraying", (unsigned)g.spray_weapon, spray ? "held" : "released");
        g.spray = spray;
        if (!spray)
            game::remote_spray(id, g.spray_weapon, false, false, 0.0f, 0.0f, 0.0f);
    }
    if (spray)
    {
        float point[3] = {0.0f, 0.0f, 0.0f};
        if (fresh)
            crosshair(a, point);
        game::remote_spray(id, weapon, true, fresh, point[0], point[1], point[2]);
    }
    g.fire_down = fire_down;
    remote_vehicle_weapons_reset(id);  // S9g: atas kaki = senjata kenderaan udara berhenti
    if (g.driver_side || g.driver_firing)
    {
        // atas kaki lagi (sync 207): drive-by pemandu dari sync 200 lama tamat
        g.driver_side = 0;
        g.driver_firing = false;
        game::remote_driver_driveby(id, false, false, false);
    }
    if (aiming != g.aiming || firing != g.firing)
    {
        if (++g.state_logs <= 60)
            mc_samp_log("%s (id %u) %s weapon %u%s", name_of(id), (unsigned)id, aiming ? "aims" : "stops aiming",
                        (unsigned)weapon, firing ? " and fires" : "");
        g.aiming = aiming;
        g.firing = firing;
    }
    float point[3] = {0.0f, 0.0f, 0.0f};
    const bool pointed = aiming && fresh && !hip_fire;
    if (pointed)
        crosshair(a, point);
    game::remote_aim(id, aiming, pointed, point[0], point[1], point[2], firing);
}

// S8d: penumpang (sync 211): senjata di tangan + drive-by (bit 6, bukan bergari; client lama 22 Okt
// StartPassengerDriveByMode(true) = senjata apa pun) ke titik aim 203 baru, FIRE = kesan tembakan
void remote_weapon_passenger(uint16_t id, uint8_t weapon, bool driveby, bool firing)
{
    if (id >= MaxPlayers)
        return;
    RemoteGun &g = Guns[id];
    const int skill_type = weapon_skill_type(weapon);
    const uint16_t skill = skill_type >= 0 ? remote_skill(id, skill_type) : 0;
    if (!g.known || g.weapon != weapon || g.skill != skill)
    {
        if ((!g.known || g.weapon != weapon) && ++g.weapon_logs <= 40)
            mc_samp_log("%s (id %u) holds weapon %u (passenger)", name_of(id), (unsigned)id, (unsigned)weapon);
        g.known = true;
        g.weapon = weapon;
        g.skill = skill;
        game::remote_weapon(id, weapon, skill);
    }
    const bool on = driveby && weapon_is_firearm(weapon);
    if (on != g.driveby)
    {
        if (++g.driveby_logs <= 40)
            mc_samp_log("passenger %s (id %u) drive-by %s (sync 211 bit 6, weapon %u)", name_of(id), (unsigned)id,
                        on ? "on" : "off", (unsigned)weapon);
        g.driveby = on;
    }
    const RemoteAim &a = Aims[id];
    const bool fresh = a.has && now_ms() - a.time < AimFresh;
    float point[3] = {0.0f, 0.0f, 0.0f};
    if (on && fresh)
        crosshair(a, point);
    game::remote_driveby(id, on, on && fresh, point[0], point[1], point[2], on && firing);
}

// S9d (A2): pemandu (sync 200). Client SA-MP PC: kekunci 200 jadi pad ped pemain lain (LOOK_LEFT = LeftShoulder2,
// LOOK_RIGHT = RightShoulder2, FIRE = Circle tembak kenderaan) dan GTA buat drive-by dia (CVehicle::DoDriveByShootings).
void remote_weapon_driver(uint16_t id, uint8_t weapon, uint16_t keys)
{
    if (id >= MaxPlayers)
        return;
    RemoteGun &g = Guns[id];
    const int skill_type = weapon_skill_type(weapon);
    const uint16_t skill = skill_type >= 0 ? remote_skill(id, skill_type) : 0;
    if (!g.known || g.weapon != weapon || g.skill != skill)
    {
        if ((!g.known || g.weapon != weapon) && ++g.weapon_logs <= 40)
            mc_samp_log("%s (id %u) holds weapon %u (driver)", name_of(id), (unsigned)id, (unsigned)weapon);
        g.known = true;
        g.weapon = weapon;
        g.skill = skill;
        game::remote_weapon(id, weapon, skill);
    }
    const bool smg = weapon_is_driveby(weapon);
    const uint8_t side = !smg ? 0 : (keys & KeyLookLeft) ? 1 : (keys & KeyLookRight) ? 2 : 0;
    const bool firing = smg && (keys & KeyFire) != 0;
    if (side != g.driver_side || firing != g.driver_firing)
    {
        if (++g.driver_logs <= 40)
            mc_samp_log("driver %s (id %u) drive-by %s%s (weapon %u, sync 200 keys %u)", name_of(id), (unsigned)id,
                        side == 1 ? "left" : side == 2 ? "right" : "off", firing ? " + fire" : "", (unsigned)weapon,
                        (unsigned)keys);
        g.driver_side = side;
        g.driver_firing = firing;
    }
    game::remote_driver_driveby(id, side == 1, side == 2, firing);
}

void remote_weapon_reset(uint16_t id)
{
    if (id >= MaxPlayers)
        return;
    Aims[id] = RemoteAim();
    Guns[id] = RemoteGun();
}

void weapons_reset()
{
    AimSent = WasBusy = false;
    LastAimTime = LastAimKeep = LastWeaponsTime = 0;
    LastAimMode = 0xFF;
    memset(LastSlotType, 0xFF, sizeof(LastSlotType));
    memset(LastSlotAmmo, 0xFF, sizeof(LastSlotAmmo));
    LastTarget = LastTargetActor = NoTarget;
    for (int i = 0; i < MaxPlayers; ++i)
    {
        Aims[i] = RemoteAim();
        Guns[i] = RemoteGun();
    }
}

bool weapon_is_firearm(uint8_t weapon)
{
    return weapon >= 22 && weapon <= 38;  // pistol .. minigun (slot 2..7: boleh bidik)
}

bool weapon_is_melee(uint8_t weapon)
{
    return weapon <= 15;  // slot 0 tangan + 1 jarak dekat + 10 hadiah (FIRETYPE_MELEE GTA)
}

bool weapon_is_driveby(uint8_t weapon)
{
    return weapon == 28 || weapon == 29 || weapon == 32;  // CVehicle::DoDriveByShootings: slot SMG sahaja
}

bool weapon_is_throwable(uint8_t weapon)
{
    return (weapon >= 16 && weapon <= 18) || weapon == 39;  // WEAPONINFO_THROW GTA (slot 8 + satchel)
}

bool weapon_is_area(uint8_t weapon)
{
    return weapon == 37 || weapon == 41 || weapon == 42;  // FIRETYPE_AREA_EFFECT GTA
}

int weapon_skill_type(uint8_t weapon)
{
    // WEAPONSKILL_*: pistol 0, pistol senyap 1, desert eagle 2, shotgun 3, sawnoff 4, spas12 5, uzi + tec9 6, mp5 7,
    // ak47 8, m4 9, sniper 10 (GTA CWeaponInfo::GetSkillStatIndex - 69)
    switch (weapon)
    {
    case 22:
        return 0;
    case 23:
        return 1;
    case 24:
        return 2;
    case 25:
        return 3;
    case 26:
        return 4;
    case 27:
        return 5;
    case 28:
    case 32:
        return 6;
    case 29:
        return 7;
    case 30:
        return 8;
    case 31:
        return 9;
    case 34:
        return 10;
    default:
        return -1;
    }
}
}  // namespace mcsamp
