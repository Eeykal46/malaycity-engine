// C++, source/samp/game_mobile/state_gta.cpp, semua platform mobile (source GTA 2.10)
// S5a jambatan game (source/samp/core/game.h): wang, kesan mabuk, graviti, laju, skil senjata, gaya lawan, animasi
// pemain sendiri dan ped pemain lain. Panggil GTA ikut nama, tiada hook. Client lama guna ScriptCommand; di sini badan
// opcode yang sama dipanggil terus: 0109 ADD_SCORE (wang), 052C SET_PLAYER_DRUNKENNESS, 07FE GIVE_MELEE_ATTACK_TO_CHAR
// (gaya lawan, gerakan 6 = semua), 04ED REQUEST_ANIMATION + 04EE HAS_ANIMATION_LOADED, 0812
// TASK_PLAY_ANIM_NON_INTERRUPTABLE (CRunningScript::PlayAnimScriptCommand). Graviti: pintu data source/doors/mc_gravity.h.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"
#include "mc_system.h"
#include "private_member.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Core/Stats.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Event/Events.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Renderer/mblur.h"
#include "Code/Task/TaskAnims.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Vehicles/Vehicle.h"

#include <cmath>
#include <cstdlib>
#include <initializer_list>

extern float fPlayerAimRotRate;  // Weapon.cpp: arah serakan peluru pemain

static_assert(WEAPONTYPE_PISTOL_SKILL == 69, "stat skil pistol GTA = 69 (client lama pPlayerStats[69 + jenis])");
static_assert(WEAPONTYPE_SNIPERRIFLE_SKILL == 79, "11 stat skil senjata berturutan 69..79");

namespace
{
struct ModelMemory
{
    typedef int32 *type;
    friend type member_of(ModelMemory);
};
template struct Grant<ModelMemory, &CStreaming::ms_memoryUsed>;

constexpr float SkillDefault = 1000.0f;  // lalai SA-MP sebelum SetPlayerSkillLevel
float WeaponSkills[11] = {SkillDefault, SkillDefault, SkillDefault, SkillDefault, SkillDefault, SkillDefault,
                          SkillDefault, SkillDefault, SkillDefault, SkillDefault, SkillDefault};

CPed *ped_of(int32_t who)
{
    if (who == mcsamp::game::LocalPed)
        return FindPlayerPed(-1);
    if (who >= mcsamp::game::ActorPeds)
        return mcsamp::game::actor_ped_of((uint16_t)(who - mcsamp::game::ActorPeds));
    return who >= 0 ? mcsamp::game::remote_ped_of((uint16_t)who) : NULL;
}

// Animasi arahan skrip mengatasi jatuh, terkena dan berenang di telefon pemain itu sendiri (E_PRIORITY_SCRIPT_COMMAND_SP)
void end_responses(CPed *p)
{
    CTaskManager *tasks = p->GetPedIntelligence()->GetTaskManager();
    for (const int slot : {CTaskManager::TASK_PRIORITY_PHYSICAL_RESPONSE, CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_TEMP,
                           CTaskManager::TASK_PRIORITY_EVENT_RESPONSE_NONTEMP})
    {
        CTask *t = tasks->GetTask(slot);
        if (t && p->IsAlive() && t->MakeAbortable(p, CTask::ABORT_PRIORITY_IMMEDIATE, NULL))
            tasks->SetTask(NULL, slot, false);
    }
}
}  // namespace

namespace mcsamp
{
namespace game
{
uint32_t streaming_memory()
{
    return CStreaming::ms_memoryAvailable;
}

MemoryUse memory_use()
{
    MemoryUse m;
    m.models = (uint32_t)*member_of(ModelMemory()) >> 20;
    m.models_limit = CStreaming::ms_memoryAvailable >> 20;
    m.game = mc_sys_memory_mb();
    return m;
}

void give_money(int32_t amount)
{
    CWorld::Players[0].Score += amount;  // COMMAND_ADD_SCORE: HUD wang bergerak ke nilai baru
}

void drunk_visuals(int32_t amount)
{
    // COMMAND_SET_PLAYER_DRUNKENNESS: kamera berayun + kabur ikut nilai, 0 = padam kabur
    CPlayerPedData &d = CWorld::Players[0].PlayerPedData;
    const UInt8 v = (UInt8)(amount < 0 ? 0 : amount > 255 ? 255 : amount);
    if (d.m_nDrunkenness == v && !d.m_bFadeDrunkenness)
        return;
    d.m_nDrunkenness = v;
    d.m_bFadeDrunkenness = false;
    if (v == 0)
        CMBlur::ClearDrunkBlur();
}

void gravity(float g)
{
    // pintu data #25 + #26: GRAVITY GTA (Physical.cpp ApplyGravity dan lain-lain, World.cpp) baca nilai ni
    mc_door_gravity = g;
}

void velocity(float x, float y, float z)
{
    CPlayerPed *p = FindPlayerPed(-1);
    if (!p || p->m_nPedFlags.bInVehicle)
        return;
    // SA-MP PC: ped di tanah diangkat dulu (bendera berdiri dibuang) supaya laju ke atas tak dihentikan geseran tanah
    p->SetIsStanding(false);
    p->SetWasStanding(false);
    p->SetMoveSpeed(x, y, z);
}

void weapon_skill(int32_t type, uint16_t level)
{
    if (type < 0 || type > 10)
        return;
    // client lama GameUpdateLocalPlayerSkill: stat terus (tanpa mesej stat GTA). Ditahan setiap frame oleh hold_stats.
    WeaponSkills[type] = (float)level;
    CStats::StatTypesFloat[WEAPONTYPE_PISTOL_SKILL + type] = (float)level;
}

void reset_weapon_skills()
{
    for (float &v : WeaponSkills)
        v = SkillDefault;
}

// Audit C6. SA-MP PC (SetMaxStats: VehicleSkillsCheat + WeaponSkillsCheat, lepas tu CStats::SetStatValue ditampal
// RET) dan client Android lama: pemain mula dengan semua kemahiran penuh dan stat GTA tak naik / turun semasa main.
// Tanpa ni skil senjata 0 (tembak perlahan, serakan besar, tiada pistol berkembar) dan memandu 0. main.scm SA-MP tulis
// DRIVING_SKILL 0 semula, jadi ditulis setiap frame.
void hold_stats()
{
    float *f = CStats::StatTypesFloat;
    Int32 *n = CStats::StatTypesInt;
    f[STAMINA] = 999.0f;
    f[FAT] = 0.0f;
    f[BODY_MUSCLE] = 0.0f;
    for (int i = 0; i < 11; ++i)
        f[WEAPONTYPE_PISTOL_SKILL + i] = WeaponSkills[i];
    n[UNDERWATER_BREATH_STAMINA - FIRST_INT_STAT] = 999;
    n[DRIVING_SKILL - FIRST_INT_STAT] = 1000;
    n[FLYING_SKILL - FIRST_INT_STAT] = 1000;
    n[BIKE_SKILL - FIRST_INT_STAT] = 1000;
    n[CYCLE_SKILL - FIRST_INT_STAT] = 1000;
    // SA-MP PC: SET_CHAR_SUFFERS_CRITICAL_HITS 0 untuk pemain sendiri: katana tak boleh bunuh terus
    if (CPlayerPed *p = FindPlayerPed(-1))
        p->m_nPedFlags.bNoCriticalHits = true;
    // H3 (client lama UJI14, JPatch WeaponSpreadFix): arah serakan peluru pemain = sin / cos(masa x fPlayerAimRotRate).
    // Mudah alih guna kadar tetap = corak bulatan ikut jam; PC rawak. Kadar rawak setiap frame = arah rawak setiap das.
    fPlayerAimRotRate = (float)((double)std::rand() / RAND_MAX * 6.283185307179586);
}

void drunk_steering(bool strong)
{
    CPlayerPed *p = FindPlayerPed(-1);
    CVehicle *v = p && p->m_nPedFlags.bInVehicle ? p->m_pMyVehicle : NULL;
    if (!v || v->pDriver != p)
        return;
    // PC: nombor 0..39, < 20 tiada apa-apa, 20..30 ke satu arah, > 30 ke arah lain; hanya bila kenderaan bergerak
    if (std::fabs(v->m_vecMoveSpeed.x) <= 0.05f && std::fabs(v->m_vecMoveSpeed.y) <= 0.05f)
        return;
    const int r = std::rand() % 40;
    if (r < 20)
        return;
    const float force = strong ? 0.015f : 0.012f;
    v->m_vecTurnSpeed.z += r <= 30 ? -force : force;
}

void fighting_style(int32_t who, uint8_t style)
{
    CPed *p = ped_of(who);
    if (!p)
        return;
    // COMMAND_GIVE_MELEE_ATTACK_TO_CHAR (ped, gaya, 6): combo baru, semua gerakan (bendera 0xF)
    if (p->m_nExtraMeleeCombo != style)
    {
        p->m_nExtraMeleeCombo = style;
        p->m_nExtraMeleeComboFlags = 0;
    }
    p->m_nExtraMeleeComboFlags |= 0xF;
}

AnimResult animation(int32_t who, const Animation &a)
{
    CPed *p = ped_of(who);
    if (!p || !p->GetPedIntelligence())
        return AnimResult::Invalid;
    // 04ED REQUEST_ANIMATION / 04EE HAS_ANIMATION_LOADED: pustaka tiada = -1 (client lama: minta pustaka tiada = crash)
    const int32 block = CAnimManager::GetAnimationBlockIndex(a.lib);
    if (block < 0)
        return AnimResult::Invalid;
    CAnimBlock *pBlock = CAnimManager::GetAnimationBlock(block);
    if (!pBlock->m_loaded)
    {
        CStreaming::RequestAnimations(block, STRFLAG_MISSION_REQUIRED);  // kekal dimuat (SA-MP PC sama)
        return AnimResult::Loading;
    }
    if (!CAnimManager::GetAnimation(a.name, pBlock))
        return AnimResult::Invalid;  // nama tiada dalam pustaka: task tanpa hierarki (client lama abaikan)
    if (p->m_nPedFlags.bInVehicle)
        return AnimResult::Invalid;  // animasi dalam kenderaan: fasa S6

    // CRunningScript::PlayAnimScriptCommand, 0812 (tak boleh diganggu): parameter delta, loop, lock x, lock y,
    // tahan frame akhir (freeze), masa
    int32 flags = ABA_FLAG_ISPARTIAL;
    if (a.loop || (a.time > 0 && !a.freeze))
        flags |= ABA_FLAG_ISLOOPED;
    if (a.lock_x)
        flags |= ABA_FLAG_CANEXTRACTVELOCITY;
    if (a.lock_y)
        flags |= ABA_FLAG_CANEXTRACTXVELOCITY;
    if (!a.freeze)
        flags |= ABA_FLAG_ISFINISHAUTOREMOVE;
    CTask *task = new CTaskSimpleRunNamedAnim(a.name, a.lib, flags, a.delta, a.time > 0 ? a.time : -1, true, false,
                                              false, false);
    if (who == LocalPed)
    {
        // pemain: lewat event skrip macam GivePedScriptedTask (task kawalan pemain digantung semasa animasi)
        local_animation_started(a.name, a.lib);
        weapon_end_fight(p);  // kalau tidak arahan ni menunggu sampai kuda-kuda tumbuknya habis
        CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
        p->GetPedIntelligence()->AddEvent(e, false);
    }
    else
    {
        // ped pemain lain / aktor: task utama terus (sama macam task jalan remote_gta.cpp; jalan disambung bila animasi
        // habis)
        weapon_remote_hands_free(p);
        end_responses(p);
        p->GetPedIntelligence()->GetTaskManager()->SetTask(task, CTaskManager::TASK_PRIORITY_PRIMARY, false);
    }
    return AnimResult::Played;
}

void clear_animation(int32_t who)
{
    CPed *p = ped_of(who);
    if (!p || !p->GetPedIntelligence())
        return;
    if (who == LocalPed)
    {
        // client lama + SA-MP PC: CPed::Teleport ke kedudukan sendiri = FlushImmediately (pemain). Dalam kenderaan
        // (a_samp ClearAnimations: "removes player out of vehicle"): FlushImmediately sahaja = task kereta dibatal
        // segera, ped diletak di pintu. Teleport ke kedudukan sendiri akan letak ped balik dalam badan kereta.
        if (p->m_nPedFlags.bInVehicle)
            p->GetPedIntelligence()->FlushImmediately(true);
        else
            p->Teleport(p->GetPosition(), false);
        return;
    }
    p->GetPedIntelligence()->FlushImmediately(true);  // ped skrip: task lalai (berdiri) kembali
}
}  // namespace game
}  // namespace mcsamp

// Pintu CPlayerInfo::Process (audit H8, client lama UJI80). GTA mudah alih: nyawa penuh = stat 24 x 220 = 125 (PC x 176 =
// 100): bar HUD 80% pada 100 HP, dan pickup hati / hidup semula beri 125 HP (server anggap curang).
extern "C" void mc_samp_max_health(float *ped_max, unsigned char *info_max)
{
    if (!mc_samp_active() || !ped_max || !info_max)
        return;
    *ped_max = 100.0f;
    *info_max = 100;
}
