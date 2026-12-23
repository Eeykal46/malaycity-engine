// C++, tools/gta_harness/vehicle_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Kenderaan berfungsi khas (gambar "Car Sync" + "New Airplane Sync" user, 24 Dis 2026) atas kod GTA SEBENAR: CAutomobile,
// CPlane, CHeli, CBoat, CBike, CBmx dibina lewat jambatan (vehicle_create), pemain lain memandu lewat paket 200
// (remote_incar + remote_process), CWorld::Process jalankan fizik. Rampa Packer, Andromada, lori simen, asap Stuntplane,
// roda pendaratan, lampu suluh Police Maverick, Vortex atas air, motosikal bawah air, lompat BMX, senapang Predator, putaran
// pesawat. Tiada fail data: model = kotak, rangka = bingkai kosong, angka kendalian ditulis di sini.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/people.h"

#include "mc/samp/core/game.h"
#include "mc/samp/core/keys.h"
#include "mc/samp/core/network.h"
#include "mc/samp/core/rotation.h"
#include "mc/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Audio/AEVehicleAudioEntity.h"
#include "Code/Core/ModelIds.h"
#include "Code/Core/Pad.h"
#include "Code/Core/SurfaceTable.h"
#include "Code/FrontEnd/Widget.h"
#include "Code/ModelInfo/VehicleModelInfo.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Bike.h"
#include "Code/Vehicles/Bmx.h"
#include "Code/Vehicles/Boat.h"
#include "Code/Vehicles/Heli.h"
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"
#include "Code/Vehicles/WaterLevel.h"
#include "Code/Vehicles/handlingMgr.h"
#include "Code/Weapons/explosion.h"

#include <chrono>

namespace game = mcsamp::game;
using game::InCar;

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

static mcsamp::ServerSettings Server;
static unsigned KeyTwo;     // kali kekunci 2 ditekan
static bool PartButton;     // butang bahagian bergerak baru dilepaskan (satu frame)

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
unsigned key_presses(const char *name)
{
    return strcmp(name, "2") ? 0 : KeyTwo;
}
namespace game
{
void head_look_local(uint32)  // ped ujian tiada rangka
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

// ---- kenderaan tanpa fail data: bingkai kosong, tiada bunyi
void CVehicle::SetModelIndex(uint32 index)
{
    SetModelIndexNoCreate(index);
    m_pRwObject = (RwObject *)new_clump();
    m_nMaxPassengers = 3;
}

static RwFrame *new_frame()
{
    RwFrame *f = (RwFrame *)calloc(1, sizeof(RwFrame));
    f->modelling.right.x = f->modelling.up.y = f->modelling.at.z = 1.0f;
    f->ltm = f->modelling;
    rwLinkListInitialize(&f->objectList);
    return f;
}

RwObject *GetFirstObject(RwFrame *)  // setiap bingkai ada satu atomik
{
    static RwObject atomic;
    return &atomic;
}

void CAutomobile::SetupModelNodes()
{
    for (RwFrame *&f : m_aCarNodes)
        f = new_frame();
}

void CBike::SetupModelNodes()
{
    for (RwFrame *&f : m_aBikeNodes)
        f = new_frame();
}

void CBoat::SetupModelNodes()
{
    for (RwFrame *&f : m_aBoatNodes)
        f = new_frame();
}

void CVehicleModelInfo::GetWheelPosn(int32 i, CVector &posn, bool)
{
    posn = CVector(i < 2 ? -0.9f : 0.9f, i == 0 || i == 2 ? 1.6f : -1.6f, -0.3f);
}

void CBike::ProcessRiderAnims(CPed *, CVehicle *, CRideAnimData *, tBikeHandlingData *, int16)  // tiada tulang
{
}

void CPed::SetPedPositionInCar()  // model ujian tiada kedudukan kerusi
{
    SetPosition(m_pMyVehicle->GetPosition());
}

void CVehicleModelInfo::ChooseVehicleColour(uint8 &a, uint8 &b, uint8 &c, uint8 &d, int32)
{
    a = b = c = d = 0;
}

void CAEVehicleAudioEntity::Initialise(CEntity *)
{
}
void CAEVehicleAudioEntity::Terminate()
{
}
void CAEVehicleAudioEntity::Service()
{
}
void CAEVehicleAudioEntity::AddAudioEvent(tAudioEvent, float)
{
}
void CAEVehicleAudioEntity::AddAudioEvent(tAudioEvent, CEntity *)
{
}

// ---- butang GTA (WIDGET_AUTO_HYDRAULICS)
void CSprite2d::SetTexture(char *)
{
}

struct PartWidget : CWidget
{
    PartWidget() : CWidget("", WidgetPosition(50.0f, 50.0f, 40.0f, 40.0f), 0, HID_MAPPING_UNKNOWN)
    {
    }
    const char *GetName() override
    {
        return "part";
    }
};

bool CTouchInterface::IsReleased(CTouchInterface::WidgetIDs id, CVector2D *, int)
{
    return id == WIDGET_AUTO_HYDRAULICS && PartButton;
}

// ---- letupan dikira sahaja
static int Explosions;
bool CExplosion::AddExplosion(CEntity *, CEntity *, eExplosionType, CVector, uint32, bool8, float, bool8)
{
    ++Explosions;
    return true;
}
CPhysical *CAutomobile::SpawnFlyingComponent(int32, uint32)
{
    return NULL;
}
void CAutomobile::SetBumperDamage(ePanels, bool)  // tiada model rosak
{
}
void CAutomobile::SetDoorDamage(eDoors, bool)
{
}

// ---- laut: aras 0 untuk y > 500
static bool Sea;
bool CWaterLevel::GetWaterLevelNoWaves(float, float y, float, float *level, float *big, float *small)
{
    if (!Sea || y < 500.0f)
        return false;
    *level = 0.0f;
    if (big)
        *big = 0.0f;
    if (small)
        *small = 0.0f;
    return true;
}

void CAudioEngine::ReportWeaponEvent(int32, eWeaponType, CPhysical *)
{
}

float SurfaceInfos_c::GetAdhesiveLimit(CColPoint &)  // data/surface.dat tiada: jalan tar kering
{
    return 1.0f;
}

static int Rounds;  // peluru senapang tetap
void FireOneInstantHitRound(CVector *, CVector *, Int32)
{
    ++Rounds;
}

static tHandlingData *handling(int model, VehicleType type, tVehicleType id, float mass, float turn_mass)
{
    CVehicleModelInfo *mi = CModelInfo::AddVehicleModel(model);
    CStreaming::ms_aInfoForModel[model].SetStatus(STRINFO_LOADED);
    mi->SetVehicleClass(type);
    mi->SetHandlingId(id);
    mi->m_wheelScale = mi->m_wheelScaleRear = 0.7f;
    mi->m_numDoors = 4;
    mi->m_pStructure = new CVehicleModelInfo::CVehicleStructure();  // semua kedudukan 0 = titik lalai GTA
    mi->SetColModel(box_model(CVector(-1.0f, -2.5f, -0.5f), CVector(1.0f, 2.5f, 0.8f)), false);
    tHandlingData *h = mod_HandlingManager.GetPointer(id);
    memset((void *)h, 0, sizeof(*h));
    h->nVehicleID = id;
    h->fMass = mass;
    h->fTurnMass = turn_mass;
    h->fDragCoeff = 2.0f;
    h->nPercentSubmerged = 75;
    h->fTractionMultiplier = 0.65f;
    h->Transmission.m_nDriveType = 'R';
    h->Transmission.m_nEngineType = 'P';
    h->Transmission.m_nNumberOfGears = 5;
    h->Transmission.m_fEngineAcceleration = 10.0f;
    h->Transmission.m_fEngineInertia = 10.0f;
    h->Transmission.m_fMaxVelocity = 160.0f;
    h->fBrakeDeceleration = 7.0f;
    h->fBrakeBias = h->fTractionBias = h->fSuspensionBias = 0.5f;
    h->fSteeringLock = 35.0f;
    h->fTractionLoss = 0.8f;
    h->fSuspensionForce = 1.0f;
    h->fSuspensionDamping = 0.1f;
    h->fSuspensionUpperLimit = 0.35f;
    h->fSuspensionLowerLimit = -0.15f;
    h->fCollisionDamageMultiplier = 0.5f;
    mod_HandlingManager.ConvertDataToGameUnits(h);
    if (type == VEHICLE_TYPE_BOAT)
    {
        tBoatHandlingData *b = mod_HandlingManager.GetBoatPointer(id);
        memset((void *)b, 0, sizeof(*b));
        b->nVehicleID = id;
        b->fAquaplaneForce = 6.5f;
        b->fAquaplaneLimit = 0.5f;
        b->vecMoveResistance = CVector(0.8f, 0.998f, 0.999f);
        b->vecTurnResistance = CVector(0.85f, 0.98f, 0.96f);
    }
    if (id >= VT_SEAPLANE)
    {
        tFlyingHandlingData *f = mod_HandlingManager.GetFlyingPointer(id);
        memset((void *)f, 0, sizeof(*f));
        f->nVehicleID = id;
        f->fThrust = 0.6f;
        f->fThrustFallOff = 0.85f;
        f->fGearUpResMult = 0.2f;
        f->fGearDownLiftMult = 1.0f;
        f->fMoveRes = 1.0f;
        f->vecTurnRes = CVector(0.998f, 0.995f, 0.998f);
        f->vecSpeedRes = CVector(10.0f, 10.0f, 10.0f);
    }
    return h;
}

static CVehicle *spawn(uint16_t id, int model, float x, float y, float z)
{
    game::VehicleSpawn s;
    s.id = id;
    s.model = model;
    s.x = x;
    s.y = y;
    s.z = z;
    s.health = 1000.0f;
    return game::vehicle_create(s) ? game::vehicle_of(id) : NULL;
}

// ---- pemain lain
static CPed *driver(uint16_t id, uint16_t vehicle, float x, float y, float z)
{
    if (!game::remote_ped_of(id))
    {
        mcsamp::RemoteInfo r;
        r.id = id;
        r.skin = 7;
        r.x = x;
        r.y = y;
        r.z = z;
        r.color = 0xFFFFFFFF;
        game::remote_create(r);
    }
    game::remote_put_in_vehicle(id, vehicle, 0);
    return game::remote_ped_of(id);
}

static InCar packet_of(CVehicle *v, uint16_t keys)
{
    InCar d;
    game::quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
    d.x = v->GetPosition().x;
    d.y = v->GetPosition().y;
    d.z = v->GetPosition().z;
    d.car_health = 1000.0f;
    d.health = 100;
    d.keys = keys;
    return d;
}

static void begin_frame()
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += 16;
    CTimer::m_FrameCounter++;
}

// satu frame telefon: kerja jambatan, kemudian ProcessControl GTA kenderaan ni
static void drive(uint16_t id, uint16_t vehicle, uint16_t keys, int frames = 1)
{
    CVehicle *v = game::vehicle_of(vehicle);
    while (frames-- > 0)
    {
        begin_frame();
        game::remote_incar(id, vehicle, packet_of(v, keys));
        game::remote_process();
        v->ProcessControl();
    }
}

static void moving_parts()
{
    printf("---- Packer ramp of another player\n");
    CAutomobile *v = (CAutomobile *)spawn(10, MODEL_PACKER, 100.0f, 100.0f, 60.0f);
    check(v && driver(1, 10, 100.0f, 100.0f, 60.0f)->m_pMyVehicle == v, "he drives it");
    drive(1, 10, 0, 5);
    check(v->m_nSuspensionHydraulics == 0, "no key: the ramp stays");
    drive(1, 10, 4096, 30);
    const int half = v->m_nSuspensionHydraulics;
    check(half > 200 && half < 300, "KEY_ANALOG_DOWN for 0.5 s: ramp %d of 2500", half);
    CVector on_ramp(0.0f, -3.0f, 1.0f);
    check(v->AddMovingCollisionSpeed(on_ramp).Magnitude() > 0.001f, "a car on the ramp is carried along (contact speed %.4f)",
          v->AddMovingCollisionSpeed(on_ramp).Magnitude());
    drive(1, 10, 0, 1);
    check(v->m_nSuspensionHydraulics == half && v->AddMovingCollisionSpeed(on_ramp).Magnitude() == 0.0f, "key released: ramp and contact speed stop");
    drive(1, 10, 4096, 400);
    check(v->m_nSuspensionHydraulics == 2500, "to the end: %d", (int)v->m_nSuspensionHydraulics);
    drive(1, 10, 2048, 400);
    check(v->m_nSuspensionHydraulics == 0, "KEY_ANALOG_UP: back down");
    game::remote_destroy(1);
    game::vehicle_destroy(10);
}

// ---- pemain sendiri memandu
static bool board(uint16_t vehicle)
{
    return game::put_in_vehicle(vehicle, 0) && Own->m_pMyVehicle->GetStatus() == STATUS_PLAYER;
}

static uint16_t Keys;         // dalam paket 200 kita
static unsigned KeyTwoEdges;  // berapa kali KEY_SUBMISSION naik

static void own_frames(int frames = 1)
{
    CVehicle *v = Own->m_pMyVehicle;
    while (frames-- > 0)
    {
        begin_frame();
        InCar d;
        const uint16_t before = Keys;
        Keys = game::local_incar(d) ? d.keys : 0;
        KeyTwoEdges += (Keys & 512) && !(before & 512);
        v->ProcessControl();
        PartButton = false;
    }
}

static void leave(uint16_t vehicle)
{
    game::vehicle_destroy(vehicle);
    Keys = 0;
}

static void own_parts()
{
    printf("---- my Andromada and cement truck (no button in GTA mobile)\n");
    CTouchInterface::m_pWidgets[CTouchInterface::WIDGET_AUTO_HYDRAULICS] = new PartWidget();
    CAutomobile *v = (CAutomobile *)spawn(11, MODEL_ANDROM, 200.0f, 100.0f, 60.0f);
    check(v && board(11), "I fly the Andromada");
    own_frames(5);
    check(v->m_nSuspensionHydraulics == 0 && !(Keys & (2048 | 4096)), "ramp closed");
    PartButton = true;
    own_frames(20);
    check(v->m_nSuspensionHydraulics > 100 && (Keys & 4096), "button: the ramp opens (%d), KEY_ANALOG_DOWN is sent", (int)v->m_nSuspensionHydraulics);
    PartButton = true;
    own_frames(60);
    check(v->m_nSuspensionHydraulics == 0 && !(Keys & (2048 | 4096)), "button again: closed, no key any more");
    leave(11);

    v = (CAutomobile *)spawn(12, MODEL_CEMENT, 200.0f, 120.0f, 60.0f);
    check(v && board(12), "I drive the cement truck");
    own_frames(5);
    check(v->m_nSuspensionHydraulics == 0 && !(Keys & 2048), "drum at normal speed");
    PartButton = true;
    own_frames(300);
    check(v->m_nSuspensionHydraulics > 2300 && (Keys & 2048), "button: the drum turns fast (%d), KEY_ANALOG_UP held", (int)v->m_nSuspensionHydraulics);
    PartButton = true;
    own_frames(450);
    check(v->m_nSuspensionHydraulics == 0 && !(Keys & 2048), "button again: slow");
    leave(12);

    v = (CAutomobile *)spawn(13, MODEL_CEMENT, 200.0f, 120.0f, 60.0f);
    driver(1, 13, 200.0f, 120.0f, 60.0f);
    drive(1, 13, 2048, 60);
    check(v->m_nSuspensionHydraulics > 500, "another player holds KEY_ANALOG_UP: his drum turns fast (%d)", (int)v->m_nSuspensionHydraulics);
    drive(1, 13, 0, 400);
    check(v->m_nSuspensionHydraulics == 0, "released: slow again");
    game::remote_destroy(1);
    game::vehicle_destroy(13);
}

static void smoke_and_gear()
{
    printf("---- smoke and landing gear: key 2 like SA-MP PC\n");
    CPlane *v = (CPlane *)spawn(20, MODEL_STUNT, 300.0f, 100.0f, 60.0f);
    check(v && board(20), "I fly the Stuntplane");
    v->m_nVehicleFlags.bEngineOn = true;
    own_frames(5);
    KeyTwoEdges = 0;
    ++KeyTwo;
    own_frames(60);
    check(v->m_fxActive && KeyTwoEdges == 1, "key 2: my smoke is on, one key press is sent (%u)", KeyTwoEdges);
    ++KeyTwo;
    own_frames(60);
    check(!v->m_fxActive && KeyTwoEdges == 2, "key 2 again: off, one more press (%u)", KeyTwoEdges);
    leave(20);

    v = (CPlane *)spawn(21, MODEL_SHAMAL, 300.0f, 120.0f, 60.0f);
    check(v && board(21), "I fly the Shamal, nothing below it");
    v->m_aWheelRatios[0] = v->m_aWheelRatios[1] = v->m_aWheelRatios[2] = v->m_aWheelRatios[3] = 1.0f;
    own_frames(90);
    InCar d;
    check(v->m_fLGearAngle == 1.0f && game::local_incar(d) && d.landing_gear == 1, "GTA pulls the gear up by itself (%.2f), sent", v->m_fLGearAngle);
    ++KeyTwo;
    own_frames(90);
    check(v->m_fLGearAngle == 0.0f && game::local_incar(d) && d.landing_gear == 0, "key 2: gear down and it stays down (%.2f), sent", v->m_fLGearAngle);
    own_frames(200);
    check(v->m_fLGearAngle == 0.0f, "GTA does not pull it up again");
    ++KeyTwo;
    own_frames(90);
    check(v->m_fLGearAngle == 1.0f, "key 2 again: up (%.2f)", v->m_fLGearAngle);
    leave(21);

    v = (CPlane *)spawn(22, MODEL_STUNT, 300.0f, 140.0f, 60.0f);
    driver(1, 22, 300.0f, 140.0f, 60.0f);
    drive(1, 22, 0, 5);
    check(!v->m_fxActive, "another player's Stuntplane: no smoke");
    drive(1, 22, 512, 10);
    check(v->m_fxActive, "he presses 2: smoke");
    drive(1, 22, 0, 10);
    check(v->m_fxActive, "he releases the key: smoke stays");
    drive(1, 22, 512, 10);
    check(!v->m_fxActive, "2 again: off");
    game::remote_destroy(1);
    game::vehicle_destroy(22);
}

static void helicopter()
{
    printf("---- searchlight of another player's Police Maverick\n");
    CHeli *v = (CHeli *)spawn(30, MODEL_POLMAV, 400.0f, 100.0f, 60.0f);
    driver(1, 30, 400.0f, 100.0f, 60.0f);
    drive(1, 30, 0, 5);
    check(!v->m_bSearchLightOn, "off");
    drive(1, 30, 2, 10);
    check(v->m_bSearchLightOn, "KEY_CROUCH: on");
    drive(1, 30, 0, 200);
    check(v->m_bSearchLightOn && v->m_LightBrightness > 0.0f, "stays on, brightness %.2f", v->m_LightBrightness);
    drive(1, 30, 2, 10);
    check(!v->m_bSearchLightOn, "KEY_CROUCH again: off");
    drive(1, 30, 0, 1);
    drive(1, 30, 2, 1);
    check(v->m_bSearchLightOn, "on again");
    game::remote_destroy(1);
    begin_frame();
    v->ProcessControl();
    check(!v->m_bSearchLightOn, "he leaves the game: the light goes off");
    game::vehicle_destroy(30);
}

static void shot_down(const char *what, uint16_t id, int model)
{
    CVehicle *v = spawn(id, model, 450.0f, 200.0f + id, 200.0f);
    CPed *ped = driver(1, id, 450.0f, 200.0f + id, 200.0f);
    v->m_nVehicleFlags.bEngineOn = true;
    drive(1, id, 8, 5);
    Explosions = 0;
    v->InflictDamage(Own, WEAPONTYPE_ROCKET, 500.0f, v->GetPosition());
    drive(1, id, 8, 5);
    check(Explosions == 0 && v->GetStatus() == STATUS_PLAYER_PLAYBACKFROMBUFFER && v->m_nHealth == 1000.0f, "%s of another player, half destroyed: his client says how much health is left", what);
    v->InflictDamage(Own, WEAPONTYPE_ROCKET, 2000.0f, v->GetPosition());
    begin_frame();
    game::remote_process();
    check(Explosions == 1 && v->GetStatus() == STATUS_WRECKED, "    destroyed by my rocket: it explodes at once");
    drive(1, id, 8, 5);
    check(Explosions == 1 && v->GetStatus() == STATUS_WRECKED, "    once only");
    game::vehicle_destroy(id);
    mcsamp::OnFoot walk;
    walk.x = 450.0f;
    walk.y = 200.0f + id;
    walk.z = 200.0f;
    walk.health = 100;
    game::remote_onfoot(1, walk);
    begin_frame();
    game::remote_process();
    check(!ped->m_nPedFlags.bInVehicle && !ped->m_nPedFlags.bDontRender, "    he got out alive on his screen: he is visible again");
    game::remote_destroy(1);
}

static void water()
{
    printf("---- water\n");
    Sea = true;
    CPlane *v = (CPlane *)spawn(40, MODEL_VORTEX, 100.0f, 600.0f, 0.0f);
    driver(1, 40, 100.0f, 600.0f, 0.0f);
    v->m_nVehicleFlags.bEngineOn = true;
    bool drowning = false;
    for (int i = 0; i < 120; ++i)
    {
        v->SetPosition(CVector(100.0f, 600.0f, -0.3f));  // sync dia: atas air
        drive(1, 40, 8, 1);
        drowning |= v->m_nVehicleFlags.bIsDrowning || !v->m_nVehicleFlags.bEngineOn;
    }
    check(!drowning, "another player's Vortex floats on the sea");
    check(v->GetStatus() != STATUS_PLAYER, "GTA status restored after every frame");
    game::remote_destroy(1);
    game::vehicle_destroy(40);

    CVehicle *b = spawn(41, MODEL_NRG500, 100.0f, 600.0f, -3.0f);
    check(b && !game::put_in_vehicle(41, 0) && !Own->m_nPedFlags.bInVehicle, "bike under water: we are not put on it");
    b->SetPosition(CVector(100.0f, 600.0f, 4.0f));
    check(game::put_in_vehicle(41, 0) && Own->m_nPedFlags.bInVehicle, "the same bike above the water: yes");
    leave(41);
    CVehicle *c = spawn(42, MODEL_PACKER, 100.0f, 600.0f, -3.0f);
    check(c && game::put_in_vehicle(42, 0), "a car under water: yes (GTA does not throw us out)");
    leave(42);
    Sea = false;
}

static void boat_guns()
{
    printf("---- Predator guns of another player\n");
    Sea = true;
    CVehicle *v = spawn(50, MODEL_PREDATOR, 100.0f, 700.0f, 0.0f);
    CPed *ped = driver(1, 50, 100.0f, 700.0f, 0.0f);
    check(v && ped->m_pMyVehicle == v, "he drives it");
    game::VehicleFire fire;
    auto run = [&](int frames) {
        while (frames-- > 0)
        {
            game::remote_vehicle_fire(1, 50, fire);
            drive(1, 50, 0, 1);
        }
    };
    Rounds = 0;
    run(30);
    check(Rounds == 0, "no key: no shot");
    fire.guns = true;
    run(62);
    const int first = Rounds;
    check(first >= 12 && first <= 40, "1 s of KEY_FIRE: %d bullets (GTA: two every 125 ms or so)", first);
    run(300);
    check(Rounds < first * 6, "clip of 20 with its reload time (%d after 6 s)", Rounds);
    fire.guns = false;
    const int before = Rounds;
    run(30);
    check(Rounds == before, "released: silence");
    game::remote_destroy(1);
    game::vehicle_destroy(50);
    Sea = false;
}

static void bicycles()
{
    printf("---- BMX hop\n");
    CBmx *v = (CBmx *)spawn(60, MODEL_BMX, 500.0f, 100.0f, 60.0f);
    CPed *ped = driver(1, 60, 500.0f, 100.0f, 60.0f);
    auto hop = [](CPed *p) { return RpAnimBlendClumpGetAssociation((RpClump *)p->m_pRwObject, ANIM_BIKE_BUNNYHOP); };
    auto animate = [](CPed *p) { RpAnimBlendClumpUpdateAnimations((RpClump *)p->m_pRwObject, 0.016f, true); };
    drive(1, 60, 0, 5);
    check(!hop(ped), "he rides: no hop");
    for (int i = 0; i < 15; ++i)
    {
        drive(1, 60, 1, 1);
        animate(ped);
    }
    CAnimBlendAssociation *a = hop(ped);
    check(a && !a->IsFlagSet(ABA_FLAG_ISPLAYING) && a->GetCurrentTime() > 0.05f, "KEY_ACTION held: he crouches (%.2f s)", a ? a->GetCurrentTime() : -1.0f);
    float peak = 0.0f;
    int frames = 0;
    for (; frames < 200 && hop(ped); ++frames)
    {
        drive(1, 60, 0, 1);
        animate(ped);
        if (hop(ped))
            peak = hop(ped)->GetBlendAmount() > peak ? hop(ped)->GetBlendAmount() : peak;
    }
    check(peak > 0.9f && frames > 10 && frames < 90, "released: he jumps, then the animation ends (%d frames)", frames);
    drive(1, 60, 0, 2);
    check(v->m_fControlJump == 0.0f, "ready for the next hop");
    drive(1, 60, 1, 1);
    check(hop(ped) != NULL, "next hop");
    game::remote_destroy(1);
    game::vehicle_destroy(60);

    v = (CBmx *)spawn(61, MODEL_BMX, 500.0f, 120.0f, 60.0f);
    check(v && board(61), "I ride the BMX");
    begin_frame();
    InCar d;
    check(game::local_incar(d) && !(d.keys & 1), "no hop: no KEY_ACTION");
    CAnimManager::BlendAnimation((RpClump *)Own->m_pRwObject, v->RideAnimData.m_animGroup, ANIM_BIKE_BUNNYHOP, 8.0f);
    int held = 0, edges = 0;
    bool was = false;
    for (int i = 0; i < 40; ++i)
    {
        begin_frame();
        const bool now = game::local_incar(d) && (d.keys & 1);
        held += now;
        edges += now && !was;
        was = now;
    }
    check(edges == 1 && held >= 6 && held <= 9, "I hop: KEY_ACTION once, %d frames", held);
    leave(61);
}

// ---- putaran pesawat: fizik GTA penuh (CWorld::Process), paket setiap ~33 ms, 60 FPS
static mcsamp::Axes axes_of(const CMatrix &m)
{
    mcsamp::Axes a;
    a.right = {m.GetRight().x, m.GetRight().y, m.GetRight().z};
    a.forward = {m.GetForward().x, m.GetForward().y, m.GetForward().z};
    a.up = {m.GetUp().x, m.GetUp().y, m.GetUp().z};
    return a;
}

static float angle_between(const mcsamp::Axes &a, const mcsamp::Axes &b)
{
    mcsamp::Vec turn;
    return mcsamp::turn_between(a, b, turn) ? std::sqrt(mcsamp::dot(turn, turn)) * 57.29578f : 180.0f;
}

static void spinning(const char *what, uint16_t id, int model, const mcsamp::Vec &degrees_per_second, float worst)
{
    Sea = model == MODEL_PREDATOR;
    const CVector start(-500.0f + id, Sea ? 600.0f : 100.0f, Sea ? 0.0f : 200.0f), speed(0.0f, 0.8f, 0.0f);  // 40 m/s
    CVehicle *v = spawn(id, model, start.x, start.y, start.z);
    driver(1, id, start.x, start.y, start.z);
    const mcsamp::Axes first = axes_of(v->GetMatrix());
    const float ms = 3.14159265f / 180.0f / 1000.0f;
    float total = 0.0f, most = 0.0f, far_off = 0.0f;
    int next = 0, n = 0;
    uint32 seed = 7;
    for (int t = 0; t < 4000; t += 16)
    {
        begin_frame();
        const mcsamp::Axes real = mcsamp::turned(first, degrees_per_second * (ms * t));
        const CVector at = start + speed * (t / 20.0f);
        if (t >= next)
        {
            seed = seed * 1103515245 + 12345;
            next = t + 25 + (seed >> 16) % 17;  // 25..41 ms
            CMatrix m;
            m.GetRight() = CVector(real.right.x, real.right.y, real.right.z);
            m.GetForward() = CVector(real.forward.x, real.forward.y, real.forward.z);
            m.GetUp() = CVector(real.up.x, real.up.y, real.up.z);
            InCar d = packet_of(v, 8);
            game::quat_from_matrix(m, d.qw, d.qx, d.qy, d.qz);
            d.x = at.x;
            d.y = at.y;
            d.z = at.z;
            d.vy = speed.y;
            game::remote_incar(1, id, d);
        }
        game::remote_process();
        CWorld::Process();
        if (t > 500)
        {
            const float off = angle_between(axes_of(v->GetMatrix()), mcsamp::turned(first, degrees_per_second * (ms * (t + 16))));
            total += off;
            most = std::max(most, off);
            far_off = std::max(far_off, dist(v->GetPosition(), start + speed * ((t + 16) / 20.0f)));
            ++n;
        }
    }
    check(total / n < worst && most < worst * 2.5f, "%s: average %.1f degrees behind the real one, at most %.1f", what, total / n, most);
    check(far_off < 3.0f, "    and at most %.2f m away", far_off);
    const float before = angle_between(first, axes_of(v->GetMatrix()));
    for (int i = 0; i < 30; ++i)
    {
        begin_frame();
        game::remote_process();
        CWorld::Process();
    }
    const mcsamp::Axes rest = axes_of(v->GetMatrix());
    for (int i = 0; i < 30; ++i)
    {
        begin_frame();
        game::remote_process();
        CWorld::Process();
    }
    check(angle_between(rest, axes_of(v->GetMatrix())) < 1.0f, "    no packets: it stops turning (%.0f -> %.0f)", before, angle_between(first, rest));
    game::remote_destroy(1);
    game::vehicle_destroy(id);
    Sea = false;
}

// ---- kenderaan darat: tayar + suspensi GTA atas lantai, laluan lurus, bulatan, dan berhenti
static const float FloorTop = 20.0f;
static void make_ground(float x, float y, int across, int along)
{
    for (int i = 0; i < across; ++i)
        for (int j = 0; j < along; ++j)
            make_floor(x + 20.0f * i, y + 20.0f * j, FloorTop);
}

struct Path
{
    const char *name;
    float speed;   // m/s
    float radius;  // 0 = lurus
    float stop_after;  // s, 0 = tak berhenti
};

static void at_time(const Path &p, float s, const CVector &start, CVector &pos, CVector &velocity, float &heading)
{
    const bool stopped = p.stop_after > 0.0f && s > p.stop_after;
    if (stopped)
        s = p.stop_after;
    const float way = p.speed * s, v = stopped ? 0.0f : p.speed / 50.0f;
    if (p.radius == 0.0f)
    {
        heading = 0.0f;
        pos = start + CVector(0.0f, way, 0.0f);
    }
    else
    {
        heading = way / p.radius;
        pos = start + CVector(-p.radius * (1.0f - std::cos(heading)), p.radius * std::sin(heading), 0.0f);
    }
    velocity = CVector(-std::sin(heading) * v, std::cos(heading) * v, 0.0f);
}

static void following(const char *what, uint16_t id, int model, const Path &p, float worst_away, float worst_angle, float worst_jump)
{
    const CVector start(1200.0f, 1010.0f, FloorTop + 1.5f);
    CVehicle *v = spawn(id, model, start.x, start.y, start.z);
    if (!v)
    {
        check(false, "%s: not created", what);
        return;
    }
    v->m_nVehicleFlags.bEngineOn = true;
    driver(1, id, start.x, start.y, start.z);
    for (int i = 0; i < 90; ++i)  // jatuh ke atas tayar sendiri
    {
        begin_frame();
        CWorld::Process();
    }
    const float ride = v->GetPosition().z;
    const CVector origin(start.x, start.y, ride);
    float total = 0.0f, most = 0.0f, angle_total = 0.0f, angle_most = 0.0f, jump = 0.0f, low = 0.0f;
    int next = 0, n = 0;
    uint32 seed = 11;
    CVector last = v->GetPosition();
    for (int t = 0; t < 6000; t += 16)
    {
        begin_frame();
        CVector pos, velocity;
        float heading;
        if (t >= next)
        {
            seed = seed * 1103515245 + 12345;
            next = t + 32 + (seed >> 16) % 17;  // 32..48 ms
            at_time(p, t / 1000.0f, origin, pos, velocity, heading);
            InCar d;
            CMatrix m;
            m.SetRotateZ(heading);
            game::quat_from_matrix(m, d.qw, d.qx, d.qy, d.qz);
            d.x = pos.x;
            d.y = pos.y;
            d.z = pos.z;
            d.vx = velocity.x;
            d.vy = velocity.y;
            d.car_health = 1000.0f;
            d.health = 100;
            d.keys = velocity.Magnitude() > 0.0f ? 8 : 0;
            d.lr = p.radius != 0.0f && velocity.Magnitude() > 0.0f ? (uint16_t)(int16_t)-40 : 0;
            game::remote_incar(1, id, d);
        }
        game::remote_process();
        CWorld::Process();
        at_time(p, (t + 16) / 1000.0f, origin, pos, velocity, heading);
        const CVector now = v->GetPosition();
        if (t > 1000 && (p.stop_after == 0.0f || t < p.stop_after * 1000.0f || t > p.stop_after * 1000.0f + 1000.0f))
        {
            const CVector off = now - pos;
            const float away = off.Magnitude2D();
            total += away;
            most = std::max(most, away);
            low = std::max(low, std::fabs(off.z));
            CMatrix m;
            m.SetRotateZ(heading);
            const float angle = angle_between(axes_of(v->GetMatrix()), axes_of(m));
            angle_total += angle;
            angle_most = std::max(angle_most, angle);
            const CVector expected = velocity * 0.8f;  // 16 ms dalam unit 20 ms
            jump = std::max(jump, (now - last - expected).Magnitude2D());
            ++n;
        }
        last = now;
    }
    check(total / n < worst_away && most < worst_away * 2.0f && low < 0.25f, "%s, %s: average %.2f m away, at most %.2f m, height %.2f m",
          what, p.name, total / n, most, low);
    check(angle_total / n < worst_angle && angle_most < worst_angle * 2.0f && jump < worst_jump,
          "    average %.1f degrees off, at most %.1f; biggest jerk %.2f m in a frame", angle_total / n, angle_most, jump);
    game::remote_destroy(1);
    game::vehicle_destroy(id);
}

// ---- lori + treler pemain lain: sync 200 lori dan 210 treler, pautan GTA sebenar
static void trailer(const Path &p)
{
    const CVector start(1200.0f, 1040.0f, FloorTop + 1.5f);
    CAutomobile *cab = (CAutomobile *)spawn(100, MODEL_LINERUN, start.x, start.y, start.z);
    CAutomobile *t = (CAutomobile *)spawn(101, MODEL_ARTICT1, start.x + 8.0f, start.y - 6.0f, start.z);
    cab->m_aCarNodes[CAR_MISC_A] = NULL;  // titik sambungan = belakang kotak
    cab->m_nVehicleFlags.bEngineOn = true;
    driver(1, 100, start.x, start.y, start.z);
    for (int i = 0; i < 90; ++i)
    {
        begin_frame();
        CWorld::Process();
    }
    check(game::vehicle_attach_trailer(100, 101) && t->m_pTowingVehicle == cab, "%s: trailer joined to his truck", p.name);
    const float ride = cab->GetPosition().z;
    const CVector origin(start.x, start.y, ride);
    const float behind = dist(cab->GetPosition(), t->GetPosition()), height = t->GetPosition().z;
    float most = 0.0f, total = 0.0f, jump = 0.0f;
    int n = 0, loose = 0, next = 0;
    CVector last = t->GetPosition();
    float trailer_heading = 0.0f;
    CVector real = origin + CVector(0.0f, -behind, 0.0f), real_before = real;
    for (int t_ms = 0; t_ms < 6000; t_ms += 16)
    {
        begin_frame();
        CVector pos, velocity;
        float heading;
        if (t_ms >= next)
        {
            next = t_ms + 40;
            at_time(p, t_ms / 1000.0f, origin, pos, velocity, heading);
            InCar d;
            CMatrix m;
            m.SetRotateZ(heading);
            game::quat_from_matrix(m, d.qw, d.qx, d.qy, d.qz);
            d.x = pos.x;
            d.y = pos.y;
            d.z = pos.z;
            d.vx = velocity.x;
            d.vy = velocity.y;
            d.car_health = 1000.0f;
            d.health = 100;
            d.keys = 8;
            game::remote_incar(1, 100, d);
            game::TrailerSync s;
            m.SetRotateZ(trailer_heading);
            game::quat_from_matrix(m, s.qw, s.qx, s.qy, s.qz);
            s.x = real.x;
            s.y = real.y;
            s.z = height;
            s.vx = (real.x - real_before.x) / 0.8f;
            s.vy = (real.y - real_before.y) / 0.8f;
            game::vehicle_trailer_apply(101, s);
        }
        game::remote_process();
        CWorld::Process();
        // treler sebenar: ditarik titik belakang lori (jarak tetap ke lori)
        at_time(p, (t_ms + 16) / 1000.0f, origin, pos, velocity, heading);
        real_before = real;
        const CVector pull = pos - real;
        real = pos - pull * (behind / pull.Magnitude());
        trailer_heading = std::atan2(-pull.x, pull.y);
        loose += t->m_pTowingVehicle != cab;
        const CVector now = t->GetPosition();
        if (t_ms > 1000)
        {
            const float away = (now - real).Magnitude2D();
            total += away;
            most = std::max(most, away);
            jump = std::max(jump, (now - last - (real - real_before)).Magnitude2D());
            ++n;
        }
        last = now;
    }
    check(loose == 0, "    never let go (%d frames)", loose);
    check(total / n < 1.0f && most < 1.6f && jump < 0.35f, "    average %.2f m away, at most %.2f m, biggest jerk %.2f m in a frame", total / n, most, jump);
    game::vehicle_detach_trailer(100);
    check(!t->m_pTowingVehicle && !cab->m_pVehicleBeingTowed, "    released when the server says so");
    game::remote_destroy(1);
    game::vehicle_destroy(100);
    game::vehicle_destroy(101);
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    Own->SetModelIndex(0);  // klump: task pemain main animasi bila masuk kenderaan
    CTimer::ms_fTimeStep = 50.0f / 60.0f;
    CVehicleModelInfo::CVehicleStructure::m_pInfoPool =
        new CPool<CVehicleModelInfo::CVehicleStructure, CVehicleModelInfo::CVehicleStructure>(64, "VehicleStruct");
    handling(MODEL_PACKER, VEHICLE_TYPE_CAR, VT_PACKER, 8000.0f, 48273.0f);
    handling(MODEL_ANDROM, VEHICLE_TYPE_PLANE, VT_ANDROM, 40000.0f, 500000.0f);
    handling(MODEL_CEMENT, VEHICLE_TYPE_CAR, VT_CEMENT, 5500.0f, 33187.0f);
    handling(MODEL_STUNT, VEHICLE_TYPE_PLANE, VT_STUNT, 5000.0f, 24000.0f);
    handling(MODEL_SHAMAL, VEHICLE_TYPE_PLANE, VT_SHAMAL, 15000.0f, 87000.0f);
    handling(MODEL_VORTEX, VEHICLE_TYPE_PLANE, VT_VORTEX, 1900.0f, 4795.0f);
    handling(MODEL_POLMAV, VEHICLE_TYPE_HELI, VT_POLICEMAV, 4500.0f, 26343.0f)->mFlags = MF_IS_HELI;
    handling(MODEL_PREDATOR, VEHICLE_TYPE_BOAT, VT_PREDATOR, 2200.0f, 20210.0f);
    handling(MODEL_NRG500, VEHICLE_TYPE_BIKE, VT_NRG500, 400.0f, 200.0f);
    handling(MODEL_BMX, VEHICLE_TYPE_BMX, VT_BMX, 100.0f, 39.0f);
    handling(MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f);
    handling(MODEL_MONSTER, VEHICLE_TYPE_MONSTERTRUCK, VT_MONSTER, 5000.0f, 20000.0f);
    handling(MODEL_QUAD, VEHICLE_TYPE_QUADBIKE, VT_QUADBIKE, 400.0f, 300.0f);
    handling(MODEL_LINERUN, VEHICLE_TYPE_CAR, VT_LINERUN, 3800.0f, 19953.0f);
    handling(MODEL_ARTICT1, VEHICLE_TYPE_TRAILER, VT_ARTICT1, 3800.0f, 30000.0f);
    if (!getenv("MC_GROUND_ONLY"))
    {
    moving_parts();
    own_parts();
    smoke_and_gear();
    helicopter();
    printf("---- other players' aircraft shot down\n");
    shot_down("Stuntplane", 31, MODEL_STUNT);
    shot_down("Police Maverick", 32, MODEL_POLMAV);
    water();
    boat_guns();
    bicycles();
    printf("---- turning of other players' aircraft and boats (GTA physics, 60 FPS, a packet every 25-41 ms)\n");
    spinning("Stuntplane, roll of 200 degrees a second", 70, MODEL_STUNT, {0.0f, 200.0f, 0.0f}, 6.0f);
    spinning("Stuntplane, looping of 90 degrees a second", 71, MODEL_STUNT, {90.0f, 0.0f, 0.0f}, 3.0f);
    spinning("Shamal flying straight", 72, MODEL_SHAMAL, {0.0f, 0.0f, 0.0f}, 0.5f);
    spinning("Police Maverick, turning 120 degrees a second", 73, MODEL_POLMAV, {0.0f, 0.0f, 120.0f}, 4.0f);
    spinning("Predator, turning 60 degrees a second", 74, MODEL_PREDATOR, {0.0f, 0.0f, 60.0f}, 3.0f);
    }
    printf("---- cars, motorcycles, bicycles and quads of other players on the ground (GTA physics, 60 FPS, a packet every 32-48 ms)\n");
    make_ground(1100.0f, 1000.0f, 12, 12);
    const Path straight = {"straight on at 90 km/h", 25.0f, 0.0f, 0.0f};
    const Path circle = {"circle of 40 m at 54 km/h", 15.0f, 40.0f, 0.0f};
    const Path stop = {"stops after 3 s", 15.0f, 0.0f, 3.0f};
    uint16_t id = 80;
    struct Kind
    {
        const char *name;
        int model;
    } kinds[] = {{"Infernus", MODEL_INFERNUS}, {"NRG-500", MODEL_NRG500}, {"BMX", MODEL_BMX}, {"Quad", MODEL_QUAD}, {"Monster", MODEL_MONSTER}};
    for (const Kind &k : kinds)
        for (const Path *p : {&straight, &circle, &stop})
            following(k.name, id++, k.model, *p, 1.0f, 8.0f, 0.35f);
    printf("---- truck and trailer of another player\n");
    trailer(straight);
    trailer(circle);
    printf("vehicle_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
