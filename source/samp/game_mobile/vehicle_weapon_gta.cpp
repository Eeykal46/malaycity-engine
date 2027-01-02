// C++, source/samp/game_mobile/vehicle_weapon_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S9g jambatan senjata kenderaan udara (game.h bahagian S9g, docs/SAMP_TERTINGGAL.md A6 separuh 1). Tiada hook.
// Pemain lain: client SA-MP PC jadikan kekunci 200 pad ped dia, jadi CVehicle::ProcessWeapons GTA tembak untuk dia.
// Kenderaan pemain lain kita STATUS_PLAYER_PLAYBACKFROMBUFFER (GTA tak tembak sendiri), jadi fungsi GTA yang sama
// dipanggil terus ikut niat dari teras (vehicle_weapons.cpp): FirePlaneGuns / FireFixedMachineGuns bot Predator (kadar
// tembak GTA), FireUnguidedMissile
// (kadar GTA), flare Hydra (CProjectileInfo::AddProjectile macam GetPlaneWeaponFiringStatus, 2 s sekali),
// FireHeatSeakingMissile ke sasaran yang dikunci. Pemilik peluru / roket = kenderaan dia: kena kita = rosak GTA biasa,
// pintu #38 hantar TakeDamage dengan id pemandu (player_of kenderaan).
// Pemain sendiri: kekunci pad PC dalam sync 200 dikesan dari masa tembakan GTA kenderaan (bukan butang skrin), supaya
// pemain PC / server nampak tembakan sebenar: senapang = KEY_ACTION ditahan, roket Hunter = KEY_FIRE ditekan, flare
// Hydra = KEY_FIRE ditekan, peluru berpandu Hydra = KEY_ACTION ditekan, bidik kunci Hydra = KEY_HANDBRAKE (R1).
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Core/ModelIds.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/ProjectileInfo.h"
#include "Code/Weapons/Weapon.h"

#include <cmath>

namespace
{
constexpr int Slots = 1004;            // MAX_PLAYERS 0.3.7
constexpr uint16_t NoVehicle = 0xFFFF;
constexpr uint32 FlareMs = 2000;       // GetPlaneWeaponFiringStatus: flare Hydra 2 s sekali
constexpr float LockCos = 0.866f;      // sasaran pencari haba dalam kon 30 darjah depan
constexpr float LockRange = 250.0f;
constexpr uint16_t KeyAction = 1, KeyFire = 4, KeyHandbrake = 128;
constexpr uint32 PressMs = 150;        // tekanan (roket / flare / peluru berpandu) dalam sekurang-kurangnya satu sync
constexpr uint32 GunHoldMs = 300;      // senapang: KEY_ACTION kekal antara das (kadar GTA 50-200 ms)
constexpr uint32 BoatReloadMs = 1400;  // DoFixedMachineGuns: berhenti menembak selama ni = klip penuh semula
constexpr uint32 BoatClip = 20;

struct Fire
{
    uint16_t vehicle = NoVehicle;
    bool guns = false, rocket = false, flare = false, missile = false, locked = false;
    unsigned bursts = 0, rockets = 0, flares = 0, missiles = 0;
    bool firing_logged = false;
};

Fire Fires[Slots];

// pemain sendiri: masa tembakan GTA kenderaan yang dipandu (berubah = satu tembakan)
struct Local
{
    const CVehicle *v = NULL;
    int32 model = -1;
    uint32 shot = 0, primary = 0, secondary = 0;
    uint32 action_until = 0, fire_until = 0;
    unsigned logs = 0;
} Mine;

bool air_model(int32 m)
{
    return m == MODEL_HUNTER || m == MODEL_SEASPAR || m == MODEL_RCBARON || m == MODEL_RUSTLER || m == MODEL_HYDRA;
}

// sasaran peluru berpandu pemain lain yang dikunci: kenderaan kita (atau kita atas kaki) dalam kon depan Hydra dia.
// Sasaran sebenar di skrin dia tak disync (SA-MP sama); kita satu-satunya sasaran yang rosaknya dikira di sini.
CEntity *lock_target(CVehicle *v)
{
    CPlayerPed *me = FindPlayerPed(-1);
    if (!me || me->m_nHealth <= 0.0f)
        return NULL;
    CEntity *target = me->m_nPedFlags.bInVehicle && me->m_pMyVehicle ? (CEntity *)me->m_pMyVehicle : (CEntity *)me;
    if (target == v)
        return NULL;
    CVector to = target->GetPosition() - v->GetPosition();
    const float d = to.Magnitude();
    if (d < 1.0f || d > LockRange)
        return NULL;
    to *= 1.0f / d;
    return DotProduct(to, v->GetMatrix().GetForward()) >= LockCos ? target : NULL;
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_vehicle_fire(uint16_t id, uint16_t vehicle, const VehicleFire &f)
{
    if (id >= Slots)
        return;
    Fire &s = Fires[id];
    if (vehicle != s.vehicle)
    {
        const Fire old = s;
        s = Fire();
        s.bursts = old.bursts;
        s.rockets = old.rockets;
        s.flares = old.flares;
        s.missiles = old.missiles;
        s.vehicle = vehicle;
    }
    s.guns = f.guns;
    s.rocket = s.rocket || f.rocket;  // tembakan satu kali menunggu frame GTA berikut
    s.flare = s.flare || f.flare;
    if (f.missile)
    {
        s.missile = true;
        s.locked = f.locked;
    }
}

// setiap frame dari remote_process (ped pemain lain dalam kenderaan). Semua masa di sini jam GTA (CTimer): sama dengan
// TimeOfLastShotFired / m_LastTime*Fired kenderaan; now_ms() remote_gta.cpp jam lain (steady_clock), jangan campur.
void vehicle_weapon_remote_apply(uint16_t id, CPed *ped)
{
    if (id >= Slots)
        return;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    Fire &s = Fires[id];
    if (s.vehicle == NoVehicle)
        return;
    CVehicle *v = ped->m_pMyVehicle;
    const bool boat = v && v->GetModelIndex() == MODEL_PREDATOR;
    if (!v || v->pDriver != ped || vehicle_id_of(v) != s.vehicle || !(boat || air_model(v->GetModelIndex())) ||
        v->GetStatus() == STATUS_WRECKED || v->m_nPhysicalFlags.bRenderScorched)
    {
        s.guns = s.rocket = s.flare = s.missile = false;
        return;
    }
    // kekunci kekal sampai sync 200 seterusnya (R5 tiada had masa: client PC hantar 200 hanya bila data berubah, jadi
    // kenderaan diam yang terus tembak tiada paket baru; S9h buang had 1 s yang dulu ada di sini)
    if (s.guns)
    {
        const uint32 before = v->TimeOfLastShotFired;
        // kadar tembak + kesan + bunyi GTA; peluru FireInstantHit pemilik kenderaan. Status pemain masa ni (SA-MP PC): bidik
        // automatik GTA + serakan 0.1 / 0.3, bukan serakan AI 0.6
        const int32 status = v->GetStatus();
        v->SetStatus(STATUS_PLAYER);
        if (boat)
            v->FireFixedMachineGuns();
        else
            v->FirePlaneGuns();
        v->SetStatus(status);
        if (v->TimeOfLastShotFired != before && !s.firing_logged)
        {
            s.firing_logged = true;
            if (++s.bursts <= 5 || s.bursts % 50 == 0)
                mc_samp_log("remote player %u: vehicle %u (model %d) guns firing (burst #%u, GTA bullets)", (unsigned)id,
                            (unsigned)s.vehicle, (int)v->GetModelIndex(), s.bursts);
        }
    }
    else
    {
        s.firing_logged = false;
        if (boat && now > v->TimeOfLastShotFired + BoatReloadMs)
            v->AmmoInClip = BoatClip;
    }
    if (s.rocket)
    {
        s.rocket = false;
        const uint32 before = v->m_LastTimePrimaryFired;
        v->FireUnguidedMissile(ORDNANCE_TYPE_PRIMARY, true);
        if (v->m_LastTimePrimaryFired != before && (++s.rockets <= 5 || s.rockets % 50 == 0))
            mc_samp_log("remote player %u: vehicle %u (model %d) rocket #%u (GTA projectile)", (unsigned)id,
                        (unsigned)s.vehicle, (int)v->GetModelIndex(), s.rockets);
    }
    if (s.flare)
    {
        s.flare = false;
        if (v->GetModelIndex() == MODEL_HYDRA && now > v->TimeOfLastShotFired + FlareMs)
        {
            // GetPlaneWeaponFiringStatus (Hydra): flare 2.5 m belakang + 1 m bawah, arah depan
            CVector pos = v->GetPosition();
            pos += v->GetMatrix().GetForward() * -2.5f;
            pos += v->GetMatrix().GetUp() * -1.0f;
            CProjectileInfo::AddProjectile(v, WEAPONTYPE_FLARE, pos, 0.0f, &v->GetMatrix().GetForward(), NULL);
            v->TimeOfLastShotFired = now;
            if (++s.flares <= 5 || s.flares % 50 == 0)
                mc_samp_log("remote player %u: Hydra %u flare #%u", (unsigned)id, (unsigned)s.vehicle, s.flares);
        }
    }
    if (s.missile)
    {
        s.missile = false;
        CEntity *target = s.locked ? lock_target(v) : NULL;
        const uint32 before = target ? v->m_LastTimeSecondaryFired : v->m_LastTimePrimaryFired;
        if (target)
            v->FireHeatSeakingMissile(target, ORDNANCE_TYPE_SECONDARY, true);
        else
            v->FireUnguidedMissile(ORDNANCE_TYPE_PRIMARY, true);
        const uint32 after = target ? v->m_LastTimeSecondaryFired : v->m_LastTimePrimaryFired;
        if (after != before && (++s.missiles <= 5 || s.missiles % 50 == 0))
            mc_samp_log("remote player %u: Hydra %u %s #%u", (unsigned)id, (unsigned)s.vehicle,
                        target                ? (target == FindPlayerPed(-1) ? "heat-seeking missile at me"
                                                                              : "heat-seeking missile at my vehicle")
                        : s.locked ? "missile (locked, but I am not in front of it: unguided)"
                                   : "missile (unguided)",
                        s.missiles);
    }
}

void vehicle_weapon_cleanup(uint16_t id)
{
    if (id < Slots)
        Fires[id] = Fire();
}

// pemain sendiri (pemandu): kekunci pad PC untuk senjata kenderaan udara, dari masa tembakan GTA
uint16_t vehicle_weapon_local_keys(CVehicle *v)
{
    const int32 m = v->GetModelIndex();
    if (!air_model(m))
    {
        Mine.v = NULL;
        return 0;
    }
    const uint32 t = CTimer::GetTimeInMilliseconds();
    if (Mine.v != v || Mine.model != m)
    {
        const unsigned logs = Mine.logs;
        Mine = Local();
        Mine.logs = logs;
        Mine.v = v;
        Mine.model = m;
        Mine.shot = v->TimeOfLastShotFired;
        Mine.primary = v->m_LastTimePrimaryFired;
        Mine.secondary = v->m_LastTimeSecondaryFired;
    }
    // masa tembakan GTA hanya naik selagi kenderaan hidup; turun (kenderaan baru di alamat sama) = asas baru sahaja
    const bool shot = v->TimeOfLastShotFired > Mine.shot;
    const bool primary = v->m_LastTimePrimaryFired > Mine.primary;
    const bool secondary = v->m_LastTimeSecondaryFired > Mine.secondary;
    Mine.shot = v->TimeOfLastShotFired;
    Mine.primary = v->m_LastTimePrimaryFired;
    Mine.secondary = v->m_LastTimeSecondaryFired;
    const char *what = NULL;
    if (shot)
    {
        if (m == MODEL_HYDRA)
        {
            Mine.fire_until = t + PressMs;  // flare = Circle
            what = "flare: KEY_FIRE pressed";
        }
        else
        {
            if (t >= Mine.action_until)
                what = "guns: KEY_ACTION held";
            Mine.action_until = t + GunHoldMs;  // senapang = L1 ditahan
        }
    }
    if (primary)
    {
        if (m == MODEL_HYDRA)
        {
            Mine.action_until = t + PressMs;  // peluru berpandu Hydra = L1
            what = "Hydra missile: KEY_ACTION pressed";
        }
        else
        {
            Mine.fire_until = t + PressMs;  // roket Hunter = Circle
            what = "rocket: KEY_FIRE pressed";
        }
    }
    if (secondary)
    {
        Mine.action_until = t + PressMs;  // pencari haba Hydra = L1 (R1 sudah ditahan)
        what = "heat-seeking missile: KEY_ACTION pressed";
    }
    if (what && ++Mine.logs <= 40)
        mc_samp_log("my vehicle (model %d) fired: %s in the in-car sync (packet 200)", (int)m, what);
    uint16_t keys = 0;
    if (t < Mine.action_until)
        keys |= KeyAction;
    if (t < Mine.fire_until)
        keys |= KeyFire;
    // bidik kunci (R1 PC). Telefon mengunci sendiri: tanpa sasaran, CPad::GetTarget berselang benar dan palsu setiap frame, jadi masa kuncinya
    // bukan keadaan butang. Dulu itu yang dibaca: satu paket dan satu OnPlayerKeyStateChange setiap frame sepanjang dia memandu Hydra
    if (m == MODEL_HYDRA && ((CPlane *)v)->m_pLastMissileTarget)
        keys |= KeyHandbrake;
    return keys;
}
}  // namespace game
}  // namespace mcsamp
