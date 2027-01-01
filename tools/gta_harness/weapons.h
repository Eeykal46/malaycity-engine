// C++, tools/gta_harness/weapons.h, Linux x86_64. Senjata tanpa data/weapon.dat: jenis tembakan, slot, jarak dan animasi setiap
// senjata diisi dengan angka bulat yang munasabah (bukan salinan fail GTA); bendera = kelakuan sebenar setiap senjata. Panggil start_weapons() selepas start_game().
#pragma once
#include "Code/Animation/AnimManagerData.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Weapons/WeaponInfo.h"

extern CWeaponInfo aWeaponInfo[80];

static const int WeaponModel = 3050;  // satu model kecil untuk semua senjata

static void start_weapons()
{
    const int Rifle = WEAPONINFO_CANAIM | WEAPONINFO_MOVEAIM | WEAPONINFO_RELOAD | WEAPONINFO_CROUCHFIRE;
    const struct
    {
        int first, last, slot;
        eFireType fire;
        AssocGroupId anim;
        float range;
        int ammo, damage, flags;
    } table[] = {
        {WEAPONTYPE_UNARMED, WEAPONTYPE_BRASSKNUCKLE, 0, FIRETYPE_MELEE, ANIM_STD_PED, 1.5f, 0, 5, 0},
        {WEAPONTYPE_GOLFCLUB, WEAPONTYPE_CHAINSAW, 1, FIRETYPE_MELEE, ANIM_STD_PED, 1.5f, 0, 10, 0},
        {WEAPONTYPE_DILDO1, WEAPONTYPE_CANE, 10, FIRETYPE_MELEE, ANIM_STD_PED, 1.5f, 0, 10, 0},
        {WEAPONTYPE_GRENADE, WEAPONTYPE_MOLOTOV, 8, FIRETYPE_PROJECTILE, ANIM_ATTACK_GRENADE, 40.0f, 1, 75, WEAPONINFO_THROW},
        {WEAPONTYPE_ROCKET, WEAPONTYPE_FREEFALL_BOMB, 0, FIRETYPE_PROJECTILE, ANIM_STD_PED, 80.0f, 1, 75, 0},
        {WEAPONTYPE_PISTOL, WEAPONTYPE_PISTOL_SILENCED, 2, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_COLT45, 35.0f, 17, 25,
         WEAPONINFO_CANAIM | WEAPONINFO_AIMWITHARM | WEAPONINFO_MOVEAIM | WEAPONINFO_MOVEFIRE | WEAPONINFO_RELOAD | WEAPONINFO_CROUCHFIRE},
        {WEAPONTYPE_DESERT_EAGLE, WEAPONTYPE_DESERT_EAGLE, 2, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_COLT45, 35.0f, 7, 140, Rifle},
        {WEAPONTYPE_SHOTGUN, WEAPONTYPE_SHOTGUN, 3, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SHOTGUN, 40.0f, 1, 10, WEAPONINFO_CANAIM | WEAPONINFO_MOVEAIM | WEAPONINFO_CROUCHFIRE},
        {WEAPONTYPE_SAWNOFF_SHOTGUN, WEAPONTYPE_SPAS12_SHOTGUN, 3, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SHOTGUN, 40.0f, 7, 10, Rifle},
        {WEAPONTYPE_MICRO_UZI, WEAPONTYPE_MP5, 4, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_UZI, 40.0f, 50, 20, Rifle | WEAPONINFO_MOVEFIRE},
        {WEAPONTYPE_AK47, WEAPONTYPE_M4, 5, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_RIFLE, 70.0f, 30, 30, Rifle},
        {WEAPONTYPE_TEC9, WEAPONTYPE_TEC9, 4, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_UZI, 40.0f, 50, 20, Rifle | WEAPONINFO_MOVEFIRE},
        // yang berat dan yang guna teropong: TIADA CANAIM (bendera tu = boleh kunci sasaran)
        {WEAPONTYPE_COUNTRYRIFLE, WEAPONTYPE_COUNTRYRIFLE, 6, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SNIPER, 100.0f, 1, 75, WEAPONINFO_ONLYFREEAIM | WEAPONINFO_CROUCHFIRE | WEAPONINFO_LONG_RELOAD},
        {WEAPONTYPE_SNIPERRIFLE, WEAPONTYPE_SNIPERRIFLE, 6, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_SNIPER, 100.0f, 1, 125,
         WEAPONINFO_FIRSTPERSON | WEAPONINFO_MOVEAIM | WEAPONINFO_CROUCHFIRE | WEAPONINFO_LONG_RELOAD},
        {WEAPONTYPE_ROCKETLAUNCHER, WEAPONTYPE_ROCKETLAUNCHER_HS, 7, FIRETYPE_PROJECTILE, ANIM_ATTACK_ROCKET, 55.0f, 1, 75,
         WEAPONINFO_FIRSTPERSON | WEAPONINFO_MOVEAIM | WEAPONINFO_HEAVY | WEAPONINFO_LONG_RELOAD},
        {WEAPONTYPE_FLAMETHROWER, WEAPONTYPE_FLAMETHROWER, 7, FIRETYPE_AREA_EFFECT, ANIM_ATTACK_FLAME, 5.1f, 500, 25,
         WEAPONINFO_ONLYFREEAIM | WEAPONINFO_MOVEAIM | WEAPONINFO_MOVEFIRE | WEAPONINFO_HEAVY},
        {WEAPONTYPE_MINIGUN, WEAPONTYPE_MINIGUN, 7, FIRETYPE_INSTANT_HIT, ANIM_ATTACK_FLAME, 75.0f, 500, 140,
         WEAPONINFO_ONLYFREEAIM | WEAPONINFO_MOVEAIM | WEAPONINFO_MOVEFIRE | WEAPONINFO_HEAVY},
        {WEAPONTYPE_REMOTE_SATCHEL_CHARGE, WEAPONTYPE_REMOTE_SATCHEL_CHARGE, 8, FIRETYPE_PROJECTILE, ANIM_ATTACK_GRENADE, 40.0f, 1, 75, WEAPONINFO_THROW},
        {WEAPONTYPE_DETONATOR, WEAPONTYPE_DETONATOR, 12, FIRETYPE_USE, ANIM_STD_PED, 25.0f, 1, 0, 0},
        {WEAPONTYPE_SPRAYCAN, WEAPONTYPE_EXTINGUISHER, 9, FIRETYPE_AREA_EFFECT, ANIM_ATTACK_SPRAYCAN, 6.1f, 500, 1, WEAPONINFO_CONTINUOUSFIRE},
        {WEAPONTYPE_CAMERA, WEAPONTYPE_CAMERA, 9, FIRETYPE_CAMERA, ANIM_STD_PED, 100.0f, 36, 0, WEAPONINFO_FIRSTPERSON},
        {WEAPONTYPE_NIGHTVISION, WEAPONTYPE_PARACHUTE, 11, FIRETYPE_USE, ANIM_STD_PED, 1.6f, 1, 0, 0},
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
                w.m_nFlags = t.flags;
                w.m_animGroup = t.anim;
                w.m_nAmmo = (int16)t.ammo;
                w.m_nDamage = (int16)t.damage;
                w.m_vecFireOffset = CVector(0.4f, 0.0f, 0.1f);
                w.m_SkillLevel = WEAPONSKILL_STD;
                w.m_fAccuracy = w.m_fMoveSpeed = 1.0f;
                const bool stream = type == WEAPONTYPE_FLAMETHROWER || type == WEAPONTYPE_MINIGUN || type == WEAPONTYPE_EXTINGUISHER;  // satu bingkai: keluar berterusan
                w.m_animLoopStart = w.m_anim2LoopStart = stream ? 0.367f : 0.2f;
                w.m_animLoopEnd = w.m_anim2LoopEnd = 0.4f;
                w.m_animFireTime = w.m_anim2FireTime = stream ? 11.0f / 30.0f : 0.3f;
                w.m_animBreakoutTime = 99.0f;
                w.m_fSpeed = 0.5f;
                w.m_fRadius = 0.1f;
                w.m_fLifeSpan = 800.0f;
                w.m_fSpread = 1.0f;
            }
}
