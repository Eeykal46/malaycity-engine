// C++, source/samp/game_mobile/body_animation_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Apa yang badannya sedang buat, dalam satu nama (medan animasi paket 207, bit asli). SA-MP PC menulis animasi terakhir yang GTA
// mulakan pada pemainnya: berenang, menyelam, jatuh, terkena, terbaring, bangun. Kita dulu menulis animasi utama sahaja, dan semua tu
// animasi separa (ABA_FLAG_ISPARTIAL), jadi pemain lain dan skrip server (GetPlayerAnimationIndex 1538 - 1544 = dia di dalam air)
// nampak dia terapung atau berdiri. Sekarang animasi separa yang menggerakkan seluruh badan disebut selagi ia main, kalau tidak
// animasi utamanya (jalan, lari, kuda-kuda ...).
// Bait delta pada nama asli tak dibaca sesiapa (PC menulis kelajuan campurannya: 2, 4, 8, 100, 232; client mobile lama: 4). Kita letak di
// situ apa yang paket tu tak ada tempat lain untuknya: di dalam air sudut badan (112 + darjah, antara 32 dan 192), selain tu
// 128 + 1 pintu kereta yang baru dipegangnya ditinggalkan terbuka + 2 terbakar + 4 memakai kaca mata malam, dengan jetpack
// 192 + tolakannya (0 - 5) + 8 terbakar + 16 kaca mata. Jadi penerima tahu nama tu dari client kita: animasi yang sedang main, bukan
// yang terakhir dimulakan.
#include "../core/anim_names.h"
#include "../core/game.h"
#include "../core/network.h"
#include "remote_gta.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Core/KeyGen.h"
#include "Code/Peds/Ped.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Task/TaskPlayer.h"

#include <cmath>
#include <cstring>
#include <initializer_list>

namespace
{
constexpr float Degrees = 57.29578f, Level = 112.0f, Steepest = 80.0f;  // SWIM_MAX_DIVE_ANGLE_DEG
constexpr int OursByte = 128, OpenDoorBit = 1, BurnsBit = 2, GogglesBit = 4, OursBits = 7;
constexpr int JetpackByte = 192, JetpackStates = 6, JetpackBurns = 8, JetpackGoggles = 16;
constexpr uint8_t SpecialJetpack = 2;

// animasi separa yang memegang seluruh badan, atau memberitahu keadaannya
// Tumbukan, tendangan, tetakan, tahan: bukan kuda-kudanya (itu animasi utama) dan bukan rasa terkena
enum class Blow
{
    None,
    Attack,
    Running  // sambil berlari: dia terus bergerak
};

Blow blow(int group, int id)
{
    if (group < ANIM_MELEE_UNARMED_1 || group > ANIM_MELEE_CHAINSAW)
        return Blow::None;
    return (id >= ANIM_MELEE_ATTACK_1 && id <= ANIM_MELEE_GROUND) || id == ANIM_MELEE_BLOCK ? Blow::Attack : id == ANIM_MELEE_RUNNING ? Blow::Running : Blow::None;
}

Blow blow_key(uint32 key)
{
    constexpr int Most = 120;
    static uint32 keys[Most];
    static Blow blows[Most];
    static int count = 0;
    if (!count)
        for (int group = ANIM_MELEE_UNARMED_1; group <= ANIM_MELEE_CHAINSAW; ++group)
        {
            const CAnimManager::AnimAssocDefinition &a = CAnimManager::ms_aAnimAssocDefinitions[group];
            for (int i = 0; i < a.numReqAnims && count < Most; ++i)
                if (blow(group, a.aAnimDesc[i].id) != Blow::None)
                {
                    keys[count] = CKeyGen::GetUppercaseKey(a.aReqAnims[i]);
                    blows[count++] = blow(group, a.aAnimDesc[i].id);
                }
        }
    for (int i = 0; i < count; ++i)
        if (keys[i] == key)
            return blows[i];
    return Blow::None;
}

bool tells(int group, int id)
{
    if (blow(group, id) != Blow::None)
        return true;
    if (group == ANIM_SWIM_PED || (group >= ANIM_VEH_STD && group <= ANIM_VEH_NEVADA))  // pintu kereta: dibuka, masuk, ditutup
        return true;
    return group == ANIM_STD_PED &&
           (id == ANIM_STD_IDLE_TIRED || (id >= ANIM_STD_KO_FRONT && id <= ANIM_STD_HIT_BEHIND) || id == ANIM_STD_BIKE_FALLOFF ||
            id == ANIM_STD_BIKE_FALLBACK || (id >= ANIM_STD_CRAWLOUT_LHS && id <= ANIM_STD_FALL_ONFRONT) ||
            (id >= ANIM_STD_CLIMB_GRAB && id <= ANIM_STD_CLIMB_VAULTFINISH) || (id >= ANIM_STD_DAM_ARML_B && id <= ANIM_STD_DAM_STOMACH_R));
}

int telling_id(uint32 key)
{
    constexpr int Most = 80;
    static uint32 keys[Most];
    static int16 ids[Most];
    static int count = 0;
    if (!count)
        for (const AssocGroupId group : {ANIM_STD_PED, ANIM_SWIM_PED})
        {
            const CAnimManager::AnimAssocDefinition &a = CAnimManager::ms_aAnimAssocDefinitions[group];
            for (int i = 0; i < a.numReqAnims && count < Most; ++i)
                if (tells(group, a.aAnimDesc[i].id))
                {
                    keys[count] = CKeyGen::GetUppercaseKey(a.aReqAnims[i]);
                    ids[count++] = (int16)a.aAnimDesc[i].id;
                }
        }
    for (int i = 0; i < count; ++i)
        if (keys[i] == key)
            return ids[i];
    return -1;
}
}  // namespace

namespace mcsamp
{
namespace game
{
// yang baru dimulakan berada di hadapan senarai
CAnimBlendAssociation *telling_animation(CPed *ped)
{
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation((RpClump *)ped->GetRwObject()); a; a = RpAnimBlendGetNextAssociation(a))
        if (a->IsFlagSet(ABA_FLAG_ISPARTIAL) && a->GetBlendDelta() >= 0.0f && tells(a->GetAnimGrp(), a->GetAnimId()) && a->GetAnimHierarchy())
            return a;
    return NULL;
}

// CVehicle::ProcessDrivingAnims menukar set animasi stereng pada 72 km/j dan melupakan set yang satu lagi: tangan pemandu kekal terpusing
void steering_arms(CPed *ped, const CVehicle *v)
{
    static const AnimationId slow[] = {ANIM_STD_CAR_DRIVE_LEFT_SLOW, ANIM_STD_CAR_DRIVE_RIGHT_SLOW, ANIM_STD_CAR_DRIVE_LEFT_PRO_SLOW, ANIM_STD_CAR_DRIVE_RIGHT_PRO_SLOW};
    static const AnimationId fast[] = {ANIM_STD_CAR_DRIVE_LEFT, ANIM_STD_CAR_DRIVE_RIGHT, ANIM_STD_CAR_DRIVE_LEFT_PRO, ANIM_STD_CAR_DRIVE_RIGHT_PRO};
    for (AnimationId id : v->m_vecMoveSpeed.Magnitude() > 0.4f ? slow : fast)
        if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), id))
            if (a->GetBlendAmount() > 0.0f && a->GetBlendDelta() == 0.0f)
                a->SetBlendDelta(-4.0f);
}

float extra_byte(CPed *ped)
{
    if (const CTaskSimpleSwim *swim = ped->GetPedIntelligence()->GetTaskSwim())
        return Level + std::round(std::fmin(std::fmax(swim->m_fDiveAngle * Degrees, -Steepest), Steepest));
    const int jetpack = jetpack_state(ped);
    const bool burns = ped->m_pFire != NULL, goggles = ped->m_pGogglesClump != NULL;
    if (jetpack >= 0)
        return (float)(JetpackByte + jetpack + (burns ? JetpackBurns : 0) + (goggles ? JetpackGoggles : 0));
    return (float)(OursByte + (own_door_left_open() ? OpenDoorBit : 0) + (burns ? BurnsBit : 0) + (goggles ? GogglesBit : 0));
}

HisAnimation his_animation(const OnFoot &d)
{
    static uint32 keys[AnimCount + 1];
    HisAnimation his;
    const uint16_t id = (uint16_t)(d.animation & 0xFFFF);
    if (d.animation == 0xFFFFFFFFu || !((d.animation >> 16) & AnimNativeFlag) || !id || id > AnimCount)
        return his;
    if (!keys[id])
        if (const char *name = strchr(AnimNames[id], ':'))
            keys[id] = CKeyGen::GetUppercaseKey(name + 1);
    static const uint32 tread = CKeyGen::GetUppercaseKey("swim_tread");
    his.key = keys[id];
    his.partial = telling_id(his.key);
    const Blow hits = his.partial < 0 ? blow_key(his.key) : Blow::None;
    his.attacks = hits == Blow::Attack;
    his.kicks = hits == Blow::Running;
    his.swims = his.key == tread || (his.partial >= ANIM_SWIM_BREAST && his.partial <= ANIM_SWIM_JUMP);
    his.extra = (uint8_t)((d.animation >> 16) & 0xFF);
    if (his.swims && his.extra >= Level - Steepest && his.extra <= Level + Steepest)
    {
        his.ours = true;
        his.angle = (his.extra - Level) / Degrees;
    }
    else if ((his.extra & ~OursBits) == OursByte)
    {
        his.ours = true;
        his.left_open = his.extra & OpenDoorBit;
        his.burns = his.extra & BurnsBit;
        his.goggles = his.extra & GogglesBit;
    }
    else if (d.special_action == SpecialJetpack && his.extra >= JetpackByte && his.extra < JetpackByte + 2 * JetpackGoggles && (his.extra & 7) < JetpackStates)
    {
        his.ours = true;
        his.jetpack = his.extra & 7;
        his.burns = his.extra & JetpackBurns;
        his.goggles = his.extra & JetpackGoggles;
    }
    return his;
}
}  // namespace game
}  // namespace mcsamp
