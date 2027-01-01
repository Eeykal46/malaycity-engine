// C++, source/samp/game_mobile/bmx_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Lompat BMX, Bike dan Mountain Bike (bunny hop), macam SA-MP PC. PC: butang L1 ditahan = penunggang tunduk, dilepas =
// melompat (CBmx::ProcessBunnyHop dengan pad), jadi KEY_ACTION dalam sync 200 cukup. GTA mudah alih: ketik dua kali butang
// kayuh, tiada kekunci. Di sini: lompatan kita dihantar sebagai KEY_ACTION, dan pemain lain yang tekan KEY_ACTION tunduk +
// melompat dengan animasi GTA yang sama (tinggi lompatan datang dari laju sync dia).
// Kayuh laju (berdiri atas pedal, basikal bergoyang): GTA mengiranya dari pad pemain sendiri sahaja, jadi pemain lain dulu nampak
// sentiasa mengayuh perlahan.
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
#include <cmath>

namespace
{
constexpr uint16_t KeyAction = 1, KeyAccelerate = 8;
constexpr uint32 TapMs = 400;       // ketukan W di PC: paling lama antara dua
constexpr float Sprinting = 5.0f;   // CBmx::m_fControlPedaling lebih dari ni = kayuh laju
constexpr uint32 PressMs = 120;  // beberapa paket; animasi PC dari "dilepas" sampai melompat lebih kurang sama dengan kita
// CBmx::ProcessBunnyHop
constexpr float MaxJumpControl = 25.0f, CrouchTime = 0.2f, JumpSpeed = 1.5f;

// CBmx::ProcessAI: pecutan tambahan setiap 20 ms
float sprint_push(const CVehicle *v)
{
    const float speed = DotProduct(v->m_vecMoveSpeed, v->GetMatrix().GetForward());
    return std::min(std::max(2.4f - 1.5f * speed / v->pHandling->Transmission.m_fMaxFlatVelocity, 0.0f), 2.0f) * 0.25f * 0.008f;
}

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

// CBmx::ProcessAI menolak basikal ke depan dengan kuat semasa kayuh laju, jadi pecutan dia menunjukkan dia mengayuh laju atau tidak
void bmx_remote_measure(const CVehicle *v, BikeSprint &s, float his, float ours, float frames)
{
    s.his += his;
    s.ours += ours;
    s.push += sprint_push(v) * frames;
    s.frames += frames;
    if (s.frames < 12.5f)
        return;
    if (((const CBmx *)v)->m_fControlPedaling > Sprinting && s.push > 0.005f && s.ours - s.his > 0.5f * s.push)
        s.no_sprint = true;
    s.his = s.ours = s.push = s.frames = 0.0f;
}

void sprint(CBmx *bike, uint16_t keys, BikeSprint &s)
{
    const uint32 now = CTimer::GetTimeInMilliseconds();
    const bool gas = (keys & KeyAccelerate) != 0;
    if (gas && !s.held)
    {
        s.taps = now - s.tap_ms < TapMs ? (uint8_t)std::min(s.taps + 1, 10) : 1;
        s.tap_ms = now;
    }
    else if (!gas && now - s.tap_ms > TapMs)
        s = BikeSprint();
    s.held = gas;
    const bool taps = s.taps >= 3 && now - s.tap_ms < TapMs, straight = std::fabs(bike->GetSteerAngle()) < 0.0001f;
    bike->m_fControlPedaling = taps || (gas && straight && !s.no_sprint) ? Sprinting + 0.0001f : 0.0f;
}

void bmx_remote_frame(CVehicle *v, CPed *ped, uint16_t keys, BikeSprint &s)
{
    if (!ped->m_pRwObject)
        return;
    CBmx *bike = (CBmx *)v;
    sprint(bike, keys, s);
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
