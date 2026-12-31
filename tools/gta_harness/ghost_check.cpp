// C++, tools/gta_harness/ghost_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Siapa boleh ditembusi dan siapa boleh ditembak. open.mp TogglePlayerGhostMode menukar aksi khas dalam paket 207 dia jadi 3
// (masuk kenderaan): orang dan kenderaan lalu menembusinya, tanah dan peluru tidak. Pemain yang menumpang kenderaan / objek pun
// tiada kolisi, tapi peluru mesti kena dia. Ped, fizik, kereta dan CWeapon GTA SEBENAR; paket dibuat di sini.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/vehicles.h"
#include "tools/gta_harness/weapons.h"

#include "source/samp/core/combat.h"
#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Objects/ObjectData.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Task/TaskAttack.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskCarAccessories.h"
#include "Code/Task/TaskGoTo.h"
#include "Code/Task/TaskManager.h"
#include "Code/Weapons/BulletInfo.h"
#include "Code/Weapons/Weapon.h"

#include <chrono>
#include <vector>

using mcsamp::OnFoot;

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

static std::vector<mcsamp::Bullet> Bullets;  // paket 206 yang akan dihantar
static int Hurt = -1;                        // pemain dalam RPC 115 terakhir (pemandu tak menghantar 206, macam SA-MP PC)
static mcsamp::ServerSettings Server;
namespace mcsamp
{
const ServerSettings &settings()
{
    return Server;
}
const Player &player(int)
{
    static Player p;
    return p;
}
void combat_local_bullet(const Bullet &b)
{
    Bullets.push_back(b);
}
bool combat_local_damage(bool taking, uint16_t other, float, uint32_t, uint32_t)
{
    Hurt = taking ? -1 : other;
    return true;
}
namespace game
{
void head_look_local(uint32)  // ped ujian tiada tulang
{
}
void head_look_remote(uint16_t, CPed *, uint32)
{
}
bool ground_ready(CPhysical *)
{
    return true;
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}
extern "C" void mc_samp_after_physics(void)
{
    game::remote_surf_after_physics();
}

void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}
void CAutomobile::dmgDrawCarCollidingParticles(const CVector &, float, eWeaponType)
{
}
void CWeapon::CheckForShootingVehicleOccupant(CEntity **, CColPoint *, eWeaponType, const CVector &, const CVector &)  // tiada tulang kepala
{
}
void CWeapon::AddGunshell(CEntity *, CVector const &, CVector2D const &, float)
{
}

// badan yang boleh ditumbuk: satu sfera di dada (tiada rangka), dan siapa yang kena
static CPed *Chest, *Punched;
CColModel *CPedModelInfo::AnimatePedColModelSkinnedWorld(RpClump *)
{
    static CColModel *model = new CColModel();
    if (!model->m_pColData)
    {
        model->m_pColData = new CCollisionData();
        model->m_pColData->m_pSphereArray = new CColSphere();
        model->m_pColData->m_nNoOfSpheres = 1;
    }
    model->m_pColData->m_pSphereArray->Set(0.35f, Chest->GetPosition() + CVector(0.0f, 0.0f, 0.4f), 0, 0, 255);
    return model;
}
CPed *CTaskSimpleFight::FightHitPed(CPed *, CPed *hit, CVector &, CVector &, int16)
{
    Punched = hit;
    return hit;
}

static const float FloorTop = 20.0f;
static const int FrameMs = 16;
static const uint8_t EnterVehicle = 3;
static CCivilianPed *Me;  // "kita" yang berjalan
static OnFoot Him;        // paket 207 pemain 1, dihantar setiap 40 ms

static void frame(bool walk = false)
{
    static int next;
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    if ((int)CTimer::m_snTimeInMilliseconds >= next)
    {
        next = CTimer::m_snTimeInMilliseconds + 40;
        game::remote_onfoot(1, Him);
    }
    game::remote_process();
    if (CPed *ped = game::remote_ped_of(1))
        feet(ped, FrameMs);
    if (Me)
        Me->m_extractedVelocity = CVector2D(0.0f, walk ? 1.4f * FrameMs / 1000.0f : 0.0f);
    CWorld::Process();
}

// tempat ujian tak boleh tepat di tepi lantai (x / y = 10 + 20 n): garis kaki GTA tak kena mana-mana kotak di situ
static CPed *him(const CVector &at, uint8_t action)
{
    Him = OnFoot();
    Him.x = at.x;
    Him.y = at.y;
    Him.z = at.z;
    Him.qw = 1.0f;
    Him.health = 100;
    Him.special_action = action;
    if (!game::remote_ped_of(1))
    {
        mcsamp::RemoteInfo r;
        r.id = 1;
        r.skin = 7;
        r.x = at.x;
        r.y = at.y;
        r.z = at.z;
        r.color = 0xFFFFFFFF;
        game::remote_create(r);
    }
    for (int i = 0; i < 60; ++i)
        frame();
    return game::remote_ped_of(1);
}

// ---- kita berjalan tepat ke arah dia, 9 m
struct Meeting
{
    float nearest = 1000.0f, end = 0.0f, he_moved = 0.0f, sideways = 0.0f;
    int not_standing = 0;
};
static Meeting walk_into(uint8_t action)
{
    const CVector start(1206.0f, 1008.0f, FloorTop + 1.0f), there(1206.0f, 1013.0f, FloorTop + 1.0f);
    CPed *p = him(there, action);
    Me = new CCivilianPed(PEDTYPE_CIVMALE, 7);
    Me->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
    Me->SetCharCreatedBy(MISSION_CHAR);
    Me->SetPosition(start);
    CWorld::Add(Me);
    for (int i = 0; i < 20; ++i)
        frame();
    Me->GetPedIntelligence()->GetTaskManager()->SetTask(new CTaskSimpleGoToPoint(PEDMOVE_WALK, start + CVector(0.0f, 5000.0f, 0.0f), 0.5f, false, false),
                                                        CTaskManager::TASK_PRIORITY_PRIMARY, false);
    Meeting m;
    for (int t = 0; t < 6500; t += FrameMs)
    {
        frame(true);
        m.nearest = std::min(m.nearest, dist(Me->GetPosition(), p->GetPosition()));
        m.he_moved = std::max(m.he_moved, dist(p->GetPosition(), there));
        m.sideways = std::max(m.sideways, std::fabs(Me->GetPosition().x - start.x));
        m.not_standing += !p->GetIsStanding();
    }
    m.end = Me->GetPosition().y - start.y;
    CWorld::Remove(Me);
    delete Me;
    Me = NULL;
    return m;
}

// ---- kereta tanpa pemandu meluncur ke arah dia
struct Crash
{
    float nearest = 1000.0f, he_moved = 0.0f, lost = 0.0f;
    bool touched = false;
};
static Crash drive_into(uint8_t action)
{
    const CVector there(1226.0f, 1033.0f, FloorTop + 1.0f);
    CPed *p = him(there, action);
    CVehicle *v = spawn(20, MODEL_INFERNUS, 1226.0f, 1008.0f, FloorTop + 1.5f);
    for (int i = 0; i < 90; ++i)
        frame();
    Crash c;
    p->m_pDamageEntity = NULL;
    v->SetStatus(STATUS_PHYSICS);
    for (int t = 0; t < 2600; t += FrameMs)
    {
        if (t < 1000)
            v->SetMoveSpeed(0.0f, 0.3f, 0.0f);  // 54 km/j
        const float before = v->m_vecMoveSpeed.y;
        const bool there_yet = std::fabs(v->GetPosition().y - there.y) < 4.0f;
        frame();
        if (there_yet)
            c.lost = std::max(c.lost, (before - v->m_vecMoveSpeed.y) * 50.0f);
        c.nearest = std::min(c.nearest, (v->GetPosition() - p->GetPosition()).Magnitude2D());
        c.he_moved = std::max(c.he_moved, dist(p->GetPosition(), there));
        c.touched = c.touched || p->m_pDamageEntity == v;
    }
    game::vehicle_destroy(20);
    return c;
}

// GTA tak kira kotak lawan kotak: badan kereta perlu sfera supaya dua kereta berlanggar
static void round_body(int model)
{
    CCollisionData *d = CModelInfo::GetModelInfo(model)->GetColModel().GetCollisionData();
    d->m_nNoOfSpheres = 4;
    d->m_pSphereArray = new CColSphere[4];
    for (int i = 0; i < 4; ++i)
        d->m_pSphereArray[i].Set(0.6f, CVector(0.0f, -1.9f + 1.27f * i, 0.15f), 0, 0, 255);
}

// ---- DisableRemoteVehicleCollisions (RPC 167): dua kenderaan yang dipandu saling menembusi, kenderaan kosong tetap keras
static CPed *at_the_wheel(CVehicle *v)
{
    CPed *p = new CCivilianPed(PEDTYPE_CIVMALE, 7);
    p->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
    p->SetCharCreatedBy(MISSION_CHAR);
    CWorld::Add(p);
    CTaskSimpleCarSetPedInAsDriver task(v, NULL);
    task.SetIsWarpingPedIntoCar();
    task.ProcessPed(p);
    return p;
}

static float Nearest;
static bool cars_touch(bool other_driven, bool server_disables)
{
    game::remote_destroy(1);
    CVehicle *mine = spawn(30, MODEL_INFERNUS, 1286.0f, 1008.0f, FloorTop + 1.5f);
    CVehicle *other = spawn(31, MODEL_PREMIER, 1286.0f, 1033.0f, FloorTop + 1.5f);
    for (int i = 0; i < 90; ++i)
        frame();
    CPed *people[] = {at_the_wheel(mine), other_driven ? at_the_wheel(other) : NULL};
    game::vehicle_collisions(server_disables);
    mine->SetStatus(STATUS_PHYSICS);
    other->SetStatus(STATUS_PHYSICS);
    bool touched = false;
    float nearest = 1000.0f;
    for (int t = 0; t < 2600; t += FrameMs)
    {
        if (t < 1000)
            mine->SetMoveSpeed(0.0f, 0.3f, 0.0f);
        frame();
        touched = touched || mine->m_pDamageEntity == other || other->m_pDamageEntity == mine;
        nearest = std::min(nearest, dist(mine->GetPosition(), other->GetPosition()));
    }
    Nearest = nearest;
    game::vehicle_collisions(false);
    for (CPed *p : people)
        if (p)
        {
            CWorld::Remove(p);
            delete p;
        }
    game::vehicle_destroy(30);
    game::vehicle_destroy(31);
    return touched;
}

// ---- tembakan kita: CWeapon GTA dari awal sampai pintu #37 + #40 / #39 -> paket 206 (pemandu: pintu #38 -> RPC 115)
enum class Gun
{
    Pistol,
    Car,     // drive-by pemandu
    Sniper,  // peluru yang terbang
};
static int hit_by(Gun gun, const CPed *target)
{
    CVector at = target->GetPosition(), from = at + CVector(0.0f, -8.0f, 0.4f);
    const CVector through = at + (at - from);
    Bullets.clear();
    Hurt = -1;
    Own->SetPosition(from + CVector(0.0f, -1.0f, 0.0f));
    Own->m_pPlayerData->m_fAttackButtonCounter = 0.0f;  // tiada sentakan dari tembakan sebelumnya
    CWorld::ResetLineTestOptions();
    if (gun == Gun::Pistol)
    {
        CWeapon weapon(WEAPONTYPE_DESERT_EAGLE, 50);
        CVector end = through;
        weapon.FireInstantHit(Own, &from, &from, NULL, &end, NULL, true, false);
    }
    else if (gun == Gun::Car)
    {
        CWeapon weapon(WEAPONTYPE_MICRO_UZI, 50);
        weapon.FireInstantHitFromCar2(from, through, NULL, Own);
    }
    else
    {
        CBulletInfo::Initialise();
        CBulletInfo::AddBullet(Own, WEAPONTYPE_SNIPERRIFLE, from, (through - from) * 2.0f);
        for (int i = 0; i < 5; ++i)
            CBulletInfo::Update();
    }
    CWorld::ResetLineTestOptions();
    if (gun == Gun::Car)
        return Bullets.empty() ? Hurt : -2;
    return Bullets.empty() || Bullets.back().type != 1 ? -1 : (int)Bullets.back().id;
}

// kita berdiri 0.7 m di depan dia, penumbuk kita sampai ke dada dia
static bool punch(uint8_t action)
{
    CPed *p = him(CVector(1206.0f, 1053.0f, FloorTop + 1.0f), action);
    Me = new CCivilianPed(PEDTYPE_CIVMALE, 7);
    Me->GetPedIntelligence()->AddTaskDefault(new CTaskSimpleStandStill(999999, true, false, 8.0f), false);
    Me->SetCharCreatedBy(MISSION_CHAR);
    Me->SetPosition(p->GetPosition() - CVector(0.0f, 0.75f, 0.0f));
    CWorld::Add(Me);
    for (int i = 0; i < 60; ++i)
        frame();
    CTaskSimpleFight fight(p, 0, 0);
    fight.m_nComboSet = MCOMBO_UNARMED_1;
    fight.m_nCurrentMove = 0;
    CTaskSimpleFight::m_aComboData[0].aRadius[0] = 0.4f;
    Chest = p;
    Punched = NULL;
    CVector fist = p->GetPosition() + CVector(0.0f, -0.4f, 0.4f);
    fight.FightStrike(Me, fist);
    CWorld::Remove(Me);
    delete Me;
    Me = NULL;
    return Punched == p;
}

static void shots(const char *who, const CPed *p)
{
    const char *names[] = {"pistol", "drive-by", "sniper"};
    for (Gun g : {Gun::Pistol, Gun::Car, Gun::Sniper})
    {
        const int id = hit_by(g, p);
        check(id == 1, "%s: my %s bullet hits him (player in %s: %d)", who, names[(int)g], g == Gun::Car ? "RPC 115" : "packet 206", id);
        frame();
    }
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    start_vehicles();
    start_weapons();
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    CObjectData::ms_aObjectInfo[0].m_fMass = 99999.0f;
    handling(MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f);
    handling(MODEL_PREMIER, VEHICLE_TYPE_CAR, VT_PREMIER, 1600.0f, 3921.0f);
    handling(MODEL_NRG500, VEHICLE_TYPE_BIKE, VT_NRG500, 400.0f, 200.0f);
    CModelInfo::GetModelInfo(MODEL_NRG500)->SetColModel(box_model(CVector(-0.35f, -0.9f, -0.4f), CVector(0.35f, 0.9f, 0.4f)), false);
    seats({MODEL_PREMIER, MODEL_NRG500});
    for (int i = 0; i < 12; ++i)
        for (int j = 0; j < 12; ++j)
            make_floor(1100.0f + 20.0f * i, 1000.0f + 20.0f * j, FloorTop);
    Own->SetPosition(CVector(1290.0f, 1100.0f, FloorTop + 1.0f));

    printf("---- walking into another player\n");
    const Meeting solid = walk_into(0);
    check(solid.nearest > 0.5f, "normal player: we bump into each other (%.2f m at the nearest)", solid.nearest);
    const Meeting ghost = walk_into(EnterVehicle);
    check(ghost.nearest < 0.1f && ghost.end > 8.0f && ghost.sideways < 0.05f,
          "ghost mode: I walk straight through him (%.2f m at the nearest, %.1f m walked, %.2f m sideways)", ghost.nearest, ghost.end, ghost.sideways);
    check(ghost.he_moved < 0.05f && ghost.not_standing == 0, "    he stays where he is (%.2f m) and stands on the ground (%d frames in the air)", ghost.he_moved,
          ghost.not_standing);
    const Meeting again = walk_into(0);
    check(again.nearest > 0.5f, "ghost mode off again: solid (%.2f m)", again.nearest);

    printf("---- a car at 54 km/h into another player\n");
    const Crash hit = drive_into(0);
    check(hit.touched, "normal player: hit by the car (he moved %.1f m, the car lost %.1f m/s)", hit.he_moved, hit.lost);
    game::remote_destroy(1);
    const Crash through = drive_into(EnterVehicle);
    check(!through.touched && through.nearest < 0.6f && through.he_moved < 0.05f, "ghost mode: the car drives through him (%.2f m at the nearest, he moved %.2f m, the car lost %.1f m/s)",
          through.nearest, through.he_moved, through.lost);

    printf("---- two cars, DisableRemoteVehicleCollisions\n");
    round_body(MODEL_INFERNUS);
    round_body(MODEL_PREMIER);
    check(cars_touch(true, false) && Nearest > 3.0f, "collisions on: my car hits another player's car (%.1f m between the middles)", Nearest);
    check(!cars_touch(true, true) && Nearest < 0.5f, "disabled by the server: my car drives through another player's car (%.1f m)", Nearest);
    check(cars_touch(false, true) && Nearest > 3.0f, "    a car nobody drives is still solid (%.1f m)", Nearest);

    printf("---- on the roof of a parked car\n");
    game::remote_destroy(1);
    CVehicle *parked = spawn(20, MODEL_INFERNUS, 1226.0f, 1053.0f, FloorTop + 1.5f);
    for (int i = 0; i < 90; ++i)
        frame();
    CColPoint roof;
    CEntity *under = NULL;
    CWorld::ProcessVerticalLine(CVector(1226.0f, 1053.0f, FloorTop + 5.0f), FloorTop, roof, under, false, true, false, false, false, false, NULL);
    check(under == parked, "the roof is %.2f m above the ground", roof.GetPosition().z - FloorTop);
    for (uint8_t action : {(uint8_t)0, EnterVehicle})
    {
        CPed *p = him(CVector(1226.0f, 1053.0f, roof.GetPosition().z + 1.0f), action);
        for (int i = 0; i < 120; ++i)
            frame();
        check(std::fabs(p->GetPosition().z - Him.z) < 0.05f && p->GetIsStanding(), "%s: he stands on it (%.2f m too low)", action ? "ghost mode" : "normal player",
              Him.z - p->GetPosition().z);
        game::remote_destroy(1);
    }
    game::vehicle_destroy(20);

    printf("---- punching another player\n");
    check(punch(0), "normal player: my fist hits him");
    check(!punch(EnterVehicle), "ghost mode: my fist goes through him (like SA-MP PC)");
    game::remote_destroy(1);

    printf("---- shooting at another player\n");
    const CVector place(1206.0f, 1053.0f, FloorTop + 1.0f);
    shots("standing", him(place, 0));
    shots("ghost mode", him(place, EnterVehicle));
    game::ObjectPose pose = {};
    pose.right[0] = pose.forward[1] = pose.up[2] = 1.0f;
    pose.pos[0] = 1205.0f;
    pose.pos[1] = 1080.0f;
    pose.pos[2] = 40.0f;
    game::object_create(5, 3001, pose);
    him(CVector(1205.0f, 1080.0f, 41.5f), 0);
    Him.surf_id = 2005;
    Him.sx = 1.0f;
    Him.sy = -6.0f;
    Him.sz = 1.5f;
    for (int i = 0; i < 30; ++i)
        frame();
    CPed *rider = game::remote_ped_of(1);
    check(dist(rider->GetPosition(), CVector(1206.0f, 1074.0f, 41.5f)) < 0.05f && !rider->GetUsesCollision(), "he rides on a server object");
    shots("riding", rider);
    CBulletInfo::Initialise();

    // dari RPC 26 sampai dia duduk: GTA mematikan kolisi dia sebaik dia berdiri di pintu
    for (int model : {MODEL_PREMIER, MODEL_NRG500})
    {
        game::remote_destroy(1);
        CVehicle *his = spawn(22, model, 1266.0f, 1053.0f, FloorTop + 1.5f);
        for (int i = 0; i < 60; ++i)
            frame();
        CPed *p = him(CVector(1262.0f, 1053.0f, FloorTop + 1.0f), 0);
        Him.special_action = EnterVehicle;
        game::remote_enter_vehicle(1, 22, false);
        int body = 0, vehicle = 0, nothing = 0, no_collision = 0, t = 0;
        for (; t < 9000 && !p->m_nPedFlags.bInVehicle; t += FrameMs)
        {
            Him.x = p->GetPosition().x;
            Him.y = p->GetPosition().y;
            frame();
            if (t % 160 || p->m_nPedFlags.bInVehicle)
                continue;
            no_collision += !p->GetUsesCollision();
            const int id = hit_by(Gun::Pistol, p);
            (id == 1 ? body : !Bullets.empty() && Bullets.back().type == 2 ? vehicle : nothing)++;
        }
        check(p->m_nPedFlags.bInVehicle && no_collision > 3 && nothing == 0, "he gets into model %d (%d ms, GTA takes his collision away for %d of %d shots): %d shots hit him, %d his vehicle, %d nothing", model, t,
              no_collision, body + vehicle + nothing, body, vehicle, nothing);
        game::remote_destroy(1);
        game::vehicle_destroy(22);
    }

    printf("---- dying while riding\n");
    him(CVector(1205.0f, 1080.0f, 41.5f), 0);
    Him.surf_id = 2005;
    Him.sx = 1.0f;
    Him.sy = -6.0f;
    Him.sz = 1.5f;
    for (int i = 0; i < 30; ++i)
        frame();
    rider = game::remote_ped_of(1);
    game::remote_die(1);
    for (int i = 0; i < 250; ++i)
        frame();
    check(rider->GetPosition().z > 40.0f && rider->GetPosition().z < 41.8f, "his body lies on the platform (%.1f m up, collision %d)", rider->GetPosition().z - 40.5f,
          (int)rider->GetUsesCollision());
    game::object_destroy(5);
    game::remote_destroy(1);

    CVehicle *truck = spawn(21, MODEL_INFERNUS, 1246.0f, 1005.0f, FloorTop + 1.5f);
    for (int i = 0; i < 90; ++i)
        frame();
    him(CVector(1246.0f, 1005.0f, FloorTop + 3.0f), 0);
    Him.surf_id = 21;
    Him.sz = 1.85f;
    truck->SetStatus(STATUS_PHYSICS);
    for (int i = 0; i < 60; ++i)
    {
        truck->SetMoveSpeed(0.0f, 0.3f, 0.0f);
        frame();
    }
    CPed *body = game::remote_ped_of(1);
    const CVector died = body->GetPosition();
    check((died - truck->GetPosition()).Magnitude2D() < 0.4f && died.z > FloorTop + 2.0f, "he rides on a car at 54 km/h (%.2f m up)", died.z - 1.0f - FloorTop);
    game::remote_die(1);
    for (int i = 0; i < 400; ++i)
    {
        if (i < 120)
            truck->SetMoveSpeed(0.0f, 0.3f, 0.0f);
        frame();
    }
    const float up = body->GetPosition().z - FloorTop, from_car = (body->GetPosition() - truck->GetPosition()).Magnitude2D();
    check(up > 0.0f && (up < 1.2f || from_car < 2.0f), "dead while the car drives on: his body stays on the car or lies on the ground, not in the air (%.2f m up, %.1f m from the car)", up,
          from_car);
    printf("ghost_check: %d checks failed\n", Failed);
    _Exit(Failed ? 1 : 0);  // GTA membebaskan sfera statik tumbukan masa program tamat (game telefon tak pernah tamat begitu)
}
