// C++, source/samp/game_mobile/number_guard_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a +
// arm64-v8a)
// Kenderaan atau ped yang kedudukan, laju atau arahnya bukan nombor lagi (log telefon 24 Dis 2026: NRG-500 pemain lain "nan m
// away"). GTA tak pernah pulihkan sendiri: setiap kiraan dengan nombor rosak jadi rosak juga, benda tu hilang dari skrin, dan
// banding jarak dengannya sentiasa palsu (butang penumpang pilih dia sebagai yang terdekat). Keadaan elok disimpan setiap frame;
// yang rosak kembali ke situ dengan laju 0, dan kedua-dua keadaan ditulis dalam log supaya puncanya boleh dicari.
#include "remote_gta.h"

#include "mc_samp.h"

#include "Code/Core/Physical.h"
#include "Code/Core/Pools.h"
#include "Code/Core/Timer.h"
#include "Code/Peds/copped.h"
#include "Code/Vehicles/Heli.h"    // kolam kenderaan: slot = CHeli pada 32-bit, CPlane pada 64-bit (Pools.h)
#include "Code/Vehicles/Planes.h"

#include <cmath>
#include <vector>

namespace
{
constexpr float FarAway = 1000000.0f;  // m: kedudukan yang hanya nombor rosak boleh capai

struct State
{
    const CPhysical *owner = NULL;
    CVector at, speed, turn, right, forward, up;
};
std::vector<State> Vehicles, Peds;  // satu setiap slot kolam GTA
unsigned Repairs;

bool number(const CVector &v)
{
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

State state_of(CPhysical *e)
{
    State s;
    s.owner = e;
    s.at = e->GetPosition();
    s.speed = e->m_vecMoveSpeed;
    s.turn = e->m_vecTurnSpeed;
    const CMatrix &m = e->GetMatrix();
    s.right = m.GetRight();
    s.forward = m.GetForward();
    s.up = m.GetUp();
    return s;
}

bool sound(const State &s)
{
    return number(s.at) && number(s.speed) && number(s.turn) && number(s.right) && number(s.forward) && number(s.up) &&
           std::fabs(s.at.x) < FarAway && std::fabs(s.at.y) < FarAway && std::fabs(s.at.z) < FarAway;
}

void write(const char *when, const State &s)
{
    mc_samp_log("    %s: place (%.2f, %.2f, %.2f), speed (%.3f, %.3f, %.3f), turn (%.3f, %.3f, %.3f), right (%.2f, %.2f, %.2f), "
                "forward (%.2f, %.2f, %.2f), up (%.2f, %.2f, %.2f)",
                when, s.at.x, s.at.y, s.at.z, s.speed.x, s.speed.y, s.speed.z, s.turn.x, s.turn.y, s.turn.z, s.right.x, s.right.y,
                s.right.z, s.forward.x, s.forward.y, s.forward.z, s.up.x, s.up.y, s.up.z);
}

// false = belum pernah elok (baru dicipta): tiada tempat untuk dikembalikan
bool put_back(CPhysical *e, const State &good)
{
    if (good.owner != e)
        return false;
    CMatrix &m = e->GetMatrix();
    m.GetRight() = good.right;
    m.GetForward() = good.forward;
    m.GetUp() = good.up;
    e->Teleport(good.at, false);  // laju 0, suspensi direset, sektor dunia dibina semula
    e->SetMoveSpeed(0.0f, 0.0f, 0.0f);
    e->SetTurnSpeed(0.0f, 0.0f, 0.0f);
    e->UpdateRwMatrix();
    return true;
}

bool log_now()
{
    return ++Repairs <= 10 || Repairs % 100 == 0;
}

void check_vehicle(CVehicle *v, State &good)
{
    if (v->GetBaseVehicleType() == VEHICLE_TYPE_TRAIN)
        return;  // kedudukan dikira dari landasan setiap frame
    const State now = state_of(v);
    CRideAnimData *ride = v->GetRideAnimData();
    if (ride && !std::isfinite(ride->m_fLeanAngle + ride->m_fDesiredLeanAngle + ride->m_fLeanFwd + ride->m_fBarSteerAngle))
        ride->m_fLeanAngle = ride->m_fDesiredLeanAngle = ride->m_fLeanFwd = ride->m_fBarSteerAngle = 0.0f;
    if (sound(now))
    {
        good = now;
        return;
    }
    const bool log = log_now();
    if (log)
    {
        mc_samp_log("vehicle %u (model %d) is broken: not numbers any more (status %d, driver %d, time step %.3f)",
                    (unsigned)mcsamp::game::vehicle_id_of(v), (int)v->GetModelIndex(), (int)v->GetStatus(),
                    v->pDriver ? (int)mcsamp::game::remote_id_of(v->pDriver) : -2, CTimer::GetTimeStep());
        write("now", now);
        if (good.owner == v)
            write("before", good);
    }
    const bool back = put_back(v, good);
    if (log)
        mc_samp_log("    %s", back ? "put back where it was" : "nothing to go back to");
}

void check_ped(CPed *p, State &good)
{
    if (p->m_nPedFlags.bInVehicle)
        return;  // ikut kenderaannya
    if (!std::isfinite(p->m_fCurrentHeading) || !std::isfinite(p->m_fDesiredHeading))
        p->m_fCurrentHeading = p->m_fDesiredHeading = 0.0f;
    const State now = state_of(p);
    if (sound(now))
    {
        good = now;
        return;
    }
    const bool log = log_now();
    if (log)
    {
        mc_samp_log("%s %d is broken: not numbers any more (state %d, time step %.3f)", p->IsPlayer() ? "our player" : "player",
                    (int)mcsamp::game::remote_id_of(p), (int)p->GetPedState(), CTimer::GetTimeStep());
        write("now", now);
        if (good.owner == p)
            write("before", good);
    }
    const bool back = put_back(p, good);
    if (log)
        mc_samp_log("    %s", back ? "put back where he was" : "nothing to go back to");
}
}  // namespace

namespace mcsamp
{
namespace game
{
void number_guard()
{
    Vehicles.resize((size_t)CPools::GetVehiclePool().GetSize());
    for (size_t i = 0; i < Vehicles.size(); ++i)
        if (CVehicle *v = CPools::GetVehiclePool().GetSlot((int32)i))
            check_vehicle(v, Vehicles[i]);
    Peds.resize((size_t)CPools::GetPedPool().GetSize());
    for (size_t i = 0; i < Peds.size(); ++i)
        if (CPed *p = CPools::GetPedPool().GetSlot((int32)i))
            check_ped(p, Peds[i]);
}
}  // namespace game
}  // namespace mcsamp
