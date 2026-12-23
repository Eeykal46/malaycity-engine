// C++, tools/gta_harness/actor_check.cpp, Linux x86_64 (dibina oleh run.sh).
// S18a: jambatan aktor (actor_gta.cpp, combat_gta.cpp, player_gta.cpp, pintu #38 + #145) atas ped GTA SEBENAR:
// CCivilianPed, CWorld::Process (fizik + kolisi + akal ped), event rosak, task mati. Model dan animasi tiada fail data:
// klump kosong, dan setiap animasi 1 saat tanpa rangka (masa, adunan dan panggilan balik tetap kod GTA sebenar).
// Keluar 1 kalau ada yang gagal.
#define protected public  // ped dan model dibina dengan tangan
#define private public
#include "tools/gta_harness/harness.h"
#include "tools/gta_harness/streaming_start.h"

#include "mc/samp/core/combat.h"
#include "mc/samp/core/game.h"
#include "mc/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Animation/AnimBlendAssocGroup.h"
#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimBlendClumpData.h"
#include "Code/Animation/AnimBlendHierarchy.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Audio/AEPedAudioEntity.h"
#include "Code/Audio/AudioEngine.h"
#include "Code/Audio/AEPedWeaponAudioEntity.h"
#include "Code/Buildings/Building.h"
#include "Code/Buildings/IplStore.h"
#include "Code/Collision/ColModel.h"
#include "Code/Collision/ColPoint.h"
#include "Code/Collision/ColStore.h"
#include "Code/Collision/TempColModels.h"
#include "Code/Control/script.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/Effects/fx.h"
#include "Code/Event/Events.h"
#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Peds/copped.h"
#include "Code/Peds/population.h"
#include "Code/Renderer/Streaming.h"
#include "Code/RwStuff/setup.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskPlayer.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Weapons/Weapon.h"

#include <chrono>
#include <map>
#include <string>
#include <vector>

namespace game = mcsamp::game;

// jam jambatan = jam game
namespace std
{
namespace chrono
{
inline namespace _V2
{
steady_clock::time_point steady_clock::now() noexcept
{
    return time_point(duration((int64_t)CTimer::m_snTimeInMilliseconds * 1000000));
}
}  // namespace _V2
}  // namespace chrono
}  // namespace std

static CPed *Own, *Remote;
static bool SaMp = true;
static bool AreaLoaded = true;
static int BackSeen;  // berapa kali dia dinaikkan semula
static int Failed;

struct Hit
{
    uint16_t id;
    float amount;
    uint32_t weapon, part;
};
static std::vector<Hit> Hits;  // apa yang teras akan hantar (RPC 177)
static std::vector<mcsamp::Bullet> Bullets;  // (paket 206)

// ---- apa yang teras + jambatan lain biasanya beri
namespace mcsamp
{
void actor_local_damage(uint16_t id, float amount, uint32_t weapon, uint32_t bodypart)
{
    Hits.push_back({id, amount, weapon, bodypart});
}
void combat_local_bullet(const Bullet &b)
{
    Bullets.push_back(b);
}
namespace game
{
CPed *remote_ped_of(uint16_t id)
{
    return id == 1 ? Remote : nullptr;
}
int32_t remote_id_of(const CPed *ped)
{
    return ped && ped == Remote ? 1 : -1;
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return SaMp;
}
extern "C" int mc_samp_remote_ped(const void *entity)
{
    return entity && entity == Remote;
}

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

void CPed::SetModelIndex(uint32 index)
{
    static CPedStats stats;
    SetModelIndexNoCreate(index);
    m_nFlags.bIsVisible = true;
    m_pPedStats = &stats;
    SetPedDefaultDecisionMaker();
    m_pRwObject = (RwObject *)new_clump();
    m_motionAnimGroup = ANIM_STD_PED;
    CAnimManager::AddAnimation((RpClump *)m_pRwObject, m_motionAnimGroup, ANIM_STD_IDLE);
}

static CAnimBlendHierarchy *hierarchy(const std::string &name)  // setiap nama satu animasi 1 saat
{
    static std::map<std::string, CAnimBlendHierarchy *> all;
    CAnimBlendHierarchy *&h = all[name];
    if (!h)
    {
        h = new CAnimBlendHierarchy();
        h->m_fTotalTime = 1.0f;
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
        for (int i = 0; i < d.numReqAnims; ++i)  // bendera dari jadual GTA sebenar
            if (d.aAnimDesc[i].id == (int)id)
                a->SetFlag(d.aAnimDesc[i].defaultFlags);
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
    static CPedStats stats;
    CPools::Initialise();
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
    Own->m_pPedStats = &stats;
    Own->SetModelIndexNoCreate(0);
    Own->SetPosition(CVector(100.0f, 90.0f, 21.0f));
    Own->SetOrientation(0.0f, 0.0f, 0.0f);
    Own->GetPedIntelligence()->AddTaskDefault(new CTaskSimplePlayerOnFoot(), false);
    Own->m_pPlayerData = &CWorld::Players[0].PlayerPedData;
    Own->m_pPlayerData->AllocateData();
    CWorld::Players[0].pPed = (CPlayerPed *)Own;
    CWorld::Players[0].MaxHealth = 100;
}

static void step(int frames = 1)
{
    while (frames-- > 0)
    {
        CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
        CTimer::m_snTimeInMilliseconds += 33;
        CTimer::m_FrameCounter++;
        game::actors_frame();
        CWorld::Process();
        game::actors_after_process();
        if (CPed *p = game::actor_ped_of(24))
        {
            static float last;
            BackSeen += p->GetPosition().z > last + 0.3f && last != 0.0f;
            last = p->GetPosition().z;
        }
    }
}

static mcsamp::game::ActorInfo info(uint16_t id, float x, float y, float z, float angle = 90.0f, float health = 100.0f, bool invulnerable = false)
{
    mcsamp::game::ActorInfo a;
    a.id = id;
    a.skin = 211;
    a.pos[0] = x;
    a.pos[1] = y;
    a.pos[2] = z;
    a.angle = angle;
    a.health = health;
    a.invulnerable = invulnerable;
    return a;
}

static void standing()
{
    printf("---- create, stand, turn, animate\n");
    make_floor(100.0f, 100.0f, 20.0f);
    check(game::actor_create(info(5, 100.0f, 100.0f, 21.0f)) == game::ActorResult::Created && game::actor_exists(5), "created");
    CPed *p = game::actor_ped_of(5);
    check(p->GetModelIndex() == 211 && p->GetPedType() == PEDTYPE_CIVFEMALE && p->GetCharCreatedBy() == MISSION_CHAR &&
              p->m_nPedFlags.bNoCriticalHits && p->m_nHealth == 100.0f && game::actor_id_of(p) == 5 && CPopulation::ms_nTotalMissionPeds == 1,
          "skin 211, type 5, mission ped, 100 health, no one-shot kills");
    check(!p->m_nPhysicalFlags.bNotDamagedByBullets && p->m_nPhysicalFlags.bNotDamagedByCollisions, "normal actor: only cars cannot hurt him");
    step(300);
    check(dist(p->GetPosition(), CVector(100.0f, 100.0f, 21.0f)) < 0.05f && p->GetIsStanding(), "10 s: stands on his floor, %.3f m moved",
          dist(p->GetPosition(), CVector(100.0f, 100.0f, 21.0f)));
    check(std::fabs(p->GetHeading() - 1.5708f) < 0.01f, "faces 90 degrees");
    game::actor_angle(5, 200.0f);
    step(90);
    check(std::fabs(std::remainder(p->GetHeading() - 200.0f * 0.0174533f, 6.2831853f)) < 0.02f, "turns by himself to 200 degrees (%.1f)",
          p->GetHeading() * 57.29578f);
    mcsamp::game::Animation a;
    snprintf(a.lib, sizeof(a.lib), "PED");
    snprintf(a.name, sizeof(a.name), "IDLE_CHAT");
    a.loop = true;
    check(game::animation(game::ActorPeds + 5, a) == game::AnimResult::Played, "ApplyActorAnimation accepted");
    step(150);
    check(plays(p, "IDLE_CHAT"), "a loop still plays after 5 s");
    game::clear_animation(game::ActorPeds + 5);
    step(60);
    check(!plays(p, "IDLE_CHAT") && dist(p->GetPosition(), CVector(100.0f, 100.0f, 21.0f)) < 0.05f, "ClearActorAnimations stops it");
    snprintf(a.name, sizeof(a.name), "WAVE");
    a.loop = false;
    game::animation(game::ActorPeds + 5, a);
    step(15);
    const bool started = plays(p, "WAVE");
    step(90);
    check(started && !plays(p, "WAVE"), "a single animation ends by itself");
    check(game::animation(game::ActorPeds + 6, a) == game::AnimResult::Invalid, "no actor 6: no animation");
    const float to[3] = {104.0f, 97.0f, 21.0f};
    game::actor_position(5, to);
    step(30);
    check(dist(p->GetPosition(), CVector(104.0f, 97.0f, 21.0f)) < 0.05f, "SetActorPos");
}

static void hit(uint16_t id, CEntity *by, eWeaponType weapon, int amount, ePedPieceTypes piece)
{
    CWeapon::GenerateDamageEvent(game::actor_ped_of(id), by, weapon, amount, piece, 0);
}

static void damage()
{
    printf("---- damage (door #38)\n");
    CPed *p = game::actor_ped_of(5);
    const CVector place = p->GetPosition();
    game::actor_create(info(9, 95.0f, 95.0f, 21.0f));
    Remote = game::actor_ped_of(9);
    Hits.clear();
    hit(5, Own, WEAPONTYPE_DESERT_EAGLE, 70, PED_SPHERE_HEAD);
    check(Hits.size() == 1 && Hits[0].id == 5 && Hits[0].amount == 70.0f && Hits[0].weapon == WEAPONTYPE_DESERT_EAGLE && Hits[0].part == PED_SPHERE_HEAD,
          "my shot is reported once with the raw damage (%d, %.1f)", (int)Hits.size(), Hits.empty() ? 0.0f : Hits[0].amount);
    check(p->m_nHealth == 100.0f, "his health does not change");
    hit(5, Own, WEAPONTYPE_UNARMED, 5, PED_SPHERE_CHEST);
    check(Hits.size() == 2 && Hits[1].weapon == WEAPONTYPE_UNARMED && Hits[1].amount > 0.0f, "my punch too");
    hit(5, Remote, WEAPONTYPE_DESERT_EAGLE, 70, PED_SPHERE_HEAD);
    hit(5, NULL, WEAPONTYPE_EXPLOSION, 200, PED_SPHERE_CHEST);
    hit(5, NULL, WEAPONTYPE_FALL, 200, PED_SPHERE_CHEST);
    check(Hits.size() == 2 && p->m_nHealth == 100.0f, "shots of others, explosions and falls: nothing is sent, health stays");
    step(300);
    check(p->IsAlive() && p->m_nHealth == 100.0f && game::actor_exists(5) && dist(p->GetPosition(), place) < 3.0f,
          "10 s later: alive, %.2f m away from his place", dist(p->GetPosition(), place));

    game::actor_create(info(6, 97.0f, 103.0f, 21.0f, 0.0f, 100.0f, true));
    CPed *strong = game::actor_ped_of(6);
    Hits.clear();
    for (eWeaponType w : {WEAPONTYPE_DESERT_EAGLE, WEAPONTYPE_UNARMED, WEAPONTYPE_EXPLOSION, WEAPONTYPE_FLAMETHROWER})
        hit(6, Own, w, 70, PED_SPHERE_CHEST);
    check(Hits.empty() && strong->m_nHealth == 100.0f, "invulnerable: no damage at all");
    step(30);
    const CVector before = strong->GetPosition(), soft = p->GetPosition();
    for (int i = 0; i < 30; ++i)  // sesuatu menolak mereka 3 m/s: laju dari perlanggaran, selepas ProcessControl
        for (CPed *q : {strong, p})
        {
            q->ProcessControl();
            q->m_vecMoveSpeed = CVector(0.06f, 0.0f, 0.0f);
            q->ProcessCollision();
            game::actors_after_process();
        }
    check(dist(strong->GetPosition(), before) < 0.001f && dist(p->GetPosition(), soft) > 2.0f,
          "something pushes them for 1 s: a normal actor moves %.1f m, an invulnerable one %.3f m", dist(p->GetPosition(), soft),
          dist(strong->GetPosition(), before));
    step(30);
    check(strong->GetIsStanding() && strong->IsAlive(), "he still stands normally");
}

// tembakan kita: garis GTA sebenar jumpa sasaran, CWeapon::DoBulletImpact (pintu #37) -> paket 206
static const mcsamp::Bullet &shoot(const CVector &from, const CVector &to)
{
    CColPoint point;
    CEntity *hit = NULL;
    CVector origin = from, end = to;
    Bullets.clear();
    if (!CWorld::ProcessLineOfSight(origin, end, point, hit, true, true, true, true, true, false, false, true))
        hit = NULL;
    CWeapon weapon(WEAPONTYPE_DESERT_EAGLE, 50);
    weapon.DoBulletImpact(Own, hit, &origin, &end, &point, 0);
    static const mcsamp::Bullet none;
    return Bullets.empty() ? none : Bullets.back();
}

static void bullets()
{
    printf("---- my bullets (door #37)\n");
    const mcsamp::game::ObjectPose pose = {{100.0f, 100.0f, 60.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {}};
    const bool made = game::object_create(12, 3001, pose) && game::object_entity(12);
    const mcsamp::Bullet object = shoot(CVector(101.0f, 98.0f, 65.0f), CVector(101.0f, 98.0f, 40.0f));
    check(made && Bullets.size() == 1 && object.type == 3 && object.id == 12 && std::fabs(object.offset[0] - 1.0f) < 0.01f &&
              std::fabs(object.offset[1] + 2.0f) < 0.01f && std::fabs(object.offset[2] - 0.5f) < 0.01f && std::fabs(object.hit[2] - 60.5f) < 0.01f,
          "a server object: type %d id %d, offset (%.2f, %.2f, %.2f)", (int)object.type, (int)object.id, object.offset[0], object.offset[1],
          object.offset[2]);
    game::object_destroy(12);
    game::object_create(0, 3001, pose);
    check(shoot(CVector(101.0f, 98.0f, 65.0f), CVector(101.0f, 98.0f, 40.0f)).type == 0 && Bullets.size() == 1, "object 0 does not exist for SA-MP: the world");
    game::object_destroy(0);
    const mcsamp::Bullet floor = shoot(CVector(101.0f, 98.0f, 65.0f), CVector(101.0f, 98.0f, 10.0f));
    check(floor.type == 0 && floor.id == 0xFFFF && std::fabs(floor.offset[2] - 20.0f) < 0.01f, "the map: type %d, offset = the point (z %.2f)", (int)floor.type,
          floor.offset[2]);
    const CVector man = Remote->GetPosition();
    const mcsamp::Bullet player = shoot(man + CVector(0.0f, 6.0f, 0.0f), man - CVector(0.0f, 6.0f, 0.0f));
    check(player.type == 1 && player.id == 1, "another player: type %d id %d", (int)player.type, (int)player.id);
}

static void death()
{
    printf("---- health 0\n");
    CPed *p = game::actor_ped_of(5);
    Hits.clear();
    game::actor_health(5, 40.0f);
    check(p->m_nHealth == 40.0f && p->IsAlive(), "SetActorHealth 40");
    game::actor_health(5, 0.0f);
    step(90);
    check(!p->IsAlive() && p->GetPedState() == PED_DEAD && p->m_nHealth == 0.0f && Hits.empty(), "SetActorHealth 0: dies, state %d, health %.0f, no report",
          (int)p->GetPedState(), p->m_nHealth);
    check(!p->m_nPedFlags.bRemoveHead, "his head stays on");
    hit(5, Own, WEAPONTYPE_DESERT_EAGLE, 70, PED_SPHERE_CHEST);
    check(Hits.empty(), "shots at the body are not reported");
    game::actor_health(5, 80.0f);
    step(300);
    check(!p->IsAlive() && game::actor_exists(5), "health afterwards does not wake him up, the body stays");
    check(game::actor_create(info(5, 104.0f, 97.0f, 21.0f)) == game::ActorResult::Created && game::actor_ped_of(5)->IsAlive(), "shown again: alive");
    game::actor_create(info(7, 92.0f, 97.0f, 21.0f, 0.0f, 0.0f));
    step(90);
    check(!game::actor_ped_of(7)->IsAlive(), "shown with health 0: lies there dead");
    game::actor_create(info(8, 92.0f, 100.0f, 21.0f, 0.0f, 0.0f, true));
    step(90);
    check(!game::actor_ped_of(8)->IsAlive(), "the same when he is invulnerable");
}

static void ground()
{
    printf("---- floor that is not there yet\n");
    game::actor_create(info(20, 300.0f, 300.0f, 51.0f));
    CPed *p = game::actor_ped_of(20);
    mcsamp::game::Animation a;
    snprintf(a.lib, sizeof(a.lib), "PED");
    snprintf(a.name, sizeof(a.name), "IDLE_CHAT");
    a.loop = true;
    game::animation(game::ActorPeds + 20, a);
    step(300);
    check(dist(p->GetPosition(), CVector(300.0f, 300.0f, 51.0f)) < 0.01f && plays(p, "IDLE_CHAT"), "nothing below: stays in the air at his place, his animation plays");
    game::actor_health(20, 0.0f);
    step(60);
    check(p->IsAlive() && plays(p, "IDLE_CHAT"), "health 0 while a server animation loops: it goes on (GTA ignores every event then, SA-MP too)");
    game::actor_health(20, 100.0f);
    game::clear_animation(game::ActorPeds + 20);
    game::actor_health(20, 0.0f);
    step(60);
    check(!p->IsAlive() && dist(p->GetPosition(), CVector(300.0f, 300.0f, 51.0f)) < 0.01f, "without the animation: dies, still in the air");
    game::actor_create(info(20, 300.0f, 300.0f, 51.0f));
    p = game::actor_ped_of(20);
    Own->SetPosition(CVector(310.0f, 290.0f, 51.0f));
    step(30);
    AreaLoaded = false;
    make_floor(300.0f, 300.0f, 50.0f);
    step(30);
    check(!p->GetUsesCollision(), "floor there, area still loading: waits");
    AreaLoaded = true;
    step(30);
    check(p->GetUsesCollision() && p->GetIsStanding() && dist(p->GetPosition(), CVector(300.0f, 300.0f, 51.0f)) < 0.05f,
          "loaded: stands on it (z %.3f, collision %d, standing %d)", p->GetPosition().z, (int)p->GetUsesCollision(), (int)p->GetIsStanding());
    game::actor_create(info(21, 330.0f, 300.0f, 51.0f));
    step(30);
    AreaLoaded = false;
    make_floor(330.0f, 300.0f, 50.0f);
    step(150);
    AreaLoaded = true;
    check(game::actor_ped_of(21)->GetUsesCollision(), "area that never finishes loading: 3 s, then the floor is enough");

    make_floor(400.0f, 400.0f, 10.0f);  // tanah peta; lantai rumah (objek server) 20 m di atasnya belum ada
    game::actor_create(info(22, 400.0f, 400.0f, 31.0f));
    p = game::actor_ped_of(22);
    step(150);
    check(p->GetPosition().z < 12.0f && p->m_nHealth == 100.0f && p->IsAlive(), "only the map ground below: he falls (z %.1f), unhurt", p->GetPosition().z);
    make_floor(400.0f, 400.0f, 30.0f);
    step(60);
    check(dist(p->GetPosition(), CVector(400.0f, 400.0f, 31.0f)) < 0.05f && p->GetIsStanding(), "his floor arrives: put back on it (z %.2f)", p->GetPosition().z);
    make_floor(430.0f, 400.0f, 10.0f);  // lantai pelayan cuma 0.8 m di atas tanah
    game::actor_create(info(23, 430.0f, 400.0f, 11.8f));
    step(60);
    const float low = game::actor_ped_of(23)->GetPosition().z;
    make_floor(430.0f, 400.0f, 10.8f);
    step(60);
    check(low < 11.1f && std::fabs(game::actor_ped_of(23)->GetPosition().z - 11.8f) < 0.05f, "a floor only 0.8 m higher: also put back (z %.2f -> %.2f)", low,
          game::actor_ped_of(23)->GetPosition().z);
    make_floor(460.0f, 400.0f, 10.0f);  // skrip letak dia 0.7 m terlalu tinggi
    game::actor_create(info(24, 460.0f, 400.0f, 11.7f));
    BackSeen = 0;
    step(150);
    check(std::fabs(game::actor_ped_of(24)->GetPosition().z - 11.0f) < 0.05f && BackSeen == 0, "placed 0.7 m too high by the script: drops once and stays");
    const float up[3] = {400.0f, 400.0f, 95.0f};
    game::actor_position(22, up);
    step(300);
    check(p->GetPosition().z < 32.0f && p->GetPosition().z > 30.0f, "SetActorPos in the air above a floor: he falls on it");
}

static void pools()
{
    printf("---- pools, targets, removal\n");
    CPlayerPed *me = (CPlayerPed *)Own;
    me->m_pEntLockOnTarget = game::actor_ped_of(5);
    check(game::local_target_actor() == 5 && game::local_target() == -1, "locked on an actor: reported as an actor, not as a player");
    me->m_pEntLockOnTarget = Remote;
    check(game::local_target() == 1, "locked on a player");
    me->m_pEntLockOnTarget = NULL;
    check(game::local_target_actor() == -1, "locked on nobody");
    game::BodyBounds b;
    check(game::camera_body(game::CameraBody::Actor, 5, b) && b.radius > 0.5f && b.radius < 1.5f && !game::camera_body(game::CameraBody::Actor, 700, b),
          "camera target size %.2f m", b.radius);

    int made = 0;
    for (uint16_t id = 100; id < 600; ++id)
        if (game::actor_create(info(id, 80.0f + id % 40, 80.0f + id / 40, 40.0f)) == game::ActorResult::Created)
            ++made;
    const int used = CPools::GetPedPool().GetNoOfUsedSpaces();
    check(made > 200 && used == CPools::GetPedPool().GetSize() && !game::actor_exists(599), "%d more actors until GTA's %d peds are used, then \"later\"", made, used);
    int high = 0, seen = 0;
    for (uint16_t id = 100; id < 600; ++id)
        if (CPed *q = game::actor_ped_of(id))
        {
            high += CPools::GetPedPool().GetJustIndex(q) >= 140;
            seen += q->IsPointerValid();
        }
    check(high > 50 && seen == made, "all of them count as valid peds, also the %d above the old limit of 140 (door #145)", high);
    step(30);
    SaMp = false;
    seen = 0;
    for (uint16_t id = 100; id < 600; ++id)
        if (CPed *q = game::actor_ped_of(id))
            seen += q->IsPointerValid();
    SaMp = true;
    check(seen == made - high, "without SA-MP the original rule stays");
    CWorld::Players[0].pPed->m_pEntLockOnTarget = game::actor_ped_of(120);
    for (uint16_t id = 0; id < 600; ++id)
        if (id != 9)
            game::actor_destroy(id);
    CWorld::Players[0].pPed->m_pEntLockOnTarget = NULL;
    step(5);
    check(CPools::GetPedPool().GetNoOfUsedSpaces() == 2 && CPopulation::ms_nTotalMissionPeds == 1 && !game::actor_exists(120) &&
              game::actor_id_of(Own) == -1,
          "all removed: %d peds left, %d mission peds", CPools::GetPedPool().GetNoOfUsedSpaces(), CPopulation::ms_nTotalMissionPeds);
    game::actor_destroy(1000);
    game::actor_position(1000, info(0, 1.0f, 2.0f, 3.0f).pos);
    game::actor_health(1000, 0.0f);
    game::actor_angle(1000, 5.0f);
    mcsamp::game::ActorInfo bad = info(30, 100.0f, 100.0f, 21.0f);
    bad.skin = 74;
    check(game::actor_create(bad) == game::ActorResult::NoSkin && game::actor_create(info(1000, 0, 0, 0)) == game::ActorResult::NoSkin, "no such skin, no such id");
    game::actor_create(info(31, 100.0f, 100.0f, 21.0f));
    CTheScripts::RemoveThisPed(game::actor_ped_of(31));
    step(5);
    check(!game::actor_exists(31), "removed by GTA: seen as gone");
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    standing();
    damage();
    bullets();
    death();
    ground();
    pools();
    printf("actor_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
