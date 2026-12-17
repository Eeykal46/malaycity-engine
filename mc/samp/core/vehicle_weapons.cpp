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
#include "vehicle_weapons.h"

#include "game.h"
#include "mc_samp.h"
#include "network.h"
#include "network_internal.h"
#include "text.h"

#include <chrono>
#include <cstdint>
#include <cstdio>

namespace mcsamp
{
namespace
{
constexpr uint16_t KeyAction = 1, KeyFire = 4, KeyTarget = 128;  // L1, Circle, R1 dalam kenderaan
constexpr uint32_t LockMs = 1500;                                // HS_MISSILE_LOCK_ON_TIME (Weapon.cpp)
constexpr uint16_t NoVehicle = 0xFFFF;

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
}  // namespace

bool vehicle_air_weapons(int model)
{
    return air_of(model) != Air::None;
}

void remote_vehicle_weapons(uint16_t id, uint16_t vehicle, int model, uint16_t keys)
{
    if (id >= MaxPlayers)
        return;
    AirState &s = States[id];
    const Air air = air_of(model);
    if (air == Air::None)
    {
        if (s.vehicle != NoVehicle)
            remote_vehicle_weapons_reset(id);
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
    AirState &s = States[id];
    if (s.vehicle != NoVehicle)
        game::remote_vehicle_fire(id, NoVehicle, game::VehicleFire());
    s = AirState();
}
}  // namespace mcsamp
