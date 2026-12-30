// C++, source/controls/pc_weapons.cpp, PC (MC_PC_CONTROLS)
// Bahagian CTaskSimplePlayerOnFoot::ProcessPlayerWeapon dan jetpack yang berbeza antara GTA mudah alih dan GTA SA PC. Di telefon satu
// tekan masuk mod bidik dan satu tekan keluar; di PC pemain membidik selagi butang kanan tetikus ditahan.
#include "mc_doors.h"

#include "Code/Core/Pad.h"
#include "Code/Core/Timer.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskManager.h"
#include "Code/Task/TaskTypes.h"
#include "Code/Weapons/WeaponInfo.h"

// Senapang kampung, penyembur api dan minigun: GTA mudah alih layan khas (teropong, tiada bidikan bebas). PC: macam senapang biasa
int mc_pc_first_person_weapon(int weapon)
{
    return weapon == WEAPONTYPE_COUNTRYRIFLE || weapon == WEAPONTYPE_FLAMETHROWER || weapon == WEAPONTYPE_MINIGUN ? WEAPONTYPE_AK47 : weapon;
}

// Sebelum blok bidik GTA mudah alih, yang berterusan selagi m_bFreeAiming atau ada sasaran: butang bidik dilepas = kedua-duanya ditutup di
// sini, macam PC. Pulang jenis senjata untuk syarat blok tu: PC membidik dengan semua senjata pukul (GTA mudah alih: pisau sahaja)
int mc_pc_aim_step(CPlayerPed *ped, int weapon)
{
    if (!McPcPad::GetTarget(ped->GetPadFromPlayer()) && !TheCamera.Using1stPersonWeaponMode())
    {
        CPlayerPedData *data = ped->GetPlayerData();
        CPedIntelligence *mind = ped->GetPedIntelligence();
        if (ped->GetWeaponLockOnTarget() || data->m_bFreeAiming)
        {
            if (mind->GetTaskFighting())
                mind->GetTaskFighting()->ControlFight(NULL, data->m_vecFightMovement.y < -0.5f ? MCOMMAND_END_RUNAWAY : MCOMMAND_END_QUICK);
            if (mind->GetTaskUseGun())
                mind->GetTaskUseGun()->AbortIK(ped);
            ped->ClearWeaponTarget();
            data->m_bFreeAiming = false;
        }
    }
    const CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->GetWeaponType(), ped->GetWeaponSkill());
    return ((CWeaponInfo *)info)->GetWeaponFireType() == FIRETYPE_MELEE ? WEAPONTYPE_KNIFE : weapon;
}

// Hujung CTaskSimpleJetPack::ProcessControlInput: daya naik / turun masa berdiri, dan kelajuan berjalan
void mc_pc_jetpack(CPlayerPed *ped, float move_blend, signed char *thrust, signed char stop)
{
    CPad *pad = ped->GetPadFromPlayer();
    if (ped->GetIsStanding() && !stop)
        *thrust = McPcPad::GetBrake(pad) ? -1 : McPcPad::GetAccelerate(pad) ? 1 : 0;
    float &blend = ped->GetPlayerData()->m_moveBlendRatio;
    const float step = 0.07f * CTimer::GetTimeStep();
    blend = move_blend <= 0.0f ? 0.0f : move_blend - blend > step ? blend + step : move_blend;
}
