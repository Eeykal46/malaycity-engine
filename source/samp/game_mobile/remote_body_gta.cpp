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
int ToldHit[Slots];  // animasi terkena dalam paket terakhirnya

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
}

// Animasi terkena tembakan atau tumbukan. GTA memilihnya sendiri di telefon penembak dan di telefon mangsa: ikut tempat kena, kadang-kadang
// rawak, dan dengan peraturan lain untuk pemain. Yang disebut dalam paketnya ialah yang main di skrinnya, jadi yang itu dipakai
void remote_hit_animation(uint16_t id, CPed *ped, const OnFoot &d)
{
    if (id >= Slots)
        return;
    const int partial = his_animation(d).partial, before = ToldHit[id];
    const int told = ToldHit[id] = hit_animation(partial) ? partial : NoHit;
    if (told == NoHit || told == before || before == NotHeard || ped->m_nPedFlags.bInVehicle || ped->m_nPedFlags.bFallenDown ||
        ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_COMPLEX_FALL_AND_GET_UP))
        return;
    RpClump *clump = (RpClump *)ped->GetRwObject();
    CAnimBlendAssociation *ours = NULL;
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation(clump, ABA_FLAG_ISPARTIAL); a && !ours; a = RpAnimBlendGetNextAssociation(a, ABA_FLAG_ISPARTIAL))
        if (a->GetAnimGrp() == ANIM_STD_PED && hit_animation(a->GetAnimId()) && a->GetBlendDelta() >= 0.0f)
            ours = a;
    if (ours && ours->GetAnimId() == told)
        return;
    const float played = ours ? ours->GetCurrentTime() : 0.0f;
    CAnimBlendAssociation *his = CAnimManager::BlendAnimation(clump, ANIM_STD_PED, (AnimationId)told, 16.0f);
    if (played < his->GetTotalTime())
        his->SetCurrentTime(played);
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
