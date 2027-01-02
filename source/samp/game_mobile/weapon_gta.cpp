// C++, source/samp/game_mobile/weapon_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S5c jambatan senjata pemain lain (game.h bahagian S5c): senjata di tangan, bidik, tembakan visual.
// Bidik ikut cara AI GTA (CTaskComplexGoToPointAiming + CTaskSimpleGunControl): task sekunder CTaskSimpleUseGun
// dikawal setiap frame (ControlGun), gerak semasa bidik = animasi strafe senjata (ControlGunMove, task jalan dibuang),
// ped pandang ikut arah sync. Senjata pemain lain diberi 0 peluru: GTA main animasi tembak (sentak tangan) tapi
// CWeapon::Fire pulang awal tanpa peluru. Kilat, cahaya, asap, bunyi + kelongsong dibuat di sini ikut masa tembak
// animasi (macam CTaskSimpleUseGun::FireGun + CWeapon::FireInstantHit). Tiada hook: GTA dipanggil ikut nama dari
// remote_process (pintu CGame::Process).
// S9e (A3 + A4): peluru = combat_gta.cpp. Lag compensation hidup: peluru datang dari 206 (dimain semula dengan peluru
// GTA, garis lalu titik kena penembak). Mati (tiada 206): setiap tembakan di sini juga peluru GTA dari muncung ke titik
// bidik dia (remote_free_shot), mangsa kira kena macam SA-MP PC.
// S9f (A5): roket pada masa tembak animasi, task baling ikut KEY_FIRE, semburan senjata kawasan (api, spray, pemadam
// api) dengan task senjata yang sama; projektil + kesan dibuat projectile_gta.cpp.
// S9d (docs/SAMP_TERTINGGAL.md A1 + A2): client SA-MP PC jadikan pemain lain CPlayerPed dengan pad sendiri, jadi GTA
// buat tumbukan + drive-by pemandu dia. Ped kita ped skrip, jadi: tumbukan = CTaskSimpleFight dikawal setiap frame
// (macam CTaskSimplePlayerOnFoot::PlayerControlFighter), drive-by pemandu = animasi + peluru GTA sebenar macam
// CVehicle::DoDriveByShootings (CWeapon::FireInstantHitFromCar2, pemandu SA-MP tak hantar 206). Kena kita = rosak GTA
// biasa, pintu #38 hantar TakeDamage dengan id penyerang.
#include "../core/game.h"
#include "private_member.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Core/General.h"
#include "Code/Core/KeyGen.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/Stats.h"
#include "Code/Core/Timer.h"
#include "Code/Effects/fx.h"
#include "Code/Event/Events.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Renderer/pointlights.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskSecondary.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <initializer_list>

namespace
{
constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7
constexpr uint32 MeleeLimit = 8000;  // kuda-kuda tak boleh tersekat
constexpr uint32 MeleeIdle = 2000;   // S9d: task tumbuk tamat 2 s tanpa serangan (pemain GTA: CTaskSimpleFight 2000)
constexpr uint32 StanceTold = 400;   // ms: paketnya menyebut kaki yang sedang luntur sebelum menyebut kuda-kudanya
constexpr uint32 MeleeWait = 500;    // serangan menunggu senjata / ped sedia paling lama 0.5 s
constexpr uint32 StrikeAgain = 80;   // ms: pukulan yang sama sudah habis di sini, dan telefonnya masih menyebutnya = pukulan baru
constexpr uint32 DriverShotMs = 70;  // CVehicle::DoDriveByShootings: m_nTimer = masa + 70 ms
constexpr uint32 ReloadLimit = 4000;  // isi semula paling lama (pistol berkembar 2 s): keadaan tak boleh tersekat
constexpr uint8_t StateReloading = 3, StateMore = 2, StateEmpty = 0;  // SA-MP WEAPONSTATE dalam aim 203
constexpr uint32 OwedShotWait = 400;  // ms: animasi dari picu ke masa tembak yang paling lama (sniper, 30 FPS)

// Titik bidik task senjata (CTaskSimpleUseGun::m_vecCoords) ialah medan peribadi (private_member.h); GTA tiada setter
// selain Reset, dan Reset batalkan IK lengan setiap kali (lengan tersentak bila titik dikemas kini setiap frame).
struct UseGunCoords
{
    typedef CVector CTaskSimpleUseGun::*type;
    friend type member_of(UseGunCoords);
};
template struct Grant<UseGunCoords, &CTaskSimpleUseGun::m_vecCoords>;
// S8d: titik sasaran drive-by pemain lain (CTaskSimpleGangDriveBy::m_vecCoords peribadi, cara sama)
struct DriveByCoords
{
    typedef CVector CTaskSimpleGangDriveBy::*type;
    friend type member_of(DriveByCoords);
};
template struct Grant<DriveByCoords, &CTaskSimpleGangDriveBy::m_vecCoords>;
struct DriveByBlocked
{
    typedef bool CTaskSimpleGangDriveBy::*type;
    friend type member_of(DriveByBlocked);
};
template struct Grant<DriveByBlocked, &CTaskSimpleGangDriveBy::m_nLOSBlocked>;
struct DriveByChecked
{
    typedef uint32 CTaskSimpleGangDriveBy::*type;
    friend type member_of(DriveByChecked);
};
template struct Grant<DriveByChecked, &CTaskSimpleGangDriveBy::m_nLOSCheckTime>;
struct DriveByWait
{
    typedef int16 CTaskSimpleGangDriveBy::*type;
    friend type member_of(DriveByWait);
};
template struct Grant<DriveByWait, &CTaskSimpleGangDriveBy::m_nAttackTimer>;
struct DriveByNext
{
    typedef int8 CTaskSimpleGangDriveBy::*type;
    friend type member_of(DriveByNext);
};
template struct Grant<DriveByNext, &CTaskSimpleGangDriveBy::m_nNextCommand>;
struct DriveByDoes
{
    typedef int8 CTaskSimpleGangDriveBy::*type;
    friend type member_of(DriveByDoes);
};
template struct Grant<DriveByDoes, &CTaskSimpleGangDriveBy::m_nLastCommand>;
struct DriveByAnim
{
    typedef CAnimBlendAssociation *CTaskSimpleGangDriveBy::*type;
    friend type member_of(DriveByAnim);
};
template struct Grant<DriveByAnim, &CTaskSimpleGangDriveBy::m_pAnim>;
struct DriveByLoop
{
    typedef float *type;
    friend type member_of(DriveByLoop);
};
template struct Grant<DriveByLoop, &CTaskSimpleGangDriveBy::ANIM_LOOP_START>;
struct DriveByLoopEnd
{
    typedef float *type;
    friend type member_of(DriveByLoopEnd);
};
template struct Grant<DriveByLoopEnd, &CTaskSimpleGangDriveBy::ANIM_LOOP_END>;

struct FightAnim
{
    typedef CAnimBlendAssociation *CTaskSimpleFight::*type;
    friend type member_of(FightAnim);
};
template struct Grant<FightAnim, &CTaskSimpleFight::m_pAnim>;
struct FightStance
{
    typedef CAnimBlendAssociation *CTaskSimpleFight::*type;
    friend type member_of(FightStance);
};
template struct Grant<FightStance, &CTaskSimpleFight::m_pIdleAnim>;
struct FightStart
{
    typedef void (CTaskSimpleFight::*type)(CPed *, int);
    friend type member_of(FightStart);
};
template struct Grant<FightStart, &CTaskSimpleFight::StartAnim>;
struct FightSet
{
    typedef int8 (CTaskSimpleFight::*type)(CPed *, int8);
    friend type member_of(FightSet);
};
template struct Grant<FightSet, &CTaskSimpleFight::GetAvailableComboSet>;

struct Gun
{
    bool set = false;      // teras sudah hantar senjata pemain ni
    bool applied = false;  // senjata sudah dipakai pada ped
    uint8_t weapon = 0;
    uint16_t skill = 0;
    uint32_t retry = 0;    // masa GTA (ms) cubaan pakai senjata terakhir
    bool aiming = false, firing = false, has_point = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    bool strafe = false;   // gerak semasa bidik (weapon_remote_strafe dari move_remote)
    bool had_gun = false;  // task senjata masih ada frame lepas
    float move_x = 0.0f, move_y = 0.0f;
    uint32_t last_shot = 0;
    bool was_firing = false, shot_owed = false;  // KEY_FIRE baru ditekan, animasi belum sampai ke masa tembak
    unsigned shots = 0, tasks = 0;
    bool driveby = false;      // S8d: sync 211 bit 6 (penumpang)
    uint32_t driveby_try = 0;  // masa GTA cubaan task drive-by terakhir (cuba semula 1 s, macam client lama)
    unsigned driveby_tasks = 0, driveby_shots = 0;
    unsigned melee_pending = 0;  // S9d: serangan jarak dekat dari teras belum dibuat
    bool melee_style = false, melee_aim = false;    // serangan tu: gaya khas, sambil bidik (pisau dari belakang)
    bool melee_cutting = false, melee_block = false;  // ditahan: gergaji memotong, tangkis
    bool was_ducking = false, melee_duck = false;   // dia tunduk semasa bertumbuk
    uint32_t melee_asked = 0, melee_last = 0, melee_began = 0;
    uint32_t strike_told = 0, strike_over = 0;  // pukulan terakhir yang disebut paketnya (hash nama), dan bila ia habis di sini
    unsigned melee_tasks = 0, melee_attacks = 0;
    bool dleft = false, dright = false, dfire = false;  // S9d: drive-by pemandu dari sync 200
    bool ddriveby = false;                              // animasi drive-by pemandu sedang dimain
    uint32_t dshot = 0;
    unsigned dshots = 0, druns = 0;
    int clip = 0;  // peluru dalam klip dia (aim 203 + tembakan di sini)
    uint8_t told = 0;      // keadaan senjata dalam paket 203 terakhirnya, dan bila ia tiba
    uint32_t told_ms = 0;
    uint32_t bullet_ms = 0;  // pelurunya (206) yang terakhir sampai, 0 = sudah ditunjukkan
    bool reloading = false;
    uint32_t reload_time = 0;
    unsigned reloads = 0;
    uint32_t reload_by = 0;     // klipnya kosong di telefonnya, tembakan terakhir belum keluar di sini: isi semula selepas tu
    bool empty_after = false;   // tembakan tu peluru dia yang terakhir
};
Gun Guns[Slots];

// 0 / -1 = senjata tanpa model (atau tanpa model kedua)
bool weapon_model(int32 model)
{
    return model <= 0 || mcsamp::game::require_model(model);
}

bool valid_weapon(uint8_t type)
{
    return type <= 46 && !(type >= 19 && type <= 21);
}

// skil SA-MP 0..999 jadi tahap GTA macam CPed::GetWeaponSkill pemain (CStats ikut keperluan weapon.dat)
int8 gta_skill(eWeaponType type, uint16_t level)
{
    if (type < WEAPONTYPE_PISTOL || type > WEAPONTYPE_TEC9)
        return WEAPONSKILL_STD;
    if ((int32)level >= CWeaponInfo::GetRequiredSkillStat(type, WEAPONSKILL_PRO))
        return WEAPONSKILL_PRO;
    if ((int32)level >= CWeaponInfo::GetRequiredSkillStat(type, WEAPONSKILL_STD))
        return WEAPONSKILL_STD;
    return WEAPONSKILL_POOR;
}

void end_gun(CPed *ped)
{
    CTaskSimpleUseGun *gun = ped->GetPedIntelligence()->GetTaskUseGun();
    if (gun)
        gun->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
}

// Senjatanya bertukar atau diambil semasa dia membidik: di telefonnya senjata diturunkan dan animasi menembaknya luntur dalam 1/8 saat
void lower_gun(CPed *ped)
{
    CTaskSimpleUseGun *gun = ped->GetPedIntelligence()->GetTaskUseGun();
    if (!gun)
        return;
    CAnimBlendAssociation *shoots = gun->GetAnim();
    gun->MakeAbortable(ped, CTask::ABORT_PRIORITY_LEISURE, NULL);  // arahan seterusnya = GCOMMAND_END_LEISURE
    gun->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
    if (shoots)
    {
        shoots->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
        shoots->SetBlendDelta(-8.0f);
    }
}

void end_fight(CPed *ped)
{
    if (CTaskSimpleFight *fight = ped->GetPedIntelligence()->GetTaskFighting())
        fight->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
}

// Klip + isi semula. Ped pemain lain tiada peluru (lihat atas), jadi klip dikira di sini macam ped pemain lain di client
// SA-MP PC: aim 203 beri keadaan senjata dia, setiap tembakan di sini tolak satu, klip kosong = isi semula. Keadaan
// WEAPONSTATE_RELOADING GTA yang sebenar: masa, bunyi dan tamatnya dikira CWeapon::Update ped tu.
int clip_size(CPed *ped)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, ped->GetWeaponSkill());
    return wi ? wi->GetWeaponAmmo() : 0;
}

bool reloading(CPed *ped)
{
    return ped->GetWeapon()->m_eState == WEAPONSTATE_RELOADING;
}

void start_reload(uint16_t id, Gun &g, CPed *ped)
{
    CWeapon *w = ped->GetWeapon();
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(w->m_eWeaponType, ped->GetWeaponSkill());
    if (!wi || wi->GetWeaponFireType() != FIRETYPE_INSTANT_HIT || reloading(ped))
        return;
    g.reload_time = CTimer::GetTimeInMilliseconds();
    w->m_eState = WEAPONSTATE_RELOADING;
    w->m_nTimer = g.reload_time + wi->GetWeaponReloadTime();
    g.reloading = true;
    if (++g.reloads <= 3 || g.reloads % 100 == 0)
        mc_samp_log("remote player %u: reloads weapon %u (#%u)", (unsigned)id, (unsigned)g.weapon, g.reloads);
}

// setiap frame: GTA selesai mengisi (WEAPONSTATE_READY) = klip penuh semula
void reload_process(Gun &g, CPed *ped)
{
    if (!g.reloading)
        return;
    if (reloading(ped))
    {
        if (CTimer::GetTimeInMilliseconds() - g.reload_time < ReloadLimit)
            return;
        ped->GetWeapon()->m_eState = WEAPONSTATE_READY;
    }
    g.reloading = false;
    g.clip = clip_size(ped);
}

bool can_shoot(const Gun &g, CPed *ped)
{
    return g.clip > 0 && !reloading(ped);
}

void shot_used(uint16_t id, Gun &g, CPed *ped)
{
    // Telefonnya yang 30 FPS menembak lebih perlahan daripada ped di sini: selagi dia berkata masih ada lebih satu peluru, klip di sini tak habis
    constexpr uint32_t MoreFor = 500;
    if (--g.clip <= 0 && g.told == StateMore && CTimer::GetTimeInMilliseconds() - g.told_ms < MoreFor)
        g.clip = 1;
    if (g.clip <= 0 && !g.empty_after)
        start_reload(id, g, ped);
    g.reload_by = 0;
    g.empty_after = false;
}

// animasi isi semula tanpa task senjata (berjalan / duduk tanpa bidik), macam CTaskSimplePlayerOnFoot
void reload_anim(CPed *ped)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, ped->GetWeaponSkill());
    RpClump *clump = (RpClump *)ped->m_pRwObject;
    if (!clump || !wi || !wi->IsWeaponFlagSet(WEAPONINFO_RELOAD))
        return;
    AnimationId anim = wi->GetReloadAnim();
    if (ped->m_nPedFlags.bIsDucking)
    {
        CTaskSimpleDuck *duck = ped->GetPedIntelligence()->GetTaskDuck(true);
        anim = wi->GetCrouchReloadAnim();
        if (anim == ANIM_STD_WALK || !duck || duck->StopAimGun())
            return;
    }
    if (!RpAnimBlendClumpGetAssociation(clump, anim))
        CAnimManager::BlendAnimation(clump, wi->GetAnimGroup(), anim, 4.0f);
}

// client lama CPedGTA::GiveWeapon pemain lain: model dimuat, senjata ditambah + dipegang. 0 peluru (lihat atas).
// Dalam kenderaan senjata dipakai hanya untuk drive-by (in_vehicle: S8d penumpang, S9d pemandu).
void apply_weapon(uint16_t id, Gun &g, CPed *ped, bool in_vehicle = false)
{
    g.retry = CTimer::GetTimeInMilliseconds();
    if (ped->m_nPedFlags.bInVehicle && !in_vehicle)
        return;
    lower_gun(ped);
    const eWeaponType type = (eWeaponType)g.weapon;
    if (type == WEAPONTYPE_UNARMED)
    {
        ped->ClearWeapons();
        g.applied = true;
        return;
    }
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, WEAPONSKILL_STD);
    if (!wi || !weapon_model(wi->GetModelId()) || !weapon_model(wi->GetModelId2()))
    {
        mc_samp_log("remote player %u: weapon %u model could not be loaded, retry in 1 s", (unsigned)id,
                    (unsigned)g.weapon);
        return;
    }
    ped->ClearWeapons();
    ped->GiveWeapon(type, 0, false);
    ped->SetCurrentWeapon(type);
    const int8 skill = gta_skill(type, g.skill);
    ped->SetWeaponSkill(type, skill);
    g.reloading = false;
    g.clip = clip_size(ped);
    // pisau: animasi bunuh dari belakang (pemain GTA muatkan masa senjata dipegang; ped biasa tidak)
    if (wi->GetWeaponFireType() == FIRETYPE_MELEE && wi->GetStealthAnimGroup() != ANIM_STD_PED)
    {
        const int32 block = CAnimManager::GetAnimationBlockIndex(CAnimManager::GetAnimBlockName(wi->GetStealthAnimGroup()));
        if (block >= 0 && !CAnimManager::GetAnimationBlock(block)->m_loaded)
            CStreaming::RequestAnimations(block, STRFLAG_MISSION_REQUIRED);
    }
    g.applied = true;
    mc_samp_log("remote player %u: weapon %u in hand, skill %s", (unsigned)id, (unsigned)g.weapon,
                skill == WEAPONSKILL_PRO ? "PRO" : skill == WEAPONSKILL_POOR ? "POOR" : "STD");
}

// S9f: senjata kawasan (flamethrower, spray, pemadam api: task senjata GTA yang sama, FireAreaEffect) dan baling
bool area_weapon(CPed *ped)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    return wi && wi->GetWeaponFireType() == FIRETYPE_AREA_EFFECT;
}

bool throw_weapon(CPed *ped)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    return wi && wi->IsWeaponFlagSet(WEAPONINFO_THROW);
}

// senjata yang boleh dibidik ped (pistol .. minigun, dan kamera: dia mengangkatnya ke muka). Bendera CANAIM weapon.dat tak dipakai: ia
// bermaksud "boleh kunci sasaran", dan senapang patah, sniper, pelancar roket, penyembur api dan minigun tiada bendera tu walaupun
// pemain membidiknya
bool aim_weapon(CPed *ped)
{
    const eWeaponType type = ped->GetWeapon()->m_eWeaponType;
    return ((type >= WEAPONTYPE_PISTOL && type <= WEAPONTYPE_MINIGUN) || type == WEAPONTYPE_CAMERA) && CWeaponInfo::GetWeaponInfo(type, ped->GetWeaponSkill());
}

// CTaskSimpleJetPack::ProcessControlInput: dengan jetpack dia menembak pistol, Uzi, Tec-9 dan sawn-off sahaja
bool one_hand_gun(CPed *ped)
{
    const CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, ped->GetWeaponSkill());
    return wi && wi->m_eFireType == FIRETYPE_INSTANT_HIT && (wi->m_nFlags & WEAPONINFO_AIMWITHARM);
}

// ped tengah buat benda lain yang tak boleh bidik (animasi server S5, special action S5b, kenderaan S6) atau tumbuk: pemain
// GTA yang berenang / melompat / memanjat tak menyerang (KEY_FIRE di air = menyelam)
bool aim_blocked(CPed *ped)
{
    CPedIntelligence *in = ped->GetPedIntelligence();
    return ped->m_nPedFlags.bInVehicle || ped->m_nHealth <= 0.0f || in->GetTaskSwim() ||
           in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_STEALTH_KILL) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_NAMED_ANIM) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HANDS_UP) ||
           (in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK) && !one_hand_gun(ped)) ||
           in->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE) || in->GetTaskHold(false);
}

bool aim_ready(const Gun &g, CPed *ped)
{
    return g.set && g.applied && g.aiming && (uint8_t)ped->GetWeapon()->m_eWeaponType == g.weapon && aim_weapon(ped) &&
           !aim_blocked(ped);
}

// S9f: senjata dia di tangan ped dan tangan bebas (baling / sembur)
bool held_ready(const Gun &g, CPed *ped)
{
    return g.set && g.applied && (uint8_t)ped->GetWeapon()->m_eWeaponType == g.weapon && !aim_blocked(ped);
}

// S9f: KEY_FIRE senjata kawasan ditahan; titik = aim 203 (point) atau depan ped paras dada
bool spray_ready(uint16_t id, const Gun &g, CPed *ped, CVector &point)
{
    bool has = false;
    if (!held_ready(g, ped) || !area_weapon(ped) || !mcsamp::game::projectile_spraying(id, has, point))
        return false;
    // api keluar ke arah muka ped (CWeapon::FireAreaEffect). Kamera yang memandang ke sisi / belakang (telefon: sembur tanpa
    // membidik) bukan arah semburan
    const CVector &f = ped->GetMatrix().GetForward();
    const CVector &p = ped->GetPosition();
    const CVector to = point - p;
    if (!has || to.x * f.x + to.y * f.y < 0.9f * to.Magnitude2D())
        point = CVector(p.x + f.x * 6.0f, p.y + f.y * 6.0f, p.z + 0.3f);
    return true;
}

CVector aim_point(const Gun &g, CPed *ped)
{
    if (g.has_point)
        return CVector(g.px, g.py, g.pz);
    // tiada aim 203 (NPC / aim lama): lurus ke hadapan ped, paras dada
    const CVector &f = ped->GetMatrix().GetForward();
    const CVector &p = ped->GetPosition();
    return CVector(p.x + f.x * 30.0f, p.y + f.y * 30.0f, p.z + 0.5f);
}

// CWeapon::FireInstantHit (bCreateGunFx) + CTaskSimpleUseGun::FireGun tanpa peluru: cahaya, asap + kilat, kelongsong,
// kilat pada model senjata, bunyi tembakan senjata ped
void shot_fx(CPed *ped, CWeaponInfo *wi, bool left, const CVector &point)
{
    CVector barrel = wi->GetWeaponFireOffset();
    if (ped->m_nPedFlags.bCalledPreRender)
        ped->GetTransformedBonePosition(barrel, left ? BONETAG_L_HAND : BONETAG_R_HAND, false);
    else
    {
        barrel = ped->GetPosition();
        barrel.z += 0.7f;
    }
    CVector dir = point - barrel;
    if (dir.Magnitude() < 0.1f)
        dir = ped->GetMatrix().GetForward();
    dir.Normalise();
    float shell = 0.0f, shell_back = 0.0f;
    switch (ped->GetWeapon()->m_eWeaponType)
    {
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
    case WEAPONTYPE_MINIGUN:
        shell = 0.25f;
        shell_back = 0.65f;
        break;
    case WEAPONTYPE_MICRO_UZI:
    case WEAPONTYPE_MP5:
    case WEAPONTYPE_TEC9:
        shell = 0.3f;
        shell_back = 0.2f;
        break;
    case WEAPONTYPE_PISTOL:
    case WEAPONTYPE_PISTOL_SILENCED:
    case WEAPONTYPE_DESERT_EAGLE:
    case WEAPONTYPE_SNIPERRIFLE:
        shell = 0.25f;
        shell_back = 0.2f;
        break;
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SAWNOFF_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
        shell = 0.45f;
        shell_back = 0.3f;
        break;
    default:
        break;  // senapang patah (country rifle): tiada kelongsong, macam GTA
    }
    CPointLights::AddLight(CPointLights::PLTYPE_POINTLIGHT, barrel, CVector(0.0f, 0.0f, 0.0f), 3.0f, 0.25f, 0.22f,
                           0.0f, CPointLights::FOGEFF_OFF, false, NULL);
    g_fx.TriggerGunshot(ped, barrel, dir, ped->m_pWeaponFlashFrame == NULL);
    if (shell > 0.0f)
    {
        const CVector at(barrel.x - dir.x * shell_back, barrel.y - dir.y * shell_back, barrel.z - dir.z * shell_back);
        ped->GetWeapon()->AddGunshell(ped, at, CVector2D::ConvertTo2D(ped->GetMatrix().GetRight()), shell);
    }
    ped->DoGunFlash(250, left);
    ped->m_PedWeaponAudioEntity.AddAudioEvent(AUDIO_EVENT_WEAPON_FIRE);
}

// Masa tembak ikut animasi task senjata (CTaskSimpleUseGun::ProcessPed: lepas masa api, dan masa api kedua untuk
// pistol berkembar); senjata tembak berterusan (minigun) ikut kadar senjata
void shots(uint16_t id, Gun &g, CPed *ped, CTaskSimpleUseGun *gun, const CVector &point)
{
    CAnimBlendAssociation *anim = gun->GetAnim();
    CWeaponInfo *wi = gun->GetWeaponInfo();
    const bool rocket = wi && wi->GetWeaponFireType() == FIRETYPE_PROJECTILE;  // S9f: pelancar roket 35 / 36
    if (!anim || !wi || !gun->GetIsFiring() || (wi->GetWeaponFireType() != FIRETYPE_INSTANT_HIT && !rocket) ||
        !anim->IsFlagSet(ABA_FLAG_ISPLAYING) || anim->GetBlendAmount() < 0.5f)
        return;
    const bool duck = ped->m_nPedFlags.bIsDucking;
    const float t = anim->GetCurrentTime(), prev = t - anim->GetTimeStep();
    const float start = wi->GetAnimLoopStart(duck), end = wi->GetAnimLoopEnd(duck);
    const float fire = wi->GetAnimFireTime(duck) + 0.01f, fire2 = fire + 0.5f * (end - start);
    const uint32 now = CTimer::GetTimeInMilliseconds();
    bool right = false, left = false;
    if (wi->IsWeaponFlagSet(WEAPONINFO_CONTINUOUSFIRE))
    {
        const int32 rate = wi->GetWeaponFiringRate();
        right = t > start && t < end && now - g.last_shot >= (uint32)(rate > 40 ? rate : 40);
    }
    else
    {
        right = t > fire && prev <= fire;
        left = wi->IsWeaponFlagSet(WEAPONINFO_TWIN_PISTOL) && !ped->m_nPedFlags.bLeftArmBlocked && t > fire2 &&
               prev <= fire2;
    }
    if (right || left)
        g.shot_owed = false;
    if (rocket)
    {
        if (right)
            mcsamp::game::projectile_rocket(id, ped, point);  // roket GTA (sela isi semula dalam projectile_gta.cpp)
        return;
    }
    right = right && can_shoot(g, ped);
    if (right)
    {
        shot_fx(ped, wi, false, point);
        mcsamp::game::remote_free_shot(id, ped, false, point);
        shot_used(id, g, ped);
    }
    left = left && can_shoot(g, ped);
    if (left)
    {
        shot_fx(ped, wi, true, point);
        mcsamp::game::remote_free_shot(id, ped, true, point);
        shot_used(id, g, ped);
    }
    if (!right && !left)
        return;
    g.last_shot = now;
    if (++g.shots == 1 || g.shots % 100 == 0)
        mc_samp_log("remote player %u: shot effect #%u (weapon %u, bullet %s)", (unsigned)id, g.shots,
                    (unsigned)g.weapon,
                    mcsamp::game::remote_free_shots() ? "fired here: lag compensation off" : "from packet 206");
}
// S8d: titik drive-by = aim 203 kalau ada, kalau tiada = 20 m keluar tingkap sisi kerusi (kiri untuk belakang kiri)
CVector driveby_point(const Gun &g, CPed *ped)
{
    if (g.has_point)
        return CVector(g.px, g.py, g.pz);
    CVehicle *v = ped->m_pMyVehicle;
    CVector side = v ? v->GetMatrix().GetRight() : ped->GetMatrix().GetRight();
    if (v && v->pPassengers[1] == ped)
        side = CVector(-side.x, -side.y, -side.z);
    const CVector &p = ped->GetPosition();
    return CVector(p.x + side.x * 20.0f, p.y + side.y * 20.0f, p.z + 0.3f);
}

// Orang jalanan GTA keluar dari tingkap hanya bila sasarannya dalam jarak senjata, selepas semakan pandangan dan masa menunggu yang rawak
// (sampai 10 s). Pemain keluar sebaik sahaja dia membidik, ke mana-mana arah: titik yang jauh didekatkan di sepanjang arah yang sama
CVector lean_point(CPed *ped, const CVector &point)
{
    constexpr float Near = 10.0f;
    const CVector from = ped->GetPosition() + CVector(0.0f, 0.0f, 0.7f), way = point - from;
    const float far = way.Magnitude();
    return far > Near ? from + way * (Near / far) : point;
}

void lean_out(CTaskSimpleGangDriveBy *db, CPed *ped, const CVector &point)
{
    db->*member_of(DriveByCoords()) = lean_point(ped, point);
    db->*member_of(DriveByBlocked()) = false;
    db->*member_of(DriveByChecked()) = 0xFFFFFFFFu;
    db->*member_of(DriveByWait()) = 0;
}

// hentakan senjata: animasi yang sama yang GTA ulang setiap tembakan pemain (task orang jalanan membekukannya semasa membidik)
void lean_recoil(CTaskSimpleGangDriveBy *db)
{
    CAnimBlendAssociation *a = db->*member_of(DriveByAnim());
    if (!a || a->IsFlagSet(ABA_FLAG_ISPLAYING) || a->GetBlendAmount() < 0.9f)
        return;
    a->SetCurrentTime(*member_of(DriveByLoop()) + CTimer::GetTimeStep() * 0.021f);  // lebih satu frame: kalau tidak ia dibekukan semula
    a->SetFlag(ABA_FLAG_ISPLAYING);
}

bool melee_weapon(CPed *ped)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    return wi && wi->GetWeaponFireType() == FIRETYPE_MELEE;
}

// S9d (A1): task tumbuk ped pemain lain. CTaskSimpleFight perlu ControlFight setiap frame (kalau tidak ia berhenti di
// tempat), macam pemain GTA (CTaskSimplePlayerOnFoot::ProcessPlayerWeapon): serangan baru = MCOMMAND_ATTACK_1, gaya khas =
// ATTACK_2 (senjata berat tiada gaya khas), gergaji / tangkis setiap frame selagi ditahan, tiada = IDLE; tamat bila senjata
// bukan jarak dekat / ped bergerak (sync) / 2 s tanpa serangan. Gerak dan kekuatan = peraturan pemain (pintu
// MC_SAMP_AS_PLAYER dalam CTaskSimpleFight::ProcessPed).
// Dia melangkah dalam kuda-kuda (mengelilingi lawannya): arah dari laju dia, kekuatan dari kayunya. CTaskSimplePlayerOnFoot::
// PlayerControlFighter
int8 stance_step(uint16_t id, CPed *ped)
{
    const mcsamp::OnFoot *d = mcsamp::game::remote_sync(id);
    float right = 0.0f, back = 0.0f;
    if (d)
    {
        const CVector v(d->vx, d->vy, 0.0f);
        const float speed = v.Magnitude(), push = std::min(std::hypot((float)(int16_t)d->lr, (float)(int16_t)d->ud) / 128.0f, 1.0f);
        if (speed > 0.002f && push > 0.0f)
        {
            right = push * DotProduct(v, ped->GetMatrix().GetRight()) / speed;
            back = -push * DotProduct(v, ped->GetMatrix().GetForward()) / speed;
        }
    }
    mcsamp::game::remote_fight_step(id, right, back);
    if (std::hypot(right, back) < 0.1f)
        return MCOMMAND_IDLE;
    return std::fabs(back) > std::fabs(right) ? (back < 0.0f ? MCOMMAND_MOVE_FWD : MCOMMAND_MOVE_BACK) : right > 0.0f ? MCOMMAND_MOVE_RIGHT : MCOMMAND_MOVE_LEFT;
}

// Pukulan yang disebut telefonnya: kombo dan gerakannya. GTA memilihnya di telefonnya sendiri (masa butang ditekan, lawan yang
// terbaring, berlari), jadi ped yang memilih sendiri menumbuk dengan tangan lain, dan kadang-kadang sekali lebih
struct Strike
{
    int combo = -1, move = 0;
};

Strike strike_named(const CPed *ped, uint32 key)
{
    const CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(const_cast<CPed *>(ped)->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    Strike s;
    const auto in_combo = [&s, key](int combo) {
        if (combo < MCOMBO_UNARMED_1 || combo >= MCOMBO_NUM)
            return false;
        const CAnimManager::AnimAssocDefinition &a = CAnimManager::ms_aAnimAssocDefinitions[CTaskSimpleFight::m_aComboData[combo - MCOMBO_UNARMED_1].nAnimGroup];
        for (int i = 0; i < a.numReqAnims; ++i)
            if (a.aAnimDesc[i].id >= ANIM_MELEE_ATTACK_1 && a.aAnimDesc[i].id <= ANIM_MELEE_RUNNING && CKeyGen::GetUppercaseKey(a.aReqAnims[i]) == key)
            {
                s.combo = combo;
                s.move = a.aAnimDesc[i].id - ANIM_MELEE_ATTACK_1;
                return true;
            }
        return false;
    };
    if (in_combo(const_cast<CWeaponInfo *>(wi)->GetMeleeCombo()) || in_combo(ped->m_nExtraMeleeCombo))
        return s;
    for (int combo = MCOMBO_UNARMED_1; combo < MCOMBO_NUM; ++combo)
        if (in_combo(combo))
            break;
    return s;
}

void start_strike(CPed *ped, CTaskSimpleFight *fight, int combo, int move)
{
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    // Dia melangkah sekejap dan menumbuk lagi: kuda-kuda di bawah pukulannya sedang luntur di sini, jadi ia dikembalikan
    CAnimBlendAssociation *&stance = fight->*member_of(FightStance());
    if (move <= MATTACK_GROUND && (!stance || stance->GetBlendDelta() < 0.0f || !stance->IsFlagSet(ABA_FLAG_ISPLAYING)))
    {
        const int8 set = (fight->*member_of(FightSet()))(ped, MCOMMAND_IDLE);
        stance = CAnimManager::BlendAnimation((RpClump *)ped->GetRwObject(), CTaskSimpleFight::m_aComboData[set - MCOMBO_UNARMED_1].nAnimGroup, ANIM_MELEE_IDLE, 8.0f);
        stance->SetFlag(ABA_FLAG_ISPLAYING);
        stance->SetDeleteCallback(CTaskSimpleFight::FinishMeleeAnimCB, fight);
    }
    const int8 command = combo != wi->GetMeleeCombo() && combo == ped->m_nExtraMeleeCombo ? MCOMMAND_ATTACK_2 : MCOMMAND_ATTACK_1;
    fight->m_nNextCommand = command;
    const int8 ready = (fight->*member_of(FightSet()))(ped, command);  // pustaka animasinya dimuat dan dipegang
    const CAnimBlock *block = CAnimManager::GetAnimBlendAssoc(CTaskSimpleFight::m_aComboData[combo - MCOMBO_UNARMED_1].nAnimGroup)->GetAnimBlock();
    fight->m_nComboSet = ready == combo || (block && block->m_loaded) ? (int8)combo : ready;
    if (move == MATTACK_MOVING && !(CTaskSimpleFight::m_aComboData[fight->m_nComboSet - MCOMBO_UNARMED_1].nFlags & MCOMBO_FLAG_MOVING_ATTACK))
        fight->m_nComboSet = MCOMBO_UNARMED_1;
    (fight->*member_of(FightStart()))(ped, move);
    if (CAnimBlendAssociation *a = fight->*member_of(FightAnim()))  // macam pemain GTA (StartAnim sendiri hanya untuk CPlayerPed)
        a->SetSpeed(CStats::GetFatAndMuscleModifier(STAT_MODIFIER_FIGHT_SPEED));
    if (move <= MATTACK_GROUND)
        ped->SetMoveState(PEDMOVE_STILL);
}

bool strikes_now(CTaskSimpleFight *fight)
{
    CAnimBlendAssociation *a = fight ? fight->*member_of(FightAnim()) : NULL;
    return a && a->GetAnimId() >= ANIM_MELEE_ATTACK_1 && a->GetAnimId() <= ANIM_MELEE_RUNNING && a->GetAnimGrp() >= ANIM_MELEE_UNARMED_1;
}

void melee_control(uint16_t id, Gun &g, CPed *ped, uint32 t)
{
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTaskSimpleFight *fight = in->GetTaskFighting();
    const bool ready = g.set && g.applied && (uint8_t)ped->GetWeapon()->m_eWeaponType == g.weapon && melee_weapon(ped) &&
                       !aim_blocked(ped);
    if (g.melee_pending && t - g.melee_asked > MeleeWait)
        g.melee_pending = 0;  // senjata / ped tak sedia setengah saat: serangan ni dilangkau
    // ENTER tanpa bidik = gaya khas hanya semasa dia bertumbuk; di luar tu butang naik kereta (dia menekannya sambil bertelefon)
    if (g.melee_style && !g.melee_aim && !fight)
        g.melee_pending = 0;
    // Dia tunduk semasa bertumbuk: GTA di telefonnya menamatkan kuda-kuda selepas tumbukan tu (MCOMMAND_END_DUCK), tak tunggu 2 s
    const bool ducks = ped->m_nPedFlags.bIsDucking;
    g.melee_duck = (fight || g.melee_pending) && (g.melee_duck || (ducks && !g.was_ducking));
    g.was_ducking = ducks;
    const bool held = g.melee_block || (g.melee_cutting && fight);
    // Butang tembak ditekan, tetapi tiada tumbukan di telefonnya: senjatanya sedang ditukar, dia dibekukan, atau kuda-kudanya sedang habis
    const mcsamp::OnFoot *told = mcsamp::game::remote_sync(id);
    const mcsamp::game::HisAnimation his = told ? mcsamp::game::his_animation(*told) : mcsamp::game::HisAnimation();
    const mcsamp::game::Doing doing = told ? mcsamp::game::remote_doing(*told, ped) : mcsamp::game::Doing::Unknown;
    if (g.melee_pending && ready && g.melee_aim && !g.melee_style && mcsamp::game::remote_stealth_kill(id, ped))
    {
        g.melee_pending = 0;
        return;
    }
    const bool names = told && mcsamp::game::remote_names_partial(id, his);
    if (names && ready && !held)
    {
        const Strike s = his.attacks || his.kicks ? strike_named(ped, his.key) : Strike();
        if (s.combo < 0)
            g.strike_told = 0;
        if (strikes_now(fight))
            g.strike_over = 0;
        else if (!g.strike_over)
            g.strike_over = t ? t : 1;
        const bool begins = s.combo >= 0 && (his.key != g.strike_told || (g.melee_pending && g.strike_over && t - g.strike_over > (his.ours ? StrikeAgain : 0u)));
        if (begins)
        {
            CTask *attack = in->GetTaskSecondaryAttack();
            if (attack && !fight)
            {
                attack->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
                return;
            }
            if (!fight)
            {
                // kuda-kudanya bermula dulu dalam frame ni (ia di bawah pukulannya), pukulannya dalam frame berikutnya
                in->AddTaskSecondaryAttack(fight = new CTaskSimpleFight(NULL, MCOMMAND_IDLE, MeleeIdle));
                fight->ControlFight(NULL, MCOMMAND_IDLE);
                g.melee_began = g.melee_last = t ? t : 1;
                if (++g.melee_tasks <= 3 || g.melee_tasks % 50 == 0)
                    mc_samp_log("remote player %u: melee with weapon %u (fight task #%u)", (unsigned)id, (unsigned)g.weapon, g.melee_tasks);
                return;
            }
            start_strike(ped, fight, s.combo, s.move);
            g.strike_told = his.key;
            g.strike_over = 0;
            g.melee_pending = 0;
            if (++g.melee_attacks == 1 || g.melee_attacks % 100 == 0)
                mc_samp_log("remote player %u: melee attack #%u (weapon %u)", (unsigned)id, g.melee_attacks, (unsigned)g.weapon);
        }
        if (begins || strikes_now(fight))
        {
            g.melee_last = t;
            if (fight)
                fight->ControlFight(NULL, g.melee_duck ? MCOMMAND_END_DUCK : MCOMMAND_IDLE);
            return;
        }
    }
    const bool strikes = g.melee_pending && !names;
    if ((strikes || held) && ready)
    {
        int8 command = MCOMMAND_BLOCK;
        if (strikes || g.melee_cutting)
        {
            const CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
            const bool style = strikes && g.melee_style && !(wi->m_nFlags & WEAPONINFO_HEAVY);
            command = style ? MCOMMAND_ATTACK_2 : MCOMMAND_ATTACK_1;
        }
        if (!fight)
        {
            CTask *attack = in->GetTaskSecondaryAttack();
            if (attack)
            {
                // task serangan lain (senjata api) ditamatkan dulu; task tumbuk dicipta frame depan
                attack->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
                return;
            }
            in->AddTaskSecondaryAttack(new CTaskSimpleFight(NULL, command, MeleeIdle));
            g.melee_began = t ? t : 1;
            if (++g.melee_tasks <= 3 || g.melee_tasks % 50 == 0)
                mc_samp_log("remote player %u: melee with weapon %u (fight task #%u)", (unsigned)id,
                            (unsigned)g.weapon, g.melee_tasks);
        }
        else
            fight->ControlFight(NULL, command);
        if (strikes)
            g.melee_pending = 0;
        g.melee_last = t;
        if (strikes && (++g.melee_attacks == 1 || g.melee_attacks % 100 == 0))
            mc_samp_log("remote player %u: melee attack #%u (weapon %u)", (unsigned)id, g.melee_attacks,
                        (unsigned)g.weapon);
        return;
    }
    using mcsamp::game::Doing;
    if (!fight)
    {
        // kuda-kuda tanpa serangan (mengunci lawan dengan tangan kosong)
        if (doing == Doing::Fights && ready && !in->GetTaskSecondaryAttack() && !ped->m_nPedFlags.bIsDucking)
        {
            in->AddTaskSecondaryAttack(new CTaskSimpleFight(NULL, MCOMMAND_IDLE, MeleeIdle));
            g.melee_last = t;
        }
        return;
    }
    int8 command = MCOMMAND_IDLE;
    if (!ready)
        command = MCOMMAND_END_QUICK;
    else if (g.melee_duck)
        command = MCOMMAND_END_DUCK;
    else if (doing == Doing::Fights)
        command = stance_step(id, ped);
    else if ((doing == Doing::Unknown ? mcsamp::game::remote_sync_speed(id) > 0.5f : doing == Doing::Steps) && (his.ours || t - g.melee_last > 600))
        command = MCOMMAND_END_QUICK;  // jalan / lari: kuda-kuda tumbuk dilepas supaya ped boleh bergerak
    else if (his.ours && doing == Doing::Other && t - g.melee_last > StanceTold)
        command = MCOMMAND_END_SLOW;  // dia sudah berdiri biasa
    else if (t - g.melee_last > MeleeLimit)
        command = MCOMMAND_END_SLOW;  // biasanya GTA sendiri menamatkan kuda-kuda: 2 s selepas animasi serangan akhir habis
    fight->ControlFight(NULL, command);
}

// animasi drive-by pemandu ikut kenderaan (CVehicle::DoDriveByShootings): motosikal (ride anim, boleh ke depan),
// kereta rendah, kereta biasa. Indeks 0 kiri, 1 kanan, 2 depan (ANIM_STD_NUM = tiada).
void driveby_anims(CVehicle *v, AssocGroupId &group, AnimationId ids[3])
{
    if (CRideAnimData *ride = v->GetRideAnimData())
    {
        group = ride->m_animGroup;
        ids[0] = ANIM_BIKE_DRIVEBY_LHS;
        ids[1] = ANIM_BIKE_DRIVEBY_RHS;
        ids[2] = ANIM_BIKE_DRIVEBY_FORWARD;
        return;
    }
    group = ANIM_STD_PED;
    ids[0] = v->m_nVehicleFlags.bLowVehicle ? ANIM_STD_CAR_DRIVEBY_LEFT_LO : ANIM_STD_CAR_DRIVEBY_LEFT;
    ids[1] = v->m_nVehicleFlags.bLowVehicle ? ANIM_STD_CAR_DRIVEBY_RIGHT_LO : ANIM_STD_CAR_DRIVEBY_RIGHT;
    ids[2] = ANIM_STD_NUM;
}

// kenderaan yang GTA beri drive-by pemandu: bukan heli / kapal terbang (kecuali Vortex), Rhino, SWAT, bomba (pancutan
// air), keretapi (CAutomobile::ProcessControl + CPad::GetCarGunFired)
bool driveby_vehicle(CVehicle *v)
{
    const int32 model = v->GetModelIndex();
    if (model == MODEL_RHINO || model == MODEL_SWATVAN || model == MODEL_FIRETRUK)
        return false;
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN || v->GetVehicleType() == VEHICLE_TYPE_HELI)
        return false;
    return v->GetVehicleType() != VEHICLE_TYPE_PLANE || model == MODEL_VORTEX;
}

// satu das drive-by pemandu = CWeapon::FireInstantHitFromCar tanpa semakan peluru: muncung pada tulang tangan kanan
// (kereta, sisi kanan: offset x 1.8, z - 0.1), sasaran sejauh jarak senjata ke sisi / depan + sebaran rawak GTA, auto
// aim drive-by GTA dengan penembak = ped dia (kita boleh jadi sasaran, macam di skrin dia), peluru GTA sebenar
void driver_shot(CPed *ped, CVehicle *v, int side)
{
    CWeapon *w = ped->GetWeapon();
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(w->m_eWeaponType, WEAPONSKILL_STD);
    if (!wi)
        return;
    CVector origin = wi->GetWeaponFireOffset();
    if (side == 1 && !v->GetRideAnimData())
    {
        origin = origin * 1.8f;
        origin.z -= 0.1f;
    }
    if (ped->m_nPedFlags.bCalledPreRender)
        ped->GetTransformedBonePosition(origin, BONETAG_R_HAND, false);
    else
    {
        origin = ped->GetPosition();
        origin.z += 0.6f;
    }
    origin += v->m_vecMoveSpeed * CTimer::GetTimeStep();
    const float range = wi->GetWeaponRange();
    const CVector &right = v->GetMatrix().GetRight(), &fwd = v->GetMatrix().GetForward();
    CVector target = side == 0 ? origin - range * right : side == 1 ? origin + range * right : origin + range * fwd;
    target += CVector((CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f,
                      (CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f,
                      (CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f);
    CWeapon::DoDriveByAutoAiming(ped, v, &origin, &target, false);
    w->FireInstantHitFromCar2(origin, target, v, ped);
    ped->m_PedWeaponAudioEntity.AddAudioEvent(AUDIO_EVENT_WEAPON_FIRE);
    ped->DoGunFlash(250, false);
}

// S9d (A2): drive-by pemandu pemain lain setiap frame (CVehicle::DoDriveByShootings: animasi sisi dimain, tembak bila
// animasi sudah penuh dan berhenti, 70 ms sekali; tiada sisi = animasi dilepas)
void driver_driveby(uint16_t id, Gun &g, CPed *ped, CVehicle *v, uint32 t)
{
    RpClump *clump = (RpClump *)ped->m_pRwObject;
    AssocGroupId group = ANIM_STD_PED;
    AnimationId ids[3];
    driveby_anims(v, group, ids);
    const bool forward = ids[2] != ANIM_STD_NUM && g.dfire && !g.dleft && !g.dright;
    const bool smg =
        g.weapon == WEAPONTYPE_MICRO_UZI || g.weapon == WEAPONTYPE_MP5 || g.weapon == WEAPONTYPE_TEC9;
    const bool want =
        clump && g.set && smg && (g.dleft || g.dright || forward) && driveby_vehicle(v) && ped->m_nHealth > 0.0f;
    if (!want)
    {
        if (g.ddriveby)
        {
            for (int i = 0; i < 3 && clump; ++i)
                if (ids[i] != ANIM_STD_NUM)
                    if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation(clump, ids[i]))
                        a->SetBlendDelta(-8.0f);
            g.ddriveby = false;
            mc_samp_log("remote player %u: driver drive-by ends", (unsigned)id);
        }
        return;
    }
    if ((!g.applied || (uint8_t)ped->GetWeapon()->m_eWeaponType != g.weapon) && (g.retry == 0 || t - g.retry > 1000))
        apply_weapon(id, g, ped, true);
    if ((uint8_t)ped->GetWeapon()->m_eWeaponType != g.weapon)
        return;  // senjata belum di tangan (model sedang dimuat)
    const int side = g.dleft ? 0 : g.dright ? 1 : 2;
    CAnimBlendAssociation *anim = RpAnimBlendClumpGetAssociation(clump, ids[side]);
    if (!anim || anim->GetBlendDelta() < 0.0f)
        anim = CAnimManager::BlendAnimation(clump, group, ids[side], 16.0f);
    if (!g.ddriveby)
    {
        g.ddriveby = true;
        if (++g.druns <= 3 || g.druns % 50 == 0)
            mc_samp_log("remote player %u: driver drive-by %s with weapon %u (#%u)", (unsigned)id,
                        side == 0 ? "left" : side == 1 ? "right" : "forward", (unsigned)g.weapon, g.druns);
    }
    if (!g.dfire || (anim && (anim->IsFlagSet(ABA_FLAG_ISPLAYING) || anim->GetBlendAmount() <= 0.99f)))
        return;
    if ((g.dshot != 0 && t - g.dshot < DriverShotMs) || !can_shoot(g, ped))
        return;
    driver_shot(ped, v, side);
    shot_used(id, g, ped);
    g.dshot = t;
    if (++g.dshots == 1 || g.dshots % 100 == 0)
        mc_samp_log("remote player %u: driver drive-by shot #%u (weapon %u, GTA bullet)", (unsigned)id, g.dshots,
                    (unsigned)g.weapon);
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_weapon(uint16_t id, uint8_t type, uint16_t skill)
{
    if (id >= Slots)
        return;
    Gun &g = Guns[id];
    g.set = true;
    g.weapon = valid_weapon(type) ? type : 0;
    g.skill = skill;
    g.applied = false;
    if (CPed *ped = remote_ped_of(id))
        apply_weapon(id, g, ped);
}

void remote_weapon_state(uint16_t id, uint8_t state)
{
    if (id >= Slots || !Guns[id].applied)
        return;
    Gun &g = Guns[id];
    CPed *ped = remote_ped_of(id);
    if (!ped || (uint8_t)ped->GetWeapon()->m_eWeaponType != g.weapon)
        return;
    g.told = state;
    g.told_ms = CTimer::GetTimeInMilliseconds();
    // Senjata satu peluru (rifle, sniper): "klip kosong" sampai sebelum animasi di sini tiba ke masa tembak, dan tembakan tu tak pernah nampak
    if (g.shot_owed && g.clip > 0 && !reloading(ped) && (state == StateReloading || state == StateEmpty))
    {
        g.clip = 1;
        g.empty_after = state == StateEmpty;
        g.reload_by = CTimer::GetTimeInMilliseconds() + OwedShotWait;
        return;
    }
    if (state == StateReloading)
        start_reload(id, g, ped);
    else if (state != StateMore)
        g.clip = state;
    else if (g.clip < 2)
        g.clip = 2;
}

void remote_aim(uint16_t id, bool aiming, bool has_point, float x, float y, float z, bool firing)
{
    if (id >= Slots)
        return;
    Gun &g = Guns[id];
    g.aiming = aiming;
    g.firing = aiming && firing;
    g.has_point = has_point && std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
    g.px = x;
    g.py = y;
    g.pz = z;
}

// Senjata dua tangan menggerakkan kakinya sendiri (CTaskSimpleUseGun::SetMoveAnim). Ped kita kembali kepada task berdiri bila task jalannya
// dibuang, dan "berdiri" itu bercampur dengan kaki yang sedang melangkah; pemain GTA tidak
static void gun_legs_only(CPed *ped)
{
    RpClump *clump = (RpClump *)ped->GetRwObject();
    bool legs = false;
    for (const AnimationId a : {ANIM_STD_WEAPON_STANCE, ANIM_STD_WEAPON_FWD, ANIM_STD_WEAPON_LEFT, ANIM_STD_WEAPON_BACK, ANIM_STD_WEAPON_RIGHT})
        legs = legs || RpAnimBlendClumpGetAssociation(clump, a);
    CAnimBlendAssociation *idle = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_IDLE);
    if (!legs || !idle || idle->GetBlendDelta() <= 0.0f)
        return;
    delete idle;
    for (const AnimationId a : {ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST})
        if (CAnimBlendAssociation *other = RpAnimBlendClumpGetAssociation(clump, a))
        {
            other->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            other->SetBlendDelta(std::min(other->GetBlendDelta(), -8.0f * other->GetBlendAmount()));
        }
}

// kayu bedik dia ditolak (PAD_WALK_STICK_THRESHOLD)
static bool pushes_stick(uint16_t id)
{
    constexpr int Threshold = 50;
    const OnFoot *d = remote_sync(id);
    return d && (std::abs((int16_t)d->lr) > Threshold || std::abs((int16_t)d->ud) > Threshold);
}

// CTaskSimpleUseGun::RemoveStanceAnims membaca pad pemain: kalau kayunya ditolak masa senjata turun, dia terus berjalan, tanpa animasi
// menurunkan senjata dan tanpa langkah mula. Ped kita sentiasa dianggap berhenti
static void walks_on_after_aiming(CPed *ped)
{
    RpClump *clump = (RpClump *)ped->GetRwObject();
    CAnimBlendAssociation *lowers = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_WEAPON_2IDLE), *idle = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_IDLE);
    CAnimManager::BlendAnimation(clump, (AssocGroupId)ped->m_motionAnimGroup, ANIM_STD_WALK, 8.0f)->SetFlag(ABA_FLAG_ISPLAYING);
    delete lowers;
    delete idle;
}

// Pistol, Uzi, Tec-9 dan sawn-off dibidik dengan tangan sahaja: dia berjalan dan berlari macam biasa di bawahnya
// (CTaskSimplePlayerOnFoot::ProcessPed), bukan melangkah ke sisi macam dengan senapang
static bool own_legs(CPed *ped)
{
    return !ped->m_nPedFlags.bIsDucking && one_hand_gun(ped);
}

bool weapon_remote_strafe(uint16_t id, CPed *ped, const CVector &goal, float heading)
{
    if (id >= Slots)
        return false;
    Gun &g = Guns[id];
    CVector spray;
    CTaskSimpleUseGun *gun = ped->GetPedIntelligence()->GetTaskUseGun();
    if (g.had_gun && !gun && pushes_stick(id) && !aim_blocked(ped))
        walks_on_after_aiming(ped);
    g.had_gun = gun && gun->GetWeaponInfo() && !gun->GetWeaponInfo()->IsWeaponFlagSet(WEAPONINFO_AIMWITHARM);
    const bool lowers = g.strafe && g.had_gun && !gun->GetIsFinished();  // butang bidik sudah dilepas, senjatanya belum turun
    if (own_legs(ped) || (!aim_ready(g, ped) && !spray_ready(id, g, ped, spray) && !lowers))
    {
        g.strafe = false;
        return false;
    }
    // task jalan (go_to) dibuang: semasa bidik ped gerak dengan animasi strafe senjata, muka ikut arah sync
    CTaskManager *tm = ped->GetPedIntelligence()->GetTaskManager();
    CTask *primary = tm->GetTask(CTaskManager::TASK_PRIORITY_PRIMARY);
    if (primary && primary->GetTaskType() == CTaskTypes::TASK_SIMPLE_GO_TO_POINT)
        tm->SetTask(NULL, CTaskManager::TASK_PRIORITY_PRIMARY, false);
    const CVector &pos = ped->GetPosition();
    const CVector to(goal.x - pos.x, goal.y - pos.y, 0.0f);
    const CMatrix &m = ped->GetMatrix();
    // macam CTaskComplexGoToPointAiming::ControlSubTask: x = ke kanan, y = ke belakang (negatif = ke depan)
    float sx = DotProduct(to, m.GetRight()), sy = -DotProduct(to, m.GetForward());
    const float len = std::sqrt(sx * sx + sy * sy);
    if (len > 0.3f)
    {
        sx /= len;
        sy /= len;
    }
    else
        sx = sy = 0.0f;
    g.move_x = sx;
    g.move_y = sy;
    g.strafe = true;
    ped->m_fDesiredHeading = heading;
    return true;
}

void weapon_remote_apply(uint16_t id, CPed *ped, uint32_t now)
{
    (void)now;
    if (id >= Slots || !ped)
        return;
    Gun &g = Guns[id];
    if (!g.set)
        return;
    // senjata di tangan: belum dipakai (ped belum ada / model gagal dimuat), atau ped pegang senjata lain: cuba semula
    // paling cepat 1 s sekali, bukan semasa aksi lain (animasi, special action) yang mungkin urus tangan sendiri
    const bool wrong = !g.applied || (uint8_t)ped->GetWeapon()->m_eWeaponType != g.weapon;
    if (wrong && !aim_blocked(ped) && (g.retry == 0 || CTimer::GetTimeInMilliseconds() - g.retry > 1000))
        apply_weapon(id, g, ped);
    g.ddriveby = false;  // atas kaki: animasi drive-by pemandu sudah tiada
    if (g.reload_by && (!g.shot_owed || CTimer::GetTimeInMilliseconds() > g.reload_by))  // tembakan tu tak jadi keluar
    {
        if (g.empty_after)
            g.clip = 0;
        else
            start_reload(id, g, ped);
        g.reload_by = 0;
        g.empty_after = false;
    }
    reload_process(g, ped);
    melee_control(id, g, ped, CTimer::GetTimeInMilliseconds());  // S9d: tumbukan / senjata jarak dekat
    // S9f: baling (task baling GTA ikut KEY_FIRE, projektil pada masa lepas)
    mcsamp::game::projectile_throw_control(id, ped, held_ready(g, ped) && throw_weapon(ped));
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTaskSimpleUseGun *gun = in->GetTaskUseGun();
    const bool aim = aim_ready(g, ped);
    CVector spray_point;
    const bool spraying = spray_ready(id, g, ped, spray_point);  // S9f: senjata kawasan
    mcsamp::game::projectile_aim(id, ped, aim_point(g, ped), aim);  // S9f: kunci roket pencari haba
    if (gun && !gun->GetIsFinished() && g.strafe)
        gun_legs_only(ped);
    if (!aim && !spraying)
    {
        g.was_firing = g.shot_owed = false;
        // berhenti bidik macam pemain GTA (PlayerPassiveControlGun): task tamat lembut (animasi isi semula dihabiskan),
        // animasi diam
        const bool still_reloads = gun && reloading(ped) && !aim_blocked(ped) && gun->GetWeaponInfo() && gun->GetWeaponInfo()->IsWeaponFlagSet(WEAPONINFO_RELOAD);
        if (gun && !gun->GetIsFinished())
        {
            // CTaskSimplePlayerOnFoot::ProcessPlayerWeapon: kayunya ditolak = turunkan senjata sekarang juga
            gun->ControlGun(ped, NULL, still_reloads ? GCOMMAND_RELOAD : pushes_stick(id) ? GCOMMAND_END_NOW : GCOMMAND_END_LEISURE);
            CVector2D move(g.move_x, g.move_y);
            if (g.strafe)
                gun->ControlGunMove(&move);
            return;
        }
        g.strafe = false;
        if (reloading(ped) && !aim_blocked(ped))
            reload_anim(ped);
        return;
    }
    const CVector point = aim ? aim_point(g, ped) : spray_point;
    if (!gun)
    {
        CTask *attack = in->GetTaskSecondaryAttack();
        if (attack)
        {
            // task serangan lain (tumbuk) ditamatkan dulu; task senjata dicipta frame depan
            attack->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
            return;
        }
        in->AddTaskSecondaryAttack(new CTaskSimpleUseGun(NULL, point, GCOMMAND_AIM, 1, false));
        gun = in->GetTaskUseGun();
        if (!gun)
            return;
        if (++g.tasks <= 3 || g.tasks % 50 == 0)
            mc_samp_log("remote player %u: aims weapon %u (gun task #%u)", (unsigned)id, (unsigned)g.weapon, g.tasks);
    }
    gun->*member_of(UseGunCoords()) = point;
    // macam pemain GTA: semasa isi semula picu yang ditekan jadi bidik sahaja, dan task senjata main animasi isi semula
    gun->ControlGun(ped, NULL, (g.firing || spraying) && !reloading(ped) ? GCOMMAND_FIRE : GCOMMAND_AIM);
    if (reloading(ped) && gun->GetWeaponInfo() && gun->GetWeaponInfo()->IsWeaponFlagSet(WEAPONINFO_RELOAD))
        gun->ControlGun(ped, NULL, GCOMMAND_RELOAD);
    CVector2D move(g.strafe ? g.move_x : 0.0f, g.strafe ? g.move_y : 0.0f);
    if (!own_legs(ped))
        gun->ControlGunMove(&move);
    // Ketukan singkat (roket, sniper) habis sebelum animasi sampai ke masa tembak, dan GTA tetap menembak pada masa tu: setiap
    // tekan memberi sekurang-kurangnya satu tembakan
    if (g.firing && !g.was_firing)
        g.shot_owed = true;
    g.was_firing = g.firing;
    if (aim && (g.firing || g.shot_owed))
        shots(id, g, ped, gun, point);
    // S9f: api / sembur GTA setiap frame, bila senjata sudah diangkat (macam di skrin dia sendiri)
    CAnimBlendAssociation *anim = gun->GetAnim();
    CWeaponInfo *wi = gun->GetWeaponInfo();
    if (spraying && gun->GetIsFiring() && anim && wi && anim->GetCurrentTime() >= wi->GetAnimLoopStart(ped->m_nPedFlags.bIsDucking))
        mcsamp::game::projectile_area(id, ped, point);
}

uint8_t weapon_remote_synced(uint16_t id)
{
    return id < Slots && Guns[id].set ? Guns[id].weapon : 0;
}

void weapon_remote_cleanup(uint16_t id, CPed *ped)
{
    if (id >= Slots)
        return;
    if (ped)
    {
        end_gun(ped);
        end_fight(ped);  // tiada siapa mengawalnya semasa dia naik kenderaan: dia duduk dengan kuda-kuda tumbuk sampai turun
    }
    Guns[id] = Gun();
    projectile_cleanup(id, ped);  // S9f
}

void remote_driveby(uint16_t id, bool want, bool has_point, float x, float y, float z, bool firing)
{
    if (id >= Slots)
        return;
    Gun &g = Guns[id];
    g.driveby = want;
    g.firing = want && firing;
    g.has_point = want && has_point && std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
    g.px = x;
    g.py = y;
    g.pz = z;
}

// S8d: drive-by penumpang pemain lain (sync 211 bit 6; client lama 22 Okt StartPassengerDriveByMode(true) = senjata apa
// pun yang dia pegang, cuba semula 1 s sekali). Task AI CTaskSimpleGangDriveBy (TASK_DRIVE_BY lewat event skrip, kadar
// tembak AI 0) dengan sasaran = titik aim 203 setiap bingkai. Ped pemain lain 0 peluru (S5c), jadi kesan tembakan
// dibuat sendiri ikut kekunci FIRE dalam 211 + kadar senjata. Peluru (S9e): 206 penumpang (SA-MP hantar), atau lag
// compensation mati = peluru GTA dari sini (remote_free_shot).
void weapon_remote_driveby(uint16_t id, CPed *ped, uint32_t now)
{
    (void)now;
    if (id >= Slots || !ped)
        return;
    Gun &g = Guns[id];
    reload_process(g, ped);
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTaskSimpleGangDriveBy *db =
        (CTaskSimpleGangDriveBy *)in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY);
    CVehicle *v = ped->m_pMyVehicle;
    if (v && v->pDriver == ped)
    {
        driver_driveby(id, g, ped, v, CTimer::GetTimeInMilliseconds());  // S9d: pemandu
        return;
    }
    // Dia turun semasa masih bersandar di tingkap: RPC 154 sampai sebelum paket yang memadamkan drive-by, dan task baru di sini akan
    // menggantikan task turunnya
    const bool leaving = in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_ANY_CAR) || in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_LEAVE_CAR);
    const bool want = g.set && g.driveby && g.weapon != 0 && v && v->pDriver != ped && !leaving;
    if (!want)
    {
        if (db)
        {
            db->MakeAbortable(ped, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);
            mc_samp_log("remote player %u: drive-by ends", (unsigned)id);
        }
        return;
    }
    const uint32 t = CTimer::GetTimeInMilliseconds();
    if ((!g.applied || (uint8_t)ped->GetWeapon()->m_eWeaponType != g.weapon) && (g.retry == 0 || t - g.retry > 1000))
        apply_weapon(id, g, ped, true);  // S9d: senjata ditukar dalam kenderaan (dulu tak dipakai langsung)
    const CVector point = driveby_point(g, ped);
    if (!db)
    {
        if (g.driveby_try != 0 && t - g.driveby_try < 1000)
            return;
        g.driveby_try = t;
        CTaskSimpleGangDriveBy *task = new CTaskSimpleGangDriveBy(NULL, &point, 300.0f, 0, 8, true);
        lean_out(task, ped, point);
        task->SetFromScriptCommand(true);
        CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
        in->AddEvent(e, false);
        if (++g.driveby_tasks <= 3 || g.driveby_tasks % 50 == 0)
            mc_samp_log("remote player %u: drive-by with weapon %u (task #%u)", (unsigned)id, (unsigned)g.weapon,
                        g.driveby_tasks);
        return;
    }
    lean_out(db, ped, point);
    // Selepas mengisi semula GTA menyuruh orang jalanan menembak sendiri: kilat dan bunyi kedua di belakang setiap tembakannya
    for (int8 *command : {&(db->*member_of(DriveByNext())), &(db->*member_of(DriveByDoes()))})
        if (*command == GCOMMAND_FIRE || *command == GCOMMAND_FIREBURST)
            *command = GCOMMAND_AIM;
    // Senjata satu peluru (senapang patah, rifle): selepas setiap tembakan GTA di telefonnya memulakan animasi itu semula dari awal, dan rifle
    // menembak bila butangnya dilepaskan. Pelurunya sendiri yang memberitahu bila; kekunci dan kadar senjata memberi 4 kali lebih banyak
    const bool single = clip_size(ped) == 1 && !remote_free_shots();
    if (single ? !g.bullet_ms || t - g.bullet_ms > 300 : !g.firing)
        return;
    g.bullet_ms = 0;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, ped->GetWeaponSkill());
    if (!wi || wi->GetWeaponFireType() != FIRETYPE_INSTANT_HIT)
        return;
    // dari tingkap semua senjata menembak ikut gelung animasi yang sama (CTaskSimpleGangDriveBy::ProcessPed), bukan kadar senjata tu
    const uint32 gap = (uint32)((*member_of(DriveByLoopEnd()) - *member_of(DriveByLoop())) * 1000.0f);
    if (!single && ((g.last_shot != 0 && t - g.last_shot < gap) || !can_shoot(g, ped)))
        return;
    lean_recoil(db);
    shot_fx(ped, wi, false, point);
    remote_free_shot(id, ped, false, point);
    shot_used(id, g, ped);
    g.last_shot = t;
    if (++g.driveby_shots == 1 || g.driveby_shots % 100 == 0)
        mc_samp_log("remote player %u: drive-by shot effect #%u (weapon %u, bullet %s)", (unsigned)id,
                    g.driveby_shots, (unsigned)g.weapon,
                    remote_free_shots() ? "fired here: lag compensation off" : "from packet 206");
}

void weapon_remote_bullet(uint16_t id)
{
    if (id < Slots)
        Guns[id].bullet_ms = CTimer::GetTimeInMilliseconds();
}

void weapon_lean_in(CPed *ped)
{
    if (CTask *t = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY))
        t->MakeAbortable(ped, CTask::ABORT_PRIORITY_IMMEDIATE, NULL);
}

void remote_melee(uint16_t id, uint8_t weapon, bool style, bool aim)
{
    (void)weapon;  // senjata di tangan ped ikut remote_weapon (sync 207 sama)
    if (id >= Slots)
        return;
    Gun &g = Guns[id];
    g.melee_pending++;
    g.melee_style = style;
    g.melee_aim = aim;
    g.melee_duck = false;
    g.melee_asked = CTimer::GetTimeInMilliseconds();
}

bool weapon_fight_new(uint16_t id)
{
    return id < Slots && Guns[id].melee_began && CTimer::GetTimeInMilliseconds() - Guns[id].melee_began < StanceTold;
}

// Kuda-kuda tumbuk dihentikan: pemain lain dipindahkan (di telefonnya semua task berhenti), pemain sendiri diarahkan server buat sesuatu
void weapon_end_fight(CPed *ped)
{
    end_fight(ped);
}

// Kalau dia sedang membidik atau bertumbuk, hujung task tu melunturkan animasi server setengah saat selepas ia bermula. Task senjata yang
// sudah tamat menurunkan senjata sekali lagi dalam frame berikutnya (RemoveStanceAnims), jadi ia dibuang terus
void weapon_remote_hands_free(CPed *ped)
{
    end_gun(ped);
    end_fight(ped);
    CPedIntelligence *in = ped->GetPedIntelligence();
    if (in->GetTaskUseGun())
        in->GetTaskManager()->SetTaskSecondary(NULL, CTaskManager::TASK_SECONDARY_ATTACK);
}

void remote_melee_hold(uint16_t id, bool cutting, bool block)
{
    if (id >= Slots)
        return;
    Guns[id].melee_cutting = cutting;
    Guns[id].melee_block = block;
}

void remote_driver_driveby(uint16_t id, bool left, bool right, bool firing)
{
    if (id >= Slots)
        return;
    Gun &g = Guns[id];
    g.dleft = left;
    g.dright = right && !left;
    g.dfire = firing;
}
}  // namespace game
}  // namespace mcsamp
