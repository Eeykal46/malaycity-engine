// source/samp/game_mobile/combat_gta.cpp - jambatan S9 senjata + mati ke GTA mobile (dipanggil ikut nama, tiada hook).
// S9a: RPC 79 = skrip ADD_EXPLOSION_VARIABLE_SHAKE (client lama create_explosion_with_radius): CExplosion::AddExplosion
// tanpa pemilik, bunyi hidup, goncang kamera dari teras (nilai R5).
// S9b: pintu #37 CWeapon::ProcessLineOfSight + #40 FireInstantHit (tembakan kita -> paket 206), #38
// CPedDamageResponseCalculator::ComputeDamageResponse (rosak kita / pemain lain -> RPC 115 + friendly fire), #39
// CBulletInfo::Update (peluru sniper teropong -> 206).
// Lag compensation server (InitGame, disemak dalam samp.dll 0.3.7-R5): 1 (lalai) = titik kena dalam 206 ikut paksi badan /
// kenderaan yang kena, 2 = beza kedudukan paksi dunia, 0 = tiada 206 langsung.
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
#include "Code/Core/ModelIds.h"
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
    CVector offset;             // 206: titik kena dari entiti (paksi ikut lag compensation, hit_point)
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

// Garis utama tembakan pemain sendiri (pintu #37), dihantar oleh pintu #40 dalam FireInstantHit yang sama
struct OwnShot
{
    bool tested = false;
    CVector start, point;  // mula garis (sinar kamera bila membidik) dan titik kena (hujung garis bila tak kena apa-apa)
    CEntity *hit = NULL;
    int weapon = 0;
};
OwnShot Shot;
CPed *Firing = NULL;  // penembak yang garisnya sedang diuji pintu #40: tak boleh kena diri sendiri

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

// titik kena <-> offset dalam 206 (SA-MP PC GameRecordBulletHit + hook garis peluru)
CVector hit_offset(CEntity *e, const CVector &point)
{
    const CVector d = point - e->GetPosition();
    if (LagCompensation != 1)
        return d;
    const CMatrix &m = e->GetMatrix();
    return CVector(DotProduct(d, m.GetRight()), DotProduct(d, m.GetForward()), DotProduct(d, m.GetUp()));
}

CVector hit_point(CEntity *e, const CVector &offset)
{
    return LagCompensation == 1 ? e->GetMatrix() * offset : e->GetPosition() + offset;
}

// tembakan pemain sendiri -> 206 (SA-MP PC CLocalPlayer::SendBullet). hit = hasil garis GTA yang asal: orang dalam kereta =
// jenis kenderaan, orang atas motosikal yang badannya kena = jenis pemain
void send_local_bullet(CEntity *hit, const CVector &origin, const CVector &pos, int weapon)
{
    if (LagCompensation == 0)
        return;  // SA-MP PC: mangsa kira sendiri dari bidikan + kekunci kita
    Bullet b;
    b.weapon = (uint8_t)weapon;
    b.origin[0] = origin.x;
    b.origin[1] = origin.y;
    b.origin[2] = origin.z;
    b.hit[0] = pos.x;
    b.hit[1] = pos.y;
    b.hit[2] = pos.z;
    if (hit && hit->GetIsTypePed())
    {
        const int32_t id = remote_id_of((CPed *)hit);
        if (id >= 0)
        {
            b.type = 1;
            b.id = (uint16_t)id;
        }
    }
    else if (hit && hit->GetIsTypeVehicle())
    {
        const uint16_t id = vehicle_id_of((CVehicle *)hit);
        if (id != 0xFFFF)
        {
            b.type = 2;
            b.id = id;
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
        }
    }
    CVector offset(0.0f, 0.0f, 0.0f);
    if (b.type != 0)
        offset = hit_offset(hit, pos);
    else if (hit)
        offset = pos;  // kena dunia / aktor / kenderaan / objek bukan SA-MP: titik kena dunia; tak kena apa-apa: 0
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

void lag_compensation(int32_t mode)
{
    if (mode != 1 && mode != 2)
        mode = 0;  // SA-MP PC: nombor lain = mati
    if (mode != LagCompensation)
        mc_samp_log("lag compensation %d: %s", (int)mode,
                    mode ? "other players' bullets come from packet 206 (replayed as GTA bullets)"
                         : "no packet 206, other players' shots fire GTA bullets from their aim + keys");
    LagCompensation = (uint8_t)mode;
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
    const CVector aim = target ? hit_point(target, Line.offset) : Line.point;
    fire(ped, muzzle(ped, wi, false), aim);
    weapon_remote_bullet(shooter);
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

// Pintu #37 (CWeapon::ProcessLineOfSight, setiap garis peluru senjata tangan): hasil garis tembakan pemain sendiri disimpan
extern "C" void mc_samp_shot_tested(const void *shooter, const void *start, const void *end, const void *colpoint, void *hit,
                                    int weapon)
{
    if (!mc_samp_active() || !shooter || shooter != (const void *)FindPlayerPed(-1))
        return;
    Shot.tested = true;
    Shot.start = *(const CVector *)start;
    Shot.hit = (CEntity *)hit;
    Shot.point = hit ? ((CColPoint *)colpoint)->GetPosition() : *(const CVector *)end;
    Shot.weapon = weapon;
}

// CWeapon::FireSniper (pintu dalam mc_doors.h): SA-MP PC mendarab laju peluru sniper kita dengan 50 dan mengujinya terus
extern "C" float mc_samp_sniper_speed(const void *shooter)
{
    return mc_samp_active() && LagCompensation != 0 && shooter && shooter == (const void *)FindPlayerPed(-1) ? 50.0f : 1.0f;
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

// Pintu #39 (CBulletInfo::Update, peluru kena sesuatu): peluru sniper teropong pemain sendiri (CWeapon::FireSniper) = 206
// bila kena entiti sahaja, macam SA-MP PC. Asal = mula garis langkah ni (langkah pertama = kamera).
extern "C" void mc_samp_sniper_bullet(void *owner, void *hit, const void *start, void *colpoint, int weapon)
{
    if (!mc_samp_active() || !owner || !hit || !start || !colpoint || owner != (void *)FindPlayerPed(-1))
        return;
    send_local_bullet((CEntity *)hit, *(const CVector *)start, ((CColPoint *)colpoint)->GetPosition(), weapon);
}

// Pintu #171 (CWorld::ProcessLineOfSightSectorList): siapa yang badannya boleh kena peluru, macam SA-MP PC. Pemain lain atas
// kaki tanpa kolisi (sedang naik kenderaan, menumpang kenderaan / objek) tetap ada badan: PC menghidupkan kolisi semua pemain
// atas kaki semasa peluru dikira. Dalam kenderaan: hanya orang atas motosikal, quad dan traktor. Penumpang yang bersandar
// keluar kereta masa drive-by pun ditanda GTA (ped dia bukan pemain bagi GTA), tapi di PC garis tu kena kereta dahulu.
// Tanda ni dipadam GTA setiap frame dan dibaca bila garis tu untuk peluru sahaja.
extern "C" void mc_samp_line_meets(void *entity)
{
    CPed *ped = (CPed *)entity;
    if (ped == Firing)
        return;
    const bool seated = ped->m_nPedFlags.bInVehicle && ped->m_pMyVehicle;
    if (!CWorld::bIncludeBikers || (!seated && ped->GetUsesCollision()) || mcsamp::game::remote_id_of(ped) < 0)
        return;
    const CVehicle *v = ped->m_pMyVehicle;
    ped->m_nPedFlags.bTestForShotInVehicle =
        !seated || ((CVehicle *)v)->GetBaseVehicleType() == VEHICLE_TYPE_BIKE ||
        ((CVehicle *)v)->GetVehicleType() == VEHICLE_TYPE_QUADBIKE || v->GetModelIndex() == MODEL_TRACTOR;
}

// Pintu #172 (CTaskSimpleFight, senarai ped yang mungkin kena tumbukan)
extern "C" int mc_samp_no_melee(const void *ped)
{
    return ped && mcsamp::game::passes_through(ped) ? 1 : 0;
}

// Pintu #40 (CWeapon::FireInstantHit, lepas garis tembakan utama, sebelum event tembakan + pelet).
// Tembakan pemain sendiri: satu 206 setiap tembakan (senapang patah pun: garis pelet kemudian tak dilapor), sebelum rosaknya
// dikira, macam SA-MP PC. Pemandu tak hantar (OnPlayerWeaponShot tiada untuk pemandu).
// Tembakan pemain lain yang dimain S9e: garis diganti macam hook lagcomp SA-MP PC. 206 dengan entiti = hujung = titik kena x 2 -
// asal (garis lalu badan / kenderaan sasaran di skrin kita; benda lain di tengah jalan tetap kena dulu); 206 tanpa entiti = lalu
// titik kena dunia (tak kena apa-apa: lurus sejauh jarak senjata) dan tak boleh kena ped / kenderaan kita; tembakan
// bebas (lagcomp mati) = tepat ke titik bidik sejauh jarak senjata. Abai ped / kenderaan penembak, termasuk tayar +
// penunggang motosikal (macam garis pemain GTA). Percikan air bila tembak ke bawah (FireInstantHit buat untuk pemain
// sahaja).
extern "C" void mc_samp_shot_line(void *shooter, void *origin, void *end, void *colpoint, void *hit)
{
    CPlayerPed *me = FindPlayerPed(-1);
    if (me && shooter == (void *)me)
    {
        const bool driver = me->m_nPedFlags.bInVehicle && me->m_pMyVehicle && me->m_pMyVehicle->pDriver == me;
        if (mc_samp_active() && Shot.tested && !driver)
            send_local_bullet(Shot.hit, Shot.start, Shot.point, Shot.weapon);
        Shot = OwnShot();
        return;
    }
    if (!Line.shooter || shooter != (void *)Line.shooter || !origin || !end || !colpoint || !hit)
        return;
    CPed *ped = Line.shooter;
    Line.shooter = NULL;
    const CVector o = *(const CVector *)origin;
    CVector stop;
    if (Line.forced && Line.target)
    {
        const CVector p = hit_point(Line.target, Line.offset);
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
    Firing = ped;
    if (!CWorld::ProcessLineOfSight(o, stop, cp, h, true, true, true, true, true, false, false, true))
        h = NULL;
    Firing = NULL;
    ped->m_nPedFlags.bTestForShotInVehicle = biker;
    if (h && h->GetIsTypeVehicle())
        CWeapon::CheckForShootingVehicleOccupant(&h, &cp, Line.weapon, o, stop);
    CEntity *car = me && me->m_nPedFlags.bInVehicle ? (CEntity *)me->m_pMyVehicle : NULL;
    const bool no_entity = Line.forced && !Line.target;  // SA-MP: 206 tanpa entiti tak boleh kena kita
    // Di telefon penembak peluru itu melepasi semua orang dan kenderaan. Garis dari muncung di sini lain beberapa sentimeter: kereta yang
    // disentuhnya teranjak di skrin ini sahaja
    if (no_entity && h && h != (CEntity *)me && h != car && (h->GetIsTypeVehicle() || h->GetIsTypePed()) &&
        !CWorld::ProcessLineOfSight(o, stop, cp, h, true, false, false, true, true, false, false, true))
        h = NULL;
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
