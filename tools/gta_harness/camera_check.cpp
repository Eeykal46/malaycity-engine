// C++, tools/gta_harness/camera_check.cpp, Linux x86_64 (dibina oleh run.sh).
// S16: jambatan kamera + spectate (camera_gta.cpp, spectate_gta.cpp, pintu #139 + #140) atas kamera GTA SEBENAR
// (CCamera::Process, CCam::Process_FollowPed_SA / FollowCar / WheelCam / Fixed, CWorld::ProcessLineOfSight, kolisi kamera).
// Setiap langkah = satu frame telefon 30 fps dengan turutan yang sama macam game: kerja teras, CCamera::Process, hujung
// CGame::Process. Keluar 1 kalau ada yang gagal.
#define protected public  // ped, kenderaan dan model dibina dengan tangan
#define private public
#include "tools/gta_harness/harness.h"

#include "source/samp/core/game.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Buildings/Building.h"
#include "Code/Collision/ColModel.h"
#include "Code/Collision/TempColModels.h"
#include "Code/Control/gamelogic.h"
#include "Code/Core/Camera.h"
#include "Code/Core/Game.h"
#include "Code/Core/Pad.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/ModelInfo/AtomicModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/ModelInfo/PedModelInfo.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Objects/Object.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Peds/PedType.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/RwStuff/setup.h"
#include "Code/Task/TaskBasic.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskPlayer.h"
#include "Code/Vehicles/Vehicle.h"

namespace game = mcsamp::game;

static CPed *Own, *Remote;
static CVehicle *Car;
static CObject *Crate;
static bool Spectating, Following, Dying;
static float FollowPos[3];
static game::SpectatorInput Input;
static int Failed;

// ---- apa yang teras + jambatan lain biasanya beri
namespace mcsamp
{
namespace game
{
CPed *remote_ped_of(uint16_t id)
{
    return id == 1 ? Remote : nullptr;
}
CVehicle *vehicle_of(uint16_t id)
{
    return id == 3 ? Car : nullptr;
}
CObject *object_entity(uint16_t id)
{
    return id == 7 ? Crate : nullptr;
}
void local_hud(bool)
{
}
}  // namespace game
void camera_follow()  // teras camera.cpp: AttachCameraToObject
{
    if (Following)
        game::camera_move(FollowPos, FollowPos, 100);
}
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}
extern "C" int mc_samp_remote_ped(const void *entity)
{
    return entity && entity == Remote;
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
static CVector camera()
{
    return TheCamera.GetPosition();
}
static CCam &active()
{
    return TheCamera.Cams[TheCamera.ActiveCam];
}
static float yaw()
{
    return std::atan2(active().Front.y, active().Front.x);
}
static float turned(float from)
{
    return std::fabs(std::remainder(yaw() - from, 6.2831853f));
}
static float looks_at(const CVector &p)  // 1 = tepat
{
    CVector to = p - camera();
    to.Normalise();
    return DotProduct(to, active().Front);
}

static void step(int frames = 1)
{
    while (frames-- > 0)
    {
        CTimer::m_snTimeInMilliseconds += 33;
        CTimer::m_FrameCounter++;
        if (Spectating)
        {
            game::spectate_frame(!Dying);
            game::spectator_input(Input);
        }
        TheCamera.Process();
        if (Spectating)
            game::spectate_after_process();
    }
}

static CPed *make_ped(uint32 type, CTask *task, float x, float y, float z)
{
    static CPedStats stats;
    CPed *p = new CPed(type);
    p->m_pPedStats = &stats;
    p->SetModelIndexNoCreate(0);
    p->SetPosition(CVector(x, y, z));
    p->SetOrientation(0.0f, 0.0f, 0.0f);
    p->GetPedIntelligence()->AddTaskDefault(task, false);
    CWorld::Add(p);
    return p;
}

static void place(CPhysical *p, float x, float y, float z, float heading, float speed)
{
    CWorld::Remove(p);
    p->SetPosition(CVector(x, y, z));
    p->SetHeading(heading);
    if (p->GetIsTypePed())
        ((CPed *)p)->m_fCurrentHeading = heading;
    p->SetMoveSpeed(-std::sin(heading) * speed / 50.0f, std::cos(heading) * speed / 50.0f, 0.0f);
    CWorld::Add(p);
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

static void start_game()
{
    static RwMatrix work[2];
    static RwCamera rw_camera;
    static RwFrame rw_frame;
    CPools::Initialise();
    CPlaceable::InitMatrixArray();
    CModelInfo::Initialise();
    CTempColModels::Initialise();
    CModelInfo::AddPedModel(0)->SetColModel(&CTempColModels::ms_colModelPed1, false);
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
    Own = make_ped(PEDTYPE_PLAYER1, new CTaskSimplePlayerOnFoot(), 100.0f, 100.0f, 20.0f);
    Own->m_pPlayerData = &CWorld::Players[0].PlayerPedData;
    Own->m_pPlayerData->AllocateData();
    CWorld::Players[0].pPed = (CPlayerPed *)Own;
    CWorld::Players[0].MaxHealth = 100;
}

static CTask *stand()
{
    return new CTaskSimpleStandStill(0, true, false, 8.0f);
}

static void empty_view()  // teras spectate.cpp: tiada sasaran
{
    game::camera_position(50.0f, 50.0f, 50.0f);
    game::camera_look_at(60.0f, 60.0f, 50.0f, 2);
}

static void own_ped()
{
    printf("---- TogglePlayerSpectating before any view\n");
    step(60);
    check(dist(camera(), Own->GetPosition()) < 5.0f && camera().y < Own->GetPosition().y, "on foot: camera %.1f m behind the own ped",
          dist(camera(), Own->GetPosition()));
    Spectating = true;
    step(200);
    check(camera().z < 25.0f && Own->GetPosition().z < 45.0f, "no endless climb in 200 frames: camera z %.1f, own ped z %.1f",
          camera().z, Own->GetPosition().z);
    check(!Own->m_nFlags.bIsVisible && !Own->GetUsesCollision() && Own->m_nPhysicalFlags.bCoorsFrozenByScript,
          "own ped hidden, frozen, no collision");
    check(CPad::GetPad(0)->DisablePlayerControls == 0, "pad is free after the frame");
    empty_view();
    step(30);
    check(dist(camera(), CVector(50.0f, 50.0f, 50.0f)) < 0.1f && turned(0.7854f) < 0.01f, "empty view: %.1f %.1f %.1f, mode %d",
          camera().x, camera().y, camera().z, active().Mode);
    check(dist(Own->GetPosition(), CVector(50.0f, 50.0f, 70.0f)) < 4.5f, "own ped 20 m above it");
}

static void player_views()
{
    printf("---- PlayerSpectatePlayer\n");
    Remote = make_ped(PEDTYPE_CIVMALE, stand(), 110.0f, 130.0f, 20.0f);
    check(game::camera_on_player(1, 1) && !game::camera_on_player(2, 1), "accepted, unknown player refused");
    step(30);
    check(dist(camera(), Remote->GetPosition()) < 6.0f, "normal: camera %.1f m from him, mode %d", dist(camera(), Remote->GetPosition()),
          active().Mode);
    float x = 110.0f, y = 130.0f, far = 0.0f, near = 100.0f, park = 0.0f;
    for (int i = 0; i < 600; ++i)  // lari 5 m/s: lurus, kemudian bulatan
    {
        const float h = i < 200 ? 0.0f : (i - 200) * 0.02f;
        x -= std::sin(h) * 5.0f / 30.0f;
        y += std::cos(h) * 5.0f / 30.0f;
        place(Remote, x, y, 20.0f, h, 5.0f);
        step();
        far = std::fmax(far, dist(camera(), Remote->GetPosition()));
        near = std::fmin(near, dist(camera(), Remote->GetPosition()));
        park = std::fmax(park, dist(camera() + CVector(0.0f, 0.0f, 20.0f), Own->GetPosition()));
    }
    check(far < 7.0f && near > 1.5f, "he runs: camera %.1f to %.1f m from him", near, far);
    check(park < 4.6f, "own ped stays above the camera (at most %.1f m off)", park);
    check(CWorld::pIgnoreEntity == NULL, "nothing left ignored in the world");
    const float before = yaw();
    TouchLook = CVector2D(20.0f, 0.0f);
    step(20);
    TouchLook = CVector2D(0.0f, 0.0f);
    check(turned(before) > 0.05f, "finger drag turns the view: %.2f -> %.2f", before, yaw());

    place(Remote, x, y, 20.0f, 0.0f, 0.0f);
    game::camera_on_player(1, 3);
    step(30);
    check(dist(camera(), Remote->GetPosition()) < 6.0f, "side: camera %.1f m from him, mode %d", dist(camera(), Remote->GetPosition()),
          active().Mode);
    const CVector fixed(x + 8.0f, y + 6.0f, 26.0f);
    game::camera_position(fixed.x, fixed.y, fixed.z);
    game::camera_on_player(1, 2);
    step(30);
    check(dist(camera(), fixed) < 0.2f && looks_at(Remote->GetPosition()) > 0.98f, "fixed: stays in its place, mode %d", active().Mode);
    place(Remote, x - 10.0f, y + 3.0f, 20.0f, 0.0f, 0.0f);
    step(30);
    check(dist(camera(), fixed) < 0.2f && looks_at(Remote->GetPosition()) > 0.98f, "fixed: turns after him");
}

static void script_moves()
{
    printf("---- InterpolateCameraPos / LookAt\n");
    const float a[3] = {0.0f, 0.0f, 100.0f}, b[3] = {200.0f, 0.0f, 100.0f}, c[3] = {0.0f, 50.0f, 80.0f}, d[3] = {200.0f, 50.0f, 80.0f};
    game::camera_move(a, b, 1000);
    game::camera_track(c, d, 1000);
    step(15);
    check(camera().x > 70.0f && camera().x < 130.0f, "half way after 0.5 s: x %.1f", camera().x);
    step(30);
    check(dist(camera(), CVector(200.0f, 0.0f, 100.0f)) < 0.1f && looks_at(CVector(200.0f, 50.0f, 80.0f)) > 0.999f,
          "stays at the end: %.1f %.1f %.1f", camera().x, camera().y, camera().z);
    game::camera_on_player(1, 1);
    step(30);
    check(dist(camera(), Remote->GetPosition()) < 6.0f, "a player again: the script move is released (%.1f m from him)",
          dist(camera(), Remote->GetPosition()));
    CWorld::Remove(Remote);
    delete Remote;
    Remote = nullptr;
    step(5);
    check(std::isfinite(camera().x + camera().y + camera().z), "his ped is deleted while the camera follows him: no crash");
}

static void free_camera()
{
    printf("---- TogglePlayerSpectating + AttachCameraToObject (free camera scripts)\n");
    empty_view();
    step(10);
    game::camera_behind();  // teras: 81 sesudah pandangan kosong
    Following = true;
    FollowPos[0] = 60.0f, FollowPos[1] = 60.0f, FollowPos[2] = 40.0f;
    step(30);
    const float start = yaw(), slope = active().Front.z;
    float off = 0.0f, turn = 0.0f, tilt = 0.0f, park = 0.0f;
    for (int i = 0; i < 900; ++i)  // 30 saat, 12 m/s, tiga arah
    {
        const float h = (i / 300) * 2.0f;
        FollowPos[0] += std::cos(h) * 0.4f;
        FollowPos[1] += std::sin(h) * 0.4f;
        FollowPos[2] += i < 300 ? 0.1f : -0.05f;
        step();
        off = std::fmax(off, dist(camera(), CVector(FollowPos[0], FollowPos[1], FollowPos[2])));
        turn = std::fmax(turn, turned(start));
        tilt = std::fmax(tilt, std::fabs(active().Front.z - slope));
        park = std::fmax(park, dist(camera() + CVector(0.0f, 0.0f, 20.0f), Own->GetPosition()));
    }
    check(off < 0.1f, "camera exactly on the object (%.2f m off)", off);
    check(turn < 0.05f && tilt < 0.05f, "the view does not turn by itself (%.3f rad, tilt %.3f)", turn, tilt);
    check(park < 4.6f, "own ped above the camera (at most %.1f m off)", park);
    const float before = yaw();
    TouchLook = CVector2D(25.0f, 0.0f);
    step(20);
    TouchLook = CVector2D(0.0f, 0.0f);
    step(5);
    const float after = yaw();
    check(turned(before) > 0.05f, "finger drag turns it: %.2f -> %.2f", before, after);
    step(60);
    check(turned(after) < 0.05f, "and it stays there");

    Following = Spectating = false;
    game::spectate_end();
    place(Own, 100.0f, 100.0f, 20.0f, 1.0f, 0.0f);
    game::camera_behind();
    step(60);
    check(dist(camera(), Own->GetPosition()) < 5.0f && Own->m_nFlags.bIsVisible && Own->GetUsesCollision() &&
              !Own->m_nPhysicalFlags.bCoorsFrozenByScript,
          "spectating off: camera %.1f m behind the own ped, ped back to normal", dist(camera(), Own->GetPosition()));
    Spectating = Following = true;
    FollowPos[0] = 100.0f, FollowPos[1] = 100.0f, FollowPos[2] = 23.0f;
    const float walking = yaw();
    step(300);
    check(dist(camera(), CVector(100.0f, 100.0f, 23.0f)) < 0.1f && turned(walking) < 0.1f,
          "straight from walking (both calls in one frame): on the object, view kept");
}

static void buttons()
{
    printf("---- spectator buttons (sync 212)\n");
    const struct
    {
        unsigned touch, key;
        const char *name;
    } list[] = {{TouchShoot, 4, "shoot = KEY_FIRE"}, {TouchAim, 128, "aim = KEY_HANDBRAKE"}, {TouchSprint, 8, "sprint = KEY_SPRINT"}, {0, 0, "released"}};
    for (const auto &b : list)
    {
        TouchButtons = b.touch;
        step(2);
        check(Input.keys == b.key, "%s", b.name);
    }
    CPad::GetPad(0)->DisablePlayerControls |= 0x20;  // TogglePlayerControllable 0
    TouchButtons = TouchShoot;
    step(2);
    check(Input.keys == 4, "also while the server froze the player");
    TouchButtons = 0;
    CPad::GetPad(0)->DisablePlayerControls = 0;
    Following = false;
}

static void vehicles_and_walls()
{
    printf("---- vehicles, walls\n");
    CModelInfo::AddVehicleModel(411)->SetColModel(box_model(CVector(-1.0f, -2.5f, -0.7f), CVector(1.0f, 2.5f, 0.8f)), false);
    CModelInfo::AddAtomicModel(3000)->SetColModel(box_model(CVector(-8.0f, -0.2f, -4.0f), CVector(8.0f, 0.2f, 6.0f)), false);
    CModelInfo::AddAtomicModel(1271)->SetColModel(box_model(CVector(-0.35f, -0.35f, -0.35f), CVector(0.35f, 0.35f, 0.35f)), false);
    static double handling[512];
    Car = new CVehicle(MISSION_VEHICLE);
    Car->SetModelIndexNoCreate(411);
    Car->m_vehicleType = Car->m_baseVehicleType = VEHICLE_TYPE_CAR;
    Car->pHandling = (tHandlingData *)handling;
    Car->SetPosition(CVector(300.0f, 300.0f, 20.0f));
    Car->SetOrientation(0.0f, 0.0f, 0.0f);
    CWorld::Add(Car);
    check(game::camera_on_vehicle(3, 1) && !game::camera_on_vehicle(4, 1), "PlayerSpectateVehicle accepted, unknown vehicle refused");
    step(30);
    float x = 300.0f, y = 300.0f, far = 0.0f, near = 100.0f;
    for (int i = 0; i < 600; ++i)  // 20 m/s
    {
        const float h = i < 200 ? 0.0f : (i - 200) * 0.01f;
        x -= std::sin(h) * 20.0f / 30.0f;
        y += std::cos(h) * 20.0f / 30.0f;
        place(Car, x, y, 20.0f, h, 20.0f);
        step();
        far = std::fmax(far, dist(camera(), Car->GetPosition()));
        near = std::fmin(near, dist(camera(), Car->GetPosition()));
    }
    check(near > 2.5f && far < 14.0f && looks_at(Car->GetPosition()) > 0.9f, "20 m/s: camera %.1f to %.1f m from the car, mode %d", near,
          far, active().Mode);
    Car->SetMoveSpeed(0.0f, 0.0f, 0.0f);

    Remote = make_ped(PEDTYPE_CIVMALE, stand(), x, y, 20.1f);
    Remote->SetHeading(Car->GetHeading());
    Remote->m_nPedFlags.bInVehicle = true;
    Remote->m_pMyVehicle = Car;
    Car->pDriver = Remote;
    game::camera_on_player(1, 1);
    step(60);
    check(dist(camera(), Remote->GetPosition()) > 3.0f, "watched on foot while he sits in a car: the car does not push the camera (%.1f m)",
          dist(camera(), Remote->GetPosition()));
    Remote->m_nPedFlags.bInVehicle = false;
    Remote->m_pMyVehicle = NULL;
    Car->pDriver = NULL;

    place(Remote, 500.0f, 500.0f, 20.0f, 0.0f, 0.0f);
    CBuilding *wall = new CBuilding();
    wall->SetModelIndexNoCreate(3000);
    wall->SetPosition(CVector(500.0f, 498.0f, 20.0f));
    CWorld::Add(wall);
    game::camera_position(500.0f, 510.0f, 20.0f);
    game::camera_look_at(500.0f, 500.0f, 20.0f, 2);
    step(5);
    game::camera_on_player(1, 1);
    step(90);
    check(camera().y > 498.2f && camera().y < 500.0f, "a wall 2 m behind him: the camera stays in front of it (y %.2f)", camera().y);
}

static void from_a_vehicle()
{
    printf("---- TogglePlayerSpectating while driving\n");
    Spectating = false;
    game::spectate_end();
    place(Car, 700.0f, 700.0f, 20.0f, 0.0f, 0.0f);
    place(Own, 700.0f, 700.0f, 20.1f, 0.0f, 0.0f);
    Own->GetPedIntelligence()->AddTaskPrimary(new CTaskSimpleCarDrive(Car, NULL, false), false);
    Own->m_nPedFlags.bInVehicle = true;
    Own->m_pMyVehicle = Car;
    Car->pDriver = Own;
    game::camera_behind();
    step(10);
    check(Own->m_nPedFlags.bInVehicle && Car->pDriver == Own, "driving, camera %.1f m from the car", dist(camera(), Car->GetPosition()));
    Spectating = true;
    game::spectate_frame(true);
    check(!Own->m_nPedFlags.bInVehicle && Car->pDriver != Own, "out of the car in the same frame");
    empty_view();
    step(30);
    check(dist(camera(), CVector(50.0f, 50.0f, 50.0f)) < 0.1f && dist(Own->GetPosition(), CVector(50.0f, 50.0f, 70.0f)) < 4.5f,
          "empty view, own ped above it");
}

static void while_dying()
{
    printf("---- spectating while the own ped is dead (death match scripts)\n");
    Spectating = false;
    game::spectate_end();
    place(Own, 520.0f, 540.0f, 20.0f, 0.0f, 0.0f);
    place(Remote, 520.0f, 560.0f, 20.0f, 0.0f, 0.0f);
    game::camera_behind();
    step(30);
    Own->SetPedState(PED_DEAD);
    Own->m_nHealth = 0.0f;
    step(10);
    check(active().Mode == CCam::MODE_PED_DEAD_BABY, "dead: the game's own death camera, mode %d", active().Mode);
    Spectating = Dying = true;
    game::camera_on_player(1, 1);
    step(60);
    check(dist(camera(), Remote->GetPosition()) < 6.0f && active().Mode == CCam::MODE_FOLLOWPED, "camera %.1f m from the watched player, mode %d",
          dist(camera(), Remote->GetPosition()), active().Mode);
    check(dist(Own->GetPosition(), CVector(520.0f, 540.0f, 20.0f)) < 0.1f && Own->m_nHealth == 0.0f, "the body stays where it died");
    game::camera_on_player(1, 3);
    step(30);
    check(active().Mode == CCam::MODE_WHEELCAM, "side view, mode %d", active().Mode);
    empty_view();
    step(30);
    check(dist(camera(), CVector(50.0f, 50.0f, 50.0f)) < 0.1f, "empty view: %.1f %.1f %.1f, mode %d", camera().x, camera().y, camera().z,
          active().Mode);
    Own->SetPedState(PED_IDLE);  // spawn semula semasa menonton
    Own->m_nHealth = 100.0f;
    Dying = false;
    game::camera_on_player(1, 1);
    step(60);
    check(dist(camera(), Remote->GetPosition()) < 6.0f && Own->GetPosition().z > 35.0f, "respawned: still on the player, own ped parked");
}

static void game_logic(int frames)
{
    while (frames-- > 0)
    {
        CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
        CTimer::m_snTimeInMilliseconds += 33;
        CTimer::m_FrameCounter++;
        CGameLogic::Update();
        TheCamera.Process();  // pudar skrin lepas mati
    }
}

static void kill_cam()
{
    printf("---- kill cam: spectating ends before the game's own death flow\n");
    Spectating = false;
    game::spectate_end();
    place(Own, 600.0f, 600.0f, 20.0f, 0.0f, 0.0f);
    Own->SetPedState(PED_DEAD);
    Own->m_nHealth = 0.0f;
    game_logic(60);
    check(CWorld::Players[0].PlayerState == CPlayerInfo::PLAYERSTATE_HASDIED && CGameLogic::GameState == CGameLogic::GAMESTATE_DEATH,
          "2 s after his death: the game waits to resurrect him");
    mcsamp::SpawnInfo info;
    info.x = 650.0f, info.y = 640.0f, info.z = 20.0f;
    check(game::spawn(info, false), "TogglePlayerSpectating 0: spawn");
    check(Own->m_nHealth > 0.0f && Own->GetPedState() == PED_IDLE && CWorld::Players[0].PlayerState == CPlayerInfo::PLAYERSTATE_PLAYING,
          "alive at once, health %.0f", Own->m_nHealth);
    place(Own, 700.0f, 700.0f, 20.0f, 0.0f, 0.0f);
    game_logic(600);
    check(dist(Own->GetPosition(), CVector(700.0f, 700.0f, 20.0f)) < 0.1f, "20 s later: not moved by a second resurrection");
}

static void camera_target()
{
    printf("---- camera target (RPC 168)\n");
    const float start[3] = {500.0f, 509.0f, 20.5f}, target[3] = {500.0f, 440.0f, 20.5f};
    float end[3];
    game::CameraRay ray;
    game::camera_position(500.0f, 510.0f, 20.5f);
    game::camera_look_at(500.0f, 500.0f, 20.5f, 2);
    step(5);
    game::camera_ray(ray);
    check(std::fabs(ray.pos[1] - 510.0f) < 0.1f && std::fabs(ray.source[1] - 510.0f) < 0.1f && ray.front[1] < -0.99f,
          "ray from the camera to the south");
    game::line_end(start, target, false, false, end);
    check(std::fabs(end[1] - 498.2f) < 0.05f, "the wall stops it (y %.2f)", end[1]);
    place(Car, 500.0f, 505.0f, 20.5f, 0.0f, 0.0f);
    game::line_end(start, target, true, true, end);
    check(std::fabs(end[1] - 507.5f) < 0.05f, "a car stops the player ray (y %.2f)", end[1]);
    game::line_end(start, target, false, true, end);
    check(std::fabs(end[1] - 498.2f) < 0.05f, "but not the vehicle ray");
    static RpAtomic atomic;
    game::BodyBounds body;
    check(!game::camera_body(game::CameraBody::Vehicle, 3, body), "a car without a loaded model is no target");
    Car->m_pRwObject = (RwObject *)&atomic;
    check(game::camera_body(game::CameraBody::Vehicle, 3, body) && body.visible && std::fabs(body.radius - 2.8f) < 0.1f,
          "car on the screen, radius %.2f", body.radius);
    game::ObjectPose pose;  // S19b /ctd: silang paksi ikut matriks entiti (muka ke utara)
    check(game::camera_body_pose(game::CameraBody::Vehicle, 3, pose) && pose.pos[1] == 505.0f && pose.right[0] > 0.999f &&
              pose.forward[1] > 0.999f && pose.up[2] > 0.999f && !game::camera_body_pose(game::CameraBody::Vehicle, 4, pose),
          "/ctd axes: the car's own matrix");
    Car->m_pRwObject = NULL;
    place(Car, 500.0f, 530.0f, 20.5f, 0.0f, 0.0f);
    Car->m_pRwObject = (RwObject *)&atomic;
    check(game::camera_body(game::CameraBody::Vehicle, 3, body) && !body.visible, "behind the camera: not on the screen");
    Car->m_pRwObject = NULL;
    Crate = new CObject();
    Crate->SetModelIndexNoCreate(1271);
    Crate->SetPosition(CVector(500.0f, 503.0f, 20.5f));
    Crate->SetUsesCollision(true);
    CWorld::Add(Crate);
    const struct
    {
        float x;
        int hit;
        const char *name;
    } rays[] = {{500.0f, 1, "through the crate"}, {500.5f, 1, "0.15 m beside it (ray 0.25 m thick)"}, {500.7f, 0, "0.35 m beside it"}};
    for (const auto &r : rays)
    {
        const float a[3] = {r.x, start[1], start[2]}, b[3] = {r.x, target[1], target[2]};
        check(game::object_line_cast(7, a, b, 0.25f) == r.hit, "%s: %s", r.name, r.hit ? "hit" : "no hit");
    }
    check(game::object_line_cast(8, start, target, 0.25f) == -1, "no object: -1");
    game::line_end(start, target, false, true, end);
    check(std::fabs(end[1] - 503.35f) < 0.05f, "the crate stops the vehicle ray (y %.2f)", end[1]);
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    start_game();
    own_ped();
    player_views();
    script_moves();
    free_camera();
    buttons();
    vehicles_and_walls();
    from_a_vehicle();
    while_dying();
    kill_cam();
    camera_target();
    printf("camera_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
