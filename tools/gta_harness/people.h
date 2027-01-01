// C++, tools/gta_harness/people.h, Linux x86_64. Dunia kecil dengan ped GTA SEBENAR tanpa fail data game, dikongsi oleh
// semua ujian yang ada ped: klump kosong satu tulang, setiap animasi 1 saat, lantai kotak, pemain sendiri.
// Fail yang guna: #define protected public + private public dahulu, dan <ujian>.real sama dengan actor_check.real.
#pragma once
#include "tools/gta_harness/harness.h"
#include "tools/gta_harness/streaming_start.h"

#include "Code/Animation/AnimBlendAssocGroup.h"
#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimBlendClumpData.h"
#include "Code/Animation/AnimBlendHierarchy.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Audio/AEPedAudioEntity.h"
#include "Code/Audio/AEPedWeaponAudioEntity.h"
#include "Code/Audio/AudioEngine.h"
#include "Code/Buildings/Building.h"
#include "Code/Buildings/IplStore.h"
#include "Code/Collision/ColModel.h"
#include "Code/Collision/ColStore.h"
#include "Code/Collision/TempColModels.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Core/KeyGen.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Core/references.h"
#include "Code/Effects/fx.h"
#include "Code/Event/Events.h"
#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Renderer/Streaming.h"
#include "Code/RwStuff/setup.h"
#include "Code/Task/TaskPlayer.h"

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <string>

static CPed *Own;
static bool AreaLoaded = true;
static int Failed;

// ---- model + animasi tanpa fail data
static const RwInt32 AnimPlugin = 512;
struct Clump
{
    RpClump clump;
    char plugins[1024];
};

RwBool RpClumpDestroy(RpClump *clump)
{
    RpAnimBlendClumpRemoveAllAssociations(clump);
    delete *RPANIMBLENDCLUMPDATA(clump);
    free(clump);
    return TRUE;
}

void CBaseModelInfo::RemoveTexDictionaryRef()
{
}

static RpClump *new_clump()
{
    static RwFrame frame;
    Clump *c = (Clump *)calloc(1, sizeof(Clump));
    c->clump.object.type = rpCLUMP;
    c->clump.object.parent = &frame;
    rwLinkListInitialize(&c->clump.atomicList);
    CAnimBlendClumpData *data = new CAnimBlendClumpData();
    data->SetNumberOfBones(1);  // satu tulang yang tak bergerak
    memset(data->GetFrameDataArray(), 0, sizeof(AnimBlendFrameData));
    data->GetFrameDataArray()->Flags = ANIMFRAME_IGNORE_ROTATION | ANIMFRAME_IGNORE_TRANSLATION;
    data->GetFrameDataArray()->pFrame = &frame;
    *(CAnimBlendClumpData **)((char *)c + AnimPlugin) = data;
    return &c->clump;
}

// data/pedstats.dat tiada: kadar pusing asal CPed (15 darjah), bukan 0 (0 / 0 dalam CPed::CalculateNewVelocity). GTA pulihkan dari
// sini juga selepas animasi
static CPedStats *ped_stats()
{
    static CPedStats stats;
    stats.m_fMaxHeadingChange = 15.0f;
    return &stats;
}

void CPed::SetModelIndex(uint32 index)
{
    SetModelIndexNoCreate(index);
    m_nFlags.bIsVisible = true;
    m_pPedStats = ped_stats();
    SetPedDefaultDecisionMaker();
    m_pRwObject = (RwObject *)new_clump();
    m_motionAnimGroup = ANIM_STD_PED;
    CAnimManager::AddAnimation((RpClump *)m_pRwObject, m_motionAnimGroup, ANIM_STD_IDLE);
}

static std::map<std::string, float> AnimSeconds;  // animasi yang bukan 1 saat, nama "kumpulan:id"

static CAnimBlendHierarchy *hierarchy(const std::string &name)  // setiap nama satu animasi 1 saat
{
    static std::map<std::string, CAnimBlendHierarchy *> all;
    CAnimBlendHierarchy *&h = all[name];
    if (!h)
    {
        h = new CAnimBlendHierarchy();
        h->SetName(name.c_str());  // GTA mencari animasi yang sedang dimainkan dengan nama
        h->m_fTotalTime = AnimSeconds.count(name) ? AnimSeconds[name] : 1.0f;
        h->m_hashKey = CKeyGen::GetUppercaseKey(name.c_str());  // skrip GTA cari animasi ikut nama
        CAnimBlendSequence *track = new CAnimBlendSequence();  // tanpa bingkai kunci
        track->SetBoneTag(1);
        h->SetNumSequences(1);  // senarai kosong = task anggap animasi belum dimuat
        h->SetAnimSequences(track);
    }
    return h;
}

CAnimBlendStaticAssociation *CAnimBlendAssocGroup::GetAnimation(uint32 id)
{
    static std::map<std::pair<int, int>, CAnimBlendStaticAssociation *> all;
    static RpClump *model = new_clump();
    CAnimBlendStaticAssociation *&a = all[{m_grpId, (int)id}];
    if (!a)
    {
        a = new CAnimBlendStaticAssociation(model, hierarchy(std::to_string(m_grpId) + ":" + std::to_string(id)));
        a->SetAnimGrp(m_grpId);
        a->SetAnimId(id);
        const CAnimManager::AnimAssocDefinition &d = CAnimManager::ms_aAnimAssocDefinitions[m_grpId];
        for (int i = 0; i < d.numReqAnims; ++i)  // bendera dan nama dari jadual GTA sebenar
            if (d.aAnimDesc[i].id == (int)id)
            {
                a->SetFlag(d.aAnimDesc[i].defaultFlags);
#ifdef HARNESS_REAL_NAMES
                if (d.aReqAnims && d.aReqAnims[i])
                    a->GetAnimHierarchy()->m_hashKey = CKeyGen::GetUppercaseKey(d.aReqAnims[i]);
#endif
            }
    }
    return a;
}

int32 CAnimManager::GetAnimationBlockIndex(const char *name)
{
    ms_aAnimBlocks[0].m_loaded = true;
    return strcmp(name, "NOSUCH") ? 0 : -1;
}

CAnimBlock *CAnimManager::GetAnimationBlock(const char *)
{
    return &ms_aAnimBlocks[0];
}

CAnimBlendHierarchy *CAnimManager::GetAnimation(const char *name, const CAnimBlock *)
{
    return hierarchy(name);
}

static bool plays(CPed *p, const char *name)
{
    for (ListLink *l = (*RPANIMBLENDCLUMPDATA(p->GetRwObject()))->GetList()->pNext; l; l = l->pNext)
        if (ANIMBLENDASSOC_FROM_LINK(l)->GetAnimHierarchy() == hierarchy(name) && ANIMBLENDASSOC_FROM_LINK(l)->GetBlendAmount() > 0.5f)
            return true;
    return false;
}

void CStreaming::SetMissionDoesntRequireModel(int32)  // tiada kamus tekstur di sini
{
}

void CAEPedAudioEntity::Service()  // tiada bunyi
{
}

void CAEPedWeaponAudioEntity::Service()
{
}

void CAudioEngine::ReportBulletHit(CEntity *, UInt8, CVector &, float)
{
}

void Fx_c::AddBulletImpact(CVector &, CVector &, int32, int32, float)  // tiada tekstur
{
}

void Fx_c::AddDebris(CVector &, RwRGBA &, float, int32)
{
}
void Fx_c::AddBlood(CVector &, CVector &, int32, float)
{
}

bool CColStore::HasCollisionLoaded(const CVector &, int32)
{
    return AreaLoaded;
}

bool CIplStore::HaveIplsLoaded(const CVector &, int32)
{
    return AreaLoaded;
}

static CColModel *box_model(const CVector &lo, const CVector &hi);
CColModel *CPedModelInfo::AnimatePedColModelSkinned(RpClump *)  // tiada rangka: badan = satu kotak
{
    static CColModel *body = box_model(CVector(-0.3f, -0.3f, -1.0f), CVector(0.3f, 0.3f, 0.9f));
    return body;
}

static void check(bool ok, const char *format, ...)
{
    va_list a;
    va_start(a, format);
    printf("%s ", ok ? "PASS" : "FAIL");
    vprintf(format, a);
    printf("\n");
    va_end(a);
    Failed += !ok;
}

static float dist(const CVector &a, const CVector &b)
{
    return (a - b).Magnitude();
}

static CColModel *box_model(const CVector &lo, const CVector &hi)
{
    CColModel *m = new CColModel();
    m->SetBoundBoxMin(lo);
    m->SetBoundBoxMax(hi);
    m->SetBoundOffset(0.5f * (lo + hi));
    m->SetBoundRadius(0.5f * (hi - lo).Magnitude());
    m->AllocateData(0, 1, 0, 0, 0, false);
    m->GetCollisionData()->m_nNoOfBoxes = 1;
    m->GetCollisionData()->m_pBoxArray[0].Set(lo, hi, 0, 0, 255);
    return m;
}

static void feet(CPed *ped, int ms)  // langkah animasi yang sedang main dalam satu frame (animasi ujian tak menggerakkan badan)
{
    const struct
    {
        AnimationId id;
        float speed;
    } steps[] = {{ANIM_STD_WALK, 1.4f}, {ANIM_STD_RUN, 4.2f}, {ANIM_STD_RUNFAST, 6.4f}};
    float speed = 0.0f;
    for (const auto &s : steps)
        if (CAnimBlendAssociation *a = RpAnimBlendClumpGetAssociation((RpClump *)ped->GetRwObject(), s.id))
            speed += s.speed * a->GetBlendAmount();
    ped->m_extractedVelocity = CVector2D(0.0f, speed * ms / 1000.0f);
}

static CBuilding *make_floor(float x, float y, float top)  // 20 x 20 m
{
    CBuilding *b = new CBuilding();
    b->SetModelIndexNoCreate(3001);
    b->SetPosition(CVector(x, y, top - 0.5f));
    CWorld::Add(b);
    return b;
}

static void start_game()
{
    static RwMatrix work[2];
    static RwCamera rw_camera;
    static RwFrame rw_frame;
    CPools::Initialise();
    CReferences::Init();  // tanpa ni penunjuk task kepada benda yang dipadam tak dikosongkan
    CPlaceable::InitMatrixArray();
    CModelInfo::Initialise();
    CTempColModels::Initialise();
    ClumpOffset = AnimPlugin;
    CAnimManager::ms_aAnimAssocGroups = new CAnimBlendAssocGroup[145];
    for (int i = 0; i < 145; ++i)
        CAnimManager::ms_aAnimAssocGroups[i].SetGroupId(i);
    for (int skin : {0, 7, 211})
        CModelInfo::AddPedModel(skin)->SetColModel(&CTempColModels::ms_colModelPed1, false);
    CModelInfo::AddAtomicModel(3001)->SetColModel(box_model(CVector(-10.0f, -10.0f, -0.5f), CVector(10.0f, 10.0f, 0.5f)), false);
    start_streaming();
    for (int skin : {0, 7, 211})
        CStreaming::ms_aInfoForModel[skin].SetStatus(STRINFO_LOADED);
    // data/PedEvent.txt tiada: semua event guna baris pertama penentu akal, yang kosong (= tiada tindak balas)
    memset(CDecisionMakerTypes::GetDecisionMakerTypes()->m_eventIndices, 0, sizeof(CDecisionMakerTypes::GetDecisionMakerTypes()->m_eventIndices));
    CGame::m_pWorkingMatrix1 = &work[0];
    CGame::m_pWorkingMatrix2 = &work[1];
    CTimer::m_snTimeInMilliseconds = 100000;
    CTimer::ms_fTimeStep = 50.0f / 30.0f;
    rw_camera.object.object.parent = &rw_frame;
    rw_camera.nearPlane = 0.3f;
    rw_camera.farPlane = 1000.0f;
    Scene.camera = &rw_camera;
    TheCamera.m_pRwCamera = &rw_camera;
    TheCamera.Init();
    TheCamera.m_pRwCamera = &rw_camera;
    Own = new CPed(PEDTYPE_PLAYER1);
    Own->m_pPedStats = ped_stats();
    Own->SetModelIndexNoCreate(0);
    Own->SetPosition(CVector(100.0f, 90.0f, 21.0f));
    Own->SetOrientation(0.0f, 0.0f, 0.0f);
    Own->GetPedIntelligence()->AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);
    Own->m_pPlayerData = &CWorld::Players[0].PlayerPedData;
    Own->m_pPlayerData->AllocateData();
    CWorld::Players[0].pPed = (CPlayerPed *)Own;
    CWorld::Players[0].MaxHealth = 100;
    CWorld::Players[0].bCanDoDriveBy = true;  // CPlayerInfo::Clear
}
