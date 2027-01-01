// C++, source/samp/game_mobile/remote_jetpack_gta.cpp, semua platform (source GTA 2.10: iOS, Android, PC)
// Jetpack pemain lain (1 Jan 2027, "jetpack pun sama check balik sync bagi nampak semua"). Task jetpack GTA yang dipegang orang lain tiada
// kawalan langsung (CTaskSimpleJetPack::ProcessControlAI kosong), jadi muncungnya tak pernah menyembur, tak pernah condong, bunyinya sama
// sahaja, dan badannya tak berpusing. Di sini kawalannya = CTaskSimpleJetPack::ProcessControlInput dengan kayu bedik dia; naik, turun dan
// terapung di tempat dari paket (client kita) atau dari kekunci pad PC (pecut = naik, lompat = turun). Ayunan kaki dan bunyi dikira task tu
// sendiri dari tolakan yang sama; lukisannya lewat pintu CPedIntelligence::GetTaskJetPack.
#include "../core/game.h"
#include "../core/network.h"
#include "private_member.h"
#include "remote_gta.h"

#include "Code/Core/Timer.h"
#include "Code/Peds/Ped.h"
#include "Code/Peds/PedIntelligence.h"
#include "Code/Task/TaskJumpFall.h"
#include "Code/Task/TaskTypes.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
using mcsamp::OnFoot;

constexpr uint16_t KeySprint = 8, KeyJump = 32;
constexpr float NozzleMost = 75.0f * 3.14159265f / 180.0f;  // THRUST_MAX_ANGLE
constexpr float NozzleKeeps = 0.9f;                         // JETPACK_ANGLE_RATE
constexpr int StickSide = 64;                               // kayu lebih jauh ke hadapan / belakang: tiada tolakan ke sisi

struct ThrustOf
{
    typedef int8 CTaskSimpleJetPack::*type;
    friend type member_of(ThrustOf);
};
template struct Grant<ThrustOf, &CTaskSimpleJetPack::m_nThrustFwd>;
struct HoverOf
{
    typedef int8 CTaskSimpleJetPack::*type;
    friend type member_of(HoverOf);
};
template struct Grant<HoverOf, &CTaskSimpleJetPack::m_nThrustStop>;
struct StrafeOf
{
    typedef float CTaskSimpleJetPack::*type;
    friend type member_of(StrafeOf);
};
template struct Grant<StrafeOf, &CTaskSimpleJetPack::m_fThrustStrafe>;
struct NozzleOf
{
    typedef float CTaskSimpleJetPack::*type;
    friend type member_of(NozzleOf);
};
template struct Grant<NozzleOf, &CTaskSimpleJetPack::m_fThrustAngle>;

CTaskSimpleJetPack *jetpack_of(CPed *ped)
{
    return (CTaskSimpleJetPack *)ped->GetPedIntelligence()->FindTaskActiveByType(CTaskTypes::TASK_SIMPLE_JETPACK);
}
}  // namespace

namespace mcsamp
{
namespace game
{
int jetpack_state(CPed *ped)
{
    const CTaskSimpleJetPack *jet = jetpack_of(ped);
    return jet ? jet->*member_of(ThrustOf()) + 1 + (jet->*member_of(HoverOf()) ? 3 : 0) : -1;
}

void remote_jetpack(CPed *ped, const OnFoot &d, bool walks)
{
    CTaskSimpleJetPack *jet = jetpack_of(ped);
    if (!jet)
        return;
    const HisAnimation his = his_animation(d);
    const bool up = d.keys & KeySprint, down = d.keys & KeyJump;
    const int state = his.jetpack >= 0 ? his.jetpack : up && down ? 3 : down ? 0 : up ? 2 : 1;
    const int8 thrust = (int8)(state % 3 - 1);
    const int lr = (int16_t)d.lr, ud = (int16_t)d.ud;
    const float step = CTimer::GetTimeStep();
    float &nozzle = jet->*member_of(NozzleOf()), &strafe = jet->*member_of(StrafeOf());
    jet->*member_of(ThrustOf()) = thrust;
    jet->*member_of(HoverOf()) = state / 3;
    if (!walks)
    {
        const float keeps = std::pow(NozzleKeeps, step);
        nozzle = keeps * nozzle + (1.0f - keeps) * (float)ud / 128.0f * NozzleMost;
    }
    else if (lr || ud)
        nozzle = -0.75f * NozzleMost * std::hypot((float)lr, (float)ud) / 60.0f * 0.46875f;
    if (state / 3)
        strafe = 0.0f;
    const int side = (thrust || !walks) && std::abs(ud) <= StickSide ? lr : 0;
    if (side)
        strafe = std::min(std::max(strafe + (side < 0 ? -0.1f : 0.1f) * step, -1.0f), 1.0f);
    else
        strafe = strafe > 0.0f ? std::max(strafe - 0.05f * step, 0.0f) : std::min(strafe + 0.05f * step, 0.0f);
}
}  // namespace game
}  // namespace mcsamp
