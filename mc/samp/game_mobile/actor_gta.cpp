// C++, mc/samp/game_mobile/actor_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// S18a aktor server (teras actors.cpp). Sama turutan dengan SA-MP PC: CREATE_CHAR jenis 5 (CCivilianPed MISSION_CHAR, task
// lalai berdiri), arah, tiada tembakan maut, DECISION_MAKER_PED_EMPTY (tiada akal: tak lari, tak lawan), nyawa, lepas tu
// SET_CHAR_PROOFS (kebal = semua; biasa = perlanggaran sahaja). Reaksi GTA lain dibiar macam PC: tersentak bila ditembak,
// ditolak, ditiup letupan. Nyawa dia tak pernah turun di sini: pintu #38 batalkan setiap rosak, dan hanya rosak dari kita
// dilapor (RPC 177).
// Aktor kebal tak boleh ditolak: PC pulihkan kedudukan + laju mendatar dalam CCivilianPed::ProcessControl (kereta masih boleh
// anjak dia sikit); di sini di hujung CGame::Process, selepas perlanggaran, jadi dia tepat di tempat server.
// Lebih dari PC: aktor tak jatuh tembus lantai. Server tunjuk aktor sampai ~200 m, sebelum kolisi kawasan dimuat atau
// sebelum objek lantai peta server dicipta. Selagi tiada lantai di bawahnya dia digantung di tempatnya (tiada graviti dan
// kolisi: GTA tak main animasi jatuh, animasi server tetap jalan).
#include "../core/actors.h"
#include "../core/game.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Collision/ColPoint.h"
#include "Code/Control/script.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Event/Events.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/copped.h"  // CPool<CPed, CCopPed>: saiz storan kolam ped
#include "Code/Peds/population.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Task/TaskBasic.h"

#include <chrono>
#include <cmath>

namespace
{
constexpr uint32 GroundCheckMs = 200;
constexpr uint32 AreaLoadMs = 3000;     // kolisi kawasan masih "belum dimuat" selama ni walau lantai ada: lantai cukup
constexpr float GroundDepth = 100.0f;   // m: tiada lantai sedalam ni = tergantung
constexpr float Feet = 1.0f;            // m tengah ped ke tapak kaki
constexpr float Step = 0.3f;            // m: lantai di tempat asal lebih tinggi dari ni = dia jatuh sebelum lantai tu dicipta
constexpr float Radians = 3.14159265f / 180.0f;

struct ActorPed
{
    int32 handle = -1;       // indeks kolam ped GTA
    CVector home;            // tempat dari server
    CVector rest;            // tempat terakhir dia berdiri (boleh ditolak dari tempat asal)
    bool held = false;       // digantung: tiada lantai
    bool fixed = false;      // kebal: tak boleh ditolak
    uint32 held_ms = 0, check_ms = 0;
};
ActorPed Actors[mcsamp::ActorIds];
unsigned HoldLogs, BackLogs;

uint32 now_ms()
{
    return (uint32)std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

CPed *ped_at(uint16_t id)
{
    return id < mcsamp::ActorIds && Actors[id].handle >= 0 ? CPools::GetPedPool().GetAt(Actors[id].handle) : NULL;
}

bool floor_below(const CVector &from, float depth, float *height = NULL)
{
    CColPoint point;
    CEntity *hit = NULL;
    if (!CWorld::ProcessVerticalLine(from, from.z - depth, point, hit, true, false, false, true, false, false, NULL))
        return false;
    if (height)
        *height = point.GetPosition().z;
    return true;
}

void hold(uint16_t id, CPed *ped, uint32 now)
{
    ActorPed &a = Actors[id];
    a.held = true;
    a.held_ms = now;
    ped->Teleport(a.rest, false);
    ped->SetUsesCollision(false);
    ped->m_nPhysicalFlags.bDoGravity = false;
    if (++HoldLogs <= 20)
        mc_samp_log("actor %u: no ground below (%.1f, %.1f, %.1f) yet, kept in place", (unsigned)id, a.rest.x, a.rest.y, a.rest.z);
}

void check_ground(uint16_t id, CPed *ped, uint32 now)
{
    ActorPed &a = Actors[id];
    a.check_ms = now;
    const CVector pos = ped->GetPosition();
    if (a.held)
    {
        if (!floor_below(a.rest, GroundDepth) || (!mcsamp::game::ground_ready(ped) && now - a.held_ms < AreaLoadMs))
            return;
        a.held = false;
        ped->SetUsesCollision(true);
        ped->m_nPhysicalFlags.bDoGravity = true;
        return;
    }
    if (!ped->IsAlive())
        return;  // mayat: GTA sendiri matikan kolisi dia
    if (!floor_below(pos, GroundDepth))
        return hold(id, ped, now);
    if (ped->GetIsStanding())
        a.rest = pos;
    const CVector up = a.home - pos;
    float floor = 0.0f;
    if (up.z > Step && up.x * up.x + up.y * up.y < 1.0f && floor_below(a.home, Feet + 0.5f, &floor) && floor > pos.z - Feet + Step)
    {
        a.rest = a.home;
        ped->Teleport(a.home, false);
        if (++BackLogs <= 20)
            mc_samp_log("actor %u: fell %.1f m before its floor was there, put back", (unsigned)id, up.z);
    }
}

// SA-MP PC: 0 ke bawah = arahan 0321 EXPLODE_CHAR_HEAD. Rosaknya dibatalkan (pintu #38), jadi kepala tak pecah: dia jatuh
// mati sebab nyawa sudah 0 masa event rosak dijawab
void set_health(CPed *ped, float health)
{
    ped->m_nHealth = health;
    if (health > 0.0f)
        return;
    CPedDamageResponseCalculator damage(NULL, 1000.0f, WEAPONTYPE_SNIPERRIFLE, PED_SPHERE_HEAD, false);
    CEventDamage event(NULL, CTimer::GetTimeInMilliseconds(), WEAPONTYPE_SNIPERRIFLE, PED_SPHERE_HEAD, 0, false, false);
    if (event.AffectsPed(ped))
        damage.ComputeDamageResponse(ped, event.GetDamageResponseData(), true);
    else
        event.GetDamageResponseData().SetDamageCalculated();
    ped->GetPedIntelligence()->AddEvent(event, false);
}

void set_proofs(CPed *ped, bool invulnerable)
{
    ped->m_nPhysicalFlags.bNotDamagedByBullets = invulnerable;
    ped->m_nPhysicalFlags.bNotDamagedByFlames = invulnerable;
    ped->m_nPhysicalFlags.bIgnoresExplosions = invulnerable;
    ped->m_nPhysicalFlags.bNotDamagedByCollisions = true;
    ped->m_nPhysicalFlags.bNotDamagedByMelee = invulnerable;
}
}  // namespace

namespace mcsamp
{
namespace game
{
ActorResult actor_create(const ActorInfo &a)
{
    if (a.id >= ActorIds || !is_ped_skin(a.skin))
        return ActorResult::NoSkin;
    actor_destroy(a.id);
    if (!ped_room() || !load_ped_model(a.skin))
        return ActorResult::Later;
    CCivilianPed *ped = new CCivilianPed(PEDTYPE_CIVFEMALE, a.skin);  // jenis 5 untuk semua skin, macam PC
    ped->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
    ped->SetCharCreatedBy(MISSION_CHAR);
    ped->m_nPedFlags.bAllowMedicsToReviveMe = false;
    ped->SetPosition(CVector(a.pos[0], a.pos[1], a.pos[2]));
    ped->SetOrientation(0.0f, 0.0f, 0.0f);
    CWorld::Add(ped);
    CPopulation::ms_nTotalMissionPeds++;
    CStreaming::SetMissionDoesntRequireModel(a.skin);
    ActorPed &p = Actors[a.id];
    p = ActorPed();
    p.handle = CPools::GetPedPool().GetIndex(ped);
    p.home = p.rest = ped->GetPosition();
    p.fixed = a.invulnerable;
    const float heading = a.angle * Radians;
    ped->SetHeading(heading);
    ped->m_fCurrentHeading = heading;
    ped->m_fDesiredHeading = heading;
    ped->m_nPedFlags.bNoCriticalHits = true;
    ped->GetPedIntelligence()->SetPedDecisionMakerType(CDecisionMakerTypes::DECISION_MAKER_PED_EMPTY);
    set_proofs(ped, a.invulnerable);  // sebelum nyawa: event mati aktor kebal yang ditanda "sudah dikira" tetap dijawab
    set_health(ped, a.health);
    check_ground(a.id, ped, now_ms());
    return ActorResult::Created;
}

void actor_destroy(uint16_t id)
{
    if (id >= ActorIds)
        return;
    if (CPed *ped = ped_at(id))
        CTheScripts::RemoveThisPed(ped);
    Actors[id] = ActorPed();
}

bool actor_exists(uint16_t id)
{
    return ped_at(id) != NULL;
}

void actor_position(uint16_t id, const float pos[3])
{
    CPed *ped = ped_at(id);
    if (!ped)
        return;
    ActorPed &a = Actors[id];
    a.home = a.rest = CVector(pos[0], pos[1], pos[2]);
    ped->Teleport(a.home, false);
    check_ground(id, ped, now_ms());
}

void actor_angle(uint16_t id, float degrees)
{
    if (CPed *ped = ped_at(id))
        ped->m_fDesiredHeading = degrees * Radians;
}

void actor_health(uint16_t id, float health)
{
    if (CPed *ped = ped_at(id))
        set_health(ped, health);
}

void actors_frame()
{
    const uint32 now = now_ms();
    for (int i = 0; i < ActorIds; ++i)
    {
        const uint16_t id = (uint16_t)i;
        if (Actors[i].handle < 0 || now - Actors[i].check_ms < GroundCheckMs)
            continue;
        if (CPed *ped = ped_at(id))
            check_ground(id, ped, now);
    }
}

void actors_after_process()
{
    for (int i = 0; i < ActorIds; ++i)
    {
        CPed *ped = Actors[i].fixed ? ped_at((uint16_t)i) : NULL;
        if (!ped)
            continue;
        const CVector &home = Actors[i].home, at = ped->GetPosition();
        ped->m_vecMoveSpeed.x = ped->m_vecMoveSpeed.y = 0.0f;
        if (at.x == home.x && at.y == home.y)
            continue;
        ped->SetPosition(CVector(home.x, home.y, at.z));
        ped->UpdateRwMatrix();
        ped->UpdateRwFrame();
    }
}

CPed *actor_ped_of(uint16_t id)
{
    return ped_at(id);
}

int32_t actor_id_of(const CPed *ped)
{
    if (!ped || !CPools::GetPedPool().IsValidPtr((CPed *)ped))
        return -1;
    const int32 handle = CPools::GetPedPool().GetIndex((CPed *)ped);
    for (int i = 0; i < ActorIds; ++i)
        if (Actors[i].handle == handle)
            return i;
    return -1;
}
}  // namespace game
}  // namespace mcsamp
