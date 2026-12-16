// C++, mc/samp/game_mobile/weapon_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S5c jambatan senjata pemain lain (game.h bahagian S5c): senjata di tangan, bidik, tembakan visual.
// Bidik ikut cara AI GTA (CTaskComplexGoToPointAiming + CTaskSimpleGunControl): task sekunder CTaskSimpleUseGun
// dikawal setiap frame (ControlGun), gerak semasa bidik = animasi strafe senjata (ControlGunMove, task jalan dibuang),
// ped pandang ikut arah sync. Senjata pemain lain diberi 0 peluru: GTA main animasi tembak (sentak tangan) tapi
// CWeapon::Fire pulang awal tanpa peluru, jadi tiada damage dari ped ni (peluru pemain lain = S9 bullet sync 206).
// Kilat, cahaya, asap, bunyi + kelongsong dibuat di sini ikut masa tembak animasi (macam CTaskSimpleUseGun::FireGun +
// CWeapon::FireInstantHit). Tiada hook: GTA dipanggil ikut nama dari remote_process (pintu CGame::Process).
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Core/Timer.h"
#include "Code/Effects/fx.h"
#include "Code/Event/Events.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Renderer/pointlights.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

#include <cmath>

namespace
{
constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7

// Titik bidik task senjata (CTaskSimpleUseGun::m_vecCoords) ialah medan peribadi; GTA tiada setter selain Reset, dan
// Reset batalkan IK lengan setiap kali (lengan tersentak bila titik dikemas kini setiap frame). Akses guna peraturan
// C++ standard: semakan akses tak berlaku pada nama dalam instansiasi templat eksplisit ([temp.explicit]). Bukan hook:
// tiada alamat atau offset, pengkompil sendiri kira kedudukan medan dari header GTA.
template <typename Tag, typename Tag::type Member>
struct Grant
{
    friend typename Tag::type member_of(Tag) { return Member; }
};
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
    float move_x = 0.0f, move_y = 0.0f;
    uint32_t last_shot = 0;
    unsigned shots = 0, tasks = 0;
    bool driveby = false;      // S8d: sync 211 bit 6 (penumpang)
    uint32_t driveby_try = 0;  // masa GTA cubaan task drive-by terakhir (cuba semula 1 s, macam client lama)
    unsigned driveby_tasks = 0, driveby_shots = 0;
};
Gun Guns[Slots];

bool load_model(int32 model)
{
    if (model <= 0)
        return true;
    if (CStreaming::HasModelLoaded(model))
        return true;
    CStreaming::RequestModel(model, STRFLAG_MISSION_REQUIRED | STRFLAG_FORCE_LOAD);
    CTimer::Suspend();
    CStreaming::LoadAllRequestedModels(false);
    CTimer::Resume();
    return CStreaming::HasModelLoaded(model);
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

// client lama CPedGTA::GiveWeapon pemain lain: model dimuat, senjata ditambah + dipegang. 0 peluru (lihat atas).
void apply_weapon(uint16_t id, Gun &g, CPed *ped)
{
    g.retry = CTimer::GetTimeInMilliseconds();
    if (ped->m_nPedFlags.bInVehicle)
        return;  // dalam kenderaan = S6
    end_gun(ped);
    const eWeaponType type = (eWeaponType)g.weapon;
    if (type == WEAPONTYPE_UNARMED)
    {
        ped->ClearWeapons();
        g.applied = true;
        return;
    }
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, WEAPONSKILL_STD);
    if (!wi || !load_model(wi->GetModelId()) || !load_model(wi->GetModelId2()))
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
    g.applied = true;
    mc_samp_log("remote player %u: weapon %u in hand, skill %s", (unsigned)id, (unsigned)g.weapon,
                skill == WEAPONSKILL_PRO ? "PRO" : skill == WEAPONSKILL_POOR ? "POOR" : "STD");
}

// senjata yang boleh dibidik ped (pistol .. minigun): CANAIM, bukan baling, bukan jarak dekat
bool aim_weapon(CPed *ped)
{
    const eWeaponType type = ped->GetWeapon()->m_eWeaponType;
    if (type < WEAPONTYPE_PISTOL || type > WEAPONTYPE_MINIGUN)
        return false;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(type, ped->GetWeaponSkill());
    return wi && wi->IsWeaponFlagSet(WEAPONINFO_CANAIM) && !wi->IsWeaponFlagSet(WEAPONINFO_THROW) &&
           wi->GetWeaponFireType() != FIRETYPE_MELEE;
}

// ped tengah buat benda lain yang tak boleh bidik (animasi server S5, special action S5b, kenderaan S6)
bool aim_blocked(CPed *ped)
{
    CPedIntelligence *in = ped->GetPedIntelligence();
    return ped->m_nPedFlags.bInVehicle || ped->m_nHealth <= 0.0f ||
           in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_NAMED_ANIM) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_HANDS_UP) ||
           in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK) ||
           in->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE) || in->GetTaskHold(false);
}

bool aim_ready(const Gun &g, CPed *ped)
{
    return g.set && g.applied && g.aiming && (uint8_t)ped->GetWeapon()->m_eWeaponType == g.weapon && aim_weapon(ped) &&
           !aim_blocked(ped);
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
    if (!anim || !wi || !gun->GetIsFiring() || wi->GetWeaponFireType() != FIRETYPE_INSTANT_HIT ||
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
    if (right)
        shot_fx(ped, wi, false, point);
    if (left)
        shot_fx(ped, wi, true, point);
    if (!right && !left)
        return;
    g.last_shot = now;
    if (++g.shots == 1 || g.shots % 100 == 0)
        mc_samp_log("remote player %u: shot effect #%u (weapon %u, no bullet: S9)", (unsigned)id, g.shots,
                    (unsigned)g.weapon);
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

bool weapon_remote_strafe(uint16_t id, CPed *ped, const CVector &goal, float heading)
{
    if (id >= Slots)
        return false;
    Gun &g = Guns[id];
    if (!aim_ready(g, ped))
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
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTaskSimpleUseGun *gun = in->GetTaskUseGun();
    if (!aim_ready(g, ped))
    {
        g.strafe = false;
        // berhenti bidik macam pemain GTA (PlayerPassiveControlGun): task tamat lembut, animasi diam
        if (gun && !gun->GetIsFinished())
            gun->ControlGun(ped, NULL, GCOMMAND_END_LEISURE);
        return;
    }
    const CVector point = aim_point(g, ped);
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
    gun->ControlGun(ped, NULL, g.firing ? GCOMMAND_FIRE : GCOMMAND_AIM);
    CVector2D move(g.strafe ? g.move_x : 0.0f, g.strafe ? g.move_y : 0.0f);
    gun->ControlGunMove(&move);
    if (g.firing)
        shots(id, g, ped, gun, point);
}

void weapon_remote_cleanup(uint16_t id, CPed *ped)
{
    if (id >= Slots)
        return;
    if (ped)
        end_gun(ped);
    Guns[id] = Gun();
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
// (tanpa peluru: S9) dibuat sendiri ikut kekunci FIRE dalam 211 + kadar senjata.
void weapon_remote_driveby(uint16_t id, CPed *ped, uint32_t now)
{
    (void)now;
    if (id >= Slots || !ped)
        return;
    Gun &g = Guns[id];
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTaskSimpleGangDriveBy *db =
        (CTaskSimpleGangDriveBy *)in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY);
    CVehicle *v = ped->m_pMyVehicle;
    const bool want = g.set && g.driveby && g.weapon != 0 && v && v->pDriver != ped;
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
        apply_weapon(id, g, ped);
    const CVector point = driveby_point(g, ped);
    if (!db)
    {
        if (g.driveby_try != 0 && t - g.driveby_try < 1000)
            return;
        g.driveby_try = t;
        CTaskSimpleGangDriveBy *task = new CTaskSimpleGangDriveBy(NULL, &point, 300.0f, 0, 8, true);
        task->SetFromScriptCommand(true);
        CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
        in->AddEvent(e, false);
        if (++g.driveby_tasks <= 3 || g.driveby_tasks % 50 == 0)
            mc_samp_log("remote player %u: drive-by with weapon %u (task #%u)", (unsigned)id, (unsigned)g.weapon,
                        g.driveby_tasks);
        return;
    }
    db->*member_of(DriveByCoords()) = point;
    if (!g.firing)
        return;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, ped->GetWeaponSkill());
    if (!wi || wi->GetWeaponFireType() != FIRETYPE_INSTANT_HIT)
        return;
    const int32 rate = wi->GetWeaponFiringRate();
    if (g.last_shot != 0 && t - g.last_shot < (uint32)(rate > 40 ? rate : 40))
        return;
    shot_fx(ped, wi, false, point);
    g.last_shot = t;
    if (++g.driveby_shots == 1 || g.driveby_shots % 100 == 0)
        mc_samp_log("remote player %u: drive-by shot effect #%u (weapon %u, no bullet: S9)", (unsigned)id,
                    g.driveby_shots, (unsigned)g.weapon);
}
}  // namespace game
}  // namespace mcsamp
