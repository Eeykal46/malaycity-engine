// C++, source/samp/game_mobile/vehicle_sync_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// S7b jambatan sync kenderaan tambahan (game.h bahagian S7b): kenderaan tanpa pemandu (sync 209), treler (arahan skrip
// GTA ATTACH_TRAILER_TO_CAB / DETACH_TRAILER_FROM_CAB = CVehicle::SetTowLink / BreakTowLink, sync 210) dan pintu
// mc_samp_no_collision untuk DisableRemoteVehicleCollisions (RPC 167). Ikut client Android lama
// (net/remoteplayer.cpp StoreUnoccupiedSyncData / StoreTrailerFullSyncData, net/localplayer.cpp SendUnoccupiedData /
// SendTrailerData, game/hooks.cpp UJI81 ProcessEntityCollision) tetapi GTA dipanggil terus ikut nama, tiada hook:
// client lama hook 4 fungsi ProcessEntityCollision; di sini 4 pintu satu baris (source/doors README #29-#32).
#include "../core/game.h"
#include "mc_doors.h"
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Core/Entity.h"
#include "Code/Core/General.h"
#include "Code/Core/Pools.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Automobile.h"
#include "Code/Vehicles/Heli.h"    // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"
#include "Code/Vehicles/Vehicle.h"

#include <algorithm>
#include <cmath>

using mcsamp::game::TrailerSync;
using mcsamp::game::Unoccupied;
using mcsamp::game::UnoccupiedState;

namespace
{
constexpr uint16_t NoVehicle = 0xFFFF;
bool CollisionsOff;  // RPC 167 (pemain sendiri): kenderaan berpemandu tak berlanggar sesama sendiri
bool Detaching;      // kita sendiri (server / sync pemandu) yang melepaskan treler: pintu mc_samp_keep_tow benarkan

void break_tow(CVehicle *trailer)
{
    Detaching = true;
    trailer->BreakTowLink();
    Detaching = false;
}

// semua paksi lari tak lebih dari ni = kenderaan dibiar (SA-MP PC: 0.1 untuk 209, 0.5 untuk treler), kalau tidak kereta
// yang pegun dikejutkan setiap paket
bool close_enough(const CVehicle *v, float x, float y, float z, float limit)
{
    const CVector &pos = ((CVehicle *)v)->GetPosition();
    return std::fabs(x - pos.x) <= limit && std::fabs(y - pos.y) <= limit && std::fabs(z - pos.z) <= limit;
}

// Client R5 (StoreUnoccupiedSyncData / StoreTrailerFullSyncData): kedudukan sync jauh (> 6 m mendatar / 3 m menegak) =
// lompat terus; kalau tak, laju near_speed + tolakan ke kedudukan sync (paksi yang lari > 0.05 m sahaja)
void follow(CVehicle *v, const CVector &target, const CVector &speed, const CVector &near_speed, const CVector &turn,
            float pull)
{
    const CVector pos = v->GetPosition();
    const float ex = std::fabs(target.x - pos.x), ey = std::fabs(target.y - pos.y), ez = std::fabs(target.z - pos.z);
    v->SetIsStatic(false);
    if (ex > 6.0f || ey > 6.0f || ez > 3.0f)
    {
        v->Teleport(target, false);  // putaran dikekal (dah ditulis), laju dikosongkan lalu ditulis semula
        v->SetMoveSpeed(speed);
    }
    else
    {
        CVector s = near_speed;
        if (ex > 0.05f)
            s.x += (target.x - pos.x) * pull;
        if (ey > 0.05f)
            s.y += (target.y - pos.y) * pull;
        if (ez > 0.05f)
            s.z += (target.z - pos.z) * pull;
        v->SetMoveSpeed(s);
    }
    v->SetTurnSpeed(turn);
}
}  // namespace

// Pintu #29-#32, #169, #170 (source/doors README): baris pertama ProcessEntityCollision CAutomobile / CBike / CMonsterTruck /
// CPhysical / CPed / CTrailer. 1 = tiada perlanggaran: salah satu pemain hantu (passes_through), atau RPC 167 aktif dan
// kedua-dua entiti kenderaan SA-MP (model 400-611) yang ada pemandu (SA-MP PC samp.dll R5 + client Android lama UJI81).
// SA-MP OFF: tiada pemain lain, RPC 167 tak aktif: terus 0.
extern "C" int mc_samp_no_collision(void *entity, void *other)
{
    CEntity *a = (CEntity *)entity, *b = (CEntity *)other;
    if (!a || !b)
        return 0;
    if (mcsamp::game::passes_through(a, b))
        return 1;
    if (!CollisionsOff || !a->GetIsTypeVehicle() || !b->GetIsTypeVehicle())
        return 0;
    const int32 ma = a->GetModelIndex(), mb = b->GetModelIndex();
    if (ma < 400 || ma > 611 || mb < 400 || mb > 611)
        return 0;
    return ((CVehicle *)a)->pDriver && ((CVehicle *)b)->pDriver ? 1 : 0;
}

// Pintu baris pertama CAutomobile / CTrailer::BreakTowLink (SA-MP PC, hook 5 vtable): treler hidup yang ditarik kenderaan
// server yang BUKAN kita pandu tak diputuskan oleh game kita. Dulu: sync pemandu lori lambat sikit = jarak penyambung
// > 0.7 m = GTA putuskan, sync 210 seterusnya sambung semula = treler berkelip lompat.
extern "C" int mc_samp_keep_tow(const void *trailer)
{
    const CVehicle *t = (const CVehicle *)trailer;
    CVehicle *cab = t->m_pTowingVehicle;
    if (Detaching || !mc_samp_on() || !cab || cab->m_pVehicleBeingTowed != t || t->m_nHealth <= 0.0f ||
        mcsamp::game::vehicle_id_of(cab) == NoVehicle)
        return 0;
    const CPlayerPed *me = FindPlayerPed(-1);
    return me && cab->pDriver == me ? 0 : 1;
}

namespace mcsamp
{
namespace game
{
bool vehicle_unoccupied(uint16_t id, UnoccupiedState &s)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return false;
    s = UnoccupiedState();
    const auto alive = [](const CPed *driver) { return driver && driver->IsAlive(); };  // mayat di kerusi pemandu tak memandu
    s.driver = alive(v->pDriver);
    s.towed = v->m_pTowingVehicle != NULL;
    s.tow_driven = s.towed && alive(v->m_pTowingVehicle->pDriver);
    const CVector &speed = v->m_vecMoveSpeed, &turn = v->m_vecTurnSpeed;
    // R5: kenderaan pegun dilangkau; yang dibekukan sebab tanah belum dimuat (vehicle_ground) pun tak dilaporkan
    s.moving = !v->m_nFlags.bIsStaticWaitingForCollision && (speed.x != 0.0f || speed.y != 0.0f || speed.z != 0.0f);
    const CVector &pos = v->GetPosition();
    if (CPlayerPed *p = FindPlayerPed(-1))
        s.distance = (pos - p->GetPosition()).Magnitude();
    const CMatrix &m = v->GetMatrix();
    const CVector &right = m.GetRight(), &fwd = m.GetForward();
    Unoccupied &d = s.d;
    d.rx = right.x;
    d.ry = right.y;
    d.rz = right.z;
    d.fx = fwd.x;
    d.fy = fwd.y;
    d.fz = fwd.z;
    d.x = pos.x;
    d.y = pos.y;
    d.z = pos.z;
    d.vx = speed.x;
    d.vy = speed.y;
    d.vz = speed.z;
    d.tx = turn.x;
    d.ty = turn.y;
    d.tz = turn.z;
    d.health = vehicle_reported_health(v);
    return true;
}

void vehicle_unoccupied_apply(uint16_t id, const Unoccupied &d)
{
    CVehicle *v = vehicle_of(id);
    if (!v)
        return;
    vehicle_told_by_driver(id, v, d.health);  // telefon yang menjaga kereta kosong ni
    if (v->GetStatus() == STATUS_WRECKED || close_enough(v, d.x, d.y, d.z, 0.1f))
        return;
    // client lama StoreUnoccupiedSyncData: atas = kanan x hadapan (paksi dah unit + ortogonal dari teras)
    const CVector right(d.rx, d.ry, d.rz), fwd(d.fx, d.fy, d.fz);
    CMatrix &m = v->GetMatrix();
    m.GetRight() = right;
    m.GetForward() = fwd;
    m.GetUp() = CrossProduct(right, fwd);
    v->UpdateRwMatrix();
    const CVector speed(d.vx, d.vy, d.vz);
    follow(v, CVector(d.x, d.y, d.z), speed, speed, CVector(d.tx, d.ty, d.tz), 0.06f);
}

bool vehicle_settle(uint16_t id, float x, float y, float z, float heading)
{
    CVehicle *v = vehicle_of(id);
    if (!v || v->m_nFlags.bIsStaticWaitingForCollision)
        return true;
    const CVector off = CVector(x, y, z) - v->GetPosition();
    const float dist = off.Magnitude2D();
    if (dist > 3.0f || std::fabs(off.z) > 1.0f || v->m_vecMoveSpeed.Magnitude() * 50.0f > 3.0f)
        return true;  // sesuatu menolaknya di sini
    const float turn = CGeneral::LimitRadianAngle(heading - v->GetHeading());
    const bool there = dist < 0.04f && std::fabs(turn) < 0.02f;
    const float pull = there ? 0.0f : std::min(0.15f, 0.055f / std::max(dist, 0.01f));  // ketinggian ikut spring roda; paling laju 2.7 m/s
    v->SetIsStatic(false);
    v->SetMoveSpeed(off.x * pull, off.y * pull, v->m_vecMoveSpeed.z);
    v->SetTurnSpeed(0.0f, 0.0f, there ? 0.0f : turn * 0.15f);
    return there;
}

float remote_distance(uint16_t player, float x, float y, float z)
{
    CPed *ped = remote_ped_of(player);
    if (!ped)
        return -1.0f;
    return (ped->GetPosition() - CVector(x, y, z)).Magnitude();
}

uint16_t vehicle_trailer(uint16_t cab)
{
    CVehicle *v = vehicle_of(cab);
    CVehicle *t = v ? v->m_pVehicleBeingTowed : NULL;
    // client lama SendInCarFullSyncData: treler mesti betul-betul ditarik kenderaan ni (GetTractor() == kenderaan)
    if (!t || t->m_pTowingVehicle != v)
        return NoVehicle;
    return vehicle_id_of(t);
}

bool vehicle_attach_trailer(uint16_t cab, uint16_t trailer)
{
    CVehicle *v = vehicle_of(cab), *t = vehicle_of(trailer);
    if (!v || !t || v == t)
        return false;
    // kenderaan yang sedang menarik kita (terus atau lewat treler lain) tak boleh kita tarik: penyambung GTA saling menolak
    // sampai kedua-duanya melantun lebih 100 meter sesaat
    for (CVehicle *ahead = v->m_pTowingVehicle; ahead; ahead = ahead->m_pTowingVehicle)
        if (ahead == t)
            return false;
    if (t->m_pTowingVehicle && t->m_pTowingVehicle != v)
        break_tow(t);  // treler sedang ditarik kenderaan lain
    if (v->m_pVehicleBeingTowed && v->m_pVehicleBeingTowed != t)
        break_tow(v->m_pVehicleBeingTowed);
    t->SetTowLink(v, true);  // ATTACH_TRAILER_TO_CAB (client lama put_trailer_on_cab)
    return t->m_pTowingVehicle == v && v->m_pVehicleBeingTowed == t;
}

void vehicle_detach_trailer(uint16_t cab)
{
    CVehicle *v = vehicle_of(cab);
    if (v && v->m_pVehicleBeingTowed)
        break_tow(v->m_pVehicleBeingTowed);  // DETACH_TRAILER_FROM_CAB
}

bool vehicle_trailer_sync(uint16_t trailer, TrailerSync &d)
{
    CVehicle *t = vehicle_of(trailer);
    if (!t)
        return false;
    d = TrailerSync();
    const CVector &pos = t->GetPosition();
    d.x = pos.x;
    d.y = pos.y;
    d.z = pos.z;
    quat_from_matrix(t->GetMatrix(), d.qw, d.qx, d.qy, d.qz);
    d.vx = t->m_vecMoveSpeed.x;
    d.vy = t->m_vecMoveSpeed.y;
    d.vz = t->m_vecMoveSpeed.z;
    d.tx = t->m_vecTurnSpeed.x;
    d.ty = t->m_vecTurnSpeed.y;
    d.tz = t->m_vecTurnSpeed.z;
    return true;
}

void vehicle_trailer_apply(uint16_t trailer, const TrailerSync &d)
{
    CVehicle *t = vehicle_of(trailer);
    if (!t || close_enough(t, d.x, d.y, d.z, 0.5f))
        return;
    CMatrix &m = t->GetMatrix();
    matrix_from_quat(d.qw, d.qx, d.qy, d.qz, m.GetRight(), m.GetForward(), m.GetUp());
    t->UpdateRwMatrix();
    // treler dekat: laju dari penyambung GTA dikekalkan (SA-MP PC), bukan laju sync
    follow(t, CVector(d.x, d.y, d.z), CVector(d.vx, d.vy, d.vz), t->GetMoveSpeed(), CVector(d.tx, d.ty, d.tz), 0.025f);
}

void vehicle_collisions(bool remote_off)
{
    CollisionsOff = remote_off;
}
}  // namespace game
}  // namespace mcsamp
