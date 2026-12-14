// C++, mc/samp/game_mobile/state_gta.cpp, semua platform mobile (source GTA 2.10)
// S5a jambatan game (mc/samp/core/game.h): wang, kesan mabuk, graviti, laju, skil senjata, gaya lawan, animasi
// pemain sendiri dan ped pemain lain. Panggil GTA ikut nama, tiada hook. Client lama guna ScriptCommand; di sini badan
// opcode yang sama dipanggil terus: 0109 ADD_SCORE (wang), 052C SET_PLAYER_DRUNKENNESS, 07FE GIVE_MELEE_ATTACK_TO_CHAR
// (gaya lawan, gerakan 6 = semua), 04ED REQUEST_ANIMATION + 04EE HAS_ANIMATION_LOADED, 0812
// TASK_PLAY_ANIM_NON_INTERRUPTABLE (CRunningScript::PlayAnimScriptCommand). Graviti: pintu data mc/doors/mc_gravity.h.
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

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

static_assert(WEAPONTYPE_PISTOL_SKILL == 69, "stat skil pistol GTA = 69 (client lama pPlayerStats[69 + jenis])");
static_assert(WEAPONTYPE_SNIPERRIFLE_SKILL == 79, "11 stat skil senjata berturutan 69..79");

namespace
{
CPed *ped_of(int32_t who)
{
    if (who == mcsamp::game::LocalPed)
        return FindPlayerPed(-1);
    return who >= 0 ? mcsamp::game::remote_ped_of((uint16_t)who) : NULL;
}
}  // namespace

namespace mcsamp
{
namespace game
{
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
    // client lama GameUpdateLocalPlayerSkill: stat terus (tanpa mesej stat GTA)
    CStats::StatTypesFloat[WEAPONTYPE_PISTOL_SKILL + type] = (float)level;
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
        CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, task, false);
        p->GetPedIntelligence()->AddEvent(e, false);
    }
    else
    {
        // ped pemain lain: task utama terus (sama macam task jalan remote_gta.cpp; jalan disambung bila animasi habis)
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
