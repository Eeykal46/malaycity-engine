// source/samp/game_mobile/combat_gta.cpp - jambatan S9 senjata + mati ke GTA mobile (dipanggil ikut nama, tiada hook).
// S9a: RPC 79 = skrip ADD_EXPLOSION_VARIABLE_SHAKE (client lama create_explosion_with_radius): CExplosion::AddExplosion
// tanpa pemilik, bunyi hidup, goncang kamera dari teras (nilai R5).
// S9b: pintu #37 CWeapon::DoBulletImpact (tembakan kita -> paket 206), #38
// CPedDamageResponseCalculator::ComputeDamageResponse (rosak kita / pemain lain -> RPC 115 + friendly fire), #39
// CBulletInfo::Update (peluru sniper teropong -> 206).
// S9e (docs/SAMP_TERTINGGAL.md A3 + A4): peluru pemain lain = peluru GTA sebenar macam client SA-MP PC. SA-MP PC (dan
// client lama) main semula 206 dengan CWeapon::FireInstantHit dari ped penembak + hook CWorld::ProcessLineOfSight
// (lagcomp: hujung garis = titik kena x 2 - asal; 206 tanpa entiti tak boleh kena ped / kenderaan kita). Kita tiada
// hook: pintu #40 (FireInstantHit lepas garis tembakan utama) buat garis yang sama. GTA buat jejak, darah, kaca, tayar,
// rosak kenderaan, pelet senapang patah; kena kita = rosak GTA biasa, pintu #38 hantar TakeDamage. Server lag
// compensation mati: tiada 206, tembakan pemain lain (S5c / S8d ikut animasi + kekunci) jadi peluru GTA dari titik
// bidik dia, mangsa kira kena (macam SA-MP PC).
#include "../core/actors.h"
#include "../core/combat.h"
#include "../core/game.h"
#include "../core/local_player.h"
#include "../core/network.h"
#include "../core/surfing.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Audio/AudioEngine.h"
#include "Code/Collision/ColPoint.h"
#include "Code/Core/Camera.h"
#include "Code/Core/SurfaceTable.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Effects/fx.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Draw.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/WaterLevel.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"
#include "Code/Weapons/explosion.h"
#include "Code/skeleton/skeleton.h"  // RsGlobal

#include <cmath>
#include <cstdio>

namespace mcsamp
{
namespace game
{
namespace
{
// Tembakan pemain lain yang sedang dimain lewat CWeapon::FireInstantHit; dibaca pintu #40 (satu garis sahaja: garis
// kedua pelet senapang patah = GTA biasa, macam hook SA-MP PC)
struct ShotLine
{
    CPed *shooter = NULL;       // NULL = tiada tembakan dimain
    bool forced = false;        // 206 (lagcomp): garis lalu titik kena penembak; false = tembakan bebas (lagcomp mati)
    CEntity *target = NULL;     // 206: pemain / kenderaan yang kena, di skrin kita (NULL = tiada / luar strim)
    CVector offset;             // 206: titik kena - kedudukan entiti (paksi dunia, client lama SendBulletSync)
    CVector point;              // 206: titik kena dunia; tembakan bebas: titik bidik
    bool nothing = false;       // 206 jenis 0 offset 0: peluru tak kena apa-apa
    bool allow_me = true;       // false = belum spawn: peluru tak kena ped kita
    bool allow_vehicle = true;  // false = EnableVehicleFriendlyFire + pasukan sama
    eWeaponType weapon = WEAPONTYPE_UNARMED;
    float range = 0.0f;
    bool used = false;          // pintu #40 sudah dilalui
    CEntity *hit = NULL;        // hasil garis
    bool cancelled = false;     // garis kena kita / kenderaan kita tapi dibatalkan
};
ShotLine Line;

uint8_t LagCompensation = 1;
uint32_t Replays = 0, FreeShots = 0;
unsigned ReplayLogs = 0, FreeLogs = 0;

CVector vec(const float v[3])
{
    return CVector(v[0], v[1], v[2]);
}

// senjata peluru (instant hit) yang server terima dalam 206: pistol .. sniper + minigun
bool gun(int weapon)
{
    return (weapon >= WEAPONTYPE_PISTOL && weapon <= WEAPONTYPE_SNIPERRIFLE) || weapon == WEAPONTYPE_MINIGUN;
}

// muncung senjata di tangan ped (macam kesan tembakan S5c): offset tembak weapon.dat pada tulang tangan
CVector muzzle(CPed *ped, CWeaponInfo *wi, bool left)
{
    CVector barrel = wi->GetWeaponFireOffset();
    if (ped->m_nPedFlags.bCalledPreRender)
        ped->GetTransformedBonePosition(barrel, left ? BONETAG_L_HAND : BONETAG_R_HAND, false);
    else
    {
        barrel = ped->GetPosition();
        barrel.z += 0.7f;
    }
    return barrel;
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
    b.origin[0] = origin.x;
    b.origin[1] = origin.y;
    b.origin[2] = origin.z;
    b.hit[0] = pos.x;
    b.hit[1] = pos.y;
    b.hit[2] = pos.z;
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
    else if (hit && hit->GetIsTypeObject())
    {
        // S19d: objek server = jenis 3, juga untuk objek pemain (server bezakan ikut id). PC tak pernah jumpa id 0
        const uint16_t id = object_id_of(hit);
        if (id != 0xFFFF && id != 0)
        {
            b.type = 3;
            b.id = id;
            base = hit;
        }
    }
    CVector offset(0.0f, 0.0f, 0.0f);
    if (base)
        offset = pos - base->GetPosition();  // lagcomp: titik kena - kedudukan entiti (paksi dunia)
    else if (world_hit)
        offset = pos;  // kena dunia / ped / kenderaan / objek bukan SA-MP: titik kena; tak kena apa-apa: 0
    b.offset[0] = offset.x;
    b.offset[1] = offset.y;
    b.offset[2] = offset.z;
    combat_local_bullet(b);
}

// peluru GTA sebenar dari ped pemain lain: CWeapon sementara jenis senjata tembakan (senjata di tangan ped mungkin
// belum bertukar; peluru 0 tak disemak FireInstantHit). Tiada kesan senjata di sini (kilat, kelongsong, bunyi = S5c /
// S8d ikut masa animasi), jadi tiada kilat berganda. Garis tembakan dibuat pintu #40 ikut Line.
void fire(CPed *ped, const CVector &barrel, const CVector &aim)
{
    CWeapon weapon(Line.weapon, 0);
    CVector start = barrel, gun_at = barrel, target = aim;
    weapon.FireInstantHit(ped, &start, &gun_at, NULL, &target, NULL, true, false);
    Line.shooter = NULL;
}

// "hit me", "hit player 3", "hit vehicle 12", "hit the world", "hit nothing", "... cancelled (...)"
void result_text(char *out, size_t size)
{
    CPlayerPed *me = FindPlayerPed(-1);
    CEntity *h = Line.hit;
    if (!Line.used)
        snprintf(out, size, "door #40 not reached");
    else if (Line.cancelled)
        snprintf(out, size, "line crossed my ped / vehicle, cancelled (%s)",
                 !Line.allow_me        ? "not spawned"
                 : !Line.allow_vehicle ? "vehicle friendly fire"
                                       : "the shooter hit no player or vehicle");
    else if (!h)
        snprintf(out, size, "hit nothing");
    else if (me && h == (CEntity *)me)
        snprintf(out, size, "hit me");
    else if (h->GetIsTypePed())
    {
        const int32_t id = remote_id_of((CPed *)h);
        if (id >= 0)
            snprintf(out, size, "hit player %d", (int)id);
        else
            snprintf(out, size, "hit a GTA ped");
    }
    else if (h->GetIsTypeVehicle())
    {
        const uint16_t id = vehicle_id_of((CVehicle *)h);
        if (me && me->m_nPedFlags.bInVehicle && h == (CEntity *)me->m_pMyVehicle)
            snprintf(out, size, "hit my vehicle %u", (unsigned)id);
        else if (id != 0xFFFF)
            snprintf(out, size, "hit vehicle %u", (unsigned)id);
        else
            snprintf(out, size, "hit a GTA vehicle");
    }
    else
        snprintf(out, size, "hit the world");
}
}  // namespace

void explosion(float x, float y, float z, uint32_t type, float camera_shake)
{
    CExplosion::AddExplosion(NULL, NULL, (eExplosionType)type, CVector(x, y, z), 0, true, camera_shake, false);
}

void lag_compensation(uint8_t mode)
{
    if (mode != LagCompensation)
        mc_samp_log("lag compensation %u: %s", (unsigned)mode,
                    mode ? "other players' bullets come from packet 206 (replayed as GTA bullets)"
                         : "no packet 206, other players' shots fire GTA bullets from their aim + keys");
    LagCompensation = mode;
}

bool remote_bullet(uint16_t shooter, const Bullet &b, bool allow_me, bool allow_vehicle)
{
    CPed *ped = remote_ped_of(shooter);
    if (!ped)
        return false;
    if (LagCompensation == 0)
        return true;  // lag compensation mati: peluru dari tembakan bebas (server tak patut hantar 206; elak berganda)
    if (!gun(b.weapon))
        return true;  // server hantar senjata menembak sahaja (client lama: 22..34 + 38)
    const eWeaponType type = (eWeaponType)b.weapon;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, WEAPONSKILL_STD);
    if (!wi)
        return true;
    CPlayerPed *me = FindPlayerPed(-1);
    CEntity *target = NULL;
    if (b.type == 1)
        target = b.id == settings().my_id ? (CEntity *)me : (CEntity *)remote_ped_of(b.id);
    else if (b.type == 2)
        target = vehicle_of(b.id);
    Line = ShotLine();
    Line.shooter = ped;
    Line.forced = true;
    Line.target = target;
    Line.offset = vec(b.offset);
    Line.point = vec(b.hit);
    Line.nothing = b.type == 0 && b.offset[0] == 0.0f && b.offset[1] == 0.0f && b.offset[2] == 0.0f;
    Line.allow_me = allow_me;
    Line.allow_vehicle = allow_vehicle;
    Line.weapon = type;
    Line.range = wi->GetWeaponRange();
    const CVector aim = target ? target->GetPosition() + Line.offset : Line.point;
    fire(ped, muzzle(ped, wi, false), aim);
    ++Replays;
    const bool on_me = me && Line.hit == (CEntity *)me;
    if (on_me ? ++ReplayLogs <= 200 : (++ReplayLogs <= 30 || Replays % 100 == 0))
    {
        char text[96];
        result_text(text, sizeof(text));
        mc_samp_log("remote player %u: bullet replay #%u (weapon %u, GTA bullet): %s", (unsigned)shooter,
                    (unsigned)Replays, (unsigned)b.weapon, text);
    }
    return true;
}

bool remote_free_shots()
{
    return LagCompensation == 0;
}

void remote_free_shot(uint16_t id, CPed *ped, bool left, const CVector &point)
{
    if (LagCompensation != 0 || !ped)
        return;
    const eWeaponType type = ped->GetWeapon()->m_eWeaponType;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, WEAPONSKILL_STD);
    if (!gun(type) || !wi)
        return;
    Line = ShotLine();
    Line.shooter = ped;
    Line.forced = false;
    Line.point = point;
    Line.allow_me = local_player_spawned();
    Line.allow_vehicle = !combat_vehicle_blocked(id);
    Line.weapon = type;
    Line.range = wi->GetWeaponRange();
    fire(ped, muzzle(ped, wi, left), point);
    ++FreeShots;
    CPlayerPed *me = FindPlayerPed(-1);
    const bool on_me = me && Line.hit == (CEntity *)me;
    if (on_me ? ++FreeLogs <= 200 : (++FreeLogs <= 30 || FreeShots % 100 == 0))
    {
        char text[96];
        result_text(text, sizeof(text));
        mc_samp_log("remote player %u: shot #%u (weapon %u, GTA bullet, lag compensation off): %s", (unsigned)id,
                    (unsigned)FreeShots, (unsigned)type, text);
    }
}
}  // namespace game
}  // namespace mcsamp

using namespace mcsamp;
using namespace mcsamp::game;

namespace
{
uint32 ShotgunFrame = 0xFFFFFFFF;
}

// Pintu #37 (awal CWeapon::DoBulletImpact): satu 206 setiap tembakan pemain sendiri. Pelet senapang patah perantaraan
// (nIncrementalHit > 0) dilangkau; das senapang patah = satu paket (frame sama, macam SA-MP: peluru dihantar dari garis
// utama, bukan setiap pelet). Pemandu tak hantar (SA-MP: OnPlayerWeaponShot tiada untuk pemandu). Peluru ped pemain
// lain (S9e) lalu sini juga: penembak bukan kita, diabaikan.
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
    if (weapon == WEAPONTYPE_SHOTGUN || weapon == WEAPONTYPE_SAWNOFF_SHOTGUN || weapon == WEAPONTYPE_SPAS12_SHOTGUN)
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
        // menumpang atas kenderaan / objek bergerak (surfing): rosak dari benda tu dan rosak jatuh dibatalkan tanpa RPC,
        // macam SA-MP 0.3.7 (kalau tidak kereta yang ditumpang melanggar kaki kita = nyawa turun)
        if (const uint16_t surface = surf_local_surface())
        {
            const CEntity *under = surface >= 2000 ? (const CEntity *)object_entity((uint16_t)(surface - 2000))
                                                   : (const CEntity *)vehicle_of(surface);
            if (weapon == WEAPONTYPE_FALL || (under && inflictor == (const void *)under))
                return 1;
        }
        const int32_t issuer = inflictor == (const void *)me ? -1 : player_of((const CEntity *)inflictor);
        return combat_local_damage(true, issuer >= 0 ? (uint16_t)issuer : 0xFFFF, amount, (uint32_t)weapon,
                                   (uint32_t)piece)
                   ? 1
                   : 0;
    }
    const int32_t id = remote_id_of((const CPed *)victim);
    if (id < 0)
    {
        // S18a: aktor server. PC: rosak dari sesiapa pun dibatalkan, yang dari kita dilapor (nilai mentah)
        const int32_t actor = actor_id_of((const CPed *)victim);
        if (actor < 0)
            return 0;  // ped GTA biasa: rosak GTA asal
        if (inflictor == (const void *)me)
            actor_local_damage((uint16_t)actor, raw, (uint32_t)weapon, (uint32_t)piece);
        return 1;
    }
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

// Pintu #171 (CWorld::ProcessLineOfSightSectorList): pemain lain atas kaki tanpa kolisi (sedang naik kenderaan, menumpang
// kenderaan / objek) tetap ada badan untuk peluru. SA-MP PC menghidupkan kolisi semua pemain atas kaki semasa peluru dikira;
// di sini tanda GTA untuk penunggang motosikal (dipadam GTA setiap frame, dibaca bila garis tu untuk peluru sahaja).
extern "C" void mc_samp_line_meets(void *entity)
{
    CPed *ped = (CPed *)entity;
    if (CWorld::bIncludeBikers && !ped->GetUsesCollision() && !ped->m_nPedFlags.bInVehicle && mcsamp::game::remote_id_of(ped) >= 0)
        ped->m_nPedFlags.bTestForShotInVehicle = true;
}

// Pintu #172 (CTaskSimpleFight, senarai ped yang mungkin kena tumbukan)
extern "C" int mc_samp_no_melee(const void *ped)
{
    return ped && mcsamp::game::passes_through(ped) ? 1 : 0;
}

// Pintu #40 (CWeapon::FireInstantHit, lepas garis tembakan utama, sebelum event tembakan + pelet): tembakan pemain lain
// yang dimain S9e. Garis diganti macam hook lagcomp SA-MP PC: 206 dengan entiti = hujung = titik kena x 2 - asal (garis
// lalu badan / kenderaan sasaran di skrin kita; benda lain di tengah jalan tetap kena dulu); 206 tanpa entiti = lalu
// titik kena dunia (tak kena apa-apa: lurus sejauh jarak senjata) dan tak boleh kena ped / kenderaan kita; tembakan
// bebas (lagcomp mati) = tepat ke titik bidik sejauh jarak senjata. Abai ped / kenderaan penembak, termasuk tayar +
// penunggang motosikal (macam garis pemain GTA). Percikan air bila tembak ke bawah (FireInstantHit buat untuk pemain
// sahaja).
extern "C" void mc_samp_shot_line(void *shooter, void *origin, void *end, void *colpoint, void *hit)
{
    if (!Line.shooter || shooter != (void *)Line.shooter || !origin || !end || !colpoint || !hit)
        return;
    CPed *ped = Line.shooter;
    Line.shooter = NULL;
    const CVector o = *(const CVector *)origin;
    CVector stop;
    if (Line.forced && Line.target)
    {
        const CVector p = Line.target->GetPosition() + Line.offset;
        stop = p + (p - o);
    }
    else if (Line.forced && !Line.nothing)
        stop = Line.point + (Line.point - o);
    else
    {
        CVector dir = Line.point - o;
        if (dir.Magnitude() < 0.01f)
            dir = ped->GetMatrix().GetForward();
        dir.Normalise();
        stop = o + dir * Line.range;
    }
    const bool in_car = ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle;
    CWorld::pIgnoreEntity = in_car ? (CEntity *)ped->m_pMyVehicle : (CEntity *)ped;
    CWorld::bIncludeDeadPeds = true;
    CWorld::bIncludeCarTyres = true;
    CWorld::bIncludeBikers = true;
    // penunggang motosikal diuji ikut bendera ni; penembak atas motosikal (abai = motosikal) tak boleh kena diri sendiri
    const bool biker = ped->m_nPedFlags.bTestForShotInVehicle;
    if (in_car)
        ped->m_nPedFlags.bTestForShotInVehicle = false;
    CColPoint &cp = *(CColPoint *)colpoint;
    CEntity *&h = *(CEntity **)hit;
    if (!CWorld::ProcessLineOfSight(o, stop, cp, h, true, true, true, true, true, false, false, true))
        h = NULL;
    ped->m_nPedFlags.bTestForShotInVehicle = biker;
    if (h && h->GetIsTypeVehicle())
        CWeapon::CheckForShootingVehicleOccupant(&h, &cp, Line.weapon, o, stop);
    CPlayerPed *me = FindPlayerPed(-1);
    CEntity *car = me && me->m_nPedFlags.bInVehicle ? (CEntity *)me->m_pMyVehicle : NULL;
    const bool no_entity = Line.forced && !Line.target;  // SA-MP: 206 tanpa entiti tak boleh kena kita
    if (h && me && h == (CEntity *)me && (!Line.allow_me || no_entity))
    {
        h = NULL;
        Line.cancelled = true;
    }
    else if (h && car && h == car && (!Line.allow_vehicle || no_entity))
    {
        h = NULL;
        Line.cancelled = true;
    }
    *(CVector *)end = stop;
    if (stop.z < o.z)
    {
        CVector water;
        if (CWaterLevel::TestLineAgainstWater(o, h ? cp.GetPosition() : stop, &water))
        {
            g_fx.TriggerBulletSplash(water);
            AudioEngine.ReportBulletHit(NULL, SURFACE_TYPE_WATER_SHALLOW, water, 0.0f);
        }
    }
    Line.used = true;
    Line.hit = h;
}

// Pintu CHud::DrawCrossHairs. Peluru orang ketiga pergi ke titik (0.53, 0.40) skrin 4:3 (CCamera::Find3rdPersonCamTarget
// Vector guna sudut pandangan kamera), tapi CDraw::SetFOV buka sudut pandangan untuk skrin lebar. Crosshair dilukis tetap di
// (0.53, 0.40): iPhone 19.5:9 peluru kena 38 piksel lebih rendah. Titik lukis dipadankan dengan sudut skrin sebenar (client
// Android lama guna anggaran lurus untuk masalah yang sama).
extern "C" void mc_samp_crosshair(float *x, float *y)
{
    if (!mc_samp_active() || !x || !y)
        return;
    const float shot = std::tan(TheCamera.FindCamFOV() * (float)(M_PI / 360.0));
    const float screen = std::tan(CDraw::GetFOV() * (float)(M_PI / 360.0));
    if (!std::isfinite(shot) || !std::isfinite(screen) || shot <= 0.0f || screen <= shot)
        return;  // 4:3 atau lebih sempit: sudah tepat
    const float cx = RsGlobal.screenWidth * 0.5f, cy = RsGlobal.screenHeight * 0.5f;
    *x = cx + (*x - cx) * (shot / screen);
    *y = cy + (*y - cy) * (shot / screen);
}
