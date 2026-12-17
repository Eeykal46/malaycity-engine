// mc/samp/core/vehicle_weapons.cpp - S9g senjata kenderaan udara pemain lain (docs/SAMP_TERTINGGAL.md A6, separuh 1:
// udara; separuh 2 = turret Rhino + pancutan air bomba / SWAT).
// Client SA-MP PC jadikan kekunci sync 200 pad ped pemain lain (R5 KeyStuff / CPed::SetKeys: KEY_ACTION 1 =
// LeftShoulder1, KEY_FIRE 4 = Circle, KEY_HANDBRAKE 128 = RightShoulder1) dan GTA PC baca pad tu
// (CVehicle::GetPlaneWeaponFiringStatus, gta-reversed; client mobile GTA 2.10 guna butang skrin, model sama):
//   Hunter: L1 ditahan (GetCarGunFired 2) = senapang, Circle baru ditekan (CarGunJustDown 1) = roket
//   Seasparrow / RC Baron / Rustler: L1 ditahan = senapang
//   Hydra: Circle baru ditekan = flare (2 s sekali), L1 baru ditekan = peluru berpandu: pencari haba bila R1 (GetTarget)
//   ditahan lebih 1.5 s sebelum itu (sasaran dikunci, HS_MISSILE_LOCK_ON_TIME), kalau tidak roket biasa
// Senjata ditembak jambatan dengan fungsi GTA yang sama (game::remote_vehicle_fire), kena kita = rosak GTA biasa lewat
// pintu #38 (TakeDamage dengan id pemandu, macam client R5 GameResolveDamagePlayer).
// S9h turret (A6 separuh 2). Client R5 (hook ProcessControl kenderaan pemain lain): pad = kekunci 200 dia, kamera = aim
// 203 dia (mod + depan), jadi GTA PC jalankan untuk dia (gta-reversed):
//   Rhino: TankControl: turret ikut depan kamera bila mod 18 (MODE_CAM_ON_A_STRING), CarGunJustDown (Circle = KEY_FIRE
//   atau L1 = KEY_ACTION baru ditekan) = satu peluru meriam (800 ms sekali, LastTimeBigGunFired)
//   bomba / SWAT: FireTruckControl: turret ikut depan kamera bila mod 18, GetCarGunFired (KEY_FIRE / KEY_ACTION
//   ditahan) = pancutan air setiap frame
//   RC Tiger: HasTurret (aim dihantar) tapi TankControl tembak hanya bila STATUS_REMOTE_CONTROLLED (mod RC GTA)
// Aim 203 + kekunci kekal sampai paket seterusnya (R5 tiada had masa: client PC hantar 200 hanya bila data berubah).
#include "vehicle_weapons.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"
#include "vehicles.h"

#include <chrono>
#include <cstdint>
#include <cstdio>

namespace mcsamp
{
namespace
{
constexpr uint16_t KeyAction = 1, KeyFire = 4, KeyTarget = 128;  // L1, Circle, R1 dalam kenderaan
constexpr uint32_t LockMs = 1500;                                // HS_MISSILE_LOCK_ON_TIME (Weapon.cpp)

enum class Air
{
    None,
    GunsRockets,  // Hunter
    Guns,         // Seasparrow, RC Baron, Rustler
    Hydra
};

struct AirState
{
    uint16_t vehicle = NoVehicle;
    uint16_t keys = 0;
    uint32_t target_since = 0;  // R1 mula ditahan (0 = tidak)
    bool guns = false;
    unsigned shots = 0, logs = 0;
};

AirState States[MaxPlayers];

// ---- S9i nitro: GTA PC NitrousControl (pemandu pemain, pad dia) = GetNitroFired (Circle = KEY_FIRE) tanpa pandang kiri /
// kanan / belakang; client R5 pad = kekunci 200. Kenderaan berudara / turret guna KEY_FIRE untuk senjata (tiada nitro).
constexpr uint16_t KeyLookRight = 64, KeyLookLeft = 256, KeyLookBehind = 512;
struct NitroState
{
    uint16_t vehicle = NoVehicle;
    uint16_t keys = 0;
    unsigned presses = 0;
};
NitroState Nitros[MaxPlayers];

// ---- S9h turret
enum class Turret
{
    None,
    Cannon,  // Rhino 432
    Water,   // bomba 407, SWAT 601
    AimOnly  // RC Tiger 564
};

struct TurretState
{
    uint16_t vehicle = NoVehicle;
    int model = 0;
    uint16_t keys = 0;
    bool water = false;
    bool aim = false;  // aim 203 terakhir pemain ni (kekal antara kenderaan, macam R5)
    uint8_t cam_mode = 0, logged_mode = 0xFF;
    float fx = 0.0f, fy = 0.0f, fz = 0.0f;
    unsigned shots = 0, logs = 0;
};

TurretState Turrets[MaxPlayers];

uint32_t now_ms()
{
    return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

Air air_of(int model)
{
    switch (model)
    {
    case 425:  // Hunter
        return Air::GunsRockets;
    case 447:  // Seasparrow
    case 464:  // RC Baron
    case 476:  // Rustler
        return Air::Guns;
    case 520:  // Hydra
        return Air::Hydra;
    default:
        return Air::None;
    }
}

void log_name(uint16_t id, char *out, size_t size)
{
    ascii_gta(player(id).name, out, size);
}

void air_stop(uint16_t id)
{
    AirState &s = States[id];
    if (s.vehicle != NoVehicle)
        game::remote_vehicle_fire(id, NoVehicle, game::VehicleFire());
    s = AirState();
}

Turret turret_of(int model)
{
    switch (model)
    {
    case 432:  // Rhino
        return Turret::Cannon;
    case 407:  // bomba
    case 601:  // SWAT
        return Turret::Water;
    case 564:  // RC Tiger
        return Turret::AimOnly;
    default:
        return Turret::None;
    }
}

void turret_send(uint16_t id, bool shoot)
{
    const TurretState &t = Turrets[id];
    game::VehicleTurret g;
    g.aim = t.aim;
    g.cam_mode = t.cam_mode;
    g.fx = t.fx;
    g.fy = t.fy;
    g.fz = t.fz;
    g.shoot = shoot;
    g.water = t.water;
    game::remote_vehicle_turret(id, t.vehicle, g);
}

void turret_stop(uint16_t id)
{
    TurretState &t = Turrets[id];
    if (t.vehicle == NoVehicle)
        return;
    game::remote_vehicle_turret(id, NoVehicle, game::VehicleTurret());
    t.vehicle = NoVehicle;
    t.model = 0;
    t.keys = 0;
    t.water = false;
    t.logged_mode = 0xFF;
}

// sync 200 pemandu kenderaan turret: CarGunJustDown / GetCarGunFired PC = Circle (KEY_FIRE) atau L1 (KEY_ACTION)
void turret_keys(uint16_t id, uint16_t vehicle, int model, uint16_t keys)
{
    const Turret kind = turret_of(model);
    if (kind == Turret::None)
    {
        turret_stop(id);
        return;
    }
    TurretState &t = Turrets[id];
    char name[64];
    if (t.vehicle != vehicle || t.model != model)
    {
        turret_stop(id);
        t.vehicle = vehicle;
        t.model = model;
        t.keys = keys;  // kenderaan baru: kekunci yang sudah ditekan bukan tekanan baru
        if (kind == Turret::AimOnly && t.logs < 40)
        {
            ++t.logs;
            log_name(id, name, sizeof(name));
            mc_samp_log("vehicle weapons of %s (id %u): vehicle %u model %d (RC Tiger): turret aim only, GTA fires the "
                        "RC Tiger gun in remote-control mode only",
                        name, (unsigned)id, (unsigned)vehicle, model);
        }
    }
    const uint16_t gun = keys & (KeyFire | KeyAction);
    const uint16_t pressed = gun & (uint16_t)~t.keys;
    t.keys = keys;
    bool shoot = false;
    if (kind == Turret::Cannon && pressed)
    {
        shoot = true;
        ++t.shots;
        if (t.logs < 40 || t.shots % 50 == 0)
        {
            ++t.logs;
            log_name(id, name, sizeof(name));
            mc_samp_log("vehicle weapons of %s (id %u): vehicle %u model %d fires the cannon (%s pressed) (#%u)", name,
                        (unsigned)id, (unsigned)vehicle, model, (pressed & KeyFire) ? "KEY_FIRE" : "KEY_ACTION",
                        t.shots);
        }
    }
    if (kind == Turret::Water)
    {
        const bool water = gun != 0;
        if (water != t.water && t.logs < 40)
        {
            ++t.logs;
            log_name(id, name, sizeof(name));
            mc_samp_log("vehicle weapons of %s (id %u): vehicle %u model %d water cannon %s (%s %s)", name,
                        (unsigned)id, (unsigned)vehicle, model, water ? "on" : "off",
                        water ? ((gun & KeyFire) ? "KEY_FIRE" : "KEY_ACTION") : "keys", water ? "held" : "released");
        }
        t.water = water;
    }
    turret_send(id, shoot);
}
}  // namespace

bool vehicle_has_turret(int model)
{
    return turret_of(model) != Turret::None;
}

void remote_vehicle_weapons_aim(uint16_t id, uint8_t cam_mode, float fx, float fy, float fz)
{
    if (id >= MaxPlayers)
        return;
    TurretState &t = Turrets[id];
    t.aim = true;
    t.cam_mode = cam_mode;
    t.fx = fx;
    t.fy = fy;
    t.fz = fz;
    if (t.vehicle == NoVehicle || !vehicles_remote_drives(id, t.vehicle))
        return;
    if (cam_mode != t.logged_mode && t.logs < 40)
    {
        ++t.logs;
        t.logged_mode = cam_mode;
        char name[64];
        log_name(id, name, sizeof(name));
        mc_samp_log("vehicle weapons of %s (id %u): vehicle %u model %d turret aim: camera mode %u%s, front (%.2f, %.2f, "
                    "%.2f)",
                    name, (unsigned)id, (unsigned)t.vehicle, t.model, (unsigned)cam_mode,
                    cam_mode == 18 ? " (the turret follows the camera)" : " (the turret stays: not camera mode 18)", fx,
                    fy, fz);
    }
    turret_send(id, false);
}

bool vehicle_air_weapons(int model)
{
    return air_of(model) != Air::None;
}

void remote_vehicle_weapons(uint16_t id, uint16_t vehicle, int model, uint16_t keys)
{
    if (id >= MaxPlayers)
        return;
    turret_keys(id, vehicle, model, keys);  // S9h (model lain = turret berhenti)
    // S9i: nitro (KEY_FIRE dipegang, macam GetNitroFired pad dia); jambatan pasang nitro GTA kalau kereta tu ada
    // komponen nitro dan tabung penuh (pegang terus = nitro lagi bila penuh semula, macam GTA)
    NitroState &n = Nitros[id];
    if (n.vehicle != vehicle)
    {
        n = NitroState();
        n.vehicle = vehicle;
        n.keys = keys;  // kenderaan baru: kekunci yang sudah ditekan bukan tekanan baru
    }
    const bool held = (keys & KeyFire) && !(keys & (KeyLookLeft | KeyLookRight | KeyLookBehind)) &&
                      air_of(model) == Air::None && !vehicle_has_turret(model);
    const bool nitro_pressed = held && !(n.keys & KeyFire);
    n.keys = keys;
    if (nitro_pressed)
    {
        ++n.presses;
        if (n.presses <= 20 || n.presses % 100 == 0)
        {
            char name[64];
            log_name(id, name, sizeof(name));
            mc_samp_log("nitro of %s (id %u): vehicle %u model %d (KEY_FIRE pressed, #%u)", name, (unsigned)id,
                        (unsigned)vehicle, model, n.presses);
        }
    }
    if (held)
        game::remote_nitro(id, vehicle, nitro_pressed);
    AirState &s = States[id];
    const Air air = air_of(model);
    if (air == Air::None)
    {
        air_stop(id);
        return;
    }
    const uint32_t now = now_ms();
    if (s.vehicle != vehicle)
    {
        // kenderaan baru: kekunci yang sudah ditekan bukan tekanan baru
        s = AirState();
        s.vehicle = vehicle;
        s.keys = keys;
    }
    const uint16_t pressed = keys & (uint16_t)~s.keys;
    if (keys & KeyTarget)
    {
        if (!s.target_since)
            s.target_since = now ? now : 1;
    }
    else
        s.target_since = 0;
    game::VehicleFire f;
    switch (air)
    {
    case Air::GunsRockets:
        f.guns = (keys & KeyAction) != 0;
        f.rocket = (pressed & KeyFire) != 0;
        break;
    case Air::Guns:
        f.guns = (keys & KeyAction) != 0;
        break;
    case Air::Hydra:
        f.flare = (pressed & KeyFire) != 0;
        f.missile = (pressed & KeyAction) != 0;
        f.locked = f.missile && s.target_since && now - s.target_since > LockMs;
        break;
    default:
        break;
    }
    s.keys = keys;
    char name[64];
    if (f.guns != s.guns && s.logs < 40)
    {
        ++s.logs;
        log_name(id, name, sizeof(name));
        mc_samp_log("vehicle weapons of %s (id %u): vehicle %u model %d guns %s (KEY_ACTION %s)", name, (unsigned)id,
                    (unsigned)vehicle, model, f.guns ? "on" : "off", f.guns ? "held" : "released");
    }
    s.guns = f.guns;
    if (f.rocket || f.flare || f.missile)
    {
        ++s.shots;
        if (s.logs < 40 || s.shots % 50 == 0)
        {
            ++s.logs;
            log_name(id, name, sizeof(name));
            mc_samp_log("vehicle weapons of %s (id %u): vehicle %u model %d fires %s (#%u)", name, (unsigned)id,
                        (unsigned)vehicle, model,
                        f.rocket    ? "a rocket (KEY_FIRE pressed)"
                        : f.flare   ? "a flare (KEY_FIRE pressed)"
                        : f.locked  ? "a heat-seeking missile (KEY_ACTION pressed, target locked by KEY_HANDBRAKE)"
                                    : "a missile (KEY_ACTION pressed, no lock)",
                        s.shots);
        }
    }
    game::remote_vehicle_fire(id, vehicle, f);
}

void remote_vehicle_weapons_reset(uint16_t id)
{
    if (id >= MaxPlayers)
        return;
    air_stop(id);
    turret_stop(id);
    Nitros[id] = NitroState();
}
}  // namespace mcsamp
