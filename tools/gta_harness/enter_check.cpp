// C++, tools/gta_harness/enter_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Pemain lain masuk dan keluar kenderaan (RPC 26 / 154 + sync 207 / 200 / 211) atas task kereta GTA SEBENAR: jalan ke pintu,
// buka, duduk, tutup, kerusi penumpang, rampas pemandu, motosikal. Kemudian setiap langkah dipotong di tengah jalan: kenderaan
// dipadam, dia keluar strim, kenderaan meletup, sync paksa duduk, dia mati. Selepas itu pintu mesti bebas (kalau tidak kita
// tak boleh naik kenderaan tu lagi) dan dia mesti boleh dilanggar, nampak dan di tempat yang betul.
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/vehicles.h"

#include "mc/samp/core/network.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Peds/CivilianPed.h"
#include "Code/Task/TaskCar.h"
#include "Code/Task/TaskCarUtils.h"
#include "Code/Task/TaskManager.h"
#include "Code/Vehicles/VehicleAnimGroupData.h"
#include "Code/Vehicles/WaterLevel.h"

#include <chrono>
#include <functional>

using mcsamp::OnFoot;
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
namespace game
{
void head_look_local(uint32)  // ped ujian tiada tulang
{
}
void head_look_remote(uint16_t, CPed *, uint32)
{
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}

bool CWaterLevel::GetWaterLevelNoWaves(float, float, float, float *, float *, float *)  // tiada laut
{
    return false;
}

void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}

RwReal _rwSqrt(const RwReal n)  // jadual RenderWare tak dimuat
{
    return std::sqrt(n);
}
RwReal _rwInvSqrt(const RwReal n)
{
    return 1.0f / std::sqrt(n);
}

static const float FloorTop = 20.0f;
static const int FrameMs = 16;
static const CVector CarAt(1062.3f, 1061.7f, FloorTop + 0.9f);  // bukan di tepi jubin lantai

static const CVector Beside(CarAt.x - 3.0f, CarAt.y + 1.0f, FloorTop + 1.0f);  // tempat dia berdiri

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

static void frame()
{
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    CTimer::m_snTimeInMilliseconds += FrameMs;
    CTimer::m_FrameCounter++;
    game::remote_process();
    for (uint16_t id = 1; id < 4; ++id)
        if (CPed *ped = game::remote_ped_of(id))
            feet(ped);
    CWorld::Process();
}

static void frames(int n)
{
    while (n-- > 0)
        frame();
}

static OnFoot stands(const CVector &pos, const CVector &speed, float heading)
{
    OnFoot d;
    d.x = pos.x;
    d.y = pos.y;
    d.z = pos.z;
    d.vx = speed.x;
    d.vy = speed.y;
    d.vz = speed.z;
    d.qw = std::cos(heading * 0.5f);
    d.qz = -std::sin(heading * 0.5f);  // quaternion SA-MP = songsang
    d.health = 100;
    return d;
}

static InCar drives(CVehicle *v)
{
    InCar d;
    game::quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
    d.x = v->GetPosition().x;
    d.y = v->GetPosition().y;
    d.z = v->GetPosition().z;
    d.car_health = 1000.0f;
    d.health = 100;
    return d;
}

static CPed *person(uint16_t id, const CVector &at)
{
    mcsamp::RemoteInfo r;
    r.id = id;
    r.skin = 7;
    r.x = at.x;
    r.y = at.y;
    r.z = at.z;
    r.color = 0xFFFFFFFF;
    game::remote_create(r);
    game::remote_onfoot(id, stands(at, CVector(0.0f, 0.0f, 0.0f), 0.0f));
    return game::remote_ped_of(id);
}

static CVehicle *car(uint16_t id, int model)
{
    CVehicle *v = spawn(id, model, CarAt.x, CarAt.y, CarAt.z);
    for (int i = 0; i < 100; ++i)
        frame();
    return v;
}

static bool doors_free(const CVehicle *v)
{
    return v->m_nGettingInFlags == 0 && v->m_nGettingOutFlags == 0 && v->m_nNumGettingIn == 0;
}

static bool normal_ped(const CPed *ped)
{
    return !ped->m_nPedFlags.bInVehicle && ped->GetUsesCollision() && ped->m_nFlags.bIsVisible && !ped->m_nPedFlags.bDontRender;
}

static const char *task_name(const CPed *ped)
{
    static char text[64];
    CTask *t = ped->GetPedIntelligence()->GetTaskManager()->GetActiveTask();
    CTask *s = t;
    while (s && s->GetSubTask())
        s = s->GetSubTask();
    snprintf(text, sizeof(text), "task %d, step %d", t ? t->GetTaskType() : -1, s ? s->GetTaskType() : -1);
    return text;
}

// ---- dia berlari 5 m ke pintu, buka, duduk; client dia hantar 207 (aksi masuk) sampai dia duduk, kemudian 200 / 211
static void gets_in(const char *what, int model, uint8_t seat)
{
    CVehicle *v = car(10, model);
    CVector real(CarAt.x - 6.0f, CarAt.y, FloorTop + 1.0f);
    CPed *ped = person(1, real);
    frames(30);
    const CVector door = CCarEnterExit::GetPositionToOpenCarDoor(*v, seat ? CAR_DOOR_LR : CAR_DOOR_LF);  // yang paling dekat dengan dia
    check(game::remote_enter_vehicle(1, 10, seat != 0), "%s: RPC 26 starts the enter animation", what);
    int seated = -1, arrived = -1;
    for (int t = 0; t < 6000 && seated < 0; t += FrameMs)
    {
        CVector way = door - real;
        way.z = 0.0f;
        const float left = way.Magnitude();
        CVector speed(0.0f, 0.0f, 0.0f);
        if (left > 0.1f)
            speed = way * (std::min(4.2f / 50.0f, left) / left);
        else if (arrived < 0)
            arrived = t;
        if (t % 48 == 0)
        {
            OnFoot d = stands(real, speed, std::atan2(-way.x, way.y));
            d.special_action = 3;  // SPECIAL_ACTION_ENTER_VEHICLE
            game::remote_onfoot(1, d);
        }
        frame();
        real += speed * (FrameMs / 20.0f);
        if (ped->m_nPedFlags.bInVehicle)
            seated = t;
    }
    check(seated >= 0 && ped->m_pMyVehicle == v, "    sits after %d ms (his real self is at the door after %d ms), %s", seated, arrived, task_name(ped));
    check(seat ? v->pDriver != ped : v->pDriver == ped, "    in the %s seat", seat ? "passenger" : "driver");
    for (int i = 0; i < 100; ++i)
    {
        if (seat == 0)
            game::remote_incar(1, 10, drives(v));
        frame();
    }
    check(ped->m_nPedFlags.bInVehicle && doors_free(v), "    doors free again (getting in %d, out %d, count %d), %s", v->m_nGettingInFlags, v->m_nGettingOutFlags,
          v->m_nNumGettingIn, task_name(ped));

    // keluar
    game::remote_exit_vehicle(1);
    int out = -1;
    real = door;
    real.z = FloorTop + 1.0f;
    for (int t = 0; t < 5000; t += FrameMs)
    {
        if (t > 1400 && t % 48 == 0)
            game::remote_onfoot(1, stands(real, CVector(0.0f, 0.0f, 0.0f), 0.0f));
        frame();
        if (out < 0 && !ped->m_nPedFlags.bInVehicle)
            out = t;
    }
    check(out >= 0 && normal_ped(ped) && dist(ped->GetPosition(), real) < 0.4f, "    RPC 154: out after %d ms, %.2f m from where he is, %s", out,
          dist(ped->GetPosition(), real), task_name(ped));
    check(doors_free(v) && v->pDriver == NULL, "    doors free again (getting in %d, out %d, count %d)", v->m_nGettingInFlags, v->m_nGettingOutFlags, v->m_nNumGettingIn);
    game::remote_destroy(1);
    game::vehicle_destroy(10);
}

static void walk_on(int count)  // client dia: berdiri di Beside; teras keluarkan dia dari kenderaan (vehicles_remote_onfoot)
{
    for (int i = 0; i < count; ++i)
    {
        CPed *ped = game::remote_ped_of(1);
        if (ped && i % 3 == 0)
        {
            game::RemoteSeat s;
            if (game::remote_seat(1, s) && s.in_vehicle && !s.exiting)
                game::remote_remove_from_vehicle(1);
            game::remote_onfoot(1, stands(Beside, CVector(0.0f, 0.0f, 0.0f), 0.0f));
        }
        frame();
    }
}

// ---- dia tukar fikiran: berhenti masuk dan berlari ke tempat lain; keluar dan terus berlari; keluar jauh dari tempat dia naik
static float away_from_him(CPed *ped, CVector &real, const CVector &speed, int ms, uint8_t action)  // paling jauh dalam masa tu
{
    float most = 0.0f;
    for (int t = 0; t < ms; t += FrameMs)
    {
        if (t % 48 == 0)
        {
            game::RemoteSeat s;
            if (action != 3 && action != 4 && game::remote_seat(1, s) && s.in_vehicle && !s.exiting)
                game::remote_remove_from_vehicle(1);  // teras vehicles_remote_onfoot
            OnFoot d = stands(real, speed, std::atan2(-speed.x, speed.y));
            d.special_action = action;
            game::remote_onfoot(1, d);
        }
        frame();
        real += speed * (FrameMs / 20.0f);
        most = std::max(most, (ped->GetPosition() - real).Magnitude2D());
    }
    return most;
}

static void changes_his_mind()
{
    const CVector away(-4.2f / 50.0f, 0.0f, 0.0f), still(0.0f, 0.0f, 0.0f);
    for (bool sends_action : {true, false})
    {
        CVehicle *v = car(10, MODEL_PREMIER);
        CVector real = Beside;
        CPed *ped = person(1, real);
        frames(20);
        game::remote_enter_vehicle(1, 10, false);
        away_from_him(ped, real, still, 1500, sends_action ? 3 : 0);
        away_from_him(ped, real, away, 1200, 0);  // sekejap nak perasan
        const float most = away_from_him(ped, real, away, 1500, 0);
        check(most < 0.5f && doors_free(v), "gives up getting in and runs away%s: at most %.2f m from him, doors free %d, %s",
              sends_action ? "" : " (client that never says it is getting in)", most, (int)doors_free(v), task_name(ped));
        game::remote_destroy(1);
        game::vehicle_destroy(10);
    }

    CVehicle *v = car(10, MODEL_PREMIER);
    CPed *ped = person(1, Beside);
    frames(20);
    game::remote_put_in_vehicle(1, 10, 0);
    for (int i = 0; i < 60; ++i)
    {
        game::remote_incar(1, 10, drives(v));
        frame();
    }
    game::remote_exit_vehicle(1);
    frames(1200 / FrameMs);
    CVector real = CCarEnterExit::GetPositionToOpenCarDoor(*v, CAR_DOOR_LF);
    real.z = FloorTop + 1.0f;
    away_from_him(ped, real, away, 400, 0);
    float most = away_from_him(ped, real, away, 1500, 0);
    check(most < 0.6f && doors_free(v), "gets out and runs away at once: at most %.2f m from him, doors free %d, %s", most, (int)doors_free(v), task_name(ped));
    game::remote_destroy(1);
    game::vehicle_destroy(10);

    // dia naik di sini, memandu 40 m, keluar; 207 pertama dia sampai 400 ms selepas animasi keluar habis di sini
    v = car(10, MODEL_PREMIER);
    ped = person(1, Beside);
    frames(20);
    game::remote_put_in_vehicle(1, 10, 0);
    v->Teleport(CarAt + CVector(20.0f, 40.0f, 0.0f), false);
    for (int i = 0; i < 100; ++i)
    {
        game::remote_incar(1, 10, drives(v));
        frame();
    }
    real = CCarEnterExit::GetPositionToOpenCarDoor(*v, CAR_DOOR_LF);
    game::remote_exit_vehicle(1);
    most = 0.0f;
    int after = 0;
    for (int t = 0; t < 4000 && after < 400; t += FrameMs)
    {
        frame();
        if (!ped->m_nPedFlags.bInVehicle)
        {
            after += FrameMs;
            most = std::max(most, (ped->GetPosition() - real).Magnitude2D());
        }
    }
    check(after >= 400 && most < 0.5f, "gets out 40 m from where he got in: he stays at the door until his first packet (at most %.2f m away)", most);
    game::vehicle_destroy(10);
    game::remote_destroy(1);

    // kenderaan dipadam dengan dia di dalam, 207 dia sampai kemudian
    v = car(10, MODEL_PREMIER);
    ped = person(1, Beside);
    frames(20);
    game::remote_put_in_vehicle(1, 10, 0);
    v->Teleport(CarAt + CVector(20.0f, 40.0f, 0.0f), false);
    for (int i = 0; i < 100; ++i)
    {
        game::remote_incar(1, 10, drives(v));
        frame();
    }
    real = v->GetPosition();
    game::vehicle_destroy(10);
    frames(20);
    most = (ped->GetPosition() - real).Magnitude2D();
    check(most < 4.0f, "his vehicle is deleted 40 m from where he got in: he stays there (%.2f m away)", most);
    game::remote_destroy(1);

    // dia keluar, orang lain pusingkan kereta tu, dia naik semula: data 200 lama dia tak boleh pusingkan kereta balik
    v = car(10, MODEL_PREMIER);
    ped = person(1, Beside);
    frames(20);
    game::remote_put_in_vehicle(1, 10, 0);
    for (int i = 0; i < 60; ++i)
    {
        game::remote_incar(1, 10, drives(v));
        frame();
    }
    game::remote_exit_vehicle(1);
    walk_on(200);
    v->SetHeading(2.0f);
    frames(60);
    game::remote_enter_vehicle(1, 10, false);
    for (int i = 0; i < 600 && !ped->m_nPedFlags.bInVehicle; ++i)
        frame();
    const float before = v->GetHeading();
    frames(30);
    check(ped->m_nPedFlags.bInVehicle && std::fabs(CGeneral::LimitRadianAngle(v->GetHeading() - before)) < 0.02f && std::fabs(before - 2.0f) < 0.05f,
          "gets in again after the car was turned: heading %.2f, %.2f half a second later", before, v->GetHeading());
    game::remote_destroy(1);
    game::vehicle_destroy(10);
}

// ---- langkah masuk / keluar dipotong di tengah jalan
struct Cut
{
    const char *name;
    void (*act)(CVehicle *v, CPed *ped);
    bool car_left, ped_left, sits, dead;  // yang mesti masih ada; duduk / mati di hujung
};

static const Cut Cuts[] = {
    {"the vehicle is deleted", [](CVehicle *, CPed *) { game::vehicle_destroy(10); }, false, true, false, false},
    {"he leaves the stream", [](CVehicle *, CPed *) { game::remote_destroy(1); }, true, false, false, false},
    {"the vehicle blows up", [](CVehicle *v, CPed *) { v->BlowUpCar(NULL, false); }, true, true, false, false},
    {"sync 200 puts him in", [](CVehicle *, CPed *) { game::remote_put_in_vehicle(1, 10, 0); }, true, true, true, false},
    {"he dies", [](CVehicle *, CPed *) { game::remote_die(1); }, true, true, false, true},
    {"he walks away", [](CVehicle *, CPed *) {}, true, true, false, false},
    {"the vehicle is moved 40 m", [](CVehicle *v, CPed *) { v->Teleport(CarAt + CVector(20.0f, 40.0f, 0.0f), false); }, true, true, false, false},
    {"the vehicle drives off", [](CVehicle *v, CPed *) { v->SetMoveSpeed(0.0f, 0.5f, 0.0f); }, true, true, false, false},
};

static void cut_off(int model, bool leaving, const int *times, int count)
{
    for (const Cut &c : Cuts)
    {
        if (leaving && c.sits)
            continue;
        int bad = 0, crashes_at = 0;
        std::string where;
        for (int n = 0; n < count; ++n)
        {
            crashes_at = times[n];
            CVehicle *v = car(10, model);
            CPed *ped = person(1, Beside);
            frames(20);
            if (leaving)
            {
                game::remote_put_in_vehicle(1, 10, 0);
                frames(60);
                game::remote_exit_vehicle(1);
            }
            else
                game::remote_enter_vehicle(1, 10, false);
            for (int t = 0; t < times[n]; t += FrameMs)
                frame();
            const std::string step = task_name(ped);
            c.act(v, ped);
            if (c.sits)
                for (int i = 0; i < 400; ++i)
                {
                    game::remote_incar(1, 10, drives(v));
                    frame();
                }
            else
                walk_on(500);
            v = game::vehicle_of(10);
            ped = game::remote_ped_of(1);
            std::string why;
            if ((v != NULL) != c.car_left || (ped != NULL) != c.ped_left)
                why = "wrong things left";
            else if (v && !doors_free(v))
                why = "door still in use";
            else if (v && !c.sits && v->pDriver)
                why = "somebody still sits in it";
            else if (ped && c.sits && (!ped->m_nPedFlags.bInVehicle || v->pDriver != ped))
                why = "he does not sit";
            else if (ped && c.dead)
                why = ped->m_nPedFlags.bInVehicle ? "the body still sits" : "";
            else if (ped && !c.sits && (!normal_ped(ped) || dist(ped->GetPosition(), Beside) > 0.2f))
                why = "he is not standing where he should";
            if (!why.empty())
            {
                char text[200];
                snprintf(text, sizeof(text), " [%d ms, %s: %s", times[n], step.c_str(), why.c_str());
                where += text;
                if (ped)
                {
                    snprintf(text, sizeof(text), "; in vehicle %d collision %d visible %d stands %d, %.2f m away, %s", (int)ped->m_nPedFlags.bInVehicle,
                             (int)ped->GetUsesCollision(), (int)ped->m_nFlags.bIsVisible, (int)ped->GetIsStanding(), dist(ped->GetPosition(), Beside), task_name(ped));
                    where += text;
                }
                where += "]";
                ++bad;
            }
            if (ped)
                game::remote_destroy(1);
            if (v)
            {
                // orang seterusnya mesti boleh naik kenderaan ni
                if (v->GetStatus() != STATUS_WRECKED && dist(v->GetPosition(), CarAt) < 1.0f)
                {
                    CPed *next = person(2, Beside);
                    game::remote_enter_vehicle(2, 10, false);
                    for (int i = 0; i < 500 && !next->m_nPedFlags.bInVehicle; ++i)
                        frame();
                    if (!next->m_nPedFlags.bInVehicle)
                    {
                        where += " [the next one can not get in]";
                        ++bad;
                    }
                    game::remote_destroy(2);
                }
                game::vehicle_destroy(10);
            }
        }
        check(bad == 0, "%s, %d moments%s", c.name, count, where.c_str());
    }
}

int main()
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    start_game();
    start_vehicles();
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j)
            make_floor(1000.0f + 20.0f * i, 1000.0f + 20.0f * j, FloorTop);
    Own->SetPosition(CVector(1070.0f, 1100.0f, FloorTop + 1.0f));
    // BMX: GTA menolak basikal selepas 1/3 saat animasi naik (BMX_PUSHOFF_*), jadi panjang animasi tu penting
    for (int id : {ANIM_VEH_GETIN_FRONT_LHS, ANIM_VEH_GETIN_FRONT_RHS})
        AnimSeconds[std::to_string(ANIM_VEH_STD) + ":" + std::to_string(id)] = 0.5f;
    const float never[] = {99999.0f, 99999.0f, 99999.0f, 99999.0f, 99999.0f}, from[] = {0.2f, 0.2f, 0.2f, 0.2f}, to[] = {0.6f, 0.6f, 0.6f, 0.6f};
    for (CVehicleAnimGroup &g : CVehicleAnimGroupData::m_vehicleAnimGroups)
    {
        g.Set(ANIM_VEH_STD, ANIM_VEH_STD, 0, 0, never, from, to);
        for (CVector &o : g.m_offsets)
            o = CVector(0.8f, 0.0f, 0.0f);  // pintu 0.8 m dari kerusi
    }
    handling(MODEL_PREMIER, VEHICLE_TYPE_CAR, VT_PREMIER, 1600.0f, 3921.0f);
    handling(MODEL_NRG500, VEHICLE_TYPE_BIKE, VT_NRG500, 400.0f, 200.0f);
    handling(MODEL_BMX, VEHICLE_TYPE_BMX, VT_BMX, 100.0f, 39.0f);
    handling(MODEL_QUAD, VEHICLE_TYPE_QUADBIKE, VT_QUADBIKE, 400.0f, 300.0f);
    for (int model : {MODEL_NRG500, MODEL_BMX, MODEL_QUAD})
        CModelInfo::GetModelInfo(model)->SetColModel(box_model(CVector(-0.35f, -0.9f, -0.4f), CVector(0.35f, 0.9f, 0.4f)), false);
    for (int model : {MODEL_PREMIER, MODEL_NRG500, MODEL_BMX, MODEL_QUAD})
    {
        CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(model);
        mi->m_pStructure->m_positions[VEHICLE_FRONTSEAT_POSN] = CVector(0.45f, 0.2f, 0.1f);
        mi->m_pStructure->m_positions[VEHICLE_BACKSEAT_POSN] = CVector(0.45f, -0.7f, 0.1f);
    }
    printf("---- a car standing still\n");
    gets_in("driver", MODEL_PREMIER, 0);
    gets_in("front passenger", MODEL_PREMIER, 1);
    printf("---- motorcycle, BMX, quad\n");
    gets_in("motorcycle", MODEL_NRG500, 0);
    gets_in("behind on a motorcycle", MODEL_NRG500, 1);
    gets_in("BMX", MODEL_BMX, 0);
    gets_in("quad", MODEL_QUAD, 0);
    printf("---- he changes his mind\n");
    changes_his_mind();
    printf("---- cut off while getting in\n");
    const int in_times[] = {16, 300, 700, 1200, 2000, 2700, 3300, 4200, 4700};
    cut_off(MODEL_PREMIER, false, in_times, 9);
    printf("---- cut off while getting out\n");
    const int out_times[] = {16, 300, 700, 1100, 1500, 2100, 2600};
    cut_off(MODEL_PREMIER, true, out_times, 7);
    printf("enter_check: %d checks failed\n", Failed);
    return Failed ? 1 : 0;
}
