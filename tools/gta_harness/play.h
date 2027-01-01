// C++, tools/gta_harness/play.h, Linux x86_64. Permainan penuh tanpa fail data: ped, kenderaan (vehicles.h), senjata (weapons.h),
// api, letupan dan projektil GTA SEBENAR, tanpa bunyi, kesan dan tekstur. Dikongsi monkey_check dan two_phones.
// Fail yang guna: #define protected public + private public dahulu, HARNESS_REAL_EXPLOSIONS, dan <ujian>.real.
#pragma once
#include "tools/gta_harness/vehicles.h"
#include "tools/gta_harness/weapons.h"

#include "Code/Audio/AEExplosionAudioEntity.h"
#include "Code/Core/Fire.h"
#include "Code/Core/ModelIndices.h"
#include "Code/Core/Pad.h"
#include "Code/Effects/fxSystem.h"
#include "Code/Objects/Object.h"
#include "Code/Objects/ObjectData.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Pipes/CustomBuildingRenderer.h"
#include "Code/RwStuff/VisibilityPlugins.h"
#include "Code/Vehicles/Floater.h"
#include "Code/Vehicles/WaterLevel.h"
#include "Code/Weapons/ProjectileInfo.h"
#include "Code/Weapons/ShotInfo.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Weapons/WeaponInfo.h"

// ---- tiada bunyi, kesan, tekstur; laut aras 18 untuk y > 1200
void CAudioEngine::ReportWaterSplash(CPhysical *, float, bool8)
{
}
void CAEExplosionAudioEntity::AddAudioEvent(int32, CVector &, float)
{
}
void CAudioEngine::ReportWeaponEvent(int32, eWeaponType, CPhysical *)
{
}
void Fx_c::TriggerWaterSplash(CVector &)
{
}
void Fx_c::TriggerTankFire(CVector &, CVector &)
{
}
void cBuoyancy::AddSplashParticles(CPhysical *, CVector, CVector, CVector, bool8)
{
}
void CTaskSimpleSwim::ProcessEffects(CPed *)
{
}
void CAnimManager::AddAnimBlockRef(int32)
{
}
void CAnimManager::RemoveAnimBlockRef(int32)
{
}
void CBaseModelInfo::AddTexDictionaryRef()
{
}
RpAtomic *CVehicle::CreateUpgradeAtomic(CBaseModelInfo *, const UpgradePosnDesc *, RwFrame *, bool)  // komponen tanpa rupa
{
    return NULL;
}
RwBool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic *)
{
    return FALSE;
}
void CWeapon::CheckForShootingVehicleOccupant(CEntity **, CColPoint *, eWeaponType, const CVector &, const CVector &)  // tiada tulang kepala
{
}
bool CWaterLevel::GetWaterLevelNoWaves(float, float y, float, float *level, float *big, float *small)
{
    if (y < 1200.0f)
        return false;
    *level = 18.0f;
    if (big)
        *big = 0.0f;
    if (small)
        *small = 0.0f;
    return true;
}

// ---- rangka palsu: semua tulang di tengah ped (task baling baca tulang tangan kanan)
static AnimBlendFrameData Bones[MAX_PED_NODES];
RpHAnimHierarchy *GetAnimHierarchyFromSkinClump(RpClump *clump)
{
    static RwMatrix bone;
    static RpHAnimHierarchy skeleton;
    bone.right.x = bone.up.y = bone.at.z = 1.0f;
    if (CPed *me = FindPlayerPed(-1))
        if ((RpClump *)me->m_pRwObject == clump)
            bone.pos = me->GetPosition();
    for (uint16_t id = 0; id <= 8; ++id)
        if (CPed *p = game::remote_ped_of(id))
            if ((RpClump *)p->m_pRwObject == clump)
                bone.pos = p->GetPosition();
    skeleton.pMatrixArray = &bone;
    return &skeleton;
}
RwInt32 RpHAnimIDGetIndex(RpHAnimHierarchy *, RwInt32)
{
    return 0;
}
RwMatrix *RpHAnimHierarchyGetMatrixArray(RpHAnimHierarchy *h)
{
    return h->pMatrixArray;
}

// badan orang untuk tumbukan: tiga bebola di tempat ped (GTA baca dari tulang)
CColModel *CPedModelInfo::AnimatePedColModelSkinnedWorld(RpClump *clump)
{
    static CColModel *body = NULL;
    if (!body)
    {
        body = new CColModel();
        body->AllocateData(3, 0, 0, 0, 0, false);
        body->GetCollisionData()->m_nNoOfSpheres = 3;
    }
    CVector at(0.0f, 0.0f, -100.0f);
    if (CPed *me = FindPlayerPed(-1))
        if ((RpClump *)me->m_pRwObject == clump)
            at = me->GetPosition();
    for (uint16_t id = 0; id <= 8; ++id)
        if (CPed *p = game::remote_ped_of(id))
            if ((RpClump *)p->m_pRwObject == clump)
                at = p->GetPosition();
    for (int i = 0; i < 3; ++i)
        body->GetCollisionData()->m_pSphereArray[i].Set(0.3f, at + CVector(0.0f, 0.0f, 0.4f * (i - 1)), 0, 0, 255);
    return body;
}
