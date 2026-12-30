// C++, tools/gta_harness/crash_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Crash yang pemain SA-MP dan GTA SA laporkan di luar (docs/KAJIAN_BUG.md), diulang atas kod GTA SEBENAR + jambatan kita: server
// awam boleh hantar semua ni bila-bila masa. Setiap kejadian jalan dalam proses anak sendiri, jadi satu crash tak hentikan yang
// lain, dan game yang tersekat dihentikan selepas 20 saat.
//   crash_check            semua kejadian
//   crash_check <nama>     satu sahaja, dengan tempat crash (addr2line)
// Keluar 1 kalau ada yang gagal.
#define protected public
#define private public
#include "tools/gta_harness/vehicles.h"
#include "tools/gta_harness/weapons.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Control/garages.h"
#include "Code/Control/tag.h"
#include "Code/Core/EntryInfoNode.h"
#include "Code/Core/ModelIndices.h"
#include "Code/FrontEnd/Radar.h"
#include "Code/Objects/Object.h"
#include "Code/Objects/Object.h"
#include "Code/Objects/ObjectData.h"
#include "Code/Peds/CivilianPed.h"
#include "Code/Pipes/CustomBuildingRenderer.h"
#include "Code/RwStuff/VisibilityPlugins.h"
#include "Code/Task/TaskManager.h"
#include "Code/Weapons/ProjectileInfo.h"
#include "Code/Weapons/Weapon.h"

#include <chrono>
#include <csignal>
#include <execinfo.h>
#include <sys/wait.h>
#include <unistd.h>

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

void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}

void CBaseModelInfo::AddTexDictionaryRef()  // tiada kamus tekstur di sini
{
}

RwBool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic *)  // tiada geometri
{
    return FALSE;
}

void CAudioEngine::ReportWeaponEvent(int32, eWeaponType, CPhysical *)
{
}

void CGarages::TriggerMessage(char *, int16, uint16, int16)  // teks "tag siap" GTA: tiada fail teks
{
}

// model objek yang "dimuat": atomik kosong dengan bingkai dan ruang plugin sendiri
RwObject *CAtomicModelInfo::CreateInstance()
{
    struct Atomic
    {
        RpAtomic atomic;
        char plugins[256];
    };
    Atomic *a = (Atomic *)calloc(1, sizeof(Atomic));
    a->atomic.object.object.type = rpATOMIC;
    a->atomic.object.object.parent = new_frame();
    return &a->atomic.object.object;
}

RwBool RpAtomicDestroy(RpAtomic *a)
{
    free(a);
    return TRUE;
}

RwBool RwFrameDestroy(RwFrame *)
{
    return TRUE;
}

static const float FloorTop = 20.0f;

static void frames(int n)
{
    for (int i = 0; i < n; ++i)
    {
        CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
        CTimer::m_snTimeInMilliseconds += 16;
        CTimer::m_FrameCounter++;
        game::special_process();
        game::remote_process();
        CWorld::Process();
        CWeapon::UpdateWeapons();
    }
}

static CPed *join(uint16_t id, float x, float y)
{
    mcsamp::RemoteInfo r;
    r.id = id;
    r.skin = 7;
    r.x = x;
    r.y = y;
    r.z = FloorTop + 1.0f;
    game::remote_create(r);
    return game::remote_ped_of(id);
}

static CAtomicModelInfo *object_model(int model)
{
    CAtomicModelInfo *mi = CModelInfo::AddAtomicModel(model);
    mi->SetColModel(box_model(CVector(-2.0f, -0.2f, -1.5f), CVector(2.0f, 0.2f, 1.5f)), false);
    CStreaming::ms_aInfoForModel[model].SetStatus(STRINFO_LOADED);
    return mi;
}

static CObject *server_object(uint16_t id, int model, const CVector &at)
{
    game::ObjectPose pose = {};
    pose.right[0] = pose.forward[1] = pose.up[2] = 1.0f;
    pose.pos[0] = at.x;
    pose.pos[1] = at.y;
    pose.pos[2] = at.z;
    game::object_create(id, model, pose);
    CObject *o = game::object_entity(id);
    if (o && !o->GetRwObject())
        o->CreateRwObject();  // CStreaming buat sendiri bila pemain dekat
    return o;
}

// ---------------------------------------------------------------- objek server

// forum SA-MP: "Crashing with one of the Pay 'n' Spray gate objects", "Re-created Movable Garage doors crash",
// "Crash | CreateObject | 0x0044A503" (0.3d sampai 0.3.7)
static void garage_door()
{
    object_model(3002)->SetIsGarageDoor(true);
    CGarages::AddOne(1000.0f, 1000.0f, FloorTop, 1010.0f, 1000.0f, 1000.0f, 1010.0f, FloorTop + 6.0f, CGarage::GARAGE_RESPRAY, 0,
                     (char *)"spray", 0);
    const CVector at(1005.0f, 1000.0f, FloorTop + 2.0f);
    CObject *o = server_object(1, 3002, at);
    frames(5);
    check(o && dist(o->GetPosition(), at) < 0.01f && o->GetUsesCollision(), "the server's garage door stays where the server put it");
    game::object_destroy(1);
    frames(2);
}

// MTA "Train crossings": 1373 (tiang) tanpa dummy peta
static void railway_barrier()
{
    object_model(3003);
    object_model(3004);
    MI_TRAINCROSSING1 = 3003;
    MI_TRAINCROSSING = 3004;
    server_object(1, 3003, CVector(1005.0f, 1005.0f, FloorTop + 2.0f));
    server_object(2, 3004, CVector(1005.0f, 1005.0f, FloorTop + 2.0f));
    frames(40);
    game::object_destroy(2);
    game::object_destroy(1);
    frames(2);
    check(true, "railway barrier made and removed by the server");
}

// forum SA-MP "Players crashing on 0.3.7" (0x0049CD77): objek 1524 sampai 1531 (tag geng). Setiap objek masuk senarai 150 tempat
// GTA dan tak pernah keluar (peta GTA sendiri guna 100), jadi yang ke-51 menulis di luar senarai
static void gang_tags()
{
    object_model(3005)->SetIsTag(true);
    CBuilding *wall = new CBuilding();  // tag peta GTA
    wall->SetModelIndexNoCreate(3005);
    wall->SetPosition(CVector(1010.0f, 1010.0f, FloorTop + 2.0f));
    CWorld::Add(wall);
    wall->CreateRwObject();
    const unsigned map_tags = CTagManager::GetNumTags();
    for (int round = 0; round < 40; ++round)
        for (uint16_t id = 1; id <= 10; ++id)
        {
            server_object(id, 3005, CVector(1005.0f, 1005.0f, FloorTop + 2.0f));
            if (round < 39)
                game::object_destroy(id);
        }
    check(map_tags == 1 && CTagManager::GetNumTags() == map_tags, "400 server tags made and removed, GTA's list of tags still has %u", (unsigned)CTagManager::GetNumTags());
    CObject *o = game::object_entity(1);
    o->DeleteRwObject();  // jauh dari kamera, kemudian dekat semula
    o->CreateRwObject();
    for (int i = 0; i < 40; ++i)
    {
        frames(1);
        CVector at = wall->GetPosition(), normal;
        CWorld::SprayPaintWorld(at, normal, 9.0f, true);
    }
    check(CTagManager::GetAlpha(wall) == 255 && CTagManager::GetAlpha(o) == 0, "the map's own tag can still be sprayed (%u of 255)", (unsigned)CTagManager::GetAlpha(wall));
}

// open.mp "Crash addresses" 0x00544BC8 (kerap): terlalu banyak objek. Objek besar masuk setiap sektor 50 m yang disentuhnya
static void many_big_objects()
{
    CModelInfo::AddAtomicModel(3006)->SetColModel(box_model(CVector(-90.0f, -90.0f, -1.0f), CVector(90.0f, 90.0f, 1.0f)), false);
    CStreaming::ms_aInfoForModel[3006].SetStatus(STRINFO_LOADED);
    int made = 0;
    for (uint16_t id = 1; id <= 1000; ++id)  // had SA-MP 0.3.7: 1000 objek setiap pemain
    {
        game::ObjectPose pose = {};
        pose.right[0] = pose.forward[1] = pose.up[2] = 1.0f;
        pose.pos[0] = 1000.0f + id;
        pose.pos[1] = 1000.0f;
        pose.pos[2] = 300.0f;
        game::object_create(id, 3006, pose);
        made += game::object_entity(id) != NULL;
    }
    frames(5);
    check(made == 1000, "%d of 1000 objects of 180 x 180 m made", made);
    printf("     sector entries %d of %d, sector list nodes %d of %d\n", (int)CPools::ms_pEntryInfoNodePool->GetNoOfUsedSpaces(),
           (int)CPools::ms_pEntryInfoNodePool->GetSize(), (int)CPools::ms_pPtrNodeDoubleLinkPool->GetNoOfUsedSpaces(),
           (int)CPools::ms_pPtrNodeDoubleLinkPool->GetSize());
}

// ---------------------------------------------------------------- pemain lain

static int satchels()
{
    int n = 0;
    for (int i = 0; i < MAX_PROJECTILES; ++i)
        n += CProjectileInfo::GetProjectileInfo(i)->m_bProjectileActive && CProjectileInfo::GetProjectileInfo(i)->m_eProjectileType == WEAPONTYPE_REMOTE_SATCHEL_CHARGE;
    return n;
}

static bool throw_satchel(CPed *ped)
{
    CVector ahead(0.0f, 1.0f, 0.0f);
    return CProjectileInfo::AddProjectile(ped, WEAPONTYPE_REMOTE_SATCHEL_CHARGE, ped->GetPosition() + CVector(0.0f, 1.0f, 0.0f), 0.2f, &ahead, NULL);
}

// MTA "Satchel crash fix": satchel yang tuannya keluar server atau jauh. GTA baca tuannya setiap frame selepas 2 saat, dan
// satchel tak pernah meletup sendiri: 32 orang yang keluar = tiada siapa boleh baling apa-apa lagi
static void satchel_owner_leaves()
{
    join(2, 1015.0f, 1015.0f);
    for (int round = 0; round < 40; ++round)
    {
        CPed *ped = join(1, 1005.0f, 1005.0f);
        check(throw_satchel(ped), "satchel %d thrown", round + 1);
        frames(20);
        game::remote_destroy(1);
        frames(round == 0 ? 300 : 3);
    }
    check(satchels() == 0, "%d satchels left of players who are gone", satchels());
    throw_satchel(game::remote_ped_of(2));
    frames(300);
    check(satchels() == 1, "the satchel of a player who stays is still there after 5 seconds");
}

// MTA "PlayFootSteps". Server beri animasi (atau dia naik kereta) tepat masa dia mendarat dari lompat, kemudian dia mati: bendera
// mendarat GTA masih hidup tetapi task mendarat sudah tiada
static void dies_after_a_broken_landing()
{
    int landed = 0;
    bool stuck = false;
    for (int wait = 0; wait < 12; ++wait)
    {
        CPed *ped = join(1, 1005.0f, 1005.0f);
        frames(30);
        mcsamp::OnFoot d;
        d.x = 1005.0f;
        d.y = 1005.0f;
        d.z = FloorTop + 1.0f;
        d.qw = 1.0f;
        d.health = 100;
        d.keys = 0x20;  // KEY_JUMP
        for (int i = 0; i < 300 && !ped->m_nPedFlags.bIsLanding; ++i)
        {
            game::remote_onfoot(1, d);
            frames(1);
            d.keys = 0;
        }
        frames(wait);
        landed += ped->m_nPedFlags.bIsLanding;
        game::Animation a;
        snprintf(a.lib, sizeof(a.lib), "PED");
        snprintf(a.name, sizeof(a.name), "WAVE");
        a.time = 2000;
        game::animation(1, a);
        frames(3);
        stuck |= ped->m_nPedFlags.bIsLanding;
        game::remote_die(1);
        frames(20);
        game::remote_destroy(1);
    }
    check(landed > 5 && !stuck, "an animation during %d of 12 landings, and nobody stays landing for ever", landed);
}

// ---------------------------------------------------------------- kenderaan

static bool number(CEntity *e)
{
    CMatrix &m = e->GetMatrix();
    return std::isfinite(m.xx + m.yx + m.zx + m.xy + m.yy + m.zy + m.xz + m.yz + m.zz + m.tx + m.ty + m.tz);
}

static const int Models[] = {MODEL_PREMIER, MODEL_INFERNUS, MODEL_NRG500, MODEL_BMX,     MODEL_QUAD,   MODEL_POLMAV, MODEL_STUNT,
                             MODEL_MONSTER, MODEL_LINERUN,  MODEL_ARTICT1, MODEL_VORTEX, MODEL_PACKER, MODEL_PREDATOR};

// AttachTrailerToVehicle dengan apa sahaja kenderaan (skrip selalu guna untuk menunda kereta)
static void any_trailer()
{
    for (int cab : Models)
        for (int trailer : Models)
        {
            CVehicle *a = spawn(1, cab, 990.0f, 990.0f, FloorTop + 1.5f), *b = spawn(2, trailer, 1010.0f, 1010.0f, FloorTop + 1.5f);
            frames(10);
            const bool before = number(a) && number(b);
            game::vehicle_attach_trailer(1, 2);
            const bool attached = number(a) && number(b);
            frames(30);
            const bool after = number(a) && number(b);
            if (!before || !attached || !after)
                check(false, "vehicle %d towing %d: a number before %d, attached %d, half a second later %d", cab, trailer, before, attached, after);
            game::vehicle_detach_trailer(1);
            game::vehicle_destroy(2);
            game::vehicle_destroy(1);
        }
    check(true, "every vehicle towing every other");
}

// senarai pepijat client SA-MP "crash looking left / right" + open.mp 0x0058370A: kereta dipadam server masa kita pandang ke sisi
static void looks_sideways_at_nothing()
{
    CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
    cam.Mode = CCam::MODE_CAM_ON_A_STRING;
    cam.DirectionWasLooking = LOOKING_LEFT;
    cam.CamTargetEntity = NULL;
    CRadar::CalculateCachedSinCos();
    check(true, "the radar turns while the camera has nothing to look at");
}

// Rhino yang mendarat dengan hidung ke atas: roda belakang dan tengah sentuh tanah dulu. GTA kira daya roda tengah dengan titik
// sentuh roda depan, iaitu tempat lama dia (sebelum server memindahkannya) atau sampah (kereta kebal baru)
static void tank_lands_nose_up()
{
    float fastest = 0.0f;
    for (int i = 0; i < 40; ++i)
    {
        CVehicle *v = spawn(1, MODEL_RHINO, 970.0f, 970.0f, FloorTop + 1.2f);
        frames(i % 2 ? 60 : 0);  // separuh: sudah pernah berdiri di tempat lain
        game::Unoccupied d;
        const float pitch = 0.05f + 0.01f * i;
        d.fy = std::cos(pitch);
        d.fz = std::sin(pitch);
        d.x = 1055.0f;
        d.y = 1055.0f;
        d.z = FloorTop + 1.6f;
        d.health = 1000.0f;
        game::vehicle_unoccupied_apply(1, d);
        for (int f = 0; f < 150 && number(v); ++f)
        {
            frames(1);
            fastest = MAX(fastest, MAX(v->m_vecTurnSpeed.Magnitude(), v->m_vecMoveSpeed.Magnitude()));
        }
        if (!number(v))
            fastest = 1e9f;
        game::vehicle_destroy(1);
    }
    check(fastest < 0.5f, "40 tanks that land nose up stay where they are (fastest %.3f)", fastest);
}

// AttachTrailerToVehicle(a, b) kemudian (b, a): dua lori yang menarik satu sama lain
static void towing_in_a_circle()
{
    CVehicle *a = spawn(1, MODEL_LINERUN, 990.0f, 990.0f, FloorTop + 1.5f), *b = spawn(2, MODEL_LINERUN, 1010.0f, 1010.0f, FloorTop + 1.5f);
    frames(60);
    game::vehicle_attach_trailer(1, 2);
    frames(60);
    game::vehicle_attach_trailer(2, 1);
    float fastest = 0.0f;
    for (int i = 0; i < 300 && number(a) && number(b); ++i)
    {
        frames(1);
        fastest = MAX(fastest, MAX(a->m_vecMoveSpeed.Magnitude(), b->m_vecMoveSpeed.Magnitude()));
    }
    check(number(a) && number(b) && fastest < 1.0f, "two trucks towing each other stay on the road (fastest %.2f)", fastest);
}

// ----------------------------------------------------------------

struct Case
{
    const char *name;
    void (*run)();
};
static const Case Cases[] = {
    {"garage_door", garage_door},
    {"railway_barrier", railway_barrier},
    {"gang_tags", gang_tags},
    {"many_big_objects", many_big_objects},
    {"satchel_owner_leaves", satchel_owner_leaves},
    {"dies_after_a_broken_landing", dies_after_a_broken_landing},
    {"looks_sideways_at_nothing", looks_sideways_at_nothing},
    {"tank_lands_nose_up", tank_lands_nose_up},
    {"any_trailer", any_trailer},
    {"towing_in_a_circle", towing_in_a_circle},
};

static const char *Program;

static void crashed(int number)
{
    void *at[40];
    const int n = backtrace(at, 40);
    char line[2000];
    int used = snprintf(line, sizeof(line), "addr2line -Cfpse %s", Program);
    for (int i = 2; i < n && used < (int)sizeof(line) - 24; ++i)
        used += snprintf(line + used, sizeof(line) - used, " %p", (void *)((char *)at[i] - 1));
    if (system(line) != 0)
        printf("%s\n", line);
    signal(number, SIG_DFL);
    raise(number);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    Program = argv[0];
    start_game();
    start_vehicles();
    start_weapons();
    mc_samp_enlarge_matrices();  // pintu #43 (CGame::Init1 tak jalan di sini)
    CTimer::ms_fTimeStep = 50.0f * 0.016f;
    CObjectData::ms_aObjectInfo[0].m_fMass = 99999.0f;
    CVisibilityPlugins::ms_atomicPluginOffset = sizeof(RpAtomic);
    CStreaming::ms_rwObjectInstances.Init(100);
    handling(MODEL_PREMIER, VEHICLE_TYPE_CAR, VT_PREMIER, 1600.0f, 3921.0f);
    handling(MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f);
    handling(MODEL_NRG500, VEHICLE_TYPE_BIKE, VT_NRG500, 400.0f, 200.0f);
    handling(MODEL_BMX, VEHICLE_TYPE_BMX, VT_BMX, 100.0f, 39.0f);
    handling(MODEL_QUAD, VEHICLE_TYPE_QUADBIKE, VT_QUADBIKE, 400.0f, 300.0f);
    handling(MODEL_POLMAV, VEHICLE_TYPE_HELI, VT_POLICEMAV, 4500.0f, 26343.0f)->mFlags = MF_IS_HELI;
    handling(MODEL_STUNT, VEHICLE_TYPE_PLANE, VT_STUNT, 5000.0f, 24000.0f);
    handling(MODEL_MONSTER, VEHICLE_TYPE_MONSTERTRUCK, VT_MONSTER, 5000.0f, 20000.0f);
    handling(MODEL_LINERUN, VEHICLE_TYPE_CAR, VT_LINERUN, 3800.0f, 19953.0f);
    handling(MODEL_ARTICT1, VEHICLE_TYPE_TRAILER, VT_ARTICT1, 3800.0f, 30000.0f);
    handling(MODEL_VORTEX, VEHICLE_TYPE_PLANE, VT_VORTEX, 1900.0f, 4795.0f);
    handling(MODEL_PACKER, VEHICLE_TYPE_CAR, VT_PACKER, 8000.0f, 48273.0f);
    handling(MODEL_PREDATOR, VEHICLE_TYPE_BOAT, VT_PREDATOR, 2200.0f, 20210.0f);
    handling(MODEL_RHINO, VEHICLE_TYPE_CAR, VT_RHINO, 25000.0f, 250000.0f);
    seats({MODEL_RHINO, MODEL_PREMIER, MODEL_INFERNUS, MODEL_NRG500, MODEL_BMX, MODEL_QUAD, MODEL_POLMAV, MODEL_STUNT, MODEL_MONSTER, MODEL_LINERUN, MODEL_ARTICT1,
           MODEL_VORTEX, MODEL_PACKER, MODEL_PREDATOR});
    for (int i = 0; i < 6; ++i)
        for (int j = 0; j < 6; ++j)
            make_floor(960.0f + 20.0f * i, 960.0f + 20.0f * j, FloorTop);
    Own->SetPosition(CVector(1030.0f, 1030.0f, FloorTop + 1.0f));
    for (const Case &c : Cases)
    {
        if (argc > 1 && strcmp(argv[1], c.name))
            continue;
        printf("---- %s\n", c.name);
        const pid_t child = fork();
        if (!child)
        {
            alarm(20);
            Failed = 0;  // kes sebelum ni
            if (argc > 1)
                for (int s : {SIGSEGV, SIGBUS, SIGABRT, SIGFPE, SIGILL, SIGALRM})
                    signal(s, crashed);
            c.run();
            _exit(Failed ? 2 : 0);
        }
        int status = 0;
        waitpid(child, &status, 0);
        if (WIFSIGNALED(status))
        {
            printf("FAIL %s: %s\n", c.name, WTERMSIG(status) == SIGALRM ? "the game hangs" : strsignal(WTERMSIG(status)));
            ++Failed;
        }
        else
            Failed += WEXITSTATUS(status) != 0;
    }
    printf("crash_check: %d of the reported cases failed\n", Failed);
    return Failed ? 1 : 0;
}
