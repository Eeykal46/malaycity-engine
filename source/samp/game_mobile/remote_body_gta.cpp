// C++, source/samp/game_mobile/remote_body_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// Badan pemain lain ikut peraturan GTA "pemain" (audit S0-S14 pusingan kedua, bahagian 11, 23 Dis 2026). SA-MP PC:
// pemain lain = CPlayerPed dengan pad sendiri. Ped kita CCivilianPed (GetPlayerData NULL), dan GTA layan dia macam orang
// jalanan:
// 1. masuk air dalam = mati lemas (bDrownsInWater); tanpa bendera tu pun dia cuma terapung, kecuali tengah berjalan;
// 2. lompat ke tembok / pagar: tepi tak dicari langsung, jadi dia terapung naik sambil main animasi jatuh; mendarat
//    sambil lari = animasi jatuh berat;
// 3. menyelam: animasi gaya dada di dalam air, tiada condong badan; tak boleh panjat keluar dari air (remote_swim_gta.cpp);
// 4. bertumbuk: gerak + kekuatan ikut AI rawak, tak tendang orang yang terbaring, tiada tumbukan sambil lari;
// 5. pisau dari belakang (stealth kill) pada kita tak pernah jadi;
// 6. tembakan kita dari jarak < 1 m = 150 rosak mentah (49.5 HP), letupan jatuhkan dia, tembakan dia terpesong rawak.
// Sebahagian dibetulkan dengan bendera ped, sebahagian lagi pintu yang jadikan ped dia "pemain" selama satu fungsi GTA
// sahaja (MC_SAMP_AS_PLAYER): jenis PEDTYPE_PLAYER2 + CPlayerPedData sementara, dipulihkan bila fungsi tu pulang. Hanya
// untuk fungsi yang tak baca pad: pad kedua GTA mudah alih baca skrin sentuh yang sama dengan kita.
#include "../core/game.h"
#include "mc_doors.h"
#include "private_member.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Audio/PC/GameAudioEvents.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Event/Events.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

#include <algorithm>
#include <cmath>

namespace
{
using mcsamp::OnFoot;

constexpr int Slots = 1004;                 // MAX_PLAYERS 0.3.7
constexpr uint8 PlayerAccuracy = 100;       // CPlayerPed::SetupPlayerPed; ped biasa 60 = peluru terpesong rawak
constexpr uint16_t KeyJump = 32;
constexpr float ClimbLost = 4.0f, ClimbFell = -1.5f;  // m: kedudukan sync jauh / di bawah = dia tak panjat
constexpr float KnifeFacing = 0.7f;         // cos sudut hadapan penyerang ke arah mangsa

struct PlayerDataOf
{
    typedef CPlayerPedData *CPed::*type;
    friend type member_of(PlayerDataOf);
};
template struct Grant<PlayerDataOf, &CPed::m_pPlayerData>;
struct ForceClimbOf
{
    typedef bool CTaskSimpleClimb::*type;
    friend type member_of(ForceClimbOf);
};
template struct Grant<ForceClimbOf, &CTaskSimpleClimb::m_bForceClimb>;

struct FightStep
{
    float right = 0.0f, back = 0.0f;
};
FightStep FightSteps[Slots];

constexpr int NotHeard = -2, NoHit = -1;
constexpr float HeTells = 0.2f;  // saat
int ToldHit[Slots];  // animasi terkena dalam paket terakhirnya
constexpr uint32 LandsLonger = 200;  // ms
uint32 LandsAlone[Slots];            // ped kita masih mendarat sejak bila, dan dia kata tidak
constexpr uint32 LeftLonger = 100;   // ms
uint32 LeftSince[Slots + 1];         // animasi tanpa task, sejak bila; yang terakhir = pemain sendiri

// spawn sedikit di atas lantai: dia mendarat di telefonnya, dan ped kita sudah berdiri
bool landing(int id)
{
    return id == ANIM_STD_FALL_LAND || id == ANIM_STD_FALL_COLLAPSE;
}

// CTaskComplexInAirAndLand memilih cara mendarat daripada laju jatuh dan kayu yang ditolak. Pilihan telefonnya yang dipakai, dari saat yang sama.
// Pulang benar = ped kita masih dalam lompatan atau jatuhnya sendiri
bool follow_landing(CPed *ped, int told)
{
    CPedIntelligence *in = ped->GetPedIntelligence();
    CTaskComplex *air = (CTaskComplex *)in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_IN_AIR_AND_LAND);
    if (!air)
        return in->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_JUMP) != NULL;
    CTask *down = air->GetSubTask();
    const int step = down ? down->GetTaskType() : CTaskTypes::TASK_NONE;
    RpClump *clump = (RpClump *)ped->GetRwObject();
    if ((step != CTaskTypes::TASK_SIMPLE_LAND && step != CTaskTypes::TASK_SIMPLE_FALL) || RpAnimBlendClumpGetAssociation(clump, (AnimationId)told))
        return true;
    float played = 0.0f;
    for (int id : {ANIM_STD_JUMP_LAND, ANIM_STD_FALL_LAND, ANIM_STD_FALL_COLLAPSE, ANIM_STD_HIGHIMPACT_BACK})
        if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation(clump, (AnimationId)id))
            played = std::max(played, a->GetCurrentTime());
    if (!down->MakeAbortable(ped, CTask::ABORT_PRIORITY_IMMEDIATE, NULL))
        return true;
    CTaskSimpleLand *his = new CTaskSimpleLand((AnimationId)told);
    air->SetSubTask(his);
    his->ProcessPed(ped);
    if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation(clump, (AnimationId)told))
        a->SetCurrentTime(std::min(played, a->GetTotalTime() - 0.01f));
    return true;
}

// Dia sudah berdiri atau berlari di telefonnya, dan ped kita masih mendarat: objek yang tiada di sini, tempat yang tak rata, berita yang lewat
void stop_landing(CPed *ped)
{
    CTaskManager *tasks = ped->GetPedIntelligence()->GetTaskManager();
    for (int slot : {CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_TEMP, CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_NONTEMP, CTaskManager::TASK_PRIORITY_PRIMARY})
        if (CTask *task = tasks->GetTask(slot))
            if (task->GetTaskType() == CTaskTypes::TASK_COMPLEX_IN_AIR_AND_LAND || task->GetTaskType() == CTaskTypes::TASK_COMPLEX_JUMP)
                tasks->SetTask(NULL, slot, false);
    for (int id : {ANIM_STD_JUMP_LAND, ANIM_STD_FALL_LAND, ANIM_STD_FALL_COLLAPSE})
        if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), (AnimationId)id))
        {
            a->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            a->SetBlendDelta(-8.0f);
        }
    ped->m_nPedFlags.bIsLanding = false;
}

bool hit_animation(int id)
{
    return (id >= ANIM_STD_HITBYGUN_FRONT && id <= ANIM_STD_HIT_RIGHT) || id == ANIM_STD_HIT_WALK || id == ANIM_STD_HIT_BEHIND ||
           (id >= ANIM_STD_DAM_ARML_B && id <= ANIM_STD_DAM_STOMACH_R);
}

unsigned KnifeLogs = 0;

// Tak pernah dibuang: destructor CPlayerPedData memadam m_Wanted + m_pClothes, yang dipinjam dari pemain sendiri
CPlayerPedData &borrowed_data()
{
    static CPlayerPedData *data = new CPlayerPedData;
    return *data;
}
}  // namespace

namespace mcsamp
{
namespace game
{
// Selepas ped dicipta dan setiap kali skin ditukar (CPed::SetModelIndex tulis semula kadar pusing)
void remote_player_rules(CPed *ped, bool npc)
{
    ped->m_nPedFlags.bAllowMedicsToReviveMe = false;
    ped->m_nPedFlags.bDoesntDropWeaponsWhenDead = true;  // CTaskSimpleDead: senjata pemain mati jadi pickup percuma
    // CEventDamage::ComputeDamageAnim: shotgun / Deagle ke dada jatuhkan ped biasa, tapi bukan pemain
    ped->m_nPedFlags.bUpperBodyDamageAnimsOnly = true;
    ped->m_nPedFlags.bNoCriticalHits = true;  // SA-MP PC: SET_CHAR_SUFFERS_CRITICAL_HITS 0
    ped->m_nPedFlags.bDrownsInWater = false;
    // SA-MP PC: SET_CHAR_PROOFS 0 0 1 0 0 (letupan) untuk semua pemain lain; bot server (ConnectNPC) kalis api juga
    ped->m_nPhysicalFlags.bIgnoresExplosions = true;
    ped->m_nPhysicalFlags.bNotDamagedByFlames = npc;
    ped->SetHeadingChangeRate(PlayerHeadingRate);
    ped->SetShootingAccuracy(PlayerAccuracy);
}

void remote_body_reset(uint16_t id)
{
    if (id >= Slots)
        return;
    remote_swim_reset(id);
    FightSteps[id] = FightStep();
    ToldHit[id] = NotHeard;
    LandsAlone[id] = LeftSince[id] = 0;
    remote_hurt_reset(id);
    remote_goggles_reset(id);
}

// Animasi yang kekal selepas tasknya tiada: badannya tersangkut dalam rupa tu sampai sesuatu yang lain bermula.
// - langkah dalam kuda-kuda tumbuk: GTA membuangnya untuk pemain sahaja (CTaskSimpleFight::MakeAbortable, SetPlayerMoveAnim)
// - bersandar di tingkap (drive-by) selepas tasknya diganti
// - naik dan turun kenderaan: tasknya dihentikan (dia sudah di tempat lain) tepat dalam frame GTA memulakan animasi seterusnya. Pemain
//   sendiri pun begitu, bila server memindahkannya semasa dia melompat keluar
void body_leftovers(int32_t player, CPed *ped)
{
    const bool me = player == LocalPed;
    const int id = me ? Slots : player;
    if (id > Slots || !ped || !ped->GetRwObject())
        return;
    CPedIntelligence *in = ped->GetPedIntelligence();
    bool at_car = ped->m_nPedFlags.bInVehicle;
    for (int slot = 0; slot < CTaskManager::TASK_PRIORITY_MAX && !at_car; ++slot)
        for (CTask *t = in->GetTaskManager()->GetTask(slot); t && !at_car; t = t->GetSubTask())
            at_car = t->GetTaskType() >= CTaskTypes::TASK_COMPLEX_ENTER_CAR_AS_PASSENGER && t->GetTaskType() <= CTaskTypes::TASK_SIMPLE_CAR_FALL_OUT;
    const bool fights = in->GetTaskFighting() != NULL, leans = in->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_GANG_DRIVEBY) != NULL;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    bool found = false;
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped->GetRwObject()); a; a = RpAnimBlendGetNextAssociation(a))
    {
        const bool step = a->GetAnimGrp() == ANIM_STD_PED && a->GetAnimId() >= ANIM_STD_MELEE_FWD && a->GetAnimId() <= ANIM_STD_MELEE_RIGHT && !fights && !me;
        const bool door = a->GetAnimGrp() >= ANIM_VEH_STD && a->GetAnimGrp() < ANIM_NUM_ASSOCGROUPS && !at_car;
        const bool window = a->GetAnimGrp() >= ANIM_GANG_DRIVEBY && a->GetAnimGrp() <= ANIM_QUAD_DRIVEBY && !leans;
        if ((!step && !door && !window) || a->GetBlendDelta() < 0.0f)
            continue;
        found = true;
        if (LeftSince[id] && now - LeftSince[id] > LeftLonger)
        {
            a->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            a->SetBlendDelta(-8.0f);
        }
    }
    LeftSince[id] = !found ? 0 : LeftSince[id] ? LeftSince[id] : now ? now : 1;
}

// Animasi terkena tembakan atau tumbukan. GTA memilihnya sendiri di telefon penembak dan di telefon mangsa: ikut tempat kena, kadang-kadang
// rawak, dan dengan peraturan lain untuk pemain. Yang disebut dalam paketnya ialah yang main di skrinnya, jadi yang itu dipakai
void remote_hit_animation(uint16_t id, CPed *ped, const OnFoot &d)
{
    if (id >= Slots)
        return;
    const HisAnimation his = his_animation(d);
    const int partial = his.partial, before = ToldHit[id];
    const bool names = remote_names_partial(id, his);
    CTask *simplest = partial < 0 && names ? ped->GetPedIntelligence()->GetTaskActiveSimplest() : NULL;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    if (!simplest || simplest->GetTaskType() != CTaskTypes::TASK_SIMPLE_LAND)
        LandsAlone[id] = 0;
    else if (!LandsAlone[id])
        LandsAlone[id] = now ? now : 1;
    else if (now - LandsAlone[id] > LandsLonger)
        stop_landing(ped);
    if ((landing(partial) || partial == ANIM_STD_JUMP_LAND) && !ped->m_nPedFlags.bInVehicle && follow_landing(ped, partial))
    {
        ToldHit[id] = partial;
        return;
    }
    const int told = ToldHit[id] = hit_animation(partial) || landing(partial) ? partial : NoHit;
    if (told == NoHit || before == NotHeard || ped->m_nPedFlags.bInVehicle || ped->m_nPedFlags.bFallenDown ||
        ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP))
        return;
    RpClump *clump = (RpClump *)ped->GetRwObject();
    CAnimBlendAssociation *ours = NULL;
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation(clump, ABA_FLAG_ISPARTIAL); a && !ours; a = RpAnimBlendGetNextAssociation(a, ABA_FLAG_ISPARTIAL))
        if (a->GetAnimGrp() == ANIM_STD_PED && hit_animation(a->GetAnimId()) && a->GetBlendDelta() >= 0.0f)
            ours = a;
    // terkena lagi: telefon ni sudah memilih animasi lain, dan dia sempat menyebut miliknya
    const bool again = ours && ours->GetCurrentTime() > HeTells;
    if ((ours && ours->GetAnimId() == told) || (told == before && !again))
        return;
    if (landing(told) && RpAnimBlendClumpGetAssociation(clump, (AnimationId)told))
        return;
    const float played = ours ? ours->GetCurrentTime() : 0.0f;
    CAnimBlendAssociation *shown = CAnimManager::BlendAnimation(clump, ANIM_STD_PED, (AnimationId)told, 16.0f);
    if (played < shown->GetTotalTime())
        shown->SetCurrentTime(played);
}

// CTaskSimplePlayerOnFoot::PlayerControlFighter: langkah dalam kuda-kuda berubah perlahan, macam kayu yang ditolak
void remote_fight_step(uint16_t id, float right, float back)
{
    if (id >= Slots)
        return;
    const float most = 0.07f * CTimer::GetTimeStep();
    FightStep &s = FightSteps[id];
    s.right += std::min(std::max(right - s.right, -most), most);
    s.back += std::min(std::max(back - s.back, -most), most);
}

// Sedang memanjat: GTA letak ped di tepi, jadi kedudukan sync ditunggu. GTA pemain: dia bergantung sampai butang lompat
// ditekan. false = tak memanjat, atau dibatalkan sebab dia tak panjat di skrin dia.
bool remote_climb(CPed *ped, uint16_t keys, float dist, float dz)
{
    CTaskSimpleClimb *climb = ped->GetPedIntelligence()->GetTaskClimb();
    if (!climb)
        return false;
    if (dist > ClimbLost || dz > ClimbLost || dz < ClimbFell)
    {
        climb->MakeAbortable(ped, CTask::ABORT_PRIORITY_URGENT, NULL);
        return false;
    }
    climb->*member_of(ForceClimbOf()) = (keys & KeyJump) != 0 || dz > 0.5f;
    return true;
}

// Pisau dari belakang: CTaskSimplePlayerOnFoot::ProcessPlayerWeapon dengan kita sebagai mangsa. SA-MP: game mangsa yang
// kira mati, jadi tanpa ni kita kebal. Kita sahaja: untuk pemain lain, game mereka sendiri yang buat.
bool remote_stealth_kill(uint16_t id, CPed *ped)
{
    CPlayerPed *me = FindPlayerPed(-1);
    CPedIntelligence *in = ped->GetPedIntelligence();
    const eWeaponType weapon = ped->GetWeapon()->m_eWeaponType;
    CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(weapon, WEAPONSKILL_STD);
    const AssocGroupId group = wi ? wi->GetStealthAnimGroup() : ANIM_STD_PED;
    if (!me || group == ANIM_STD_PED || in->GetTaskSecondaryAttack() || ped->GetMoveState() == PEDMOVE_SPRINT)
        return false;
    CAnimBlock *block = CAnimManager::GetAnimBlendAssoc(group)->GetAnimBlock();
    if (!block || !block->m_loaded || !in->TestForStealthKill(me, false))
        return false;
    CVector to = me->GetPosition() - ped->GetPosition();
    to.z = 0.0f;
    to.Normalise();
    if (DotProduct(to, ped->GetMatrix().GetForward()) < KnifeFacing)
        return false;
    in->AddTaskPrimary(new CTaskSimpleStealthKill(true, me, group), false);
    CPedDamageResponseCalculator damage(ped, 0.0f, weapon, PED_SPHERE_CHEST, false);
    CEventDamage event(ped, CTimer::GetTimeInMilliseconds(), weapon, PED_SPHERE_CHEST, 0, false,
                       me->m_nPedFlags.bInVehicle);
    if (event.AffectsPed(me))
    {
        damage.ComputeDamageResponse(me, event.GetDamageResponseData(), false);
        me->GetPedIntelligence()->AddEvent(event, false);
        ped->m_PedWeaponAudioEntity.AddAudioEvent(AUDIO_EVENT_WEAPON_STEALTH_KILL);
    }
    if (++KnifeLogs <= 20)
        mc_samp_log("remote player %u: knife kill from behind on me", (unsigned)id);
    return true;
}
}  // namespace game
}  // namespace mcsamp

extern "C" int mc_samp_as_player_begin(void *ped)
{
    if (!mc_samp_remote_ped(ped))
        return -1;
    CPed *p = (CPed *)ped;
    const CPlayerPed *me = FindPlayerPed(-1);
    if (p->IsPlayer() || p->GetPlayerData() || !me || !me->GetPlayerData())
        return -1;
    const int32_t id = mcsamp::game::remote_id_of(p);
    CPlayerPedData &d = borrowed_data();
    d.m_Wanted = me->GetPlayerData()->m_Wanted;
    d.m_pClothes = me->GetPlayerData()->m_pClothes;
    d.m_vecFightMovement = CVector2D(FightSteps[id].right, FightSteps[id].back);
    d.m_bAdrenaline = false;
    d.m_moveBlendRatio = mcsamp::game::remote_blend((uint16_t)id);
    mcsamp::game::remote_swim_data((uint16_t)id, d);
    d.m_waterHeight = p->GetPosition().z + 0.5f;
    p->*member_of(PlayerDataOf()) = &d;
    const int old = p->GetPedType();
    p->SetPedType(PEDTYPE_PLAYER2);
    return old;
}

extern "C" void mc_samp_as_player_end(void *ped, int old_type)
{
    CPed *p = (CPed *)ped;
    p->SetPedType(old_type);
    p->*member_of(PlayerDataOf()) = NULL;
    borrowed_data().m_Wanted = NULL;
    borrowed_data().m_pClothes = NULL;
}

// Syarat CTaskComplexInAirAndLand pemain: dia berlari semasa melompat, dan kayunya masih ditolak
extern "C" int mc_samp_remote_running(const void *ped)
{
    if (!mc_samp_remote_ped(ped))
        return 0;
    const uint16_t id = (uint16_t)mcsamp::game::remote_id_of((const CPed *)ped);
    const OnFoot *d = mcsamp::game::remote_sync(id);
    return d && (d->lr || d->ud) && mcsamp::game::remote_blend(id) > 1.5f ? 1 : 0;
}
