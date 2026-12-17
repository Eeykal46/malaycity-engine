// mc/samp/game_mobile/combat_gta.cpp - jambatan S9 senjata + mati ke GTA mobile (dipanggil ikut nama, tiada hook).
// S9a: RPC 79 = skrip ADD_EXPLOSION_VARIABLE_SHAKE (client lama create_explosion_with_radius): CExplosion::AddExplosion
// tanpa pemilik, bunyi hidup, goncang kamera dari teras (nilai R5).
// S9b: pintu #37 CWeapon::DoBulletImpact (tembakan kita -> paket 206), #38
// CPedDamageResponseCalculator::ComputeDamageResponse (rosak kita / pemain lain -> RPC 115 + friendly fire), #39
// CBulletInfo::Update (peluru sniper teropong -> 206). Client lama buat ni dengan hook CWeapon::FireInstantHit /
// CWeapon::ProcessLineOfSight / ComputeDamageResponse + main semula tembakan pemain lain dengan peluru GTA; kita tiada
// hook, jadi peluru pemain lain (206) dilukis sendiri (jejak + kesan hentaman di titik CWorld::ProcessLineOfSight) dan
// rosak kita lalu CWeapon::GenerateDamageEvent (laluan rosak GTA biasa, pintu #38 hantar TakeDamage).
#include "../core/combat.h"
#include "../core/game.h"
#include "../core/network.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Audio/AudioEngine.h"
#include "Code/Collision/ColModel.h"
#include "Code/Collision/ColPoint.h"
#include "Code/Collision/ColTriangle.h"
#include "Code/Collision/Collision.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/localisation.h"
#include "Code/Core/player.h"
#include "Code/Effects/fx.h"
#include "Code/Maths/Maths.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/glass.h"
#include "Code/Renderer/specialfx.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"
#include "Code/Weapons/explosion.h"

#include <cmath>

// Pemalar GTA untuk pelet senapang patah (global dalam Code/Weapons/Weapon.cpp, dipakai CWeapon::FireInstantHit)
extern float SHOTGUN_SPREAD_RATE;
extern int SHOTGUN_NUM_PELLETS;
extern int SPAS_NUM_PELLETS;

namespace mcsamp
{
namespace game
{
namespace
{
constexpr int MaxPellets = 15;  // MAX_SHOTGUN_PELLETS (Weapon.cpp)
uint32 ShotgunFrame = 0xFFFFFFFF;

CVector vec(const float v[3])
{
    return CVector(v[0], v[1], v[2]);
}

void put(float out[3], const CVector &v)
{
    out[0] = v.x;
    out[1] = v.y;
    out[2] = v.z;
}

bool shotgun(int weapon)
{
    return weapon == WEAPONTYPE_SHOTGUN || weapon == WEAPONTYPE_SAWNOFF_SHOTGUN || weapon == WEAPONTYPE_SPAS12_SHOTGUN;
}

// senjata peluru (instant hit) yang server terima dalam 206: pistol .. sniper + minigun
bool gun(int weapon)
{
    return (weapon >= WEAPONTYPE_PISTOL && weapon <= WEAPONTYPE_SNIPERRIFLE) || weapon == WEAPONTYPE_MINIGUN;
}

// pemain SA-MP bagi entiti GTA: ped pemain lain, atau pemandu pemain lain kenderaan server (macam death_cause S9a)
int32_t player_of(const CEntity *e)
{
    if (!e)
        return -1;
    if (e->GetIsTypePed())
        return remote_id_of((const CPed *)e);
    if (e->GetIsTypeVehicle())
    {
        const CVehicle *v = (const CVehicle *)e;
        if (vehicle_id_of(v) != 0xFFFF && v->pDriver)
            return remote_id_of(v->pDriver);
    }
    return -1;
}

// tembakan pemain sendiri -> Bullet (client lama SendBulletSync + SendBulletSyncData)
void send_local_bullet(CPlayerPed *me, CEntity *hit, const CVector &origin, const CVector &pos, bool world_hit,
                       int weapon)
{
    Bullet b;
    b.weapon = (uint8_t)weapon;
    put(b.origin, origin);
    put(b.hit, pos);
    CEntity *base = NULL;  // entiti rujukan offset
    if (hit && hit->GetIsTypePed())
    {
        CPed *ped = (CPed *)hit;
        const int32_t id = remote_id_of(ped);
        const uint16_t car = ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle ? vehicle_id_of(ped->m_pMyVehicle) : 0xFFFF;
        if (id >= 0 && car != 0xFFFF)
        {
            // SA-MP: pemain dalam kenderaan = kena kenderaan dia (OnPlayerWeaponShot tak pernah jenis pemain)
            b.type = 2;
            b.id = car;
            base = ped->m_pMyVehicle;
        }
        else if (id >= 0)
        {
            b.type = 1;
            b.id = (uint16_t)id;
            base = ped;
            // client lama: pemain yang kena < 1 m dari kita = senjata 0 (server buang, macam SA-MP)
            if ((ped->GetPosition() - me->GetPosition()).Magnitude() < 1.0f)
                b.weapon = 0;
        }
    }
    else if (hit && hit->GetIsTypeVehicle())
    {
        const uint16_t id = vehicle_id_of((CVehicle *)hit);
        if (id != 0xFFFF)
        {
            b.type = 2;
            b.id = id;
            base = hit;
        }
    }
    if (base)
        put(b.offset, pos - base->GetPosition());  // lagcomp: titik kena - kedudukan entiti (paksi dunia)
    else if (world_hit)
        put(b.offset, pos);  // kena dunia / ped / kenderaan bukan SA-MP: titik kena; tak kena apa-apa: 0
    combat_local_bullet(b);
}

// kesan hentaman peluru pemain lain (macam CWeapon::DoBulletImpact tanpa rosak): darah pada ped, kaca, debu / percikan
// ikut permukaan, bunyi kena
void impact(CEntity *hit, CColPoint &cp, const CVector &dir)
{
    if (hit->GetIsTypePed())
    {
        if (CLocalisation::Blood())
            g_fx.AddBlood(cp.GetPosition(), cp.GetNormal(), cp.GetPieceTypeB() == PED_SPHERE_HEAD ? 16 : 8,
                          ((CPed *)hit)->m_lightingFromCollision);
        return;
    }
    CGlass::WasGlassHitByBullet(hit, cp.GetPosition());
    if (TheCamera.IsSphereVisible(cp.GetPosition(), 1.0f))
        g_fx.AddBulletImpact(cp.GetPosition(), cp.GetNormal(), cp.GetSurfaceTypeB(), 8,
                             CColTriangle::CalculateLighting(cp.GetLightingB(), 0.5f));
    const float dot = DotProduct(dir, cp.GetNormal());
    if (dot < 0.0f)
        AudioEngine.ReportBulletHit(hit, cp.GetSurfaceTypeB(), cp.GetPosition(), CMaths::ASin(-dot) * 180.0f / PI);
}

// bahagian badan bila garis kita tak kena ped kita (pose lain di skrin penembak): ikut tinggi offset dari kedudukan ped
ePedPieceTypes guess_piece(CPed *victim, const CVector &offset)
{
    if (offset.z > 0.55f)
        return PED_SPHERE_HEAD;
    if (offset.z > 0.1f)
        return PED_SPHERE_CHEST;
    if (offset.z > -0.25f)
        return PED_SPHERE_MIDSECTION;
    return DotProduct(offset, victim->GetMatrix().GetRight()) < 0.0f ? PED_SPHERE_LEG_L : PED_SPHERE_LEG_R;
}

// pelet senapang patah yang kena ped kita: ujian pelet GTA sendiri (CWeapon::SetUpPelletCol + ProcessColModels, macam
// FireInstantHit) pada titik kena. Penembak sudah tentukan kena (lagcomp): sekurang-kurangnya satu pelet.
int pellets(CPed *victim, CEntity *shooter, const CVector &origin, CColPoint &at, eWeaponType type)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, WEAPONSKILL_STD);
    const int count = type == WEAPONTYPE_SPAS12_SHOTGUN ? SPAS_NUM_PELLETS : SHOTGUN_NUM_PELLETS;
    if (!wi || wi->GetAccuracy() <= 0.0f || count <= 0 || count > MaxPellets || !victim->m_pRwObject)
        return 1;
    CWorld::fWeaponSpreadRate = SHOTGUN_SPREAD_RATE / wi->GetAccuracy();
    CWeapon weapon;
    CMatrix test;
    CVector start = origin;
    weapon.SetUpPelletCol(count, shooter, victim, start, at, test);
    CColModel *col = ((CPedModelInfo *)CModelInfo::GetModelInfo(victim->GetModelIndex()))
                         ->AnimatePedColModelSkinned((RpClump *)victim->m_pRwObject);
    float ratios[MaxPellets];
    for (int i = 0; i < MaxPellets; ++i)
        ratios[i] = 1.0f;
    if (col)
        CCollision::ProcessColModels(test, CWeapon::ms_PelletTestCol, victim->GetMatrix(), *col, CWorld::m_aTempColPts,
                                     CWorld::m_aTempColPts, ratios, false);
    CWorld::ResetLineTestOptions();
    int hits = 0;
    for (int i = 0; i < count; ++i)
        hits += ratios[i] < 1.0f ? 1 : 0;
    return hits > 0 ? hits : 1;
}

// peluru pemain lain kena kita: rosak GTA biasa (penembak = ped dia, jadi pintu #38 hantar TakeDamage dengan id dia)
void hurt_local(CPlayerPed *me, CPed *shooter, const Bullet &b, const CVector &origin, const CVector &end,
                const CVector &dir, CColPoint *line)
{
    const eWeaponType type = (eWeaponType)b.weapon;
    CColPoint at;
    if (line)
        at = *line;
    else
    {
        at.SetPosition(end);
        at.SetNormal(CVector(-dir.x, -dir.y, -dir.z));
        at.SetPieceTypeB((uint8)guess_piece(me, vec(b.offset)));
    }
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, shooter->GetWeaponSkill(type));
    int32 damage = wi ? wi->GetWeaponDamage() : 0;
    if (damage > 0 && shotgun(b.weapon))
        damage *= pellets(me, shooter, origin, at, type);
    if (damage <= 0)
        return;
    const CVector &pos = me->GetPosition();
    const int32 side = me->GetLocalDirection(CVector2D(origin.x - pos.x, origin.y - pos.y));
    CWeapon::GenerateDamageEvent(me, shooter, type, damage, (ePedPieceTypes)at.GetPieceTypeB(), side);
    if (!line && CLocalisation::Blood())
        g_fx.AddBlood(at.GetPosition(), at.GetNormal(), 8, me->m_lightingFromCollision);
}

// peluru pemain lain kena kenderaan yang kita pandu (macam DoBulletImpact cabang kenderaan): tayar pecah atau rosak
void hurt_vehicle(CVehicle *v, CPed *shooter, const Bullet &b, const CVector &end, CEntity *hit, CColPoint &cp)
{
    const uint8 piece = cp.GetPieceTypeB();
    if (hit == v && piece >= COLPOINT_PIECETYPE_FRONTLEFTWHEEL && piece <= COLPOINT_PIECETYPE_REARRIGHTWHEEL)
    {
        v->BurstTyre(piece, true);
        g_fx.AddTyreBurst(cp.GetPosition(), cp.GetNormal());
        return;
    }
    const eWeaponType type = (eWeaponType)b.weapon;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, shooter->GetWeaponSkill(type));
    if (wi && wi->GetWeaponDamage() > 0)
        v->InflictDamage(shooter, type, (float)wi->GetWeaponDamage(), hit == v ? cp.GetPosition() : end);
}
}  // namespace

void explosion(float x, float y, float z, uint32_t type, float camera_shake)
{
    CExplosion::AddExplosion(NULL, NULL, (eExplosionType)type, CVector(x, y, z), 0, true, camera_shake, false);
}

bool remote_bullet(uint16_t shooter, const Bullet &b, bool hurt_me, bool hurt_vehicle_flag)
{
    CPed *ped = remote_ped_of(shooter);
    if (!ped)
        return false;
    CPlayerPed *me = FindPlayerPed(-1);
    const CVector origin = vec(b.origin);
    CVector end = vec(b.hit);
    CEntity *target = NULL;
    if (b.type == 1)
        target = b.id == settings().my_id ? (CEntity *)me : (CEntity *)remote_ped_of(b.id);
    else if (b.type == 2)
        target = vehicle_of(b.id);
    if (target)
        end = target->GetPosition() + vec(b.offset);  // entiti di skrin kita (lagcomp: offset dari penembak)
    CVector dir = end - origin;
    const float length = dir.Magnitude();
    const bool line_ok = length > 0.05f && length < 500.0f;
    CColPoint cp;
    CEntity *hit = NULL;
    if (line_ok)
    {
        dir /= length;
        const CVector far = end + dir * 0.5f;  // garis tembus titik kena supaya permukaan entiti dikesan
        CWorld::pIgnoreEntity =
            ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle ? (CEntity *)ped->m_pMyVehicle : (CEntity *)ped;
        CWorld::bIncludeCarTyres = true;
        CWorld::bIncludeBikers = true;
        if (!CWorld::ProcessLineOfSight(origin, far, cp, hit, true, true, true, true, true, false, false, true))
            hit = NULL;
        if (hit && hit->GetIsTypeVehicle())
            CWeapon::CheckForShootingVehicleOccupant(&hit, &cp, (eWeaponType)b.weapon, origin, far);
        CWorld::ResetLineTestOptions();
        CVector from = origin, stop = hit ? cp.GetPosition() : end;
        CBulletTraces::AddTrace(&from, &stop, b.weapon, ped);
        if (hit)
            impact(hit, cp, dir);
    }
    else
        dir = CVector(0.0f, 0.0f, -1.0f);
    if (!me || !gun(b.weapon))
        return true;
    if (hurt_me && me->IsAlive() && (b.type == 1 || (hit && hit == me)))
        hurt_local(me, ped, b, origin, end, dir, hit == me ? &cp : NULL);
    CVehicle *car = b.type == 2 ? vehicle_of(b.id) : NULL;
    if (hurt_vehicle_flag && car && me->m_nPedFlags.bInVehicle && me->m_pMyVehicle == car && hit != me)
        hurt_vehicle(car, ped, b, end, hit, cp);
    return true;
}
}  // namespace game
}  // namespace mcsamp

using namespace mcsamp;
using namespace mcsamp::game;

// Pintu #37 (awal CWeapon::DoBulletImpact): satu 206 setiap tembakan pemain sendiri. Pelet senapang patah perantaraan
// (nIncrementalHit > 0) dilangkau; das senapang patah = satu paket (frame sama, macam SA-MP: peluru dihantar dari garis
// utama, bukan setiap pelet). Pemandu tak hantar (SA-MP: OnPlayerWeaponShot tiada untuk pemandu).
extern "C" void mc_samp_bullet(void *shooter, void *hit, void *origin, void *target, void *colpoint, int incremental,
                               int weapon)
{
    if (!mc_samp_active() || incremental > 0 || !shooter || !origin || !target)
        return;
    CPlayerPed *me = FindPlayerPed(-1);
    if (!me || shooter != (void *)me)
        return;
    if (me->m_nPedFlags.bInVehicle && me->m_pMyVehicle && me->m_pMyVehicle->pDriver == me)
        return;
    if (shotgun(weapon))
    {
        if (CTimer::m_FrameCounter == ShotgunFrame)
            return;
        ShotgunFrame = CTimer::m_FrameCounter;
    }
    CEntity *e = (CEntity *)hit;
    const CVector pos = e && colpoint ? ((CColPoint *)colpoint)->GetPosition() : *(CVector *)target;
    send_local_bullet(me, e, *(CVector *)origin, pos, e != NULL, weapon);
}

// Pintu #38 (ComputeDamageResponse lepas respons dimulakan): rosak yang GTA kira. Kita mangsa = TakeDamage (penyerang
// = ped / pemandu pemain lain) atau disekat (pasukan sama). Ped pemain lain mangsa = GiveDamage bila kita penyerang;
// nyawa ped dia tak diubah langsung (nyawa = sync dia, mati = RPC 166). 1 = GTA tak tolak nyawa.
extern "C" int mc_samp_damage(void *victim, const void *inflictor, float raw, int weapon, int piece)
{
    if (!mc_samp_active() || !victim || !std::isfinite(raw))
        return 0;
    CPlayerPed *me = FindPlayerPed(-1);
    if (!me)
        return 0;
    const float amount = raw * 0.33f;  // SA-MP: rosak mentah GTA x 0.33 (AccountForPedDamageStats untuk pemain)
    if (victim == (void *)me)
    {
        const int32_t issuer = inflictor == (const void *)me ? -1 : player_of((const CEntity *)inflictor);
        return combat_local_damage(true, issuer >= 0 ? (uint16_t)issuer : 0xFFFF, amount, (uint32_t)weapon,
                                   (uint32_t)piece)
                   ? 1
                   : 0;
    }
    const int32_t id = remote_id_of((const CPed *)victim);
    if (id < 0)
        return 0;  // ped GTA biasa: rosak GTA asal
    if (inflictor == (const void *)me)
        combat_local_damage(false, (uint16_t)id, amount, (uint32_t)weapon, (uint32_t)piece);
    return 1;
}

// Pintu #39 (CBulletInfo::Update, peluru kena sesuatu): peluru sniper teropong pemain sendiri (CWeapon::FireSniper,
// peluru bergerak) = 206 macam client lama (sniper dihantar hanya bila kena entiti). Asal = kamera (FireSniper mula
// peluru di kamera aktif).
extern "C" void mc_samp_sniper_bullet(void *owner, void *hit, void *colpoint, int weapon)
{
    if (!mc_samp_active() || !owner || !hit || !colpoint)
        return;
    CPlayerPed *me = FindPlayerPed(-1);
    if (!me || owner != (void *)me)
        return;
    const CVector origin = TheCamera.Cams[TheCamera.ActiveCam].Source;
    send_local_bullet(me, (CEntity *)hit, origin, ((CColPoint *)colpoint)->GetPosition(), true, weapon);
}
