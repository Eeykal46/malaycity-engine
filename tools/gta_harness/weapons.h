// C++, tools/gta_harness/weapons.h, Linux x86_64. Senjata tanpa data/weapon.dat: jenis tembakan, slot, jarak dan animasi setiap
// senjata diisi dengan angka bulat yang munasabah (bukan salinan fail GTA); bendera dan gelung tembakan = kelakuan sebenar setiap senjata. Panggil start_weapons() selepas start_game().
#pragma once
#include "Code/Animation/AnimManagerData.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Weapons/WeaponInfo.h"

#include <algorithm>

extern CWeaponInfo aWeaponInfo[80];

static const int WeaponModel = 3050;  // satu model kecil untuk semua senjata

static void start_weapons()
{
    // Bendera dan kumpulan animasi = weapon.dat SA-MP 0.3.7 (digit kanan dahulu: CANAIM 1, AIMWITHARM 2 | MOVEAIM 1, MOVEFIRE 2 | ... | RELOAD
    // 1, CROUCHFIRE 2, RELOAD2START 4, LONG_RELOAD 8), untuk skil biasa, rendah dan penuh (999, lalai SA-MP). Nombor lain bulat sahaja
    const struct
    {
        int first, last, slot;
        eFireType fire;
        AssocGroupId anim;
        float range;
        int ammo, damage, flags, poor, pro;
        int loop, end, shot;  // gelung tembakan, dalam bingkai 1/30 s
    } table[] = {
        {WEAPONTYPE_UNARMED, WEAPONTYPE_BRASSKNUCKLE, 0, FIRETYPE_MELEE, ANIM_STD_PED, 1.5f, 0, 5, 0, 0, 0, 0, 10, 3},
        {WEAPONTYPE_GOLFCLUB, WEAPONTYPE_CHAINSAW, 1, FIRETYPE_MELEE, ANIM_STD_PED, 1.5f, 0, 10, 0, 0, 0, 0, 10, 3},
        {WEAPONTYPE_DILDO1, WEAPONTYPE_CANE, 10, FIRETYPE_MELEE, ANIM_STD_PED, 1.5f, 0, 10, 0, 0, 0, 0, 10, 3},
        {WEAPONTYPE_GRENADE, WEAPONTYPE_MOLOTOV, 8, FIRETYPE_PROJECTILE, ANIM_ATTACK_GRENADE, 40.0f, 1, 75, WEAPONINFO_THROW, 0, 0, 0, 99, 6},
        {WEAPONTYPE_ROCKET, WEAPONTYPE_FREEFALL_BOMB, 0, FIRETYPE_PROJECTILE, ANIM_STD_PED, 80.0f, 1, 75, 0, 0, 0, 0, 99, 6},
        {WEAPONTYPE_PISTOL, WEAPONTYPE_PISTOL, 2, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_COLT45, 35.0f, 17, 25, 0x3033, 0x3033, 0x3833, 6, 18, 6},
        {WEAPONTYPE_PISTOL_SILENCED, WEAPONTYPE_PISTOL_SILENCED, 2, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SILENCED, 35.0f, 17, 40, 0x7011, 0x7001, 0x7031, 6, 17, 6},
        {WEAPONTYPE_DESERT_EAGLE, WEAPONTYPE_DESERT_EAGLE, 2, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_PYTHON, 35.0f, 7, 140, 0x7011, 0x7001, 0x7031, 6, 28, 7},
        {WEAPONTYPE_SHOTGUN, WEAPONTYPE_SHOTGUN, 3, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SHOTGUN, 40.0f, 1, 10, 0x2011, 0x2001, 0x2031, 6, 38, 7},
        {WEAPONTYPE_SAWNOFF_SHOTGUN, WEAPONTYPE_SAWNOFF_SHOTGUN, 3, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SAWNOFF, 40.0f, 2, 10, 0x3033, 0x3033, 0x3833, 6, 15, 6},
        {WEAPONTYPE_SPAS12_SHOTGUN, WEAPONTYPE_SPAS12_SHOTGUN, 3, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_BUDDYSGUN, 40.0f, 7, 15, 0x7011, 0x7001, 0x7031, 6, 16, 7},
        {WEAPONTYPE_MICRO_UZI, WEAPONTYPE_MICRO_UZI, 4, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_COLT45, 35.0f, 50, 20, 0x3033, 0x3013, 0x3833, 6, 10, 6},
        {WEAPONTYPE_MP5, WEAPONTYPE_MP5, 4, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_UZI, 45.0f, 30, 25, 0x7011, 0x7001, 0x7031, 6, 9, 7},
        {WEAPONTYPE_AK47, WEAPONTYPE_M4, 5, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_RIFLE, 70.0f, 30, 30, 0x7011, 0x7001, 0x7031, 6, 10, 7},
        {WEAPONTYPE_TEC9, WEAPONTYPE_TEC9, 4, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_COLT45, 35.0f, 50, 20, 0x3033, 0x3013, 0x3833, 11, 15, 12},
        // yang berat dan yang guna teropong: TIADA CANAIM (bendera tu = boleh kunci sasaran)
        {WEAPONTYPE_COUNTRYRIFLE, WEAPONTYPE_COUNTRYRIFLE, 6, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SNIPER, 100.0f, 1, 75, 0xA008, 0, 0, 6, 17, 7},
        {WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_SNIPERRIFLE, 6, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SNIPER, 100.0f, 1, 125, 0xA014, 0, 0, 6, 17, 7},
        {WEAPONTYPE_ROCKETLAUNCHER, WEAPONTYPE_ROCKETLAUNCHER_HS, 7, FIRETYPE_PROJECTILE, ANIM_ATTACK_ROCKET, 55.0f, 1, 75, 0x48214, 0, 0, 11, 19, 12},
        {WEAPONTYPE_FLAMETHROWER, WEAPONTYPE_FLAMETHROWER, 7, FIRETYPE_AREA_EFFECT, ANIM_ATTACK_FLAME, 5.1f, 500, 25, 0x30238, 0, 0, 11, 12, 11},
        {WEAPONTYPE_MINIGUN, WEAPONTYPE_MINIGUN, 7, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_FLAME, 75.0f, 500, 140, 0x238, 0, 0, 11, 12, 11},
        {WEAPONTYPE_REMOTE_SATCHEL_CHARGE, WEAPONTYPE_REMOTE_SATCHEL_CHARGE, 8, FIRETYPE_PROJECTILE, ANIM_ATTACK_GRENADE, 40.0f, 1, 75, WEAPONINFO_THROW, 0, 0, 0, 99, 6},
        {WEAPONTYPE_DETONATOR, WEAPONTYPE_DETONATOR, 12, FIRETYPE_USE, ANIM_STD_PED, 25.0f, 1, 0, 0, 0, 0, 0, 10, 3},
        {WEAPONTYPE_SPRAYCAN, WEAPONTYPE_SPRAYCAN, 9, FIRETYPE_AREA_EFFECT, ANIM_ATTACK_SPRAYCAN, 6.1f, 500, 1, 0x0431, 0, 0, 12, 58, 13},
        {WEAPONTYPE_EXTINGUISHER, WEAPONTYPE_EXTINGUISHER, 9, FIRETYPE_AREA_EFFECT, ANIM_ATTACK_FLAME, 10.1f, 500, 1, 0x0038, 0, 0, 11, 12, 11},
        {WEAPONTYPE_CAMERA, WEAPONTYPE_CAMERA, 9, FIRETYPE_CAMERA, ANIM_STD_PED, 100.0f, 36, 0, WEAPONINFO_FIRSTPERSON, 0, 0, 10, 99, 11},
        {WEAPONTYPE_NIGHTVISION, WEAPONTYPE_PARACHUTE, 11, FIRETYPE_USE, ANIM_STD_PED, 1.6f, 1, 0, 0, 0, 0, 10, 99, 11},
    };
    CAtomicModelInfo *mi = CModelInfo::AddAtomicModel(WeaponModel);
    CColModel *box = new CColModel();
    box->SetBoundBoxMin(CVector(-0.1f, -0.3f, -0.1f));
    box->SetBoundBoxMax(CVector(0.1f, 0.3f, 0.1f));
    box->SetBoundOffset(CVector(0.0f, 0.0f, 0.0f));
    box->SetBoundRadius(0.33f);
    box->AllocateData(1, 0, 0, 0, 0, false);  // bebola: benda yang dibaling melanggar lantai
    box->GetCollisionData()->m_nNoOfSpheres = 1;
    box->GetCollisionData()->m_pSphereArray[0].Set(0.1f, CVector(0.0f, 0.0f, 0.0f), 0, 0, 255);
    mi->SetColModel(box, false);
    CStreaming::ms_aInfoForModel[WeaponModel].SetStatus(STRINFO_LOADED);
    for (CWeaponInfo &w : aWeaponInfo)
        w = CWeaponInfo();
    for (const auto &t : table)
        for (int type = t.first; type <= t.last; ++type)
            for (int skill = 0; skill < (type >= WEAPONTYPE_PISTOL && type <= WEAPONTYPE_TEC9 ? 4 : 1); ++skill)
            {
                CWeaponInfo &w = *CWeaponInfo::GetWeaponInfo((eWeaponType)type, skill == 0 ? WEAPONSKILL_STD : skill == 1 ? WEAPONSKILL_POOR : skill);
                memset((void *)&w, 0, sizeof(w));
                w.m_eFireType = t.fire;
                w.m_fTargetRange = t.range;
                w.m_fWeaponRange = t.range;
                w.m_modelId = type == WEAPONTYPE_UNARMED ? -1 : WeaponModel;
                w.m_modelId2 = -1;
                w.m_nWeaponSlot = t.slot;
                w.m_nFlags = skill == 1 ? t.poor : skill == 2 ? t.pro : t.flags;
                const bool twin = skill == 2 && (t.pro & WEAPONINFO_TWIN_PISTOL);
                w.m_animGroup = !twin ? t.anim : t.anim == ANIM_ATTACK_SAWNOFF ? ANIM_ATTACK_SAWNOFF_PRO : ANIM_ATTACK_COLT45_PRO;
                w.m_nAmmo = (int16)t.ammo;
                w.m_nDamage = (int16)t.damage;
                w.m_vecFireOffset = CVector(0.4f, 0.0f, 0.1f);
                w.m_SkillLevel = WEAPONSKILL_STD;
                w.m_fAccuracy = w.m_fMoveSpeed = 1.0f;
                w.m_animLoopStart = w.m_anim2LoopStart = t.loop / 30.0f;
                w.m_animLoopEnd = w.m_anim2LoopEnd = std::min(t.end / 30.0f, 0.95f);  // animasi ujian 1 saat sahaja
                w.m_animFireTime = w.m_anim2FireTime = t.shot / 30.0f;
                w.m_animBreakoutTime = 99.0f;
                w.m_fSpeed = 0.5f;
                w.m_fRadius = 0.1f;
                w.m_fLifeSpan = 800.0f;
                w.m_fSpread = 1.0f;
            }
}
