// C++, source/samp/game_mobile/remote_legs_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Kaki pemain lain sama dengan di telefonnya sendiri (1 Jan 2027, video dia: jalan perlahan, sederhana, laju dan pecut).
// Ped biasa GTA ada tiga gaya sahaja (CPed::SetMoveAnim: jalan, lari atau pecut, bertukar perlahan). Pemain GTA (CPlayerPed::
// SetRealMoveAnim) mencampur jalan dan lari ikut berapa jauh kayu bedik ditolak, ada langkah mula, menggelongsor bila berhenti dari
// pecut, mempercepat animasi pecut ikut ketukan butang, dan tercungap-cungap bila tenaganya habis. Kayu bedik dan kekunci dia ada dalam
// paket 207, jadi peraturan yang sama dijalankan di sini untuk ped dia.
// Paket tu juga membawa nama animasi yang sedang main di skrinnya (body_animation_gta.cpp). Itulah kebenarannya bila kekunci sahaja
// tak cukup: kayu ditolak tetapi dia dibekukan server, pecut ditekan tetapi dia tak boleh pecut lagi. SA-MP PC menyebut animasi yang
// terakhir dimulakan, dan semasa pecut GTA memulakan semula "lari" di bawahnya: untuk mereka lajunya yang menjawab.
#include "../core/game.h"
#include "../core/network.h"
#include "mc_doors.h"
#include "private_member.h"
#include "remote_gta.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimBlendHierarchy.h"
#include "Code/Animation/AnimBlendSequence.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Core/KeyGen.h"
#include "Code/Core/Stats.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/ModelInfo/WeaponModelInfo.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/RwStuff/VisibilityPlugins.h"
#include "Code/Task/TaskGoTo.h"
#include "Code/Task/TaskSecondary.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace
{
using mcsamp::OnFoot;

constexpr int Slots = 1004;  // MAX_PLAYERS 0.3.7
constexpr uint16_t KeySprint = 8, KeyAim = 128, KeyWalk = 1024;
constexpr float Moves = 0.5f, Runs = 2.2f, Sprints = 5.2f;  // m/s
constexpr float Change = 0.07f;          // PlayerControlZelda: m_moveBlendRatio paling banyak berubah setiap 20 ms
constexpr uint32 SprintShows = 1200;     // ms: dari berdiri sampai animasi pecut jadi yang utama
constexpr float FastestSprint = 1.3f;    // CPlayerPed::GetButtonSprintResults, ketukan paling laju
constexpr uint8_t SpecialEnterVehicle = 3, SpecialHandsUp = 10;
constexpr float Exhausted = -150.0f;     // CPlayerPed::HandleSprintEnergy

struct DuckMoveOf
{
    typedef CVector2D CTaskSimpleDuck::*type;
    friend type member_of(DuckMoveOf);
};
template struct Grant<DuckMoveOf, &CTaskSimpleDuck::m_vecMoveCommand>;

struct Legs
{
    uint32 frame = 0;       // frame terakhir kakinya dikawal di sini (remote_legs)
    uint32 task_frame = 0;  // ... oleh task GTA yang menyuruhnya berjalan (ke pintu kenderaan)
    float blend = 0.0f;     // m_moveBlendRatio pemain GTA: 0 berdiri, 1 jalan, 2 lari, di antaranya campuran
    float crouch = 0.0f;    // sama, semasa duduk
    float pace = 1.0f;      // kelajuan animasi pecut
    float energy = 0.0f;    // m_fSprintEnergy
    uint32 sprint_ms = 0;   // KEY_SPRINT ditekan sejak bila, 0 = tidak
    bool tired = false;     // dia menekan pecut, tetapi di skrinnya dia berlari sahaja
    bool panting = false;   // tercungap-cungap semasa berdiri
    uint32 runs_ms = 0;     // telefonnya menyebut kaki yang berlari, sejak bila (0 = tidak): dia tak menggelongsor berhenti
};
Legs All[Slots];

uint32 key_of(AssocGroupId group, AnimationId id)
{
    CAnimBlendStaticAssociation *a = CAnimManager::GetAnimAssociation(group, id);
    return a && a->GetAnimHierarchy() ? a->GetAnimHashKey() : 0;
}

bool has_sprint(AssocGroupId group)
{
    return key_of(group, ANIM_STD_RUN) != key_of(group, ANIM_STD_RUNFAST);
}

// nama animasi kakinya: 0 = tak tahu, termasuk bila animasi separa (terkena, mendarat) yang disebut
struct Told
{
    uint32 key;
    bool any, ours;  // client dia menyebut animasi; client kita
    int partial;
};
Told told(const OnFoot &d)
{
    const mcsamp::game::HisAnimation his = mcsamp::game::his_animation(d);
    return {his.partial < 0 ? his.key : 0, his.key != 0, his.ours, his.partial};
}

bool steps(uint32 his, AssocGroupId group)
{
    for (const AnimationId id : {ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_STARTWALK})
        if (his == key_of(group, id))
            return true;
    return his == key_of(ANIM_STD_PED, ANIM_STD_RUNSTOP1) || his == key_of(ANIM_STD_PED, ANIM_STD_RUNSTOP2);
}

// kuda-kuda tumbuk mana-mana senjata: nama dari jadual GTA, sebab blok animasinya mungkin belum dimuat di sini
bool stance(uint32 his)
{
    static uint32 keys[ANIM_MELEE_CHAINSAW - ANIM_MELEE_UNARMED_1 + 1];
    for (int i = 0; i <= ANIM_MELEE_CHAINSAW - ANIM_MELEE_UNARMED_1; ++i)
    {
        const CAnimManager::AnimAssocDefinition &a = CAnimManager::ms_aAnimAssocDefinitions[ANIM_MELEE_UNARMED_1 + i];
        for (int k = 0; !keys[i] && k < a.numReqAnims; ++k)
            if (a.aAnimDesc[k].id == ANIM_MELEE_IDLE)
                keys[i] = CKeyGen::GetUppercaseKey(a.aReqAnims[k]);
        if (his == keys[i])
            return true;
    }
    return false;
}

// cara CPed::GetWalkAnimSpeed
float root_speed(CAnimBlendHierarchy *h)
{
    if (!h || h->GetNumSequences() < 1 || h->GetTotalTime() <= 0.0f)
        return 0.0f;
    CAnimManager::UncompressAnimation(h);
    CAnimBlendSequence *root = h->GetAnimSequence(0);
    const int n = root->GetNumKeyFrames();
    if (n < 2 || !root->IsFlagSet(ABS_FLAG_HASTRANSLATION))
        return 0.0f;
    return (root->GetKeyFrame(n - 1).m_vecTranslation.y - root->GetKeyFrame(0).m_vecTranslation.y) / h->GetTotalTime();
}

float style_speed(AssocGroupId group, AnimationId id)
{
    CAnimBlendStaticAssociation *a = CAnimManager::GetAnimAssociation(group, id);
    return a ? root_speed(a->GetAnimHierarchy()) : 0.0f;
}

// Berapa jauh kayunya ditolak (panjang / 60: 1 = jalan, 2 = lari), 0 = dia berdiri. legs = kaki ped ni sekarang
float push_of(const OnFoot &d, float speed, const Told &his, AssocGroupId group, float legs)
{
    // Bukan kayunya yang menggerakkannya: task GTA membawanya ke pintu kenderaan, atau dia diangkat tangannya oleh server semasa berjalan
    // (GTA membekukan kakinya dalam campuran yang terakhir, dan dia terus bergerak)
    const bool led = d.special_action == SpecialEnterVehicle && !d.lr && !d.ud && his.key && steps(his.key, group);
    if (speed >= Moves && (led || d.special_action == SpecialHandsUp))
    {
        const float walk = style_speed(group, ANIM_STD_WALK), run = style_speed(group, ANIM_STD_RUN);
        return run > walk ? 1.0f + std::min(std::max((speed - walk) / (run - walk), 0.0f), 1.0f) : speed > Runs ? 2.0f : 1.0f;
    }
    float push = std::hypot((float)(int16_t)d.lr, (float)(int16_t)d.ud) / 60.0f;
    if ((d.keys & KeyWalk) && speed < Runs)
        push = std::min(push, 1.0f);
    if (speed < Moves)  // ditolak tetapi dia tak bergerak: berlari ke dinding, atau dibekukan server (kekunci tetap dihantar)
    {
        // mendarat, memanjat: animasi separa di atas kaki yang kekal macam sebelum dia melompat
        const bool holds = his.partial >= ANIM_STD_JUMP_LAUNCH && his.partial <= ANIM_STD_CLIMB_VAULTFINISH && push > 0.0f;
        return holds ? legs : his.key && steps(his.key, group) ? push : 0.0f;
    }
    if (push <= 0.0f && !his.any)
        push = speed > Runs ? 2.0f : 1.0f;  // bot dan client yang tak menghantar kayu: lajunya sahaja yang ada
    return push;
}

bool heavy(CPed *ped)
{
    const CWeaponInfo *wi = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType, WEAPONSKILL_STD);
    return wi && (wi->m_nFlags & WEAPONINFO_HEAVY);
}

// CTaskSimplePlayerOnFoot: selagi telefon di tangan (juga semasa menyimpannya) butang pecut tak dibaca
bool holds_phone(CPed *ped)
{
    return ped->GetPedIntelligence()->FindTaskPrimaryByType(CTaskTypes::TASK_COMPLEX_USE_MOBILE_PHONE) != NULL;
}

bool sprints(Legs &l, CPed *ped, const OnFoot &d, float push, float speed, const Told &his, uint32 now)
{
    const AssocGroupId group = ped->m_motionAnimGroup;
    // tangan diangkat oleh server semasa berlari: kayunya dan butang pecutnya tak dibaca lagi, kakinya kekal
    const bool held = d.special_action == SpecialHandsUp;
    const bool pressed = held ? speed > 0.5f * (style_speed(group, ANIM_STD_RUN) + style_speed(group, ANIM_STD_RUNFAST)) : (d.keys & KeySprint) || (!his.any && speed > Sprints);
    if (!pressed || push <= 0.0f || !has_sprint(group) || heavy(ped) || holds_phone(ped))
    {
        l.sprint_ms = 0;
        l.tired = false;
        return false;
    }
    if (!l.sprint_ms)
        l.sprint_ms = now ? now : 1;
    if (!his.any || his.key == key_of(group, ANIM_STD_RUNFAST))
        l.tired = false;
    else if (now - l.sprint_ms > SprintShows)
    {
        if (!his.ours)
            l.tired = speed < 0.5f * (style_speed(group, ANIM_STD_RUN) + style_speed(group, ANIM_STD_RUNFAST));
        else if (his.key && (his.key == key_of(group, ANIM_STD_RUN) || his.key == key_of(group, ANIM_STD_WALK)))
            l.tired = true;
    }
    return !l.tired;
}

// Dia melepaskan kayu sekejap (untuk menekan butang naik kereta) dan terus berlari: di sini dia sudah mula menggelongsor berhenti
void note_run(Legs &l, const Told &his, AssocGroupId group, float speed, uint32 now)
{
    const bool runs = his.ours && speed > Runs && his.key && steps(his.key, group) && his.key != key_of(ANIM_STD_PED, ANIM_STD_RUNSTOP1) && his.key != key_of(ANIM_STD_PED, ANIM_STD_RUNSTOP2);
    l.runs_ms = !runs ? 0 : l.runs_ms ? l.runs_ms : now ? now : 1;
}

void still(CAnimBlendAssociation *a, float amount)
{
    a->SetBlendAmount(amount);
    a->SetBlendDelta(0.0f);
}

// animasi seluruh badan lain (bukan berdiri) sedang mengambil alih
bool other_body(RpClump *clump, CAnimBlendAssociation *idle)
{
    for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation(clump); a; a = RpAnimBlendGetNextAssociation(a))
        if (a != idle && !a->IsFlagSet(ABA_FLAG_ISPARTIAL) && a->GetBlendAmount() > 0.0f && a->GetBlendDelta() >= 0.0f)
            return true;
    return false;
}

// berdiri: tercungap-cungap bila tenaga pecutnya habis
void stand(CPed *ped, const Legs &l, CAnimBlendAssociation *idle)
{
    RpClump *clump = (RpClump *)ped->GetRwObject();
    CPedIntelligence *in = ped->GetPedIntelligence();
    if (!idle || (idle->GetBlendDelta() < 0.0f && !other_body(clump, idle)))
        CAnimManager::BlendAnimation(clump, ped->m_motionAnimGroup, ANIM_STD_IDLE, 4.0f);
    CAnimBlendAssociation *tired = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_IDLE_TIRED);
    if (l.panting && !in->GetTaskFighting() && !in->GetTaskUseGun() && !in->GetTaskThrow() && !ped->m_nPedFlags.bIsDucking &&
        !CWorld::TestSphereAgainstWorld(ped->GetPosition(), 0.5f, NULL, true, false, false, false, false, false))
    {
        if (!tired)
            CAnimManager::BlendAnimation(clump, ANIM_STD_PED, ANIM_STD_IDLE_TIRED, 4.0f)->SetFlag(ABA_FLAG_ISPLAYING);
    }
    else if (tired && tired->GetBlendAmount() > 0.0f && tired->GetBlendDelta() >= 0.0f)
    {
        tired->ClearFlag(ABA_FLAG_ISPLAYING);
        tired->SetBlendDelta(-2.0f);
    }
}

// CPlayerPed::SetRealMoveAnim. Keadaan gerak GTA ditulis sekali supaya CPed::SetMoveAnim tak memulakan semula apa-apa bila kawalan
// kembali kepadanya. started = dia sudah melepasi langkah mula
void step(CPed *ped, Legs &l, bool sprint, bool started = false)
{
    RpClump *clump = (RpClump *)ped->GetRwObject();
    const AssocGroupId group = ped->m_motionAnimGroup;
    const auto find = [clump](AnimationId id) { return RpAnimBlendClumpGetAssociation(clump, id); };
    CAnimBlendAssociation *walk = find(ANIM_STD_WALK), *run = find(ANIM_STD_RUN), *fast = find(ANIM_STD_RUNFAST);
    CAnimBlendAssociation *start = find(ANIM_STD_STARTWALK), *idle = find(ANIM_STD_IDLE), *stop = find(ANIM_STD_RUNSTOP1);
    if (!stop)
        stop = find(ANIM_STD_RUNSTOP2);
    const auto done = [ped](eMoveState state) {
        ped->SetMoveState(state);
        ped->m_eMoveStateAnim = state;
    };

    constexpr uint32 RunsOn = 120;  // ms: paketnya menyebut lariannya sesaat lagi selepas dia mula berhenti
    if (stop && stop->GetBlendDelta() >= 0.0f && l.runs_ms && CTimer::GetTimeInMilliseconds() - l.runs_ms > RunsOn && l.blend > 1.0f)
    {
        delete stop;
        stop = NULL;
        for (CAnimBlendAssociation *a : {walk, run})
            if (a)
                a->SetFlag(ABA_FLAG_ISPLAYING);
    }
    if (stop && stop->GetBlendDelta() >= 0.0f)
    {
        if (stop->IsFlagSet(ABA_FLAG_ISPLAYING))
            return done(PEDMOVE_RUN);  // menggelongsor berhenti: habis dulu
        stop->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
        stop->SetBlendAmount(1.0f);
        stop->SetBlendDelta(-8.0f);
        if (!idle)
            idle = CAnimManager::BlendAnimation(clump, group, ANIM_STD_IDLE, 8.0f);
        idle->SetBlendAmount(0.0f);
        idle->SetBlendDelta(8.0f);
        return done(PEDMOVE_STILL);
    }
    if (l.blend <= 0.0f && !fast)
    {
        stand(ped, l, idle);
        return done(PEDMOVE_STILL);
    }

    eMoveState state = sprint ? PEDMOVE_SPRINT : PEDMOVE_STILL;
    if (idle)
    {
        if (!start && !started)
            start = CAnimManager::AddAnimation(clump, group, ANIM_STD_STARTWALK);
        if (start)
            still(start, 1.0f);
        if (walk)
            walk->SetCurrentTime(0.0f);
        if (run)
            run->SetCurrentTime(0.0f);
        delete idle;
        if (CAnimBlendAssociation *tired = find(ANIM_STD_IDLE_TIRED))
            tired->SetBlendDelta(-4.0f);
        delete fast;
        fast = NULL;
        state = PEDMOVE_WALK;
    }
    delete stop;
    delete find(ANIM_STD_TURN_L);
    delete find(ANIM_STD_TURN_R);
    if (!walk)
    {
        walk = CAnimManager::AddAnimation(clump, group, ANIM_STD_WALK);
        walk->SetBlendAmount(0.0f);
    }
    if (!run)
    {
        run = CAnimManager::AddAnimation(clump, group, ANIM_STD_RUN);
        run->SetBlendAmount(0.0f);
    }
    if (start && (!start->IsFlagSet(ABA_FLAG_ISPLAYING) || start->GetCurrentTime() + start->GetTimeStep() >= start->GetTotalTime()))
    {
        delete start;
        start = NULL;
        walk->SetFlag(ABA_FLAG_ISPLAYING);
        run->SetFlag(ABA_FLAG_ISPLAYING);
    }
    if (state == PEDMOVE_SPRINT && start)
        state = PEDMOVE_STILL;

    if (fast && (state != PEDMOVE_SPRINT || l.blend < 0.4f))
    {
        if (fast->GetBlendAmount() == 0.0f)
        {
            fast->SetBlendDelta(-1000.0f);
            fast->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
        }
        else if (fast->GetBlendDelta() < 0.0f && fast->GetBlendAmount() < 0.8f)
        {
            if (l.blend < 1.0f)
            {
                fast->SetBlendDelta(-8.0f);
                run->SetBlendDelta(8.0f);
            }
        }
        else if (l.blend < 0.4f)
        {
            const bool left = fast->GetCurrentTime() / fast->GetTotalTime() < 0.5f;
            CAnimManager::AddAnimation(clump, ANIM_STD_PED, left ? ANIM_STD_RUNSTOP1 : ANIM_STD_RUNSTOP2)->SetBlendAmount(1.0f);
            fast->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            fast->SetBlendDelta(-1000.0f);
            walk->ClearFlag(ABA_FLAG_ISPLAYING);
            run->ClearFlag(ABA_FLAG_ISPLAYING);
            still(walk, 0.0f);
            still(run, 0.0f);
        }
        else if (fast->GetBlendDelta() >= 0.0f)
        {
            fast->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            fast->SetBlendDelta(-1.0f);
            run->SetBlendDelta(1.0f);
        }
        state = l.blend > 1.0f ? PEDMOVE_RUN : PEDMOVE_WALK;
    }
    else if (start)
    {
        walk->ClearFlag(ABA_FLAG_ISPLAYING);
        run->ClearFlag(ABA_FLAG_ISPLAYING);
        walk->SetBlendAmount(0.0f);
        run->SetBlendAmount(0.0f);
    }
    else if (state == PEDMOVE_SPRINT)
    {
        if (!fast)
        {
            if (run->GetBlendAmount() < 1.0f)
            {
                if (walk->GetBlendAmount() == 0.0f && run->GetBlendAmount() == 0.0f)
                    walk->SetBlendAmount(1.0f);
                if (run->GetBlendDelta() <= 0.0f)
                    run = CAnimManager::BlendAnimation(clump, group, ANIM_STD_RUN, 4.0f);
                l.blend = 1.0f + run->GetBlendDelta();
            }
            else
                fast = CAnimManager::BlendAnimation(clump, group, ANIM_STD_RUNFAST, 2.0f);
        }
        else if (fast->GetBlendDelta() < 0.0f)
        {
            fast->SetBlendDelta(2.0f);
            run->SetBlendDelta(-2.0f);
        }
    }
    else
    {
        const float part = std::min(std::max(l.blend - 1.0f, 0.0f), 1.0f);
        still(walk, 1.0f - part);
        still(run, part);
        state = part > 0.0f ? PEDMOVE_RUN : PEDMOVE_WALK;
    }
    if (CAnimBlendAssociation *a = find(ANIM_STD_RUNFAST))
        a->SetSpeed(l.pace);
    done(state);
}

// ketukan butang pecut mempercepat animasinya (dan dia): lajunya dibanding dengan laju animasi tu sendiri
void sprint_pace(CPed *ped, Legs &l, float speed)
{
    CAnimBlendAssociation *fast = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), ANIM_STD_RUNFAST);
    if (!fast || fast->GetBlendAmount() < 0.9f || fast->GetBlendDelta() < 0.0f)
    {
        l.pace = 1.0f;
        return;
    }
    const float own = mcsamp::game::ground_speed(fast);
    const float want = own > 1.0f ? std::min(std::max(speed / own, 1.0f), FastestSprint) : 1.0f;
    l.pace += (want - l.pace) * std::min(0.1f * CTimer::GetTimeStep(), 1.0f);
}

float towards(float from, float to)
{
    const float most = Change * CTimer::GetTimeStep();
    return from + std::min(std::max(to - from, -most), most);
}

// CPlayerPed::ReApplyMoveAnims
void restyle(CPed *ped)
{
    RpClump *clump = (RpClump *)ped->GetRwObject();
    for (const AnimationId id : {ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_IDLE, ANIM_STD_STARTWALK})
        if (CAnimBlendAssociation *old = RpAnimBlendClumpGetAssociation(clump, id))
            if (old->GetAnimHashKey() != key_of(ped->m_motionAnimGroup, id))
            {
                CAnimBlendAssociation *a = CAnimManager::AddAnimation(clump, ped->m_motionAnimGroup, id);
                a->SetBlendDelta(old->GetBlendDelta());
                a->SetBlendAmount(old->GetBlendAmount());
                old->SetBlendDelta(-1000.0f);
                old->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
            }
}

// gaya jalan CJ (UsePlayerPedAnims) ikut senjata yang nampak di tangan, CPlayerPed::ProcessAnimGroups
AssocGroupId armed_style(const CPed *ped)
{
    CClumpModelInfo *mi = ped->m_pWeaponClump ? CVisibilityPlugins::GetClumpModelInfo(ped->m_pWeaponClump) : NULL;
    switch (mi && mi->GetModelType() == MI_TYPE_WEAPON ? ((CWeaponModelInfo *)mi)->GetWeaponInfo() : WEAPONTYPE_UNARMED)
    {
    case WEAPONTYPE_ROCKETLAUNCHER:
    case WEAPONTYPE_ROCKETLAUNCHER_HS:
        return ANIM_PLAYER_ROCKET_PED;
    case WEAPONTYPE_BASEBALLBAT:
    case WEAPONTYPE_SHOVEL:
    case WEAPONTYPE_POOL_CUE:
        return ANIM_PLAYER_BBBAT_PED;
    case WEAPONTYPE_SHOTGUN:
    case WEAPONTYPE_SPAS12_SHOTGUN:
    case WEAPONTYPE_AK47:
    case WEAPONTYPE_M4:
    case WEAPONTYPE_COUNTRYRIFLE:
    case WEAPONTYPE_SNIPERRIFLE:
        return ANIM_PLAYER_2ARMED_PED;
    case WEAPONTYPE_CHAINSAW:
    case WEAPONTYPE_FLAMETHROWER:
    case WEAPONTYPE_MINIGUN:
        return ANIM_PLAYER_CHAINSAW_PED;
    default:
        return ANIM_PLAYER_PED;
    }
}
}  // namespace

namespace mcsamp
{
namespace game
{
void remote_legs_reset(uint16_t id)
{
    if (id < Slots)
        All[id] = Legs();
}

void remote_style(CPed *ped)
{
    CBaseModelInfo *mi = CModelInfo::GetModelInfo(ped->GetModelIndex());
    const AssocGroupId style = ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK) ? ANIM_PLAYER_JETPACK_PED
                               : settings().cj_walk ? armed_style(ped)
                               : mi && mi->GetModelType() == MI_TYPE_PED ? ((CPedModelInfo *)mi)->GetMotionAnimGroup()
                                                                        : ped->m_motionAnimGroup;
    if (style == ped->m_motionAnimGroup)
        return;
    ped->m_motionAnimGroup = style;
    if (ped->GetRwObject())
        restyle(ped);
}

Doing remote_doing(const OnFoot &d, const CPed *ped)
{
    const HisAnimation his = his_animation(d);
    if (his.kicks)
        return std::hypot(d.vx, d.vy) * 50.0f > Moves ? Doing::Steps : Doing::Other;
    return !his.key ? Doing::Unknown : steps(his.key, ped->m_motionAnimGroup) ? Doing::Steps : his.attacks || stance(his.key) ? Doing::Fights : Doing::Other;
}

float ground_speed(CAnimBlendAssociation *a)
{
    return root_speed(a->GetAnimHierarchy());
}

// Setiap frame selagi dia sendiri yang mengawal kakinya (bukan animasi server, lompat, bidik ...). true = kakinya melangkah
bool remote_legs(uint16_t id, CPed *ped, const OnFoot &d, float speed)
{
    if (id >= Slots || !ped->GetRwObject())
        return false;
    Legs &l = All[id];
    const uint32 now = CTimer::GetTimeInMilliseconds();
    const Told his = told(d);
    const float push = push_of(d, speed, his, ped->m_motionAnimGroup, l.blend);
    const bool again = CTimer::m_FrameCounter - l.frame > 2;
    if (!l.frame)
        l.energy = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_SPRINT_ENERGY);  // stat semua pemain ditahan sama (hold_stats)
    l.frame = CTimer::m_FrameCounter;
    l.crouch = 0.0f;
    // baru mendarat, baru habis membidik: dia sudah berlari. Kaki yang masih berdiri sedangkan dia sudah laju (bot, paket yang hilang)
    // tak memulakan langkah dulu: dia akan tertinggal lebih semeter
    const bool started = speed > Runs && (l.blend < 0.5f || again);
    l.blend = push <= 0.0f ? 0.0f : (again && speed > Moves) || started ? push : towards(l.blend, push);
    const bool sprint = sprints(l, ped, d, push, speed, his, now);
    note_run(l, his, ped->m_motionAnimGroup, speed, now);
    sprint_pace(ped, l, speed);
    step(ped, l, sprint, started);
    const eMoveState state = ped->GetMoveState();
    const float most = CStats::GetFatAndMuscleModifier(STAT_MODIFIER_SPRINT_ENERGY);
    if (state == PEDMOVE_SPRINT)
        l.energy = std::max(l.energy - CTimer::GetTimeStep(), Exhausted);
    else
        l.energy = std::min(l.energy + CTimer::GetTimeStep() * (state == PEDMOVE_RUN ? 0.15f : 0.5f), most);
    if (l.tired)
        l.energy = std::min(l.energy, 0.0f);
    l.panting = his.ours ? his.partial == ANIM_STD_IDLE_TIRED : l.energy < 0.0f;
    ped->m_ik.SetFlag(PEDIK_SLOPE_PITCH);
    return push > 0.0f;
}

float remote_blend(uint16_t id)
{
    return id < Slots ? All[id].blend : 0.0f;
}

// CTaskSimpleLand::ProcessPed pemain: animasi mendarat dua kali laju kalau dia pecut terus, dan ikut stat badan
void remote_landing(CPed *ped, uint16_t keys)
{
    const bool on = ped->GetMoveState() == PEDMOVE_SPRINT && (keys & KeySprint);
    for (const AnimationId id : {ANIM_STD_JUMP_LAND, ANIM_STD_FALL_LAND, ANIM_STD_FALL_COLLAPSE})
        if (CAnimBlendAssociation *a = ped->GetRwObject() ? RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), id) : NULL)
            if (a->GetCurrentTime() < 0.05f)
                a->SetSpeed((on ? 2.0f : 1.0f) * CStats::GetFatAndMuscleModifier(STAT_MODIFIER_JUMP_SPEED));
}

// Duduk (cangkung): CTaskSimplePlayerOnFoot::PlayerControlDucked. Laju animasinya ikut kayu. Bidik atau pecut: kayu ikut badannya, jadi dia
// berguling ke sisi dan merangkak ke belakang; selain tu dia menghadap ke arah kayu dan merangkak ke hadapan
bool remote_crouch(uint16_t id, CPed *ped, const OnFoot &d)
{
    CTaskSimpleDuck *duck = id < Slots ? ped->GetPedIntelligence()->GetTaskDuck(true) : NULL;
    if (!duck)
        return false;
    // Langkah terakhirnya sebelum duduk: GTA memadam kaki sekali sahaja, bila task duduk bermula, dan selepas tu tiada siapa lagi
    RpClump *clump = (RpClump *)ped->GetRwObject();
    const CAnimBlendAssociation *crouched = RpAnimBlendClumpGetAssociation(clump, ANIM_STD_WEAPON_CROUCH);
    if (crouched && crouched->GetBlendDelta() >= 0.0f)
        for (CAnimBlendAssociation *a = RpAnimBlendClumpGetFirstAssociation(clump); a; a = RpAnimBlendGetNextAssociation(a))
            if (a->GetAnimId() <= ANIM_STD_RUNSTOP2 && !a->IsFlagSet(ABA_FLAG_ISPARTIAL) && a->GetBlendDelta() >= 0.0f)
            {
                a->SetFlag(ABA_FLAG_ISBLENDAUTOREMOVE);
                a->SetBlendDelta(-8.0f);
            }
    Legs &l = All[id];
    const float x = (float)(int16_t)d.lr / 128.0f, y = (float)(int16_t)d.ud / 128.0f, push = std::min(std::hypot(x, y), 1.0f);
    const bool melee = ped->GetWeapon()->m_eWeaponType < WEAPONTYPE_PISTOL;
    const bool by_body = (d.keys & (KeyAim | KeySprint)) && !melee;
    const bool side = by_body && std::fabs(y) < 0.1f && std::fabs(x) > 0.9f;
    l.crouch = side ? 0.0f : towards(l.crouch, by_body ? -y : push);
    l.blend = 0.0f;
    CVector2D &move = duck->*member_of(DuckMoveOf());
    if (side)  // ditahan = berguling lagi sebaik sahaja yang ini habis
        duck->ControlDuckMove(CVector2D(x > 0.0f ? 1.0f : -1.0f, 0.0f));
    else if (move.x == 0.0f)
        move.y = -l.crouch;  // task berdiri GTA menariknya ke 0 setiap frame
    return push > 0.0f;
}
}  // namespace game
}  // namespace mcsamp

// Pintu CPed::SetMoveAnim. 1 = kaki ped ni sudah diuruskan
extern "C" int mc_samp_legs(void *ped)
{
    CPed *p = (CPed *)ped;
    if (p->IsPlayer() || !p->GetRwObject() || !mc_samp_on())
        return 0;
    const int32_t id = mcsamp::game::remote_id_of(p);
    if (id < 0)
        return 0;
    Legs &l = All[id];
    if (CTimer::m_FrameCounter - l.frame <= 1)
        return 1;
    const eMoveState state = p->GetMoveState();
    if (state < PEDMOVE_WALK)
        return 0;
    const CTask *simplest = p->GetPedIntelligence()->GetTaskActiveSimplest();
    for (const int airborne : {CTaskTypes::TASK_SIMPLE_JUMP, CTaskTypes::TASK_SIMPLE_IN_AIR, CTaskTypes::TASK_SIMPLE_CLIMB, CTaskTypes::TASK_SIMPLE_LAND})
        if (simplest && simplest->GetTaskType() == airborne)
            return 1;  // animasi kaki pemain GTA kekal macam saat dia melompat
    if (l.task_frame != CTimer::m_FrameCounter)
    {
        // task GTA menyuruhnya berjalan (ke pintu kenderaan): CPlayerPed::SetPlayerMoveBlendRatio
        l.task_frame = CTimer::m_FrameCounter;
        l.blend = state == PEDMOVE_WALK ? 1.0f : state == PEDMOVE_RUN ? 1.8f : 2.5f;
        CTask *task = p->GetPedIntelligence()->GetTaskActiveSimplest();
        if (task && task->GetTaskType() == CTaskTypes::TASK_SIMPLE_GO_TO_POINT && task->GetParent() &&
            task->GetParent()->GetTaskType() == CTaskTypes::TASK_COMPLEX_GO_TO_CAR_DOOR_AND_STAND_STILL)
            l.blend = std::min((((CTaskSimpleGoToPoint *)task)->GetTarget() - p->GetPosition()).Magnitude2D() * 2.0f, 2.0f);  // perlahan di pintu
        l.pace = 1.0f;
        if (const mcsamp::OnFoot *d = mcsamp::game::remote_sync((uint16_t)id))
            note_run(l, told(*d), p->m_motionAnimGroup, mcsamp::game::remote_sync_speed((uint16_t)id), CTimer::GetTimeInMilliseconds());
        step(p, l, state == PEDMOVE_SPRINT && has_sprint(p->m_motionAnimGroup) && !heavy(p));
    }
    return 1;
}
