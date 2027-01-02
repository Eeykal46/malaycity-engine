// C++, source/samp/game_mobile/turret_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S9h jambatan turret (game.h bahagian S9h, docs/SAMP_TERTINGGAL.md A6 separuh 2). Tiada hook.
// Pemain lain: client R5 jalankan CAutomobile::TankControl / FireTruckControl GTA untuk kenderaan dia dengan pad = kekunci
// 200 dia dan kamera = aim 203 dia. Kenderaan pemain lain kita STATUS_PLAYER_PLAYBACKFROMBUFFER (GTA tak buat apa-apa
// untuk dia: TankControl perlu STATUS_PLAYER, FireTruckControl dipanggil hanya untuk STATUS_PLAYER), jadi kerja yang sama
// dibuat di sini setiap frame dengan pemalar + fungsi GTA:
//   arah turret: depan kamera dia dalam ruang kenderaan (mod 18 sahaja), kadar pusing / angkat GTA setiap langkah masa,
//   had sudut GTA; GunOrientation / GunElevation yang sama dipakai CAutomobile::PreRender (turret nampak berpusing)
//   Rhino: peluru meriam = DoTankDoomAiming + ProcessLineOfSight 60 m + CExplosion EXP_TYPE_TANK_GRENADE (pencipta = ped
//   dia, macam R5: FindPlayerPed dalam hook = ped pemain tu; rosak kita lewat pintu #38 = TakeDamage id dia) + kesan
//   TriggerTankFire + hentakan ApplyForce, 800 ms sekali (LastTimeBigGunFired setiap pemain)
//   bomba / SWAT: CWaterCannons::UpdateOne setiap frame selagi kekunci ditahan (air tolak ped, padam api: kod GTA)
// Meriam mengejar kamera pada 43 darjah sesaat. Bila kamera hampir bertentangan dengannya, dua telefon boleh memusingnya ke arah yang berlainan:
// meriam dia nampak menghala ke tempat lain sampai 7 saat, dan pelurunya meletup di tempat lain. Jadi client kita menulis sudut meriamnya
// yang sebenar dalam medan lean paket 200 (SA-MP PC memakai medan tu untuk motosikal, keretapi dan Hydra sahaja); 0 = pemain PC: kamera.
// Pemain sendiri: kekunci pad PC dalam sync 200 dari keadaan GTA: Rhino = LastTimeBigGunFired naik (KEY_FIRE 150 ms),
// bomba / SWAT = CPad::GetCarGunFired(true, false) yang sama dipanggil FireTruckControl (KEY_FIRE ditahan).
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Core/Camera.h"
#include "Code/Core/General.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Effects/fx.h"
#include "Code/FrontEnd/TouchInterface.h"
#include "Code/Maths/Maths.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/watercannon.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/explosion.h"

#include <cmath>

namespace
{
constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7
constexpr uint16_t NoVehicle = 0xFFFF;
constexpr uint16_t KeyFire = 4;
constexpr uint32 PressMs = 150;  // tembakan meriam sendiri: KEY_FIRE dalam sekurang-kurangnya satu sync 200

// Pemalar GTA (static dalam Automobile.cpp / watercannon.cpp, tak boleh dirujuk ikut nama; nilai sama dengan gta-reversed)
constexpr float TankGunElevation = 0.2617994f;         // TANK_GUN_ELEVATION (15 darjah)
constexpr float TankRotateRate = 0.015f;               // TANK_ROTATE_RATE
constexpr float TankElevateRate = 0.005f;              // TANK_ELEVATE_RATE
constexpr float TankElevateMax = 0.6108653f;           // TANK_ELEVATE_MAX (35 darjah)
constexpr float TankElevateMin = -0.122173056f;        // TANK_ELEVATE_MIN (-7 darjah)
constexpr float TankElevateMinReverse = -0.05235988f;  // TANK_ELEVATE_MIN_REVERSE (-3 darjah)
constexpr float TankRecoilForceMult = -0.1f;           // TANK_RECOIL_FORCE_MULT
constexpr uint32 TankReloadMs = 800;                   // LastTimeBigGunFired + 800
constexpr float TankShotRange = 60.0f;
const CVector TurretCentre(0.0f, -1.394f, 2.296f);  // vecTURRET_CENTRE
const CVector BarrelEnd(0.0f, 2.95f, 2.97f);        // vecBARREL_END
constexpr float Deg = 0.017453292f;
constexpr float TruckGunElevation = 15.0f * Deg, SwatGunElevation = 22.0f * Deg;  // PLAYER_*_GUN_ELEVATION
constexpr float TruckElevationMin = -20.0f * Deg, TruckElevationMax = 20.0f * Deg;
constexpr float SwatElevationMin = -10.0f * Deg, SwatElevationMax = 35.0f * Deg;
constexpr float TruckRotateRate = 0.05f, TruckElevateRate = 0.02f;  // PLAYER_FIRETRUCK_ROTATE / ELEVATE_RATE
constexpr float TruckNozzleLength = 1.2f, SwatNozzleLength = 2.0f;
constexpr float TruckJetSpeed = 0.5f, SwatJetSpeed = 0.4f;

constexpr float ToldBase = 200000.0f;       // lean: 200000 + langkah pusing x 512 + langkah angkat
constexpr int TurnSteps = 1440, UpSteps = 512;  // 0.25 dan 0.35 darjah

struct Turret
{
    uint16_t vehicle = NoVehicle;
    bool aim = false;
    uint8_t cam_mode = 0;
    CVector front = CVector(0.0f, 1.0f, 0.0f);
    bool shoot = false;  // satu tembakan menunggu frame GTA berikut
    bool water = false;
    bool told = false;     // sudut meriam di telefonnya sendiri
    float turn = 0.0f, up = 0.0f;
    uint32 last_shot = 0;  // LastTimeBigGunFired pemain ni
    bool spraying = false;
    unsigned shots = 0, sprays = 0, aims = 0;
};

Turret Turrets[Slots];

// pemain sendiri
struct Local
{
    const CVehicle *v = NULL;
    int32 model = -1;
    uint32 big_gun = 0;  // LastTimeBigGunFired asas
    uint32 fire_until = 0;
    bool water = false;
    unsigned logs = 0;
} Mine;

bool turret_model(int32 m)
{
    return m == MODEL_RHINO || m == MODEL_FIRETRUK || m == MODEL_SWATVAN;
}

// arah turret ikut depan kamera (TankControl / FireTruckControl, cabang MODE_CAM_ON_A_STRING)
void aim_turret(CAutomobile *car, bool tank, bool swat, const CVector &front)
{
    CVector f = Multiply3x3(front, car->GetMatrix());  // dunia -> ruang kenderaan
    float o = CMaths::ATan2(-f.x, f.y);
    float e = CMaths::ATan2(f.z, f.Magnitude2D()) + (tank ? TankGunElevation : swat ? SwatGunElevation : TruckGunElevation);
    if (o > car->GunOrientation + PI)
        o -= TWOPI;
    else if (o < car->GunOrientation - PI)
        o += TWOPI;
    const float rotate = (tank ? TankRotateRate : TruckRotateRate) * CTimer::GetTimeStep();
    const float elevate = (tank ? TankElevateRate : TruckElevateRate) * CTimer::GetTimeStep();
    float move = o - car->GunOrientation;
    if (move > rotate)
        car->GunOrientation += rotate;
    else if (move < -rotate)
        car->GunOrientation -= rotate;
    else
        car->GunOrientation = o;
    move = e - car->GunElevation;
    if (move > elevate)
        car->GunElevation += elevate;
    else if (move < -elevate)
        car->GunElevation -= elevate;
    else
        car->GunElevation = e;
}

// had sudut GTA (setiap frame, lepas cabang kamera)
void clamp_turret(CAutomobile *car, bool tank, bool swat)
{
    if (car->GunOrientation < -PI)
        car->GunOrientation += TWOPI;
    else if (car->GunOrientation > PI)
        car->GunOrientation -= TWOPI;
    if (tank)
    {
        if (car->GunElevation > TankElevateMax)
            car->GunElevation = TankElevateMax;
        else if (car->GunOrientation > HALFPI || car->GunOrientation < -HALFPI)
        {
            const float rear_min = TankElevateMin + (TankElevateMin - TankElevateMinReverse) *
                                                        CMaths::Max(-1.0f, CMaths::Cos(car->GunOrientation) * 1.3f);
            if (car->GunElevation < rear_min)
                car->GunElevation = rear_min;
        }
        else if (car->GunElevation < TankElevateMin)
            car->GunElevation = TankElevateMin;
        return;
    }
    const float lo = swat ? SwatElevationMin : TruckElevationMin, hi = swat ? SwatElevationMax : TruckElevationMax;
    if (car->GunElevation < lo)
        car->GunElevation = lo;
    else if (car->GunElevation > hi)
        car->GunElevation = hi;
}

// satu peluru meriam Rhino (TankControl selepas CarGunJustDown)
void tank_shot(uint16_t id, Turret &s, CAutomobile *car, CPed *ped)
{
    const uint32 now = CTimer::GetTimeInMilliseconds();
    if (now <= s.last_shot + TankReloadMs)
        return;
    s.last_shot = now;
    CVector shot(CMaths::Sin(-car->GunOrientation), CMaths::Cos(car->GunOrientation), CMaths::Sin(car->GunElevation));
    shot = Multiply3x3(car->GetMatrix(), shot);
    CVector origin;
    if (car->m_aCarNodes[CAR_MISC_C])
    {
        origin = *RwMatrixGetPos(RwFrameGetLTM(car->m_aCarNodes[CAR_MISC_C]));
        CVector offset = origin - car->GetPosition();
        offset = car->GetSpeed(offset);
        origin += offset * CTimer::GetTimeStep();
    }
    else
    {
        // laras tanpa nod (model tanpa CAR_MISC_C): hujung laras dari pusat turret (gta-reversed; source mobile terlupa
        // tetapkan ShotOrigin di sini)
        const CVector bar = BarrelEnd - TurretCentre;
        const float sinx = CMaths::Sin(car->GunOrientation), cosx = CMaths::Cos(car->GunOrientation);
        CVector offset(cosx * bar.x - sinx * bar.y, sinx * bar.x + cosx * bar.y, bar.z - 1.0f);
        offset += TurretCentre;
        origin = car->GetMatrix() * offset;
    }
    CVector offset = origin - car->GetPosition();
    car->ApplyForce(TankRecoilForceMult * car->m_fMass * shot, offset, true);
    CVector target = origin + shot * TankShotRange;
    CWeapon::DoTankDoomAiming(car, ped, &origin, &target);
    CColPoint col;
    CEntity *hit = NULL;
    CWorld::pIgnoreEntity = car;
    CWorld::ProcessLineOfSight(origin, target, col, hit, true, true, true, true, true, true, false, false);
    CWorld::pIgnoreEntity = NULL;
    if (hit)
    {
        target = col.GetPosition();
        target -= (target - origin) * 0.04f;
    }
    CExplosion::AddExplosion(NULL, ped, EXP_TYPE_TANK_GRENADE, target, 0, true, -1.0f, false);
    CVector dir = target - origin;
    g_fx.TriggerTankFire(origin, dir);
    if (++s.shots <= 10 || s.shots % 50 == 0)
        mc_samp_log("remote player %u: Rhino %u cannon shot #%u (GTA explosion at %.1f m%s)", (unsigned)id,
                    (unsigned)s.vehicle, s.shots, dir.Magnitude(), hit ? ", hit" : "");
}

// pancutan air bomba / SWAT satu frame (FireTruckControl bila bFireWaterCannon)
void water_cannon(CAutomobile *car, bool swat)
{
    CVector pos, speed, offset;
    if (car->m_aCarNodes[CAR_MISC_A])
        pos = *RwMatrixGetPos(RwFrameGetLTM(car->m_aCarNodes[CAR_MISC_A]));
    else
        pos = car->GetMatrix() * CVector(0.0f, 1.5f, 1.8f);
    offset = CVector(-CMaths::Sin(car->GunOrientation) * CMaths::Cos(car->GunElevation),
                     CMaths::Cos(car->GunOrientation) * CMaths::Cos(car->GunElevation), CMaths::Sin(car->GunElevation));
    speed = Multiply3x3(car->GetMatrix(), offset);
    if (car->m_aCarNodes[CAR_MISC_A])
    {
        pos += (swat ? SwatNozzleLength : TruckNozzleLength) * speed;
        offset = pos - car->GetPosition();
        offset = car->GetSpeed(offset);
        pos += offset * CTimer::GetTimeStep();
    }
    speed.z += (CGeneral::GetRandomNumber() & 15) * 0.001f;
    speed *= swat ? SwatJetSpeed : TruckJetSpeed;
    CVector car_speed = car->m_vecMoveSpeed;
    car_speed.z *= 0.3f;
    speed += car_speed;
    CWaterCannons::UpdateOne((UInt32)(u_native)car, &pos, &speed);
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_vehicle_turret(uint16_t id, uint16_t vehicle, const VehicleTurret &t)
{
    if (id >= Slots)
        return;
    Turret &s = Turrets[id];
    if (vehicle != s.vehicle)
    {
        const Turret old = s;
        s = Turret();
        s.shots = old.shots;
        s.sprays = old.sprays;
        s.aims = old.aims;
        s.last_shot = old.last_shot;  // LastTimeBigGunFired milik pemain, bukan kenderaan
        s.vehicle = vehicle;
    }
    if (vehicle == NoVehicle)
        return;
    s.aim = t.aim;
    s.cam_mode = t.cam_mode;
    if (t.aim)
        s.front = CVector(t.fx, t.fy, t.fz);
    s.shoot = s.shoot || t.shoot;
    s.water = t.water;
}

float turret_lean(const CVehicle *v)
{
    if (!turret_model(v->GetModelIndex()) || v->GetVehicleType() != VEHICLE_TYPE_CAR)
        return 0.0f;
    const CAutomobile *car = (const CAutomobile *)v;
    const int turn = (int)std::lround((CGeneral::LimitRadianAngle(car->GunOrientation) + PI) / TWOPI * TurnSteps) % TurnSteps;
    const int up = (int)std::lround((car->GunElevation + HALFPI) / PI * UpSteps);
    return ToldBase + (float)(turn * UpSteps + (up < 0 ? 0 : up >= UpSteps ? UpSteps - 1 : up));
}

void turret_told(uint16_t id, float lean)
{
    Turret &s = Turrets[id];
    s.told = lean >= ToldBase && lean < ToldBase + (float)(TurnSteps * UpSteps);
    if (!s.told)
        return;
    const int all = (int)(lean - ToldBase);
    s.turn = (float)(all / UpSteps) / TurnSteps * TWOPI - PI;
    s.up = (float)(all % UpSteps) / UpSteps * PI - HALFPI;
}

// setiap frame dari remote_process (ped pemain lain dalam kenderaan)
void turret_remote_apply(uint16_t id, CPed *ped)
{
    if (id >= Slots)
        return;
    Turret &s = Turrets[id];
    if (s.vehicle == NoVehicle)
        return;
    CVehicle *v = ped->m_pMyVehicle;
    const int32 m = v ? v->GetModelIndex() : -1;
    if (!v || v->pDriver != ped || vehicle_id_of(v) != s.vehicle || v->GetVehicleType() != VEHICLE_TYPE_CAR ||
        !turret_model(m) || v->GetStatus() == STATUS_WRECKED || v->m_nPhysicalFlags.bRenderScorched)
    {
        s.shoot = false;
        s.spraying = false;
        return;
    }
    CAutomobile *car = (CAutomobile *)v;
    const bool tank = m == MODEL_RHINO, swat = m == MODEL_SWATVAN;
    if (s.told)
    {
        const float part = s.shoot ? 1.0f : 1.0f - std::pow(0.7f, CTimer::GetTimeStep());  // peluru keluar tepat ke arah meriamnya
        car->GunOrientation += CGeneral::LimitRadianAngle(s.turn - car->GunOrientation) * part;
        car->GunElevation += (s.up - car->GunElevation) * part;
    }
    else if (s.aim && s.cam_mode == CCam::MODE_CAM_ON_A_STRING)
    {
        aim_turret(car, tank, swat, s.front);
        if (++s.aims == 1)
            mc_samp_log("remote player %u: vehicle %u (model %d) turret follows his camera (GunOrientation %.2f, "
                        "GunElevation %.2f)",
                        (unsigned)id, (unsigned)s.vehicle, (int)m, car->GunOrientation, car->GunElevation);
    }
    clamp_turret(car, tank, swat);
    if (s.shoot)
    {
        s.shoot = false;
        if (tank)
            tank_shot(id, s, car, ped);
    }
    if (s.water && !tank)
    {
        water_cannon(car, swat);
        if (!s.spraying && (++s.sprays <= 10 || s.sprays % 50 == 0))
            mc_samp_log("remote player %u: vehicle %u (model %d) water cannon #%u (GTA water jet)", (unsigned)id,
                        (unsigned)s.vehicle, (int)m, s.sprays);
        s.spraying = true;
    }
    else
        s.spraying = false;
}

void turret_cleanup(uint16_t id)
{
    if (id < Slots)
    {
        const uint32 last = Turrets[id].last_shot;
        Turrets[id] = Turret();
        Turrets[id].last_shot = last;
    }
}

// pemain sendiri (pemandu): kekunci pad PC untuk turret, dari keadaan GTA
uint16_t turret_local_keys(CVehicle *v)
{
    const int32 m = v->GetModelIndex();
    if (!turret_model(m) || v->GetVehicleType() != VEHICLE_TYPE_CAR)
    {
        Mine.v = NULL;
        return 0;
    }
    const uint32 t = CTimer::GetTimeInMilliseconds();
    const uint32 big_gun = CWorld::Players[CWorld::PlayerInFocus].LastTimeBigGunFired;
    if (Mine.v != v || Mine.model != m)
    {
        const unsigned logs = Mine.logs;
        Mine = Local();
        Mine.logs = logs;
        Mine.v = v;
        Mine.model = m;
        Mine.big_gun = big_gun;
    }
    uint16_t keys = 0;
    if (m == MODEL_RHINO)
    {
        // TankControl: LastTimeBigGunFired = masa peluru meriam (hanya naik; turun = asas baru)
        if (big_gun > Mine.big_gun)
        {
            Mine.fire_until = t + PressMs;
            if (++Mine.logs <= 40)
                mc_samp_log("my Rhino fired the cannon: KEY_FIRE pressed in the in-car sync (packet 200)");
        }
        Mine.big_gun = big_gun;
        if (t < Mine.fire_until)
            keys |= KeyFire;
        return keys;
    }
    // FireTruckControl: bFireWaterCannon = GetCarGunFired(true, false) (pemandu, kenderaan pemain)
    const bool water = CPad::GetPad(0)->GetCarGunFired(true, false) != 0;
    if (water != Mine.water && ++Mine.logs <= 40)
        mc_samp_log("my vehicle (model %d) water cannon %s: KEY_FIRE %s in the in-car sync (packet 200)", (int)m,
                    water ? "on" : "off", water ? "held" : "released");
    Mine.water = water;
    if (water)
        keys |= KeyFire;
    return keys;
}
}  // namespace game
}  // namespace mcsamp

// Pintu CPad::GetCarGunFired. GTA telefon memancutkan air SWAT hanya bila senjata di tangan ada peluru (lori bomba dikecualikan): pemain
// tanpa senjata menekan butang tembak dan tiada apa berlaku di telefonnya, sedangkan orang lain nampak airnya. SA-MP PC: sentiasa memancut
extern "C" int mc_samp_swat_water(void)
{
    const CVehicle *v = mc_samp_active() ? FindPlayerVehicle(-1, false) : NULL;
    return v && v->GetModelIndex() == MODEL_SWATVAN && v->pDriver == FindPlayerPed(-1) && CTouchInterface::IsTouched(CTouchInterface::WIDGET_CAR_SHOOT, NULL, 1) ? 1 : 0;
}
