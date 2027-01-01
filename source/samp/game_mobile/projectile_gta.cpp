// C++, source/samp/game_mobile/projectile_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S9f jambatan projektil + senjata kawasan pemain lain (game.h bahagian S9f, docs/SAMP_TERTINGGAL.md A5). Tiada hook.
// SA-MP tiada sync projektil: client PC jadikan pemain lain CPlayerPed dengan pad sendiri, jadi GTA tembak roket, baling
// bom tangan dan sembur api untuk dia di setiap skrin. Ped kita ped skrip dengan 0 peluru (S5c: GTA tak tembak sendiri),
// jadi projektil dibuat di sini dengan fungsi GTA yang sama, pemilik = ped dia (letupan / api / gas kena kita = rosak
// GTA biasa, pintu #38 hantar TakeDamage dengan id dia):
// - roket 35 / 36: dari shots() (weapon_gta.cpp) pada masa tembak animasi = CProjectileInfo::AddProjectile macam
//   CWeapon::FireProjectile laluan pemain (1 m depan muncung ke arah bidik; terhalang = meletup di situ). Sela = kadar
//   tembak + isi semula (pemain GTA isi semula RPG selepas setiap das). Pencari haba kunci kenderaan yang dibidik 1.5 s
//   (PickTargetForHeatSeekingMissile, macam pemain GTA); belum kunci = roket biasa.
// - baling 16 / 17 / 18 / 39: CTaskSimpleThrowProjectile (task yang pemain GTA guna) ikut KEY_FIRE; pada masa lepas
//   animasi baling = CWeapon::FireProjectile dengan daya lama tekan (had 533 ms) macam pemain.
// - detonator 40: CWorld::UseDetonator(ped dia); pintu #41 = satchel dia sahaja meletup.
// - senjata kawasan 37 / 41 / 42: CWeapon::FireAreaEffect senjata ped setiap frame ke titik bidik (api, sembur, pemadam
//   api: kesan + rosak GTA), keadaan senjata FIRING supaya kesan kekal (CWeapon::Update); task senjata = weapon_gta.cpp.
#include "../core/game.h"
#include "../core/weapons.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Objects/Projectile.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskManager.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/ProjectileInfo.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"
#include "Code/Weapons/explosion.h"

#include <cmath>

namespace
{
constexpr int Slots = 1004;               // MAX_PLAYERS 0.3.7
constexpr uint32 HsLockMs = 1500;         // HS_MISSILE_LOCK_ON_TIME_MS (Weapon.cpp)
constexpr float ThrowHoldMaxMs = 533.0f;  // THROW_BUTTON_HOLD_MAX_MS (TaskAttack.cpp): daya baling penuh
constexpr float ThrowForceMs = 533.333f;  // pemain: daya = (ms x 50 / 1000) / 26.666 = ms / 533.333
constexpr uint32 ThrowWaitMs = 500;       // tekan menunggu senjata / ped sedia paling lama 0.5 s

struct Arms
{
    // baling (remote_throw)
    bool held = false, pending = false, thrown = false;
    uint8_t throw_weapon = 0;
    uint32 press = 0, release = 0;
    unsigned throw_tasks = 0, throws = 0;
    // senjata kawasan (remote_spray)
    bool spray = false, spray_point = false, spraying = false;
    uint8_t spray_weapon = 0;
    float sx = 0.0f, sy = 0.0f, sz = 0.0f;
    unsigned spray_runs = 0;
    uint32 spray_frames = 0;
    // roket
    uint32 rocket_last = 0;
    unsigned rockets = 0;
    int32 hs_ref = -1;  // kenderaan sasaran pencari haba (rujukan pool, -1 = tiada)
    uint32 hs_since = 0;
    unsigned detonates = 0;
};
Arms A[Slots];

// tangan kanan + offset tembak weapon.dat (macam CTaskSimpleUseGun::FireGun / CTaskSimpleThrowProjectile::ProcessPed)
CVector hand_point(CPed *ped, CWeaponInfo *wi)
{
    CVector p = wi->GetWeaponFireOffset();
    if (ped->m_nPedFlags.bCalledPreRender)
        ped->GetTransformedBonePosition(p, BONETAG_R_HAND, false);
    else
    {
        p = ped->GetPosition();
        p.z += 0.7f;
    }
    return p;
}

// macam CProjectileInfo::RemoveDetonatorProjectiles: GTA buang objeknya dalam CWorld::Process seterusnya
void take_away(CProjectileInfo *info, CProjectile *proj)
{
    info->m_bProjectileActive = false;
    info->RemoveFXSystem(false);
    proj->m_nFlags.bRemoveFromWorld = true;
}

CVehicle *hs_vehicle(const Arms &a)
{
    return a.hs_ref >= 0 ? CPools::GetVehicle(a.hs_ref) : NULL;
}

CVector dir_to(CPed *ped, const CVector &from, const CVector &to)
{
    CVector d = to - from;
    if (d.Magnitude() < 0.1f)
        d = ped->GetMatrix().GetForward();
    d.Normalise();
    return d;
}

void end_throw(CPed *ped, CTaskSimpleThrowProjectile *task)
{
    task->MakeAbortable(ped, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);  // animasi baling dilepas
    ped->GetPedIntelligence()->GetTaskManager()->SetTaskSecondary(NULL, CTaskManager::TASK_SECONDARY_ATTACK);
}

// projektil baling GTA dari tangan dia, daya ikut lama KEY_FIRE ditekan (masih ditekan = setakat ni, macam ProcessPed)
void throw_now(uint16_t id, Arms &a, CPed *ped, CWeaponInfo *wi, uint32 t)
{
    const eWeaponType type = ped->GetWeapon()->m_eWeaponType;
    const uint32 held = (a.held ? t : a.release) - a.press;
    const float force = std::fmin((float)held, ThrowHoldMaxMs) / ThrowForceMs;
    CVector hand = hand_point(ped, wi);
    CWeapon weapon(type, 0);
    weapon.FireProjectile(ped, &hand, NULL, NULL, force);
    ped->m_PedWeaponAudioEntity.AddAudioEvent(AUDIO_EVENT_WEAPON_FIRE);
    ped->m_nPedFlags.bFiringWeapon = true;
    if (++a.throws <= 30 || a.throws % 100 == 0)
        mc_samp_log("remote player %u: throw #%u: weapon %u thrown (force %.2f after %u ms, GTA projectile)",
                    (unsigned)id, a.throws, (unsigned)type, force, (unsigned)held);
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_throw(uint16_t id, uint8_t weapon, bool held)
{
    if (id >= Slots)
        return;
    Arms &a = A[id];
    const uint32 t = CTimer::GetTimeInMilliseconds();
    if (held)
    {
        a.held = true;
        a.pending = true;
        a.press = t;
        a.throw_weapon = weapon;
    }
    else
    {
        a.held = false;
        a.release = t;
    }
}

void remote_detonate(uint16_t id)
{
    if (id >= Slots)
        return;
    CPed *ped = remote_ped_of(id);
    if (!ped)
        return;
    CWorld::UseDetonator(ped);  // bom kenderaan jauh milik dia + satchel dia (pintu #41)
    Arms &a = A[id];
    if (++a.detonates <= 30 || a.detonates % 100 == 0)
        mc_samp_log("remote player %u: detonator #%u: his satchel charges explode", (unsigned)id, a.detonates);
}

void remote_spray(uint16_t id, uint8_t weapon, bool on, bool has_point, float x, float y, float z)
{
    if (id >= Slots)
        return;
    Arms &a = A[id];
    a.spray = on;
    if (!on)
        a.spraying = false;  // log "spray #N" lagi bila mula semula
    a.spray_weapon = weapon;
    a.spray_point = on && has_point && std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
    a.sx = x;
    a.sy = y;
    a.sz = z;
}

void projectile_rocket(uint16_t id, CPed *ped, const CVector &point)
{
    if (id >= Slots || !ped)
        return;
    Arms &a = A[id];
    const eWeaponType type = ped->GetWeapon()->m_eWeaponType;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, WEAPONSKILL_STD);
    if (!wi || (type != WEAPONTYPE_ROCKETLAUNCHER && type != WEAPONTYPE_ROCKETLAUNCHER_HS))
        return;
    const uint32 t = CTimer::GetTimeInMilliseconds();
    const int32 rate = wi->GetWeaponFiringRate(), reload = wi->GetWeaponReloadTime();
    const uint32 gap = (uint32)(rate > 0 ? rate : 0) + (uint32)(reload > 0 ? reload : 0);
    if (a.rocket_last != 0 && t - a.rocket_last < gap)
        return;  // pemain GTA isi semula RPG lepas setiap das: KEY_FIRE ditahan tak bermakna roket setiap animasi
    const CVector muzzle = hand_point(ped, wi);
    // roket terbang SELARI dengan kamera pemain (AddProjectile: depan kamera), bukan ke satu titik: 50 m ke depan beza tinggi
    // muncung dan kamera = roket jatuh beberapa meter dari tempat dia nampak
    float front[3];
    CVector dir = mcsamp::remote_aim_front(id, front) ? CVector(front[0], front[1], front[2]) : dir_to(ped, muzzle, point);
    const CVector start = muzzle + dir;  // CWeapon::FireProjectile pemain: muncung + hadapan (kamera)
    CEntity *target = NULL;
    eWeaponType rocket = WEAPONTYPE_ROCKET;
    if (type == WEAPONTYPE_ROCKETLAUNCHER_HS)
    {
        CVehicle *v = hs_vehicle(a);
        if (v && t - a.hs_since > HsLockMs)
        {
            target = v;
            rocket = WEAPONTYPE_ROCKET_HS;  // terkunci: roket pencari haba ke kenderaan tu
        }
    }
    CWorld::pIgnoreEntity = ped;
    const bool clear = CWorld::GetIsLineOfSightClear(muzzle, start, true, true, false, true, false, false, false);
    if (clear)
        CProjectileInfo::AddProjectile(ped, rocket, start, 0.0f, &dir, target);
    else
        CProjectileInfo::RemoveNotAdd(ped, rocket, start);  // muncung rapat dinding: roket meletup di situ
    CWorld::pIgnoreEntity = NULL;
    ped->m_PedWeaponAudioEntity.AddAudioEvent(AUDIO_EVENT_WEAPON_FIRE);
    ped->m_nPedFlags.bFiringWeapon = true;
    a.rocket_last = t;
    if (++a.rockets <= 30 || a.rockets % 100 == 0)
        mc_samp_log("remote player %u: rocket #%u (weapon %u, GTA projectile%s%s)", (unsigned)id, a.rockets,
                    (unsigned)type, target ? ", heat seeking locked on a vehicle" : "",
                    clear ? "" : ", blocked at the muzzle: explodes there");
}

void projectile_aim(uint16_t id, CPed *ped, const CVector &point, bool aiming)
{
    if (id >= Slots || !ped)
        return;
    Arms &a = A[id];
    if (!aiming || ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_ROCKETLAUNCHER_HS)
    {
        a.hs_ref = -1;
        return;
    }
    // pemain GTA: sasaran dipilih setiap frame sepanjang arah bidik (keutamaan sasaran lama), kunci bila sama 1.5 s
    const CVector pos = ped->GetPosition();
    CVehicle *prev = hs_vehicle(a);
    CEntity *e = CWeapon::PickTargetForHeatSeekingMissile(pos, dir_to(ped, pos, point), 1.2f, ped, false, prev);
    CVehicle *v = e && e->GetIsTypeVehicle() ? (CVehicle *)e : NULL;
    if (v != prev)
    {
        a.hs_ref = v ? CPools::GetVehicleRef(v) : -1;
        a.hs_since = CTimer::GetTimeInMilliseconds();
    }
}

bool projectile_spraying(uint16_t id, bool &has_point, CVector &point)
{
    if (id >= Slots || !A[id].spray)
        return false;
    const Arms &a = A[id];
    has_point = a.spray_point;
    point = CVector(a.sx, a.sy, a.sz);
    return true;
}

void projectile_area(uint16_t id, CPed *ped, const CVector &point)
{
    if (id >= Slots || !ped)
        return;
    Arms &a = A[id];
    CWeapon *w = ped->GetWeapon();
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(w->m_eWeaponType, WEAPONSKILL_STD);
    if (!wi || wi->GetWeaponFireType() != FIRETYPE_AREA_EFFECT)
        return;
    CVector muzzle = hand_point(ped, wi), target = point;
    w->FireAreaEffect(ped, &muzzle, NULL, &target);
    // macam CWeapon::Fire senjata kawasan (tanpa pemasa): FIRING = CWeapon::Update kekalkan kesan api / sembur; berhenti
    // menyembur = READY = kesan dimatikan frame depan
    w->m_eState = WEAPONSTATE_FIRING;
    w->m_nTimer = CTimer::GetTimeInMilliseconds();
    ped->m_nPedFlags.bFiringWeapon = true;
    ped->m_PedWeaponAudioEntity.AddAudioEvent(AUDIO_EVENT_WEAPON_FIRE);
    if (!a.spraying)
    {
        a.spraying = true;
        if (++a.spray_runs <= 30 || a.spray_runs % 100 == 0)
            mc_samp_log("remote player %u: spray #%u with weapon %u (GTA area effect%s)", (unsigned)id, a.spray_runs,
                        (unsigned)w->m_eWeaponType, a.spray_point ? ", to his aim" : ", straight ahead");
    }
    ++a.spray_frames;
}

void projectile_throw_control(uint16_t id, CPed *ped, bool ready)
{
    if (id >= Slots || !ped)
        return;
    Arms &a = A[id];
    const uint32 t = CTimer::GetTimeInMilliseconds();
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTaskSimpleThrowProjectile *task = in->GetTaskThrow();
    if (a.pending && !ready && t - a.press > ThrowWaitMs)
        a.pending = false;  // senjata / ped tak sedia setengah saat: baling ni dilangkau
    if (a.pending && ready && !task)
    {
        CTask *attack = in->GetTaskSecondaryAttack();
        if (attack)
        {
            // task serangan lain (senjata api / tumbuk) ditamatkan dulu; task baling dicipta frame depan
            attack->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
            return;
        }
        in->AddTaskSecondaryAttack(new CTaskSimpleThrowProjectile(NULL, CVector(0.0f, 0.0f, 0.0f)));
        task = in->GetTaskThrow();
        a.pending = false;
        a.thrown = false;
        if (++a.throw_tasks <= 30 || a.throw_tasks % 100 == 0)
            mc_samp_log("remote player %u: throw task #%u (weapon %u, arm up)", (unsigned)id, a.throw_tasks,
                        (unsigned)a.throw_weapon);
    }
    if (!task)
        return;
    if (!ready)
    {
        end_throw(ped, task);  // naik kenderaan, aksi lain, senjata lain: baling dibatalkan
        return;
    }
    task->ControlThrow(!a.held, NULL, NULL);
    if (a.thrown)
        return;
    // masa api animasi baling (CTaskSimpleThrowProjectile::ProcessPed: THROW_HI bila belum dilepas / jauh, LO dekat)
    RpClump *clump = (RpClump *)ped->m_pRwObject;
    if (!clump)
        return;
    CAnimBlendAssociation *anim = RpAnimBlendClumpGetAssociation(clump, ANIM_WEAPON_THROW_HI);
    const bool hi = anim != NULL;
    if (!anim)
        anim = RpAnimBlendClumpGetAssociation(clump, ANIM_WEAPON_THROW_LO);
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    if (!anim || !wi || !anim->IsFlagSet(ABA_FLAG_ISPLAYING) || anim->GetCurrentTime() <= wi->GetAnimFireTime(hi))
        return;
    throw_now(id, a, ped, wi, t);
    a.thrown = true;
}

// Satchel dia dibuang sekali dengan ped dia. GTA baca tuan satchel setiap frame selepas 2 saat (tuan tiada = crash, pintu
// CProjectileInfo::Update), dan satchel tak pernah meletup sendiri: 32 yang tertinggal = tiada siapa boleh baling lagi.
void projectile_cleanup(uint16_t id, CPed *ped)
{
    if (id < Slots)
        A[id] = Arms();
    for (int32 i = 0; ped && i < MAX_PROJECTILES; ++i)
    {
        CProjectileInfo *info = CProjectileInfo::GetProjectileInfo(i);
        CProjectile *proj = CProjectileInfo::ms_apProjectile[i];
        if (info->m_bProjectileActive && info->m_eProjectileType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE && proj &&
            info->m_pEntProjectileOwner == (CEntity *)ped)
            take_away(info, proj);
    }
}
}  // namespace game
}  // namespace mcsamp

// Pintu #41 (CWorld::UseDetonator, sebelum RemoveDetonatorProjectiles): GTA letupkan semua satchel di dunia (permainan
// seorang). SA-MP: setiap pemain ada satchel sendiri (kita + pemain lain yang dibaling S9f), jadi satchel pengguna
// detonator sahaja meletup, macam CProjectileInfo::RemoveDetonatorProjectiles (letupan bom tangan, pemilik = dia).
extern "C" int mc_samp_detonate(void *user)
{
    if (!mc_samp_active())
        return 0;
    for (int32 i = 0; i < MAX_PROJECTILES; ++i)
    {
        CProjectileInfo *info = CProjectileInfo::GetProjectileInfo(i);
        CProjectile *proj = CProjectileInfo::ms_apProjectile[i];
        if (!info->m_bProjectileActive || info->m_eProjectileType != WEAPONTYPE_REMOTE_SATCHEL_CHARGE || !proj ||
            info->m_pEntProjectileOwner != (CEntity *)user)
            continue;
        CExplosion::AddExplosion(NULL, info->m_pEntProjectileOwner, EXP_TYPE_GRENADE, proj->GetPosition(), 0, true,
                                 -1.0f, false);
        take_away(info, proj);
    }
    return 1;
}
