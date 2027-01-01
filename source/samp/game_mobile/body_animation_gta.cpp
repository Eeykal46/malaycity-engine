// C++, source/samp/game_mobile/body_animation_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Apa yang badannya sedang buat, dalam satu nama (medan animasi paket 207, bit asli). SA-MP PC menulis animasi terakhir yang GTA
// mulakan pada pemainnya: berenang, menyelam, jatuh, terkena, terbaring, bangun. Kita dulu menulis animasi utama sahaja, dan semua tu
// animasi separa (ABA_FLAG_ISPARTIAL), jadi pemain lain dan skrip server (GetPlayerAnimationIndex 1538 - 1544 = dia di dalam air)
// nampak dia terapung atau berdiri. Sekarang animasi separa yang menggerakkan seluruh badan disebut selagi ia main, kalau tidak
// animasi utamanya (jalan, lari, kuda-kuda ...).
// Bait delta pada nama asli tak dibaca sesiapa (PC menulis kelajuan campurannya: 2, 4, 8, 100, 232; client mobile lama: 4). Kita letak di
// situ apa yang paket tu tak ada tempat lain untuknya: di dalam air sudut badan (112 + darjah, antara 32 dan 192), dengan jetpack
// tolakannya (64 - 69), 71 = pintu kereta yang baru dipegangnya ditinggalkan terbuka, selain tu 70. Jadi penerima tahu nama tu dari client kita: animasi yang sedang main, bukan yang terakhir dimulakan.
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
#include "Code/Peds/PedIntelligence.h"
#include "Code/Task/TaskPlayer.h"

#include <cmath>
#include <cstring>
#include <initializer_list>

namespace
{
constexpr float Degrees = 57.29578f, Level = 112.0f, Steepest = 80.0f;  // SWIM_MAX_DIVE_ANGLE_DEG
constexpr int JetpackByte = 64, JetpackStates = 6, OursByte = JetpackByte + JetpackStates, OpenDoorByte = OursByte + 1;
constexpr uint8_t SpecialJetpack = 2;

// animasi separa yang memegang seluruh badan, atau memberitahu keadaannya
bool tells(int group, int id)
{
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

float extra_byte(CPed *ped)
{
    if (const CTaskSimpleSwim *swim = ped->GetPedIntelligence()->GetTaskSwim())
        return Level + std::round(std::fmin(std::fmax(swim->m_fDiveAngle * Degrees, -Steepest), Steepest));
    const int jetpack = jetpack_state(ped);
    return (float)(jetpack >= 0 ? JetpackByte + jetpack : own_door_left_open() ? OpenDoorByte : OursByte);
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
    his.swims = his.key == tread || (his.partial >= ANIM_SWIM_BREAST && his.partial <= ANIM_SWIM_JUMP);
    his.extra = (uint8_t)((d.animation >> 16) & 0xFF);
    if (his.swims && his.extra >= Level - Steepest && his.extra <= Level + Steepest)
    {
        his.ours = true;
        his.angle = (his.extra - Level) / Degrees;
    }
    else if (his.extra == OursByte || his.extra == OpenDoorByte)
    {
        his.ours = true;
        his.left_open = his.extra == OpenDoorByte;
    }
    else if (d.special_action == SpecialJetpack && his.extra >= JetpackByte && his.extra < JetpackByte + JetpackStates)
    {
        his.ours = true;
        his.jetpack = his.extra - JetpackByte;
    }
    return his;
}
}  // namespace game
}  // namespace mcsamp
