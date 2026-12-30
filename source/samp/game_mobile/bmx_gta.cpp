// C++, source/samp/game_mobile/bmx_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Lompat BMX, Bike dan Mountain Bike (bunny hop), macam SA-MP PC. PC: butang L1 ditahan = penunggang tunduk, dilepas =
// melompat (CBmx::ProcessBunnyHop dengan pad), jadi KEY_ACTION dalam sync 200 cukup. GTA mudah alih: ketik dua kali butang
// kayuh, tiada kekunci. Di sini: lompatan kita dihantar sebagai KEY_ACTION, dan pemain lain yang tekan KEY_ACTION tunduk +
// melompat dengan animasi GTA yang sama (tinggi lompatan datang dari laju sync dia).
#include "../core/game.h"
#include "remote_gta.h"

#include "Code/Animation/AnimBlendAssociation.h"
#include "Code/Animation/AnimManager.h"
#include "Code/Animation/AnimManagerData.h"
#include "Code/Animation/RpAnimBlend.h"
#include "Code/Core/Timer.h"
#include "Code/Peds/Ped.h"
#include "Code/Vehicles/Bmx.h"

#include <algorithm>

namespace
{
constexpr uint16_t KeyAction = 1;
constexpr uint32 PressMs = 120;  // beberapa paket; animasi PC dari "dilepas" sampai melompat lebih kurang sama dengan kita
// CBmx::ProcessBunnyHop
constexpr float MaxJumpControl = 25.0f, CrouchTime = 0.2f, JumpSpeed = 1.5f;

CAnimBlendAssociation *hop_of(CPed *ped)
{
    return RpAnimBlendClumpGetAssociation((RpClump *)ped->m_pRwObject, ANIM_BIKE_BUNNYHOP);
}
}  // namespace

namespace mcsamp
{
namespace game
{
uint16_t bmx_local_keys(CVehicle *v)
{
    static bool Hopping;
    static uint32 PressUntil;
    CPed *me = v->pDriver;
    CAnimBlendAssociation *hop =
        v->GetVehicleType() == VEHICLE_TYPE_BMX && me && me->m_pRwObject ? hop_of(me) : NULL;
    const bool hopping = hop && hop->GetBlendDelta() >= 0.0f;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    if (hopping && !Hopping)
        PressUntil = now + PressMs;
    Hopping = hopping;
    // joypad: butang ditahan = animasi berhenti pada tunduk
    return hopping && (now < PressUntil || !hop->IsFlagSet(ABA_FLAG_ISPLAYING)) ? KeyAction : 0;
}

void bmx_remote_frame(CVehicle *v, CPed *ped, uint16_t keys)
{
    if (!ped->m_pRwObject)
        return;
    CBmx *bike = (CBmx *)v;
    const bool held = (keys & KeyAction) != 0;
    CAnimBlendAssociation *hop = hop_of(ped);
    if (held && bike->m_fControlJump == 0.0f)
    {
        hop = CAnimManager::BlendAnimation((RpClump *)ped->m_pRwObject, bike->RideAnimData.m_animGroup, ANIM_BIKE_BUNNYHOP, 8.0f);
        if (!hop)
            return;
        hop->SetCurrentTime(0.0f);
        hop->ClearFlag(ABA_FLAG_ISPLAYING);
        bike->m_fControlJump = CTimer::GetTimeStep();
    }
    else if (!hop)
    {
        if (!held)
            bike->m_fControlJump = 0.0f;  // sudah mendarat, sedia untuk lompatan baru
    }
    else if (!hop->IsFlagSet(ABA_FLAG_ISPLAYING))
    {
        bike->m_fControlJump = std::min(bike->m_fControlJump + CTimer::GetTimeStep(), MaxJumpControl);
        if (held)
            hop->SetCurrentTime(bike->m_fControlJump * CrouchTime / MaxJumpControl);
        else
        {
            const float done = std::min(hop->GetCurrentTime() / CrouchTime, 1.0f);
            hop->SetCurrentTime(CrouchTime + (1.0f - done) * (hop->GetTotalTime() - CrouchTime));
            hop->SetSpeed(JumpSpeed);
            hop->SetFlag(ABA_FLAG_ISPLAYING);
            hop->SetFlag(ABA_FLAG_ISFINISHAUTOREMOVE);
        }
    }
}
}  // namespace game
}  // namespace mcsamp
