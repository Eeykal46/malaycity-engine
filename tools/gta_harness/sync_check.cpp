// C++, tools/gta_harness/sync_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Sync kenderaan hujung ke hujung atas kod GTA SEBENAR. Pusingan 1: pemain sendiri memandu (pad berskrip) atas jalan dari
// segi tiga (rata, bukit, lompatan, dinding) dan paket 200 dia diambil dengan penghantar sebenar (local_incar). Pusingan 2:
// paket tu lalu rangkaian tiruan (lambat, tak sekata, hilang, tersekat) dan kenderaan yang sama dipandu "pemain lain" lewat
// jambatan (remote_incar + remote_process), CWorld::Process jalankan fizik. Yang diukur ialah apa yang kita nampak: jauh
// dari tempat sebenar, sentakan setiap frame, lompatan. Pusingan 3 (MC_PC=1): cara client PC 0.3.7 (pad tiruan + status
// pemain) pada paket yang sama, untuk banding.
//   sync_check               semua ujian, keluar 1 kalau ada yang gagal
//   MC_TABLE=1 sync_check    jadual angka sahaja
#define protected public
#define private public
#define HARNESS_OWN_WHEELS
#include "tools/gta_harness/vehicles.h"

#include "mc/samp/core/game.h"
#include "mc/samp/core/network.h"
#include "mc/samp/core/rotation.h"
#include "mc/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Collision/ColTriangle.h"
#include "Code/Collision/Collision.h"
#include "Code/Core/Pad.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Task/TaskPlayer.h"
#include "Code/Vehicles/Floater.h"
#include "Code/Vehicles/WaterLevel.h"

#include <chrono>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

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
unsigned key_presses(const char *)
{
    return 0;
}
namespace game
{
void head_look_local(uint32)
{
}
void head_look_remote(uint16_t, CPed *, uint32)
{
}
static bool MapLoaded = true;
bool ground_ready(CPhysical *)
{
    return MapLoaded;
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}

void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}
void CAudioEngine::ReportWaterSplash(CPhysical *, float, bool8)
{
}
void cBuoyancy::AddSplashParticles(CPhysical *, CVector, CVector, CVector, bool8)  // tiada kesan
{
}
void CTaskSimpleSwim::ProcessEffects(CPed *)
{
}
void Fx_c::TriggerWaterSplash(CVector &)
{
}
static bool Water;  // laut aras 0
bool CWaterLevel::GetWaterLevelNoWaves(float, float, float, float *level, float *big, float *small)
{
    if (!Water)
        return false;
    *level = 0.0f;
    if (big)
        *big = 0.0f;
    if (small)
        *small = 0.0f;
    return true;
}

// ---- pad berskrip
struct Input
{
    int lr = 0, ud = 0;  // -128 .. 128
    bool gas = false, brake = false, hand = false;
};
static Input Pad;
int16 CPad::GetSteeringLeftRight()
{
    return (int16)Pad.lr;
}
int16 CPad::GetSteeringUpDown()
{
    return (int16)Pad.ud;
}
int16 CPad::GetAccelerate()
{
    return Pad.gas ? 255 : 0;
}
int16 CPad::GetBrake()
{
    return Pad.brake ? 255 : 0;
}
int16 CPad::GetHandBrake()
{
    return Pad.hand ? 255 : 0;
}
bool CPad::GetExitVehicle()
{
    return false;
}

// ---- jalan dari segi tiga, berulang setiap 100 m
static const float Tile = 100.0f, Cell = 2.5f, Level = 20.0f;
enum GroundKind
{
    Flat,
    Hills,
    Jumps,
    Bumps,
    GroundKinds
};
static float height(int kind, float x, float y)
{
    const float p = 6.2831853f / Tile;
    switch (kind)
    {
    case Hills:  // naik turun 3 m, cerun sampai 20%
        return 3.0f * std::sin(p * y) + 1.0f * std::sin(p * 2.0f * x + 1.0f) + 0.3f * std::sin(p * 7.0f * y);
    case Jumps:  // tanjakan 1.5 m setiap 100 m yang tiba-tiba habis
        return y > 40.0f && y <= 50.0f ? (y - 40.0f) * 0.15f : 0.0f;
    case Bumps:  // bonggol + tepi jalan 0.15 m
        return (std::fmod(y, 20.0f) < 2.5f ? 0.15f : 0.0f) + 0.05f * std::sin(p * 10.0f * x);
    default:
        return 0.0f;
    }
}

static CColModel *ground_model(int kind)
{
    const int n = (int)(Tile / Cell);
    CColModel *m = new CColModel();
    const float half = Tile * 0.5f;
    m->SetBoundBoxMin(CVector(-half, -half, -6.0f));
    m->SetBoundBoxMax(CVector(half, half, 6.0f));
    m->SetBoundOffset(CVector(0.0f, 0.0f, 0.0f));
    m->SetBoundRadius(half * 1.5f);
    m->AllocateData(0, 0, 0, (n + 1) * (n + 1), n * n * 2, false);
    CCollisionData *d = m->GetCollisionData();
    d->m_pTrianglePlaneArray = NULL;  // AllocateData tinggalkan yang ni kepada pemuat fail kolisi
    d->m_nNoOfShadTriangles = d->m_nNoOfShadTriangleVerts = 0;
    d->m_pTriCompressedShadVectorArray = NULL;
    d->m_pShadTriangleArray = NULL;
    d->m_modelSec = NULL;
    d->m_useDisksNotLines = d->m_useColModelSections = d->m_hasShadowTris = 0;
    for (int j = 0; j <= n; ++j)
        for (int i = 0; i <= n; ++i)
        {
            const float x = i * Cell, y = j * Cell;
            CVector v(x - half, y - half, height(kind, x, j == n ? 0.0f : y));
            d->m_pTriCompressedVectorArray[j * (n + 1) + i] = v;
        }
    int t = 0;
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
        {
            const int a = j * (n + 1) + i, b = a + 1, c = a + n + 1, e = c + 1;
            d->m_pTriangleArray[t++].Set(a, c, b, 0, 0xFF);
            d->m_pTriangleArray[t++].Set(b, c, e, 0, 0xFF);
        }
    return m;
}

// ---- kenderaan: angka kendalian GTA (data/handling.cfg), rangka kotak
struct Kind
{
    const char *name;
    int model;
    VehicleType type;
    tVehicleType id;
    float mass, turn_mass, drag, com_y, com_z, grip, grip_loss, grip_bias;
    float top, accel, inertia;
    char drive;
    float brake, brake_bias, lock, spring, damp, up, down, spring_bias, dive;
    uint32 flags;
    float width, front, rear, low, high, axle_front, axle_rear, wheel_x, wheel_z, wheel;
};
static const Kind Kinds[] = {
    {"Infernus", MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.3f, 1.5f, 0.0f, -0.25f, 0.70f, 0.8f, 0.50f, 240.0f, 30.0f, 10.0f, '4', 11.0f, 0.51f, 30.0f, 1.2f, 0.19f,
     0.25f, -0.10f, 0.5f, 0.4f, 0x00C04000, 1.0f, 2.4f, -2.4f, -0.45f, 0.75f, 1.45f, -1.35f, 0.85f, -0.2f, 0.7f},
    {"Sultan", MODEL_SULTAN, VEHICLE_TYPE_CAR, VT_SULTAN, 1400.0f, 3400.0f, 2.4f, 0.1f, -0.1f, 0.80f, 0.8f, 0.5f, 200.0f, 28.0f, 5.0f, '4', 10.0f, 0.5f, 30.0f, 1.2f, 0.15f, 0.28f, -0.20f,
     0.5f, 0.3f, 0x04000002, 1.0f, 2.3f, -2.3f, -0.45f, 0.8f, 1.4f, -1.4f, 0.8f, -0.2f, 0.7f},
    {"NRG-500", MODEL_NRG500, VEHICLE_TYPE_BIKE, VT_NRG500, 400.0f, 200.0f, 4.0f, 0.08f, -0.09f, 1.8f, 0.9f, 0.48f, 190.0f, 60.0f, 5.0f, 'R', 15.0f, 0.50f, 35.0f, 0.85f, 0.15f, 0.15f,
     -0.16f, 0.5f, 0.0f, 0x2, 0.25f, 1.0f, -1.0f, -0.35f, 0.55f, 0.72f, -0.68f, 0.0f, -0.28f, 0.68f},
    {"BMX", MODEL_BMX, VEHICLE_TYPE_BMX, VT_BMX, 100.0f, 39.0f, 7.0f, 0.05f, -0.09f, 1.6f, 0.9f, 0.48f, 120.0f, 18.0f, 5.0f, 'R', 19.0f, 0.50f, 35.0f, 0.80f, 0.15f, 0.20f, -0.10f, 0.5f,
     0.0f, 0x0, 0.2f, 0.9f, -0.9f, -0.35f, 0.5f, 0.55f, -0.5f, 0.0f, -0.28f, 0.6f},
    {"Coach", MODEL_COACH, VEHICLE_TYPE_CAR, VT_COACH, 9500.0f, 57324.6f, 1.8f, 0.0f, 0.0f, 0.65f, 0.85f, 0.35f, 160.0f, 18.0f, 10.0f, 'R', 5.7f, 0.35f, 30.0f, 1.5f, 0.04f, 0.45f, -0.25f,
     0.5f, 0.0f, 0x200000, 1.35f, 5.5f, -5.5f, -1.0f, 1.6f, 3.5f, -3.2f, 1.1f, -0.7f, 1.0f},
};
static const int KindCount = sizeof(Kinds) / sizeof(*Kinds);

void CVehicleModelInfo::GetWheelPosn(int32 i, CVector &posn, bool)
{
    const Kind *k = &Kinds[0];
    for (const Kind &c : Kinds)
        if (CModelInfo::GetModelInfo(c.model) == this)
            k = &c;
    posn = CVector(i < 2 ? -k->wheel_x : k->wheel_x, i == 0 || i == 2 ? k->axle_front : k->axle_rear, k->wheel_z);
}

static void add_kind(const Kind &k)
{
    tHandlingData *h = handling(k.model, k.type, k.id, k.mass, k.turn_mass);
    memset((void *)h, 0, sizeof(*h));
    h->nVehicleID = k.id;
    h->fMass = k.mass;
    h->fTurnMass = k.turn_mass;
    h->fDragCoeff = k.drag;
    h->CentreOfMass = CVector(0.0f, k.com_y, k.com_z);
    h->nPercentSubmerged = 75;
    h->fTractionMultiplier = k.grip;
    h->fTractionLoss = k.grip_loss;
    h->fTractionBias = k.grip_bias;
    h->Transmission.m_nDriveType = k.drive;
    h->Transmission.m_nEngineType = 'P';
    h->Transmission.m_nNumberOfGears = 5;
    h->Transmission.m_fMaxVelocity = k.top;
    h->Transmission.m_fEngineAcceleration = k.accel;
    h->Transmission.m_fEngineInertia = k.inertia;
    h->fBrakeDeceleration = k.brake;
    h->fBrakeBias = k.brake_bias;
    h->fSteeringLock = k.lock;
    h->fSuspensionForce = k.spring;
    h->fSuspensionDamping = k.damp;
    h->fSuspensionUpperLimit = k.up;
    h->fSuspensionLowerLimit = k.down;
    h->fSuspensionBias = k.spring_bias;
    h->fSuspensionAntiDive = k.dive;
    h->fCollisionDamageMultiplier = 0.5f;
    h->hFlags = k.flags;
    mod_HandlingManager.ConvertDataToGameUnits(h);
    CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(k.model);
    mi->m_wheelScale = mi->m_wheelScaleRear = k.wheel;
    mi->SetColModel(box_model(CVector(-k.width, k.rear, k.low), CVector(k.width, k.front, k.high)), false);
    seats({k.model});
    if (k.type != VEHICLE_TYPE_BIKE && k.type != VEHICLE_TYPE_BMX)
        return;
    const bool bmx = k.type == VEHICLE_TYPE_BMX;
    tBikeHandlingData *b = mod_HandlingManager.GetBikePointer(k.id);
    memset((void *)b, 0, sizeof(*b));
    b->nVehicleID = k.id;
    b->fLeanFwdCOMMult = bmx ? 0.35f : 0.25f;
    b->fLeanFwdForceMult = bmx ? 0.50f : 0.10f;
    b->fLeanBakCOMMult = 0.30f;
    b->fLeanBakForceMult = bmx ? 0.09f : 0.10f;
    b->fMaxBankAngle = bmx ? 48.0f : 55.0f;
    b->fFullAnimAngle = bmx ? 43.0f : 38.0f;
    b->fDesLeanReturnFrac = bmx ? 0.92f : 0.95f;
    b->fSpeedSteerFrac = 0.60f;
    b->fSlippySpeedSteerMult = bmx ? 1.0f : 0.5f;
    b->fNoRiderCOMz = 0.1f;
    b->fWheelieBalancePoint = bmx ? 45.0f : 30.0f;
    b->fStoppieBalancePoint = -35.0f;
    b->fWheelieSteerMult = bmx ? -0.007f : -0.012f;
    b->fRearBalanceMult = bmx ? 1.0f : 0.7f;
    b->fFrontBalanceMult = bmx ? 0.5f : 0.6f;
    mod_HandlingManager.ConvertBikeDataToGameUnits(b);
}

// ---- cara pandu
enum Style
{
    Cruise,    // pecut, belok sana sini, brek, brek tangan, undur
    Straight,  // pecut lurus
    Crash,     // langgar dinding, undur, pusing, pergi
    Styles
};
static Input script(Style style, int ms)
{
    Input p;
    const float s = ms / 1000.0f;
    if (style == Straight)
    {
        p.gas = true;
        return p;
    }
    if (style == Crash)
    {
        p.gas = s < 5.0f || s > 7.5f;
        p.brake = s >= 5.5f && s < 7.5f;
        p.lr = s >= 5.5f && s < 7.5f ? 100 : s > 7.5f && s < 9.0f ? -100 : 0;
        return p;
    }
    if (s < 4.0f)
        p.gas = true;
    else if (s < 4.6f)
        p.gas = true, p.lr = 90;
    else if (s < 5.6f)
        p.gas = true, p.lr = -100;
    else if (s < 6.4f)
        p.gas = true, p.lr = 80;
    else if (s < 7.4f)
        p.brake = true;
    else if (s < 9.4f)
        p.gas = true, p.lr = 60;
    else if (s < 10.0f)
        p.hand = true, p.lr = 128;
    else if (s < 12.0f)
        p.gas = true;
    else if (s < 15.5f)
        p.brake = true, p.lr = s > 14.0f ? -80 : 0;  // berhenti, kemudian undur
    else
        p.gas = true, p.lr = s < 17.0f ? 50 : 0;
    return p;
}

// ---- pusingan 1: pemandu sebenar
struct Shot
{
    CVector pos, speed;
    mcsamp::Axes axes;
};
struct Sent
{
    int at;
    InCar d;
};
struct Trip
{
    std::vector<Shot> shots;  // selepas setiap frame
    std::vector<Sent> packets;
};
static const int FrameMs = 16;
static const uint16_t Car = 1;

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

static Shot shot_of(CVehicle *v)
{
    Shot s;
    s.pos = v->GetPosition();
    s.speed = v->m_vecMoveSpeed;
    s.axes = axes_of(v->GetMatrix());
    return s;
}

static void begin_frame()
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
}

static CVector start_of(int kind)
{
    return CVector(-1850.0f + 1000.0f * kind, 20.0f, Level + 1.5f);
}

static CVehicle *place_car(const Kind &k, int ground)
{
    const CVector at = start_of(ground);
    CVehicle *v = spawn(Car, k.model, at.x, at.y, at.z + height(ground, 50.0f, at.y));
    v->m_nVehicleFlags.bEngineOn = true;
    return v;
}

static void settle(CVehicle *)
{
    for (int i = 0; i < 90; ++i)  // jatuh ke atas tayar sendiri
    {
        begin_frame();
        game::remote_process();
        CWorld::Process();
    }
}

// pelayan mampatkan paket yang dia edarkan (0.3.7 dan open.mp): kuaternion 16 bit, laju 16 bit
static InCar through_server(InCar d)
{
    auto pack = [](float v) { return std::floor(std::fabs(v) * 65535.0f) / 65535.0f * (v < 0.0f ? -1.0f : 1.0f); };
    d.qx = pack(d.qx);
    d.qy = pack(d.qy);
    d.qz = pack(d.qz);
    const float w = std::max(0.0f, 1.0f - d.qx * d.qx - d.qy * d.qy - d.qz * d.qz);
    d.qw = d.qw < 0.0f ? -std::sqrt(w) : std::sqrt(w);
    const float speed = std::sqrt(d.vx * d.vx + d.vy * d.vy + d.vz * d.vz);
    if (speed > 0.00001f)
    {
        auto unit = [](float v) { return ((float)(int)((v + 1.0f) * 32767.5f) / 32767.5f - 1.0f); };
        d.vx = unit(d.vx / speed) * speed;
        d.vy = unit(d.vy / speed) * speed;
        d.vz = unit(d.vz / speed) * speed;
    }
    d.car_health = std::floor(d.car_health);
    return d;
}

struct Result
{
    int behind = 0;           // ms: berapa lewat apa yang kita nampak
    float away = 0.0f, away_most = 0.0f, angle = 0.0f, angle_most = 0.0f;
    float jerk = 0.0f, jerk_most = 0.0f;  // m dalam satu frame yang tiada pada kenderaan sebenar
    int jerks = 0, jumps = 0, frames = 0;  // frame dengan sentakan > 0.10 m / > 0.5 m
    float turn_most = 0.0f;   // darjah dalam satu frame yang tiada pada kenderaan sebenar
    int turns = 0;            // frame dengan sentakan putaran > 2 darjah
    bool number = true;
};

// Setiap pusingan dalam proses sendiri: dunia sentiasa bermula sama, tiada saki-baki pusingan sebelumnya
struct Shared
{
    Result result;
    int shots, packets;
    Shot shot[4000];
    Sent packet[4000];
};
static Shared *Board;

template <class F>
static bool in_child(F run)
{
    const pid_t child = fork();
    if (!child)
    {
        alarm(240);
        run();
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static void drive_here(const Kind &k, int ground, Style style, int length, Trip &trip)
{
    CVehicle *v = place_car(k, ground);
    Pad = Input();
    settle(v);
    if (!game::put_in_vehicle(Car, 0) || v->GetStatus() != STATUS_PLAYER || v->pDriver != Own)
        check(false, "%s: we could not sit at the wheel", k.name);
    settle(v);
    int last = -1000;
    InCar before;
    for (int t = 0; t < length; t += FrameMs)
    {
        begin_frame();
        Pad = script(style, t);
        InCar d;
        if (game::local_incar(d) && (t - last >= 32 || d.lr != before.lr || d.ud != before.ud || d.keys != before.keys))
        {
            last = t;
            before = d;
            trip.packets.push_back({t, through_server(d)});
        }
        CWorld::Process();
        trip.shots.push_back(shot_of(v));
        if (getenv("MC_DRIVE"))
            printf("D %5d  at %8.2f %8.2f %6.2f  speed %6.3f %6.3f %6.3f  turn %6.3f %6.3f %6.3f  up.z %5.2f fwd.z %5.2f  status %d driver %d  wheels %d  lean %.2f steer %.2f\n", t, v->GetPosition().x,
                   v->GetPosition().y, v->GetPosition().z, v->m_vecMoveSpeed.x, v->m_vecMoveSpeed.y, v->m_vecMoveSpeed.z, v->m_vecTurnSpeed.x, v->m_vecTurnSpeed.y, v->m_vecTurnSpeed.z,
                   v->GetMatrix().GetUp().z, v->GetMatrix().GetForward().z, (int)v->GetStatus(), v->pDriver == Own, (int)((CBike *)v)->nNoOfContactWheels, v->GetRideAnimData() ? v->GetRideAnimData()->m_fLeanAngle : 0.0f, v->GetSteerAngle());
    }
}

static Trip drive(const Kind &k, int ground, Style style, int length)
{
    Trip trip;
    const bool ok = in_child([&] {
        drive_here(k, ground, style, length, trip);
        Board->shots = (int)trip.shots.size();
        Board->packets = (int)trip.packets.size();
        std::copy(trip.shots.begin(), trip.shots.end(), Board->shot);
        std::copy(trip.packets.begin(), trip.packets.end(), Board->packet);
    });
    if (!ok)
        check(false, "%s: the drive crashed", k.name);
    else
    {
        trip.shots.assign(Board->shot, Board->shot + Board->shots);
        trip.packets.assign(Board->packet, Board->packet + Board->packets);
    }
    return trip;
}

// ---- rangkaian: lambat sehala, turun naik, hilang, tersekat sekejap (paket sampai serentak lepas tu)
struct Net
{
    const char *name;
    int delay, jitter;
    int loss;  // seribu
    int stall_every, stall;
};
static const Net Nets[] = {
    {"good", 40, 4, 0, 0, 0},
    {"phone", 70, 25, 20, 0, 0},
    {"bad", 100, 50, 60, 3000, 500},
};

static uint32 Seed;
static float roll()
{
    Seed ^= Seed << 13;
    Seed ^= Seed >> 17;
    Seed ^= Seed << 5;
    return (float)(Seed & 0xFFFFFF) / 16777216.0f;
}

struct Arrival
{
    int at;
    const InCar *d;
};
static std::vector<Arrival> deliver(const Trip &trip, const Net &net)
{
    std::vector<Arrival> all;
    std::vector<int> order;
    for (const Sent &s : trip.packets)
    {
        const float r = roll();
        if (roll() * 1000.0f < net.loss)
            continue;
        int at = s.at + net.delay + (int)(-std::log(1.0f - r * 0.999f) * net.jitter * 0.5f);
        if (net.stall_every && at % net.stall_every < net.stall)
            at += net.stall - at % net.stall_every;
        all.push_back({at, &s.d});
        order.push_back(s.at);
    }
    // UNRELIABLE_SEQUENCED: paket yang lebih lama daripada yang sudah sampai dibuang
    std::vector<Arrival> kept;
    for (size_t i = 0; i < all.size(); ++i)
    {
        bool late = false;
        for (size_t j = i + 1; j < all.size() && j < i + 40; ++j)
            late |= all[j].at < all[i].at;
        if (!late)
            kept.push_back(all[i]);
    }
    return kept;
}

// ---- pusingan 2 dan 3
static CVector vec(float x, float y, float z)
{
    return CVector(x, y, z);
}

static float held(float v, float limit)
{
    return std::max(-limit, std::min(limit, v));
}

// client PC 0.3.7 CRemotePlayer: sekali setiap paket + setiap frame (nota samp-rs remote-control-vehicles.md)
static void pc_packet(CVehicle *v, const InCar &d)
{
    const CVector target = vec(d.x, d.y, d.z), speed = vec(d.vx, d.vy, d.vz), pos = v->GetPosition();
    v->SetMoveSpeed(speed);
    const float ex = std::fabs(target.x - pos.x), ey = std::fabs(target.y - pos.y), ez = std::fabs(target.z - pos.z);
    if (ex <= 0.05f && ey <= 0.05f && ez <= 0.05f)
        return;
    if (ex > 8.0f || ey > 8.0f || ez > 0.5f)
    {
        v->Teleport(target, false);
        v->SetMoveSpeed(speed);
        return;
    }
    CVector s = speed;
    if (ex > 0.05f)
        s.x += (target.x - pos.x) * 0.06f;
    if (ey > 0.05f)
        s.y += (target.y - pos.y) * 0.06f;
    if (ez > 0.05f)
        s.z += (target.z - pos.z) * 0.06f;
    if (std::fabs(s.x) > 0.01f || std::fabs(s.y) > 0.01f || std::fabs(s.z) > 0.01f)
        v->SetMoveSpeed(s);
}

static void pc_frame(CVehicle *v, const InCar &d)
{
    const CVector turn = v->m_vecTurnSpeed;
    v->SetTurnSpeed(held(turn.x, 0.02f), held(turn.y, 0.02f), held(turn.z, 0.02f));
    CMatrix &m = v->GetMatrix();
    CVector right, forward, up;
    game::matrix_from_quat(d.qw, d.qx, d.qy, d.qz, right, forward, up);
    mcsamp::Axes want;
    want.right = {right.x, right.y, right.z};
    want.forward = {forward.x, forward.y, forward.z};
    want.up = {up.x, up.y, up.z};
    const mcsamp::Axes at = axes_of(m);
    mcsamp::Vec turn_left;
    const mcsamp::Axes next = mcsamp::turn_between(at, want, turn_left) ? mcsamp::turned(at, turn_left * 0.25f) : want;
    m.GetRight() = vec(next.right.x, next.right.y, next.right.z);
    m.GetForward() = vec(next.forward.x, next.forward.y, next.forward.z);
    m.GetUp() = vec(next.up.x, next.up.y, next.up.z);
    v->UpdateRwMatrix();
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE && std::fabs(d.lean) > 0.0001f)
    {
        CRideAnimData *ride = v->GetRideAnimData();
        ride->m_fLeanAngle += (d.lean - ride->m_fLeanAngle) * 0.5f;
        ride->m_fDesiredLeanAngle = ride->m_fLeanAngle;
    }
}


static CVector shot_at(const Trip &trip, float ms)
{
    const float f = std::max(0.0f, ms / FrameMs - 1.0f);  // shots[i] = selepas frame i
    const size_t i = std::min((size_t)f, trip.shots.size() - 2);
    const float part = std::min(f - i, 1.0f);
    return trip.shots[i].pos * (1.0f - part) + trip.shots[i + 1].pos * part;
}

static const mcsamp::Axes &axes_at(const Trip &trip, float ms)
{
    const int i = (int)std::floor(ms / FrameMs - 0.5f);
    return trip.shots[std::max(0, std::min(i, (int)trip.shots.size() - 1))].axes;
}

static Result measure(const std::vector<Shot> &seen, const Trip &trip)
{
    Result r;
    for (const Shot &s : seen)
        r.number &= std::isfinite(s.pos.x + s.pos.y + s.pos.z + s.axes.up.z);
    // apa yang kita nampak ialah kenderaan sebenar beberapa ms dulu: cari berapa
    const int skip = 1000 / FrameMs;
    float best = 1e9f;
    for (int behind = 0; behind <= 500; behind += 4)
    {
        float total = 0.0f;
        for (size_t i = skip; i < seen.size(); ++i)
            total += dist(seen[i].pos, shot_at(trip, (float)(((int)i + 1) * FrameMs - behind)));
        if (total < best)
        {
            best = total;
            r.behind = behind;
        }
    }
    for (size_t i = skip; i < seen.size(); ++i)
    {
        const float at = (float)(((int)i + 1) * FrameMs - r.behind);
        const float away = dist(seen[i].pos, shot_at(trip, at));
        const float angle = angle_between(seen[i].axes, axes_at(trip, at));
        const float jerk = ((seen[i].pos - seen[i - 1].pos) - (shot_at(trip, at) - shot_at(trip, at - FrameMs))).Magnitude();
        const float turn = std::fabs(angle_between(seen[i].axes, seen[i - 1].axes) - angle_between(axes_at(trip, at), axes_at(trip, at - FrameMs)));
        r.away += away;
        r.away_most = std::max(r.away_most, away);
        r.angle += angle;
        r.angle_most = std::max(r.angle_most, angle);
        r.jerk += jerk;
        r.jerk_most = std::max(r.jerk_most, jerk);
        r.jerks += jerk > 0.10f;
        r.jumps += jerk > 0.5f;
        r.turn_most = std::max(r.turn_most, turn);
        r.turns += turn > 2.0f;
        ++r.frames;
    }
    r.away /= r.frames;
    r.angle /= r.frames;
    r.jerk /= r.frames;
    if (getenv("MC_TRACE") && !game::MapLoaded)
        for (size_t i = skip; i < seen.size(); ++i)
        {
            const float at = (float)(((int)i + 1) * FrameMs - r.behind);
            const CVector real = shot_at(trip, at);
            printf("T %5d  seen %8.2f %8.2f %6.2f  real %8.2f %8.2f %6.2f  away %.2f  speed %.0f km/h\n", (int)(i + 1) * FrameMs, seen[i].pos.x, seen[i].pos.y, seen[i].pos.z, real.x, real.y,
                   real.z, dist(seen[i].pos, real), seen[i].speed.Magnitude() * 180.0f);
        }
    return r;
}

static Result replay_here(const Kind &k, int ground, Trip trip, const Net &net, bool pc, bool far_away)
{
    Seed = 12345;
    if (far_away)  // lebih 200 m dari kita: tiada tanah di bawahnya, 300 m ke atas = tiada apa-apa di sini juga
    {
        game::MapLoaded = false;
        for (Shot &s : trip.shots)
            s.pos.z += 300.0f;
        for (Sent &p : trip.packets)
            p.d.z += 300.0f;
    }
    const std::vector<Arrival> packets = deliver(trip, net);
    CVehicle *v = place_car(k, ground);
    if (far_away)
        v->SetPosition(trip.shots[0].pos);
    else
        settle(v);
    if (pc)
        game::put_in_vehicle(Car, 0);
    else
        driver(1, Car, v->GetPosition().x, v->GetPosition().y, v->GetPosition().z);
    if (!far_away)
        settle(v);
    std::vector<Shot> seen;
    size_t next = 0;
    const InCar *now = NULL;
    Pad = Input();
    for (int t = 0; t < (int)trip.shots.size() * FrameMs; t += FrameMs)
    {
        begin_frame();
        bool fresh = false;
        for (; next < packets.size() && packets[next].at <= t; ++next)
        {
            now = packets[next].d;
            fresh = true;
            if (!pc)
                game::remote_incar(1, Car, *now);
        }
        if (pc && now)
        {
            Pad.lr = (int16_t)now->lr;
            Pad.ud = (int16_t)now->ud;
            Pad.gas = (now->keys & 8) != 0;
            Pad.brake = (now->keys & 32) != 0;
            Pad.hand = (now->keys & 128) != 0;
            if (fresh)
                pc_packet(v, *now);
            pc_frame(v, *now);
        }
        game::remote_process();
        CWorld::Process();
        seen.push_back(shot_of(v));
    }

    return measure(seen, trip);
}

static Result replay(const Kind &k, int ground, const Trip &trip, const Net &net, bool pc = false, bool far_away = false)
{
    Board->result = Result();
    if (!in_child([&] { Board->result = replay_here(k, ground, trip, net, pc, far_away); }))
        check(false, "%s: the replay crashed", k.name);
    return Board->result;
}

static void print(const char *who, const Result &r)
{
    printf("      %-9s behind %3d ms, away %.2f (most %.2f) m, angle %.1f (most %.0f), jerk %.3f (most %.2f) m, %d frames > 0.1 m, %d jumps, turn jerk most %.1f, %d frames > 2 deg%s\n", who, r.behind,
           r.away, r.away_most, r.angle, r.angle_most, r.jerk, r.jerk_most, r.jerks, r.jumps, r.turn_most, r.turns, r.number ? "" : ", NOT A NUMBER");
}

// had lulus untuk setiap rangkaian; nombor sebenar lebih kecil, lihat jadual (MC_TABLE=1)
struct Limits
{
    float away, away_most, angle;  // m, m, darjah purata
    int jumps;
};

static void judge(const char *what, const Net &net, const Result &r, const Limits &l)
{
    check(r.number && r.away < l.away && r.away_most < l.away_most && r.angle < l.angle && r.jumps <= l.jumps,
          "%s, %s network: %d ms behind, %.2f m off on average, %.2f m at most, %.1f degrees, %d jumps", what, net.name, r.behind, r.away, r.away_most, r.angle, r.jumps);
}

// ---- nombor rosak (log telefon 24 Dis 2026: motosikal pemain lain "nan m away"): kembali dalam satu frame
static void broken_numbers()
{
    printf("---- a vehicle or a player that is no longer a number\n");
    const Kind &k = Kinds[2];
    CVehicle *v = place_car(k, Flat);
    settle(v);
    CPed *ped = driver(1, Car, v->GetPosition().x, v->GetPosition().y, v->GetPosition().z);
    settle(v);
    const CVector parked = v->GetPosition();
    InCar d;
    game::quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
    d.x = parked.x;
    d.y = parked.y;
    d.z = parked.z;
    d.health = 100;
    auto run = [&](int frames) {
        for (int i = 0; i < frames; ++i)
        {
            begin_frame();
            if (i % 3 == 0)
                game::remote_incar(1, Car, d);
            game::remote_process();
            CWorld::Process();
        }
    };
    run(60);
    const float nan = std::nanf(""), inf = INFINITY;
    const struct
    {
        const char *name;
        float *what;
        float value;
    } cases[] = {{"place", &v->GetMatrix().GetTranslate().x, nan}, {"place, infinite", &v->GetMatrix().GetTranslate().z, inf}, {"speed", &v->m_vecMoveSpeed.y, nan},
                 {"turning", &v->m_vecTurnSpeed.z, nan}, {"direction", &v->GetMatrix().GetForward().x, nan}, {"lean", &v->GetRideAnimData()->m_fLeanAngle, nan}};
    for (const auto &c : cases)
    {
        *c.what = c.value;
        run(1);
        const Shot s = shot_of(v);
        const bool ok = std::isfinite(s.pos.x + s.pos.y + s.pos.z + s.speed.x + s.speed.y + s.speed.z + s.axes.forward.x + s.axes.up.z + v->GetRideAnimData()->m_fLeanAngle);
        run(60);
        check(ok && dist(v->GetPosition(), parked) < 0.3f && v->GetMatrix().GetUp().z > 0.9f && ped->m_pMyVehicle == v, "motorcycle, %s: sound again after one frame, %.2f m from its place", c.name,
              dist(v->GetPosition(), parked));
    }
    game::remote_remove_from_vehicle(1);
    mcsamp::OnFoot w;
    w.x = parked.x + 5.0f;
    w.y = parked.y;
    w.z = Level + 1.0f;
    w.health = 100;
    auto stand = [&](int frames) {
        for (int i = 0; i < frames; ++i)
        {
            begin_frame();
            if (i % 3 == 0)
                game::remote_onfoot(1, w);
            game::remote_process();
            CWorld::Process();
        }
    };
    stand(120);
    ped->m_vecMoveSpeed.x = nan;
    ped->GetMatrix().GetTranslate().y = nan;
    ped->m_fCurrentHeading = nan;
    stand(60);
    check(dist(ped->GetPosition(), CVector(w.x, w.y, w.z)) < 0.2f && std::isfinite(ped->m_fCurrentHeading), "player on foot: %.2f m from his place", dist(ped->GetPosition(), CVector(w.x, w.y, w.z)));
    game::remote_destroy(1);
    game::vehicle_destroy(Car);
}

// ---- SetVehiclePos pada kenderaan yang dia pandu di kawasan yang belum dimuat (kedudukan dipegang ikut paket setiap frame):
// tanpa paket baru ia mesti kekal di tempat baru
static void server_moves_it()
{
    printf("---- the server moves a vehicle that another player drives\n");
    for (const bool loaded : {true, false})
    {
        const Kind &k = Kinds[0];
        CVehicle *v = place_car(k, Flat);
        settle(v);
        driver(1, Car, v->GetPosition().x, v->GetPosition().y, v->GetPosition().z);
        settle(v);
        InCar d;
        game::quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
        d.x = v->GetPosition().x;
        d.y = v->GetPosition().y;
        d.z = v->GetPosition().z;
        d.vy = 0.5f;
        d.health = 100;
        d.keys = 8;
        game::MapLoaded = loaded;
        for (int i = 0; i < 60; ++i)
        {
            begin_frame();
            if (i % 3 == 0)
                game::remote_incar(1, Car, d);
            d.y += d.vy * FrameMs / 20.0f;
            game::remote_process();
            CWorld::Process();
        }
        const CVector to(d.x + 60.0f, d.y + 100.0f, Level + 1.0f);
        game::vehicle_position(Car, to.x, to.y, to.z);
        game::vehicle_zangle(Car, 90.0f);  // barat
        float most = 0.0f, turned = 0.0f;
        for (int i = 0; i < 20; ++i)  // 0.3 s sebelum paket pertamanya dari sana
        {
            begin_frame();
            game::remote_process();
            CWorld::Process();
            most = std::max(most, dist(v->GetPosition(), to));
            turned = std::max(turned, std::fabs(v->GetMatrix().GetForward().x + 1.0f));
        }
        check(most < 1.5f && turned < 0.02f, "%s: it stays where the server put it until its driver sends from there (%.2f m), the way the server turned it", loaded ? "near us" : "far away, map not loaded", most);
        game::MapLoaded = true;
        game::remote_destroy(1);
        game::vehicle_destroy(Car);
    }
}

// ---- pemain jalan kaki: laluan dibuat di sini (animasi tiada fail data, jadi langkah ped diberi dalam feet)
struct Leg
{
    float seconds, heading, speed;  // darjah, m/s
    uint16_t keys;
};
static const Leg Legs[] = {
    {1.5f, 0.0f, 4.2f, 0},   {0.5f, 60.0f, 4.2f, 0},   {0.5f, -60.0f, 4.2f, 0}, {0.5f, 60.0f, 4.2f, 0},   {0.5f, -60.0f, 4.2f, 0},  // zig-zag
    {1.5f, 0.0f, 6.6f, 8},   {0.8f, 90.0f, 6.6f, 8},   {0.8f, -90.0f, 6.6f, 8}, {0.7f, -90.0f, 0.0f, 0},  // pecut, patah balik, henti
    {1.2f, 0.0f, 1.4f, 0},   {0.4f, 0.0f, 0.0f, 0},    {0.3f, 90.0f, 4.2f, 0},  {0.3f, -90.0f, 4.2f, 0},  {0.3f, 90.0f, 4.2f, 0},
    {0.3f, -90.0f, 4.2f, 0}, {1.0f, 180.0f, 4.2f, 0},  {2.0f, 180.0f, 7.2f, 8}, {1.0f, 0.0f, 0.0f, 0},
};
struct SentFoot
{
    int at;
    mcsamp::OnFoot d;
};
struct FootTrip
{
    std::vector<Shot> shots;
    std::vector<SentFoot> packets;
};

static FootTrip walk(int ground)
{
    FootTrip trip;
    CVector pos = start_of(ground);
    float heading = 0.0f, speed = 0.0f;
    size_t leg = 0;
    int leg_end = (int)(Legs[0].seconds * 1000.0f), last = -1000;
    for (int t = 0;; t += FrameMs)
    {
        if (t >= leg_end)
        {
            if (++leg == sizeof(Legs) / sizeof(*Legs))
                return trip;
            leg_end += (int)(Legs[leg].seconds * 1000.0f);
        }
        const float want = Legs[leg].heading * 3.14159265f / 180.0f;
        const float turn = std::remainder(want - heading, 6.2831853f);
        heading += held(turn, 0.21f);  // pemain GTA pusing ~750 darjah sesaat
        speed += held(Legs[leg].speed - speed, 0.5f);
        const CVector v(-std::sin(heading) * speed / 50.0f, std::cos(heading) * speed / 50.0f, 0.0f);
        pos += v * (FrameMs / 20.0f);
        pos.z = Level + 1.0f + height(ground, std::fmod(pos.x + 2000.0f, Tile), std::fmod(pos.y + 300.0f, Tile));
        Shot s;
        s.pos = pos;
        s.speed = v;
        CMatrix m;
        m.SetRotateZ(heading);
        s.axes = axes_of(m);
        trip.shots.push_back(s);
        if (t - last >= 32)
        {
            last = t;
            SentFoot p;
            p.at = t;
            p.d.x = pos.x;
            p.d.y = pos.y;
            p.d.z = pos.z;
            p.d.vx = v.x;
            p.d.vy = v.y;
            p.d.qw = std::cos(heading * 0.5f);
            p.d.qz = -std::sin(heading * 0.5f);
            p.d.keys = Legs[leg].keys;
            p.d.ud = speed > 0.1f ? (uint16_t)(int16_t)-128 : 0;
            p.d.health = 100;
            trip.packets.push_back(p);
        }
    }
}

static void feet(CPed *ped)  // langkah animasi yang sedang main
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
    ped->m_extractedVelocity = CVector2D(0.0f, speed * FrameMs / 1000.0f);
}

static Result walk_replay_here(const FootTrip &real, const Net &net)
{
    Seed = 12345;
    Trip trip;  // pengukur yang sama
    trip.shots = real.shots;
    for (const SentFoot &p : real.packets)
    {
        InCar d;
        d.x = (float)trip.packets.size();
        trip.packets.push_back({p.at, d});
    }
    const std::vector<Arrival> packets = deliver(trip, net);
    mcsamp::RemoteInfo r;
    r.id = 1;
    r.skin = 7;
    r.x = real.shots[0].pos.x;
    r.y = real.shots[0].pos.y;
    r.z = real.shots[0].pos.z;
    r.color = 0xFFFFFFFF;
    game::remote_create(r);
    CPed *ped = game::remote_ped_of(1);
    std::vector<Shot> seen;
    size_t next = 0;
    for (int t = 0; t < (int)trip.shots.size() * FrameMs; t += FrameMs)
    {
        begin_frame();
        for (; next < packets.size() && packets[next].at <= t; ++next)
            game::remote_onfoot(1, real.packets[(size_t)packets[next].d->x].d);
        game::remote_process();
        feet(ped);
        CWorld::Process();
        Shot s;
        s.pos = ped->GetPosition();
        CMatrix m;
        m.SetRotateZ(ped->m_fCurrentHeading);
        s.axes = axes_of(m);
        seen.push_back(s);
    }
    return measure(seen, trip);
}

static Result walk_replay(const FootTrip &trip, const Net &net)
{
    Board->result = Result();
    if (!in_child([&] { Board->result = walk_replay_here(trip, net); }))
        check(false, "on foot: the replay crashed");
    return Board->result;
}

static void pilot_somewhere_else()  // skrip server pindahkan juruterbang: tiada SetVehiclePos, hanya paketnya dari tempat lain
{
    const CVector start(-1000.0f, -1500.0f, 300.0f);
    CVehicle *v = spawn(Car, MODEL_POLMAV, start.x, start.y, start.z);
    v->m_nVehicleFlags.bEngineOn = true;
    driver(1, Car, start.x, start.y, start.z);
    InCar d;
    d.x = start.x;
    d.y = start.y;
    d.z = start.z;
    d.health = 100;
    float fastest = 0.0f;
    for (int i = 0; i < 90; ++i)
    {
        begin_frame();
        if (i == 60)
            d.y += 400.0f;
        if (i % 3 == 0)
            game::remote_incar(1, Car, d);
        game::remote_process();
        CWorld::Process();
        if (i > 60)
            fastest = std::max(fastest, v->m_vecMoveSpeed.Magnitude());
    }
    check(dist(v->GetPosition(), CVector(d.x, d.y, d.z)) < 0.5f && fastest < 0.5f, "a helicopter whose pilot is suddenly 400 m further on is there at once (%.2f m), it does not fly there (%.0f km/h)",
          dist(v->GetPosition(), CVector(d.x, d.y, d.z)), fastest * 180.0f);
    game::remote_destroy(1);
    game::vehicle_destroy(Car);
}

// ---- pesawat, heli, bot: laluan dibuat di sini (laju, belok dan naik berubah), jambatan pegang kedudukan setiap frame
struct Turn
{
    float seconds, speed, rate, climb;  // m/s, darjah sesaat, m/s
};
static const Turn Flight[] = {{2.0f, 20.0f, 0.0f, 0.0f}, {3.0f, 45.0f, 0.0f, 4.0f}, {2.0f, 45.0f, 60.0f, 0.0f}, {2.0f, 45.0f, -60.0f, -5.0f}, {2.0f, 15.0f, 90.0f, 0.0f}, {1.5f, 0.0f, 0.0f, 0.0f}, {3.0f, 60.0f, -20.0f, 6.0f}};

static Trip fly(const CVector &start, bool level)
{
    Trip trip;
    CVector pos = start;
    float heading = 0.0f, speed = 0.0f, rate = 0.0f, climb = 0.0f;
    size_t leg = 0;
    int leg_end = (int)(Flight[0].seconds * 1000.0f), last = -1000;
    for (int t = 0;; t += FrameMs)
    {
        if (t >= leg_end)
        {
            if (++leg == sizeof(Flight) / sizeof(*Flight))
                return trip;
            leg_end += (int)(Flight[leg].seconds * 1000.0f);
        }
        const float s = FrameMs / 1000.0f;
        speed += held(Flight[leg].speed - speed, 25.0f * s);  // sampai 2.5 g
        rate += held(Flight[leg].rate - rate, 200.0f * s);
        climb += held((level ? 0.0f : Flight[leg].climb) - climb, 15.0f * s);
        heading += rate * s * 3.14159265f / 180.0f;
        const CVector v(-std::sin(heading) * speed / 50.0f, std::cos(heading) * speed / 50.0f, climb / 50.0f);
        pos += v * (FrameMs / 20.0f);
        mcsamp::Axes a;
        a = mcsamp::turned(a, {0.0f, 0.0f, heading});
        if (!level)
            a = mcsamp::turned(a, a.forward * (-rate * 0.01f));  // condong masuk selekoh
        Shot shot;
        shot.pos = pos;
        shot.speed = v;
        shot.axes = a;
        trip.shots.push_back(shot);
        if (t - last >= 32)
        {
            last = t;
            InCar d;
            CMatrix m;
            m.GetRight() = vec(a.right.x, a.right.y, a.right.z);
            m.GetForward() = vec(a.forward.x, a.forward.y, a.forward.z);
            m.GetUp() = vec(a.up.x, a.up.y, a.up.z);
            game::quat_from_matrix(m, d.qw, d.qx, d.qy, d.qz);
            d.x = pos.x;
            d.y = pos.y;
            d.z = pos.z;
            d.vx = v.x;
            d.vy = v.y;
            d.vz = v.z;
            d.keys = 8;
            d.health = 100;
            trip.packets.push_back({t, through_server(d)});
        }
    }
}

static Result air_replay(int model, const CVector &start, const Trip &trip, const Net &net)
{
    Board->result = Result();
    const bool ok = in_child([&] {
        Seed = 12345;
        const std::vector<Arrival> packets = deliver(trip, net);
        CVehicle *v = spawn(Car, model, start.x, start.y, start.z);
        v->m_nVehicleFlags.bEngineOn = true;
        driver(1, Car, start.x, start.y, start.z);
        std::vector<Shot> seen;
        size_t next = 0;
        for (int t = 0; t < (int)trip.shots.size() * FrameMs; t += FrameMs)
        {
            begin_frame();
            for (; next < packets.size() && packets[next].at <= t; ++next)
                game::remote_incar(1, Car, *packets[next].d);
            game::remote_process();
            CWorld::Process();
            seen.push_back(shot_of(v));
        }
        Board->result = measure(seen, trip);
    });
    if (!ok)
        check(false, "model %d: the replay crashed", model);
    return Board->result;
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    start_vehicles();
    CCollision::ms_colModelCache.Init(50);
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    mod_HandlingManager.m_fCoefficientOfRestitution = 0.1f;
    mod_HandlingManager.m_fWheelFriction = 0.9f;
    for (const Kind &k : Kinds)
        add_kind(k);
    handling(MODEL_STUNT, VEHICLE_TYPE_PLANE, VT_STUNT, 5000.0f, 24000.0f);
    handling(MODEL_POLMAV, VEHICLE_TYPE_HELI, VT_POLICEMAV, 4500.0f, 26343.0f)->mFlags = MF_IS_HELI;
    handling(MODEL_PREDATOR, VEHICLE_TYPE_BOAT, VT_PREDATOR, 2200.0f, 20210.0f);
    for (int g = 0; g < GroundKinds; ++g)
    {
        CModelInfo::AddAtomicModel(3010 + g)->SetColModel(ground_model(g), false);
        for (int i = 0; i < 4; ++i)
            for (int j = 0; j < 20; ++j)
            {
                CBuilding *b = new CBuilding();
                b->SetModelIndexNoCreate(3010 + g);
                b->SetPosition(CVector(-2000.0f + 1000.0f * g + Tile * (i + 0.5f), Tile * (j - 3 + 0.5f), Level));
                CWorld::Add(b);
            }
    }
    CPlayerPed::SetupPlayerPed(0);
    Own = CWorld::Players[0].pPed;
    Own->SetPosition(CVector(-2500.0f, -2500.0f, 100.0f));
    Own->m_nHealth = 100.0f;  // 0 = GTA jatuhkan dia dari motosikal
    Board = (Shared *)mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    const int only = getenv("MC_KIND") ? atoi(getenv("MC_KIND")) : -1;
    const bool table = getenv("MC_TABLE") || getenv("MC_PC");
    static const char *Grounds[] = {"flat road", "hills", "jumps", "bumps"};
    if (only < 0)
    {
        in_child([] {
            broken_numbers();
            server_moves_it();
            pilot_somewhere_else();
            _exit(Failed ? 1 : 0);
        }) ? (void)0
           : (void)++Failed;
        printf("---- other players on foot: zig-zag, sprint, turn back, stop\n");
    }
    if (only < 0 || only == 100)
        for (int g : {(int)Flat, (int)Hills, (int)Bumps})
        {
            const FootTrip trip = walk(g);
            for (const Net &net : Nets)
            {
                const Result r = walk_replay(trip, net);
                if (table)
                    print(Grounds[g], r);
                else
                    judge(Grounds[g], net, r, net.stall ? Limits{0.6f, 6.0f, 25.0f, 2} : Limits{0.25f, 1.0f, 9.0f, 0});
            }
        }
    if (only < 0 || only == 101)
    {
        if (!table)
            printf("---- aircraft and boats of other players: speeding up, turning, stopping\n");
        const struct
        {
            const char *name;
            int model;
            bool sea;
        } flying[] = {{"Stuntplane", MODEL_STUNT, false}, {"Police Maverick", MODEL_POLMAV, false}, {"Predator", MODEL_PREDATOR, true}};
        for (const auto &f : flying)
        {
            const CVector start(-1000.0f, -1500.0f, f.sea ? 0.3f : 300.0f);
            Water = f.sea;
            const Trip trip = fly(start, f.sea);
            for (const Net &net : Nets)
            {
                const Result r = air_replay(f.model, start, trip, net);
                if (table)
                    print(f.name, r);
                else
                    judge(f.name, net, r, net.stall ? Limits{0.8f, 8.0f, 9.0f, 4} : Limits{0.25f, 0.9f, 4.0f, 0});
            }
            Water = false;
        }
    }
    for (int k = 0; k < KindCount; ++k)
    {
        if (only >= 0 && only != k)
            continue;
        if (!table)
            printf("---- %s of another player\n", Kinds[k].name);
        for (int g = 0; g < GroundKinds; ++g)
        {
            const Trip trip = drive(Kinds[k], g, g == Jumps ? Straight : Cruise, 18000);
            float fastest = 0.0f;
            for (const Shot &s : trip.shots)
                fastest = std::max(fastest, s.speed.Magnitude() * 180.0f);
            if (table || fastest < 30.0f)
                check(fastest >= 30.0f, "%s, %s: up to %.0f km/h, %d packets", Kinds[k].name, Grounds[g], fastest, (int)trip.packets.size());
            for (const Net &net : Nets)
            {
                const Result r = replay(Kinds[k], g, trip, net);
                if (table)
                    print(net.name, r);
                else
                    judge(Grounds[g], net, r, net.stall ? Limits{0.45f, 4.0f, 9.0f, 0} : Limits{0.12f, 0.40f, 3.5f, 0});
                if (getenv("MC_PC"))
                    print("PC", replay(Kinds[k], g, trip, net, true));
            }
            if (g == Flat || g == Hills)
            {
                const Result r = replay(Kinds[k], g, trip, Nets[1], false, true);
                if (table)
                    print("far", r);
                else
                    judge("far away, map not loaded", Nets[1], r, {0.45f, 2.0f, 5.0f, 0});
            }
        }
    }
    printf("sync_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
