// C++, tools/gta_harness/monkey_check.cpp, Linux x86_64 (dibina oleh run.sh).
// Server awam boleh hantar apa sahaja, bila-bila masa: kejadian rawak (52 jenis dari server + 21 jenis untuk pemain sendiri)
// pada 8 pemain lain, 14 kenderaan (33 model), 12 objek dan 12 aktor lewat jambatan kita, dengan kod GTA SEBENAR (task, fizik,
// api, letupan, peluru). Benda yang dipadam diisi sampah, jadi penunjuk lama crash serta-merta, dan kedudukan yang bukan
// nombor dihentikan di frame yang sama. Cari crash yang tiada siapa terfikir untuk uji. Lepas huru-hara semua orang mesti
// normal semula: berdiri, memandu kenderaan baru, turun (tiada yang ghaib, tembus lantai / kereta, atau tersangkut).
//   monkey_check                  60 permainan rawak, 3000 frame (48 saat game) setiap satu
//   monkey_check <benih>          satu permainan, dengan tempat crash dan 48 kejadian terakhir
//   monkey_check <benih> <frame> <pusingan>    semua orang pergi selepas setiap pusingan: isi kolam GTA dicetak (bocor?)
// Keluar 1 kalau ada yang crash atau tersekat.
#define protected public
#define private public
#define HARNESS_REAL_EXPLOSIONS
#include "tools/gta_harness/vehicles.h"
#include "tools/gta_harness/weapons.h"

#include "source/samp/core/game.h"
#include "source/samp/core/network.h"
#include "source/samp/game_mobile/remote_gta.h"

#include "mc_doors.h"
#include "mc_samp.h"

#include "Code/Audio/AEExplosionAudioEntity.h"
#include "Code/Core/Fire.h"
#include "Code/Core/Pad.h"
#include "Code/Effects/fxSystem.h"
#include "Code/Objects/CutsceneObject.h"
#include "Code/Objects/Object.h"
#include "Code/Objects/ObjectData.h"
#include "Code/Peds/copped.h"
#include "Code/Peds/PedGroup.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Pipes/CustomBuildingRenderer.h"
#include "Code/RwStuff/VisibilityPlugins.h"
#include "Code/Vehicles/Floater.h"
#include "Code/Vehicles/WaterLevel.h"
#include "Code/Weapons/ProjectileInfo.h"
#include "Code/Weapons/ShotInfo.h"
#include "Code/Weapons/Weapon.h"
#include "Code/Core/EntryInfoNode.h"
#include "Code/Core/ModelIndices.h"
#include "Code/Core/Placeable.h"
#include "Code/Weapons/WeaponInfo.h"

#include <cfenv>
#include <chrono>
#include <csignal>
#include <execinfo.h>
#include <malloc.h>
#include <sys/wait.h>
#include <ucontext.h>
#include <unistd.h>

using game::InCar;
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
int Map = 0;  // 0 dimuat, 1 belum dimuat (semua jauh dari kita), 2 separuh
bool ground_ready(CPhysical *e)
{
    return Map == 0 || (Map == 2 && e->GetPosition().x < 1030.0f);
}
}  // namespace game
}  // namespace mcsamp
extern "C" int mc_samp_active(void)
{
    return 1;
}

// ---- tiada bunyi, kesan, tekstur; laut aras 18 untuk y > 1200
void CAudioEngine::ReportCollision(CEntity *, CEntity *, UInt8, UInt8, CVector &, CVector *, float, float, Bool8, Bool8)
{
}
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
void FxSystem_c::AddParticle(RwV3d *, RwV3d *, float, FxPrtMult_c *, float, float, float, bool8)
{
}
void FxSystem_c::AddParticle(RwMatrix *, RwV3d *, float, FxPrtMult_c *, float, float, float, bool8)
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
    for (uint16_t id = 1; id <= 8; ++id)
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

// ---- benda yang dipadam diisi sampah, kecuali tiga benda yang GTA sendiri baca selepas padam dan memang selamat dalam game:
// jenis entiti + senarai sektor kosong (CPed::IsPointerValid) dan matriks NULL (CProjectileInfo::Update, OldCoors)
template <class Pool>
static void poison(Pool &pool, void *p, bool entity)
{
    const uint32 type = entity ? ((CEntity *)p)->GetType() : 0;
    memset(p, 0xDD, sizeof(typename Pool::StorageType));
    if (entity)
    {
        ((CEntity *)p)->SetType(type);
        memset(&((CPhysical *)p)->m_listEntryInfo, 0, sizeof(((CPhysical *)p)->m_listEntryInfo));
        ((CPlaceable *)p)->m_pMat = NULL;
    }
    pool.Delete((typename Pool::ReturnType *)p);
}
void CPed::operator delete(void *p)
{
    poison(CPools::GetPedPool(), p, true);
}
void CVehicle::operator delete(void *p)
{
    poison(CPools::GetVehiclePool(), p, true);
}
void CObject::operator delete(void *p)
{
    poison(CPools::GetObjectPool(), p, true);
}
void CTask::operator delete(void *p)
{
    poison(CPools::GetTaskPool(), p, false);
}

// ---------------------------------------------------------------- rawak

static uint32 Seed;
static uint32 roll()
{
    Seed ^= Seed << 13;
    Seed ^= Seed >> 17;
    Seed ^= Seed << 5;
    return Seed;
}
static int any(int n)  // 0 .. n - 1
{
    return (int)(roll() % (uint32)n);
}
static float between(float a, float b)
{
    return a + (b - a) * (float)(roll() & 0xFFFF) / 65535.0f;
}
static bool chance(int percent)
{
    return any(100) < percent;
}

static const float FloorTop = 20.0f;
static const int FrameMs = 16;
static const int People = 8, Cars = 14, Things = 12;
static int Frame;
static bool Uneven;  // frame tak sekata, 1 sampai 60 ms

static char Last[48][260];
static int LastCount;
static void note(const char *format, ...)
{
    va_list a;
    va_start(a, format);
    char *line = Last[LastCount++ % 48];
    const int n = snprintf(line, sizeof(Last[0]), "%d ", Frame);
    vsnprintf(line + n, sizeof(Last[0]) - n, format, a);
    va_end(a);
}

static CVector place()
{
    return CVector(between(1000.0f, 1060.0f), between(1000.0f, 1060.0f), FloorTop + 1.0f);
}

// satu wakil setiap jenis, dan setiap model yang ada kod khas dalam GTA (turret, garpu, magnet, senjata, RC)
static const struct
{
    int model;
    VehicleType type;
    tVehicleType id;
    float mass, turn_mass;
} Kinds[] = {
    {MODEL_PREMIER, VEHICLE_TYPE_CAR, VT_PREMIER, 1600.0f, 3921.0f},
    {MODEL_INFERNUS, VEHICLE_TYPE_CAR, VT_INFERNUS, 1400.0f, 2725.0f},
    {MODEL_NRG500, VEHICLE_TYPE_BIKE, VT_NRG500, 400.0f, 200.0f},
    {MODEL_BMX, VEHICLE_TYPE_BMX, VT_BMX, 100.0f, 39.0f},
    {MODEL_QUAD, VEHICLE_TYPE_QUADBIKE, VT_QUADBIKE, 400.0f, 300.0f},
    {MODEL_POLMAV, VEHICLE_TYPE_HELI, VT_POLICEMAV, 4500.0f, 26343.0f},
    {MODEL_STUNT, VEHICLE_TYPE_PLANE, VT_STUNT, 5000.0f, 24000.0f},
    {MODEL_MONSTER, VEHICLE_TYPE_MONSTERTRUCK, VT_MONSTER, 5000.0f, 20000.0f},
    {MODEL_LINERUN, VEHICLE_TYPE_CAR, VT_LINERUN, 3800.0f, 19953.0f},
    {MODEL_ARTICT1, VEHICLE_TYPE_TRAILER, VT_ARTICT1, 3800.0f, 30000.0f},
    {MODEL_VORTEX, VEHICLE_TYPE_PLANE, VT_VORTEX, 1900.0f, 4795.0f},
    {MODEL_PACKER, VEHICLE_TYPE_CAR, VT_PACKER, 8000.0f, 48273.0f},
    {MODEL_PREDATOR, VEHICLE_TYPE_BOAT, VT_PREDATOR, 2200.0f, 20210.0f},
    {MODEL_TOWTRUCK, VEHICLE_TYPE_CAR, VT_TOWTRUCK, 3500.0f, 12000.0f},
    {MODEL_RHINO, VEHICLE_TYPE_CAR, VT_RHINO, 25000.0f, 250000.0f},
    {MODEL_FIRETRUK, VEHICLE_TYPE_CAR, VT_FIRETRUK, 6500.0f, 36670.0f},
    {MODEL_SWATVAN, VEHICLE_TYPE_CAR, VT_SWATVAN, 5000.0f, 20000.0f},
    {MODEL_HYDRA, VEHICLE_TYPE_PLANE, VT_HYDRA, 9000.0f, 48000.0f},
    {MODEL_HUNTER, VEHICLE_TYPE_HELI, VT_HUNTER, 10000.0f, 150000.0f},
    {MODEL_LEVIATHN, VEHICLE_TYPE_HELI, VT_LEVIATHN, 15000.0f, 200000.0f},
    {MODEL_SKIMMER, VEHICLE_TYPE_PLANE, VT_SEAPLANE, 5000.0f, 27000.0f},
    {MODEL_RUSTLER, VEHICLE_TYPE_PLANE, VT_RUSTLER, 5000.0f, 24000.0f},
    {MODEL_DUMPER, VEHICLE_TYPE_CAR, VT_DUMPER, 20000.0f, 200000.0f},
    {MODEL_DOZER, VEHICLE_TYPE_CAR, VT_DOZER, 10000.0f, 35000.0f},
    {MODEL_FORKLIFT, VEHICLE_TYPE_CAR, VT_FORKLIFT, 1000.0f, 1500.0f},
    {MODEL_ANDROM, VEHICLE_TYPE_PLANE, VT_ANDROM, 40000.0f, 500000.0f},
    {MODEL_COMBINE, VEHICLE_TYPE_CAR, VT_COMBINE, 8500.0f, 48000.0f},
    {MODEL_BAGGAGE, VEHICLE_TYPE_CAR, VT_BAGGAGE, 1000.0f, 1500.0f},
    {MODEL_BAGBOXA, VEHICLE_TYPE_TRAILER, VT_BAGBOXA, 1000.0f, 1500.0f},
    {MODEL_RCBANDIT, VEHICLE_TYPE_CAR, VT_RCBANDIT, 100.0f, 24.0f},
    {MODEL_RCTIGER, VEHICLE_TYPE_CAR, VT_TIGER, 100.0f, 24.0f},
    {MODEL_RCGOBLIN, VEHICLE_TYPE_HELI, VT_RCGOBLIN, 100.0f, 24.0f},
    {MODEL_RCBARON, VEHICLE_TYPE_PLANE, VT_RCBARON, 100.0f, 24.0f},
};
static const int Skins[] = {7, 211};
static const uint8_t Weapons[] = {0, 1, 4, 5, 9, 16, 17, 18, 22, 24, 25, 27, 28, 29, 30, 31, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 46};

static CPed *person(int id)
{
    return game::remote_ped_of((uint16_t)id);
}

static OnFoot walks(const CVector &at)
{
    OnFoot d;
    const float heading = between(-3.1f, 3.1f);
    d.x = at.x;
    d.y = at.y;
    d.z = at.z;
    if (chance(60))
    {
        d.vx = between(-0.15f, 0.15f);
        d.vy = between(-0.15f, 0.15f);
        d.ud = (uint16_t)-128;
    }
    if (chance(5))
        d.vz = between(-0.3f, 0.3f);
    d.keys = (uint16_t)(chance(50) ? roll() & 0x1FF : 0);
    d.qw = std::cos(heading * 0.5f);
    d.qz = -std::sin(heading * 0.5f);
    d.health = (uint8_t)(1 + any(100));
    d.weapon = Weapons[any(sizeof(Weapons))];
    static const uint8_t actions[] = {0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 10, 11, 12, 20, 21, 24, 25, 68};
    d.special_action = actions[any(sizeof(actions))];
    if (chance(5))
    {
        d.surf_id = (uint16_t)(1 + any(Cars));
        d.sz = 1.5f;
    }
    return d;
}

// kereta dan lori sahaja: bot, kapal terbang atau kereta mainan yang menarik kereta kebal melantun tak tentu dalam GTA sendiri
static bool pulls(CVehicle *v)
{
    return v && v->m_fMass > 500.0f && (v->GetVehicleType() == VEHICLE_TYPE_CAR || v->GetVehicleType() == VEHICLE_TYPE_MONSTERTRUCK);
}

static bool Dead[People + 1];
static void server_event()
{
    const uint16_t who = (uint16_t)(1 + any(People)), car = (uint16_t)(1 + any(Cars)), thing = (uint16_t)(1 + any(Things));
    CPed *ped = person(who);
    CVehicle *v = game::vehicle_of(car);
    switch (any(52))
    {
    case 0:
    case 1:
    {
        if (ped && chance(70))
            break;
        mcsamp::RemoteInfo r;
        r.id = who;
        r.skin = Skins[any(2)];
        const CVector at = place();
        r.x = at.x;
        r.y = at.y;
        r.z = at.z;
        r.color = roll();
        note("player %u streams in", who);
        game::remote_create(r);
        Dead[who] = false;
        break;
    }
    case 2:
        if (chance(30))
        {
            note("player %u leaves", who);
            game::remote_destroy(who);
        }
        break;
    case 3:
    case 4:
        if (!v)
        {
            const CVector at = place();
            const int model = Kinds[any(sizeof(Kinds) / sizeof(*Kinds))].model;
            note("vehicle %u created, model %d", car, model);
            spawn(car, model, at.x, at.y, at.z + 0.5f);
        }
        break;
    case 5:
        if (v && chance(40))
        {
            note("vehicle %u destroyed", car);
            game::vehicle_destroy(car);
        }
        break;
    case 6:
    case 7:
    case 8:
        note("player %u goes to vehicle %u (%s)", who, car, v ? "exists" : "none");
        game::remote_enter_vehicle(who, car, chance(40));
        break;
    case 9:
        note("player %u gets out", who);
        game::remote_exit_vehicle(who);
        break;
    case 10:
    {
        const int seat = any(5);
        note("player %u put in vehicle %u seat %d", who, car, seat);
        game::remote_put_in_vehicle(who, car, (uint8_t)seat);
        break;
    }
    case 11:
        note("player %u taken out", who);
        game::remote_remove_from_vehicle(who);
        break;
    case 12:
        note("player %u skin", who);
        game::remote_skin(who, Skins[any(2)]);
        break;
    case 13:
    {
        game::Animation a;
        snprintf(a.lib, sizeof(a.lib), "%s", chance(10) ? "NOSUCH" : "PED");
        snprintf(a.name, sizeof(a.name), "anim%d", any(20));
        a.loop = chance(30);
        a.lock_x = a.lock_y = chance(50);
        a.freeze = chance(30);
        a.time = chance(50) ? any(3000) : 0;
        note("player %u animation %s", who, a.name);
        game::animation(who, a);
        break;
    }
    case 14:
        note("player %u clear animations", who);
        game::clear_animation(who);
        break;
    case 15:
        note("player %u dies", who);
        if (game::remote_die(who))
            Dead[who] = true;
        break;
    case 16:
    case 17:
    {
        const uint8_t w = Weapons[any(sizeof(Weapons))];
        note("player %u weapon %u", who, w);
        game::remote_weapon(who, w, (uint16_t)any(1000));
        break;
    }
    case 18:
    case 19:
    {
        const CVector at = place();
        note("player %u aims / fires", who);
        game::remote_aim(who, chance(70), chance(80), at.x, at.y, at.z, chance(60));
        break;
    }
    case 20:
    {
        static const uint8_t thrown[] = {16, 17, 18, 39};
        const uint8_t w = thrown[any(4)];
        note("player %u throws %u", who, w);
        game::remote_weapon(who, w, 0);
        game::remote_throw(who, w, chance(60));
        break;
    }
    case 21:
        note("player %u detonator", who);
        game::remote_detonate(who);
        break;
    case 22:
    {
        static const uint8_t spray[] = {37, 41, 42};
        const uint8_t w = spray[any(3)];
        const CVector at = place();
        note("player %u sprays %u", who, w);
        game::remote_weapon(who, w, 0);
        game::remote_spray(who, w, chance(70), chance(80), at.x, at.y, at.z);
        break;
    }
    case 23:
    {
        const CVector at = place();
        const int type = any(13);
        note("explosion type %d", type);
        game::explosion(at.x, at.y, at.z, (uint32_t)type, 10.0f);
        break;
    }
    case 24:
        if (v)
        {
            const float health = chance(30) ? 0.0f : between(1.0f, 1000.0f);
            note("vehicle %u health %.0f", car, health);
            game::vehicle_health(car, health);
        }
        break;
    case 25:
        if (v)
        {
            const CVector at = place();
            note("vehicle %u moved", car);
            game::vehicle_position(car, at.x, at.y, at.z + 0.5f);
        }
        break;
    case 26:
    {
        const uint16_t other = (uint16_t)(1 + any(Cars));
        CVehicle *towed = game::vehicle_of(other);
        if (!pulls(v) || !towed || (towed->GetVehicleType() != VEHICLE_TYPE_TRAILER && !pulls(towed)))
            break;
        note("vehicle %u (model %d) trailer %u (model %d)", car, v ? v->GetModelIndex() : 0, other, towed ? towed->GetModelIndex() : 0);
        if (chance(60))
            game::vehicle_attach_trailer(car, other);
        else
            game::vehicle_detach_trailer(car);
        break;
    }
    case 27:
    {
        const CVector at = place();
        note("object %u created", thing);
        game::ObjectPose pose = {};
        pose.right[0] = pose.forward[1] = pose.up[2] = 1.0f;
        pose.pos[0] = at.x;
        pose.pos[1] = at.y;
        pose.pos[2] = at.z;
        game::object_create(thing, 3002, pose);
        break;
    }
    case 28:
        note("object %u destroyed", thing);
        game::object_destroy(thing);
        break;
    case 29:
        if (v)
        {
            note("vehicle %u burns", car);
            gFireManager.StartFire(v, NULL, 0.8f, true, 7000, 100);
        }
        else if (ped)
        {
            note("player %u burns", who);
            gFireManager.StartFire(ped, NULL, 0.8f, true, 7000, 100);
        }
        break;
    case 30:
    {
        const uint8_t style = (uint8_t)(4 + any(4));
        game::fighting_style(who, style);
        const CVector at = place();
        note("player %u melee", who);
        game::remote_melee(who, (uint8_t)any(10), chance(50), chance(50));
        break;
    }
    case 31:
    {
        mcsamp::Bullet b;
        const CVector from = place(), to = place();
        b.type = (uint8_t)any(4);
        b.id = b.type == 1 ? (uint16_t)any(People + 1) : b.type == 2 ? car : b.type == 3 ? thing : 0xFFFF;
        b.origin[0] = from.x, b.origin[1] = from.y, b.origin[2] = from.z;
        b.hit[0] = to.x, b.hit[1] = to.y, b.hit[2] = to.z;
        b.weapon = Weapons[8 + any(9)];
        note("player %u bullet, hits type %u id %u", who, b.type, b.id);
        game::remote_bullet(who, b, true, true);
        break;
    }
    case 32:
        if (v)
        {
            game::VehicleDamage d = {};
            d.panels = roll();
            d.doors = roll() & 0x07070707;
            d.lights = (uint8_t)roll();
            d.tyres = (uint8_t)any(16);
            note("vehicle %u damage", car);
            game::vehicle_set_damage(car, d);
        }
        break;
    case 33:
        if (v)
        {
            note("vehicle %u params", car);
            game::vehicle_engine_lights(car, (int8_t)any(2), (int8_t)any(2), true);
            game::vehicle_lock(car, chance(20));
            game::vehicle_door(car, (uint8_t)(1 + any(4)), chance(50));
            game::vehicle_siren(car, chance(50));
            game::vehicle_alarm(car, chance(20));
        }
        break;
    case 34:
    {
        game::ActorInfo a;
        a.id = thing;
        a.skin = Skins[any(2)];
        const CVector at = place();
        a.pos[0] = at.x;
        a.pos[1] = at.y;
        a.pos[2] = at.z;
        a.health = chance(10) ? 0.0f : 100.0f;
        a.invulnerable = chance(50);
        note("actor %u created", thing);
        if (!game::actor_exists(thing))
            game::actor_create(a);
        break;
    }
    case 35:
        note("actor %u destroyed", thing);
        game::actor_destroy(thing);
        break;
    case 36:
    {
        game::Animation a;
        snprintf(a.lib, sizeof(a.lib), "PED");
        snprintf(a.name, sizeof(a.name), "anim%d", any(20));
        a.loop = chance(50);
        a.time = chance(50) ? any(3000) : 0;
        note("actor %u animation %s", thing, a.name);
        if (chance(80))
            game::animation(game::ActorPeds + thing, a);
        else
            game::clear_animation(game::ActorPeds + thing);
        break;
    }
    case 37:
    {
        const CVector at = place();
        const float pos[3] = {at.x, at.y, at.z};
        note("actor %u health / place", thing);
        if (chance(50))
            game::actor_health(thing, chance(30) ? 0.0f : 80.0f);
        else
            game::actor_position(thing, pos);
        break;
    }
    case 38:
    {
        game::ObjectPose pose = {};
        const CVector at = place();
        const float turn = between(-3.0f, 3.0f);
        pose.right[0] = pose.forward[1] = std::cos(turn);
        pose.right[1] = std::sin(turn);
        pose.forward[0] = -std::sin(turn);
        pose.up[2] = 1.0f;
        pose.pos[0] = at.x;
        pose.pos[1] = at.y;
        pose.pos[2] = at.z;
        note("object %u moved", thing);
        game::object_place(thing, pose, chance(70));
        break;
    }
    case 39:
        note("vehicle %u part", car);
        game::vehicle_add_component(car, (uint16_t)(chance(50) ? 1010 : 1087));
        break;
    case 40:
        note("vehicle %u part gone", car);
        game::vehicle_remove_component(car, (uint16_t)(chance(50) ? 1010 : 1087));
        break;
    case 41:
        note("player %u nitro / hydraulics on vehicle %u", who, car);
        game::remote_nitro(who, car, chance(50));
        game::remote_hydraulics(who, car, chance(50), (int8_t)(any(3) - 1), (int8_t)(any(3) - 1));
        break;
    case 42:
        note("player %u drives by", who);
        game::remote_driver_driveby(who, chance(50), chance(50), chance(60));
        break;
    case 43:
    case 44:
    {
        game::RemoteSeat seat;
        if (!game::remote_seat(who, seat) || !seat.in_vehicle)
            break;
        game::VehicleFire f;
        f.guns = chance(50);
        f.rocket = chance(30);
        f.flare = chance(30);
        f.missile = chance(30);
        f.locked = chance(50);
        game::VehicleTurret t;
        const float turn = between(-3.0f, 3.0f);
        t.aim = chance(80);
        t.cam_mode = (uint8_t)(chance(80) ? 18 : any(60));
        t.fx = std::cos(turn);
        t.fy = std::sin(turn);
        t.shoot = chance(50);
        t.water = chance(50);
        note("player %u fires from vehicle %u", who, seat.vehicle);
        game::remote_vehicle_fire(who, seat.vehicle, f);
        game::remote_vehicle_turret(who, seat.vehicle, t);
        break;
    }
    case 45:
    {
        static const char *const anims[] = {"PARA_OPEN", "PARA_FLOAT", "PARA_STEERL", "PARA_DECEL", "PARA_LAND_WATER", ""};
        const char *anim = anims[any(6)];
        note("player %u parachute %s", who, anim);
        game::remote_parachute(who, anim);
        break;
    }
    case 46:
    {
        static const uint8_t actions[] = {1, 2, 10, 11, 20, 21, 22, 23, 24, 25, 68};
        const uint8_t action = actions[any(sizeof(actions))];
        note("player %u special action %u", who, action);
        if (chance(60))
            game::special_start(who, action);
        else
            game::special_stop(who, action);
        break;
    }
    case 47:
    {
        game::Unoccupied d;
        const CVector at = place();
        d.rx = d.fy = 1.0f;
        d.x = at.x;
        d.y = at.y;
        d.z = at.z;
        d.health = 900.0f;
        note("vehicle %u pushed by a player", car);
        game::vehicle_unoccupied_apply(car, d);
        break;
    }
    case 48:
        note("vehicle %u colours", car);
        game::vehicle_colours(car, (uint8_t)any(256), (uint8_t)any(256));
        game::vehicle_paintjob(car, (uint8_t)any(4));
        break;
    case 49:
        note("vehicle %u proofs", car);
        game::vehicle_proofs(car, chance(50));
        break;
    case 50:
        note("player %u jacks us", who);
        game::local_jacked();
        break;
    case 51:
        note("lag compensation");
        game::lag_compensation(any(3));
        break;
    }
}

// pemain sendiri: apa yang server buat pada kita, dan butang yang kita tekan
static void own_event()
{
    const uint16_t car = (uint16_t)(1 + any(Cars));
    CVehicle *v = game::vehicle_of(car);
    CPlayerPed *me = FindPlayerPed(-1);
    switch (any(21))
    {
    case 0:
    {
        const int seat = any(5);
        note("me put in vehicle %u (%s) seat %d", car, v ? "exists" : "none", seat);
        game::put_in_vehicle(car, (uint8_t)seat);
        break;
    }
    case 1:
        note("me removed from the vehicle");
        game::remove_from_vehicle();
        break;
    case 2:
    case 3:
        note("me goes to vehicle %u (%s)", car, v ? "exists" : "none");
        if (chance(40))
            game::local_enter_as_passenger(car);
        else if (v && me && !me->m_nPedFlags.bInVehicle && v->CanBeDriven())  // butang kereta GTA (CPlayerInfo::Process)
        {
            CEventScriptCommand e(CTaskManager::TASK_PRIORITY_PRIMARY, new CTaskComplexEnterCarAsDriver(v), false);
            me->GetPedIntelligence()->AddEvent(e, false);
        }
        break;
    case 4:
    {
        game::Animation a;
        snprintf(a.lib, sizeof(a.lib), "%s", chance(10) ? "NOSUCH" : "PED");
        snprintf(a.name, sizeof(a.name), "anim%d", any(20));
        a.loop = chance(30);
        a.freeze = chance(30);
        a.time = chance(50) ? any(3000) : 0;
        note("me animation %s", a.name);
        game::animation(game::LocalPed, a);
        break;
    }
    case 5:
        note("me clear animations");
        game::clear_animation(game::LocalPed);
        break;
    case 6:
        note("me skin");
        game::skin(Skins[any(2)]);
        break;
    case 7:
    {
        const CVector at = place();
        note("me moved");
        game::set_position(at.x, at.y, at.z);
        break;
    }
    case 8:
    {
        const int health = any(101);
        note("me health %d", health);
        game::health((float)health);
        break;
    }
    case 9:
        if (game::ped_dead())
        {
            mcsamp::SpawnInfo s;
            const CVector at = place();
            s.x = at.x;
            s.y = at.y;
            s.z = at.z;
            s.skin = Skins[any(2)];
            note("me spawns");
            game::spawn(s, false);
        }
        break;
    case 10:
    case 11:
    {
        const uint8_t w = Weapons[any(sizeof(Weapons))];
        note("me gets weapon %u", w);
        game::give_weapon(w, any(200));
        break;
    }
    case 12:
    {
        const uint8_t w = Weapons[any(sizeof(Weapons))];
        note("me holds weapon %u", w);
        game::armed_weapon(w);
        break;
    }
    case 13:
        note("me loses the weapons");
        game::clear_weapons();
        break;
    case 14:
    case 15:
    {
        static const uint8_t actions[] = {2, 10, 11, 20, 21, 22, 23, 24, 25, 68};
        const uint8_t action = actions[any(sizeof(actions))];
        const bool on = chance(60);
        note("me special action %u %s", action, on ? "starts" : "stops");
        if (on)
            game::special_start(game::LocalPed, action);
        else
            game::special_stop(game::LocalPed, action);
        break;
    }
    case 16:
        note("me velocity");
        game::velocity(between(-0.3f, 0.3f), between(-0.3f, 0.3f), between(0.0f, 0.3f));
        break;
    case 17:
        note("me controllable");
        game::set_controllable(chance(80));
        break;
    case 18:
    case 19:
        TouchButtons = roll() & 7;
        note("me buttons %u", TouchButtons);
        break;
    case 20:
        if (me && me->m_nPedFlags.bInVehicle && me->m_pMyVehicle)
        {
            const uint16_t mine = game::vehicle_id_of(me->m_pMyVehicle);
            note("my vehicle %u destroyed", mine);
            game::vehicle_destroy(mine);
        }
        break;
    }
}

// paket sync setiap pemain lain, macam teras: 200 / 211 dalam kenderaan, 207 jalan kaki
static void packets()
{
    for (uint16_t id = 1; id <= People; ++id)
    {
        CPed *ped = person(id);
        if (!ped || !chance(40))
            continue;
        game::RemoteSeat seat;
        if (!game::remote_seat(id, seat))
            continue;
        if (seat.in_vehicle && seat.vehicle != 0xFFFF && seat.seat == 0 && chance(97))
        {
            CVehicle *v = game::vehicle_of(seat.vehicle);
            if (!v)
                continue;
            InCar d;
            CVector at = v->GetPosition() + CVector(between(-0.5f, 0.5f), between(-0.5f, 0.5f), 0.0f);
            at.x = std::min(std::max(at.x, 990.0f), 1070.0f);
            at.y = std::min(std::max(at.y, 990.0f), 1230.0f);
            at.z = std::max(at.z, FloorTop - 5.0f);
            game::quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
            d.x = at.x;
            d.y = at.y;
            d.z = at.z;
            const float fast = chance(10) ? 6.0f : chance(30) ? 1.8f : 0.4f;
            d.vx = between(-fast, fast);
            d.vy = between(-fast, fast);
            if (chance(20))
                d.vz = between(-0.3f, 0.3f);
            d.ud = (uint16_t)(int16_t)between(-128.0f, 128.0f);
            if (v->GetBaseVehicleType() == VEHICLE_TYPE_BIKE)
                d.lean = between(-1.0f, 1.0f);
            if (chance(3))
                d.car_health = 10250.0f;
            d.keys = (uint16_t)(chance(40) ? roll() & 0xFFFF : 8);
            d.lr = (uint16_t)(chance(30) ? (chance(50) ? 128 : -128) : 0);
            d.car_health = chance(5) ? between(0.0f, 300.0f) : v->m_nHealth;
            d.health = (uint8_t)(1 + any(100));
            d.weapon = Weapons[any(sizeof(Weapons))];
            d.siren = (uint8_t)any(2);
            game::remote_incar(id, seat.vehicle, d);
        }
        else if (seat.in_vehicle && seat.seat > 0 && chance(97))
        {
            game::Passenger d;
            d.health = (uint8_t)(1 + any(100));
            d.weapon = Weapons[any(sizeof(Weapons))];
            game::remote_passenger(id, d);
            const CVector at = place();
            game::remote_driveby(id, chance(30), true, at.x, at.y, at.z, chance(50));
        }
        else
            game::remote_onfoot(id, walks(chance(80) ? ped->GetPosition() + CVector(between(-1.0f, 1.0f), between(-1.0f, 1.0f), 0.0f) : place()));
    }
}

// kedudukan bukan nombor = game tersekat atau crash kemudian, jauh dari puncanya: berhenti di frame yang sama
static void still_a_number(CEntity *e, const char *what, int id, const char *when)
{
    if (!e)
        return;
    const CVector p = e->GetPosition(), v = ((CPhysical *)e)->m_vecMoveSpeed, t = ((CPhysical *)e)->m_vecTurnSpeed;
    CMatrix &m = e->GetMatrix();
    if (std::isfinite(p.x + p.y + p.z + v.x + v.y + v.z + t.x + t.y + t.z + m.xx + m.yx + m.zx + m.xy + m.yy + m.zy + m.xz + m.yz + m.zz))
        return;
    note("%s %d (model %d) is not a number after %s: place %.1f %.1f %.1f, speed %.2f %.2f %.2f, turn %.2f %.2f %.2f, forward %.2f %.2f %.2f", what, id, e->GetModelIndex(),
         when, p.x, p.y, p.z, v.x, v.y, v.z, t.x, t.y, t.z, m.xy, m.yy, m.zy);
    abort();
}

// model dikongsi semua kenderaan: kotak kolisi yang bertukar = ada yang menulis di luar tempatnya
static void models_intact(const char *when)
{
    static std::map<int, CVector> first;
    for (const auto &kind : Kinds)
    {
        const int model = kind.model;
        const CVector size = CModelInfo::GetModelInfo(model)->GetColModel().GetBoundBoxMin();
        if (!first.count(model))
            first[model] = size;
        // peluru berselerak GTA membesarkan kotak lalu mengecilkannya semula: beza pembundaran sahaja. Tinggi tak disemak:
        // GTA memanjangkan kotak ke tayar bila kenderaan pertama dibuat
        if (fabsf(size.x - first[model].x) < 0.01f && fabsf(size.y - first[model].y) < 0.01f)
            continue;
        note("the collision box of model %d changed after %s: %f %f %f", model, when, size.x, size.y, size.z);
        abort();
    }
}

static void all_numbers(const char *when)
{
    models_intact(when);
    for (int id = 1; id <= Cars; ++id)
        still_a_number(game::vehicle_of((uint16_t)id), "vehicle", id, when);
    for (int id = 1; id <= People; ++id)
        still_a_number(person(id), "player", id, when);
}

static void frame(bool events = true)
{
    ++Frame;
    CTimer::m_snPreviousTimeInMilliseconds = CTimer::m_snTimeInMilliseconds;
    const int ms = Uneven && chance(5) ? 1 + any(60) : FrameMs;
    CTimer::m_snTimeInMilliseconds += ms;
    CTimer::ms_fTimeStep = ms / 20.0f;
    CTimer::m_FrameCounter++;
    if (events && chance(30))
        server_event();
    if (events && chance(10))
        own_event();
    if (events)
        packets();
    for (int id = 1; id <= People; ++id)
        if (CPed *p = person(id))
            for (int i = 0; i < MAX_PED_NODES; ++i)
                p->m_aPedFrames[i] = &Bones[i];
    all_numbers("the packets");
    if (CPlayerPed *me = FindPlayerPed(-1))
    {
        me->m_extractedVelocity = CVector2D(0.0f, 0.0f);  // GTA: dari animasi setiap frame (tiada animasi di sini)
        for (int i = 0; i < MAX_PED_NODES; ++i)
            me->m_aPedFrames[i] = &Bones[i];
    }
    game::special_process();
    game::remote_process();
    game::actors_frame();
    all_numbers("the bridge");
    CWorld::Process();
    all_numbers("the physics");
    game::remote_surf_after_physics();
    gFireManager.Update();
    CExplosion::Update();
    CWeapon::UpdateWeapons();
}

extern CMatrixLinkList gMatrixList;

// ---- selepas semua orang pergi, kolam GTA mesti kembali seperti sebelum mereka datang: yang bocor sikit setiap kali = crash
// selepas main lama
struct Pools
{
    int peds = CPools::GetPedPool().GetNoOfUsedSpaces(), minds = CPools::ms_pPedIntelligencePool->GetNoOfUsedSpaces(),
        vehicles = CPools::GetVehiclePool().GetNoOfUsedSpaces(), objects = CPools::GetObjectPool().GetNoOfUsedSpaces(),
        tasks = CPools::GetTaskPool().GetNoOfUsedSpaces(), events = CPools::GetEventPool().GetNoOfUsedSpaces(),
        entries = CPools::ms_pEntryInfoNodePool->GetNoOfUsedSpaces(), nodes = CPools::ms_pPtrNodeDoubleLinkPool->GetNoOfUsedSpaces(),
        matrices = gMatrixList.GetNumUsed1() + gMatrixList.GetNumUsed2();
    long heap = (long)mallinfo2().uordblks - FrameBytes;
    void print(const char *when) const
    {
        printf("     %s: %d peds, %d minds, %d vehicles, %d objects, %d tasks, %d events, %d sector entries, %d nodes, %d matrices, %ld KB of memory\n", when, peds, minds,
               vehicles, objects, tasks, events, entries, nodes, matrices, heap / 1024);
    }
};

static void everybody_leaves()
{
    for (uint16_t id = 1; id <= People; ++id)
        game::remote_destroy(id);
    for (uint16_t id = 1; id <= Things; ++id)
    {
        game::object_destroy(id);
        game::actor_destroy(id);
    }
    for (uint16_t id = 1; id <= Cars; ++id)
        game::vehicle_destroy(id);
    TouchButtons = 0;
}

// ---- selepas huru-hara semua orang mesti normal semula: berdiri biasa, memandu kenderaan baru, turun, berdiri lagi
static int Stuck;
static void stuck(int seed, const char *when, int id, const char *format, ...)
{
    ++Stuck;
    printf("     seed %d, %s, %s %d: ", seed, when, id ? "player" : "me", id);
    va_list a;
    va_start(a, format);
    vprintf(format, a);
    va_end(a);
    printf("\n");
}

static const uint8_t Actions[] = {1, 2, 10, 11, 20, 21, 22, 23, 24, 25, 68};
static CVector spot(int id)  // tengah petak lantai: garis kaki GTA tepat di sempadan dua petak tak kena apa-apa
{
    return CVector(1003.0f + 6.0f * id, 1083.0f, FloorTop + 1.0f);
}

static void stand(int seed, const char *when)
{
    for (int i = 0; i < 700; ++i)
    {
        for (uint16_t id = 1; id <= People && i % 3 == 0; ++id)
        {
            CPed *ped = person(id);
            if (!ped || Dead[id])
                continue;
            if (i == 0)
            {
                game::clear_animation(id);
                for (uint8_t action : Actions)
                    game::special_stop(id, action);
                game::remote_parachute(id, "");
                game::remote_weapon(id, 0, 0);
            }
            if (ped->m_nPedFlags.bInVehicle)
                game::remote_remove_from_vehicle(id);
            game::remote_aim(id, false, false, 0.0f, 0.0f, 0.0f, false);
            OnFoot d;
            d.x = spot(id).x;
            d.y = spot(id).y;
            d.z = spot(id).z;
            d.health = 100;
            game::remote_onfoot(id, d);
        }
        frame(false);
    }
    for (uint16_t id = 0; id <= People; ++id)
    {
        CPed *p = id ? person(id) : FindPlayerPed(-1);
        if (!p || (id && Dead[id]) || (!id && game::ped_dead()))
            continue;
        const float away = id ? dist(p->GetPosition(), spot(id)) : 0.0f;
        CTask *task = p->GetPedIntelligence()->GetTaskManager()->GetTask(CTaskManager::TASK_PRIORITY_PRIMARY);
        if (away > 0.3f || task)
            stuck(seed, when, id, "%.2f m away, task %d", away, task ? task->GetTaskType() : -1);
        if (!p->m_nFlags.bUsesCollision || !p->m_nPhysicalFlags.bDoGravity || !p->GetIsStanding() || p->m_pNOCollisionVehicle || p->m_pAttachToEntity)
            stuck(seed, when, id, "collision %d, gravity %d, stands %d, ignores a vehicle %d, attached %d", (int)p->m_nFlags.bUsesCollision, (int)p->m_nPhysicalFlags.bDoGravity, (int)p->GetIsStanding(),
                  p->m_pNOCollisionVehicle != NULL, p->m_pAttachToEntity != NULL);
        if (!p->m_nFlags.bIsVisible || p->m_nPedFlags.bDontRender || p->m_nPedFlags.bInVehicle || p->m_nPedFlags.bIsDucking || p->m_nPedFlags.bFallenDown || p->GetMoveState() > PEDMOVE_STILL)
            stuck(seed, when, id, "visible %d, hidden %d, in a vehicle %d, ducks %d, lies down %d, moves %d", (int)p->m_nFlags.bIsVisible, (int)p->m_nPedFlags.bDontRender, (int)p->m_nPedFlags.bInVehicle,
                  (int)p->m_nPedFlags.bIsDucking, (int)p->m_nPedFlags.bFallenDown, (int)p->GetMoveState());
    }
}

static void ride(int seed)
{
    static const int models[] = {MODEL_PREMIER, MODEL_NRG500, MODEL_BMX, MODEL_QUAD, MODEL_INFERNUS, MODEL_MONSTER, MODEL_POLMAV, MODEL_STUNT};
    for (uint16_t id = 1; id <= People; ++id)
        if (person(id) && !Dead[id])
        {
            const CVector at(1000.0f + 10.0f * id, 1040.0f, FloorTop + 1.5f);
            spawn(id, models[id - 1], at.x, at.y, at.z);
        }
    for (int i = 0; i < 60; ++i)
        frame(false);
    CVector parked[People + 1];
    InCar still[People + 1];
    for (uint16_t id = 1; id <= People; ++id)
        if (CVehicle *v = game::vehicle_of(id))
        {
            InCar &d = still[id];
            parked[id] = v->GetPosition();
            d.x = parked[id].x;
            d.y = parked[id].y;
            d.z = parked[id].z;
            game::quat_from_matrix(v->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
            d.health = 100;
            if (!game::remote_put_in_vehicle(id, id, 0))
                stuck(seed, "in a vehicle", id, "cannot take the wheel of model %d", v->GetModelIndex());
        }
    for (int i = 0; i < 400; ++i)
    {
        for (uint16_t id = 1; id <= People && i % 3 == 0; ++id)
            if (game::vehicle_of(id))
                game::remote_incar(id, id, still[id]);
        frame(false);
    }
    for (uint16_t id = 1; id <= People; ++id)
        if (CVehicle *v = game::vehicle_of(id))
        {
            CPed *p = person(id);
            const float away = dist(v->GetPosition(), parked[id]);
            if (v->pDriver != p || p->m_pMyVehicle != v || !p->m_nPedFlags.bInVehicle || away > 0.3f || v->GetMatrix().GetUp().z < 0.95f || !v->m_nFlags.bUsesCollision ||
                (!p->m_nFlags.bIsVisible && !game::rc_driver(p)) || p->m_nPedFlags.bDontRender)
                stuck(seed, "in a vehicle", id, "model %d: he drives %d, %.2f m away (%.2f up), upright %.2f, collision %d, he is visible %d, hidden %d", v->GetModelIndex(), v->pDriver == p, away,
                      v->GetPosition().z - parked[id].z, v->GetMatrix().GetUp().z,
                      (int)v->m_nFlags.bUsesCollision, (int)p->m_nFlags.bIsVisible, (int)p->m_nPedFlags.bDontRender);
        }
}

static int calm(int seed)
{
    game::Map = 0;
    for (uint16_t id = 1; id <= Cars; ++id)
        game::vehicle_destroy(id);
    for (uint16_t id = 1; id <= Things; ++id)
    {
        game::object_destroy(id);
        game::actor_destroy(id);
    }
    for (uint16_t id = 1; id <= People; ++id)
        if (Dead[id])
            game::remote_destroy(id);  // mayat dan yang belum spawn semula: kereta ujian tak diletak atas mereka
    TouchButtons = 0;
    game::set_controllable(true);
    game::remove_from_vehicle();
    game::clear_animation(game::LocalPed);
    for (uint8_t action : Actions)
        game::special_stop(game::LocalPed, action);
    if (!game::ped_dead())
        game::set_position(1035.0f, 1015.0f, FloorTop + 1.0f);
    Stuck = 0;
    stand(seed, "on foot");
    if (!Stuck)
        ride(seed);
    if (!Stuck)
        stand(seed, "on foot again");
    return Stuck;
}

static const char *Program;
// MC_TRAP=1: catat setiap tempat dalam kod GTA yang kiraannya bukan nombor (punca kuasa dua nombor negatif, 0 / 0,
// terlalu besar) dan teruskan permainan: arahan tu dilangkau dengan pengecualian dimatikan, satu langkah, dihidupkan semula
struct BadNumber
{
    void *at[8];
    int depth, frame, times, kind;
};
static BadNumber BadNumbers[400];
static int BadCount;
static bool Trap;

static void bad_number(int, siginfo_t *info, void *context)
{
    ucontext_t *c = (ucontext_t *)context;
    void *pc = (void *)c->uc_mcontext.gregs[REG_RIP];
    int i = 0;
    while (i < BadCount && BadNumbers[i].at[0] != pc)
        ++i;
    if (i < 400)
    {
        BadNumber &b = BadNumbers[i];
        if (i == BadCount)
        {
            ++BadCount;
            void *at[12];
            const int n = backtrace(at, 12);
            b.frame = Frame;
            b.kind = info->si_code;
            b.at[0] = pc;
            b.depth = 1;
            for (int k = 3; k < n && b.depth < 8; ++k)
                b.at[b.depth++] = (char *)at[k] - 1;
        }
        ++b.times;
    }
    c->uc_mcontext.fpregs->mxcsr = (c->uc_mcontext.fpregs->mxcsr | 0x1f80) & ~0x3f;
    c->uc_mcontext.gregs[REG_EFL] |= 0x100;  // selepas satu arahan: SIGTRAP
}

static void one_step(int, siginfo_t *, void *context)
{
    ucontext_t *c = (ucontext_t *)context;
    c->uc_mcontext.fpregs->mxcsr = (c->uc_mcontext.fpregs->mxcsr & ~0x3f & ~(0x80 | 0x200 | 0x400)) | 0x1900;
    c->uc_mcontext.gregs[REG_EFL] &= ~0x100;
}

static void print_bad_numbers()
{
    for (int i = 0; i < BadCount; ++i)
    {
        const BadNumber &b = BadNumbers[i];
        printf("BAD NUMBER %d times, first in frame %d: %s\n", b.times, b.frame,
               b.kind == FPE_FLTDIV ? "divided by 0" : b.kind == FPE_FLTOVF ? "too large" : "not a number");
        char line[600];
        int used = snprintf(line, sizeof(line), "addr2line -Cfpse %s", Program);
        for (int k = 0; k < b.depth; ++k)
            used += snprintf(line + used, sizeof(line) - used, " %p", b.at[k]);
        if (system(line) != 0)
            printf("%s\n", line);
    }
}

static void trap_bad_numbers()
{
    if (!getenv("MC_TRAP"))
        return;
    void *warm[4];
    backtrace(warm, 4);
    struct sigaction a = {};
    a.sa_flags = SA_SIGINFO | SA_NODEFER;
    a.sa_sigaction = bad_number;
    sigaction(SIGFPE, &a, nullptr);
    a.sa_sigaction = one_step;
    sigaction(SIGTRAP, &a, nullptr);
    Trap = true;
}

static void crashed(int number)
{
    void *at[60];
    const int n = backtrace(at, 60);
    if (Trap)
    {
        fedisableexcept(FE_ALL_EXCEPT);
        print_bad_numbers();
    }
    char line[3000];
    int used = snprintf(line, sizeof(line), "addr2line -Cfpse %s", Program);
    for (int i = 2; i < n && used < (int)sizeof(line) - 24; ++i)
        used += snprintf(line + used, sizeof(line) - used, " %p", (void *)((char *)at[i] - 1));
    if (system(line) != 0)
        printf("%s\n", line);
    for (int i = std::max(LastCount - 48, 0); i < LastCount; ++i)
        printf("  %s\n", Last[i % 48]);
    signal(number, SIG_DFL);
    raise(number);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    LogShown = getenv("MC_LOG") != nullptr;
    Program = argv[0];
    trap_bad_numbers();
    start_game();
    start_vehicles();
    start_weapons();
    CTimer::ms_fTimeStep = 50.0f * FrameMs / 1000.0f;
    CObjectData::ms_aObjectInfo[0].m_fMass = 99999.0f;
    CModelInfo::AddAtomicModel(3002)->SetColModel(box_model(CVector(-1.0f, -1.0f, -1.0f), CVector(1.0f, 1.0f, 1.0f)), false);
    for (const auto &kind : Kinds)
    {
        tHandlingData *h = handling(kind.model, kind.type, kind.id, kind.mass, kind.turn_mass);
        if (kind.type == VEHICLE_TYPE_HELI)
            h->mFlags = MF_IS_HELI;
        seats({kind.model});
    }
    for (int part : {1008, 1009, 1010, 1087})  // nitro, hidraulik
        if (!CModelInfo::GetModelInfo(part))
        {
            CModelInfo::AddAtomicModel(part)->SetColModel(&CModelInfo::GetModelInfo(WeaponModel)->GetColModel(), false);
            CStreaming::ms_aInfoForModel[part].SetStatus(STRINFO_LOADED);
        }
    for (int i = 0; i < 9; ++i)
        for (int j = 0; j < 9; ++j)
            make_floor(960.0f + 20.0f * i, 960.0f + 20.0f * j, FloorTop);
    for (int item : {330, 342, 343, 344, 345, 354, 370, 1484, 1485, 1486, 1543, 1544, 1546, 1665, 1950, 2912, 3027, 3044, 3131, 19896, 19897})  // telefon, jetpack, botol, rokok, kotak
        if (!CModelInfo::GetModelInfo(item))
        {
            CModelInfo::AddAtomicModel(item)->SetColModel(&CModelInfo::GetModelInfo(WeaponModel)->GetColModel(), false);
            CStreaming::ms_aInfoForModel[item].SetStatus(STRINFO_LOADED);
        }
    MI_FLARE = MODEL_FLARE;  // GTA cari nombornya dari nama dalam data
    CPlayerPed::SetupPlayerPed(0);  // ped pemain GTA sebenar, bukan CPed kosong people.h
    Own = CWorld::Players[0].pPed;
    Own->SetPosition(CVector(1030.0f, 1030.0f, FloorTop + 1.0f));
    const int first = argc > 1 ? atoi(argv[1]) : 1, last = argc > 1 ? first : getenv("MC_GAMES") ? atoi(getenv("MC_GAMES")) : 60;
    const int length = argc > 2 ? atoi(argv[2]) : 3000, rounds = argc > 3 ? atoi(argv[3]) : 1;
    for (int seed = first; seed <= last; ++seed)
    {
        const pid_t child = fork();
        if (!child)
        {
            alarm(60 * rounds);
            if (argc > 1)
                for (int s : {SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGALRM})
                    signal(s, crashed);
            if (Trap)
                feenableexcept(FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW);
            Seed = (uint32)seed * 2654435761u + 1;
            game::Map = seed % 3;
            Uneven = seed % 5 == 0;
            for (int i = 0; i < 60; ++i)
                frame(false);
            const Pools before;
            for (int round = 0; round < rounds; ++round)
            {
                for (int i = 0; i < length; ++i)
                    frame();
                if (rounds == 1 && calm(seed))
                    _exit(4);
                everybody_leaves();
                for (int i = 0; i < 1500; ++i)  // satchel, api dan gas habis
                    frame(false);
                if (rounds > 1)
                    Pools().print("everybody gone");
            }
            const Pools after;
            if (after.peds > before.peds || after.minds > before.minds || after.vehicles > before.vehicles || after.objects > before.objects + 4 ||
                after.tasks > before.tasks + 10 || after.events > before.events + 4 || after.entries > before.entries + 10 ||
                after.nodes > before.nodes + 10 || after.matrices > before.matrices + 6 + 81 ||  // 81 petak lantai dapat matriks bila dipijak
                after.heap > before.heap + 400 * 1024 + rounds * 8 * 1024)
            {
                before.print("before the game");
                after.print("everybody gone");
                _exit(3);
            }
            if (Trap)
            {
                fedisableexcept(FE_ALL_EXCEPT);
                print_bad_numbers();
            }
            _exit(0);
        }
        int status = 0;
        waitpid(child, &status, 0);
        if (WIFSIGNALED(status))
        {
            printf("FAIL seed %d: %s\n", seed, WTERMSIG(status) == SIGALRM ? "the game hangs" : strsignal(WTERMSIG(status)));
            ++Failed;
        }
        else if (WEXITSTATUS(status))
        {
            printf("FAIL seed %d: %s\n", seed, WEXITSTATUS(status) == 4 ? "somebody is stuck after it" : "something of the players who left stays in GTA's pools");
            ++Failed;
        }
    }
    printf("monkey_check: %d of %d random games crashed, leaked or left somebody stuck\n", Failed, last - first + 1);
    return Failed ? 1 : 0;
}
