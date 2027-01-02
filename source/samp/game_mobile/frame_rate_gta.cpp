// C++, source/samp/game_mobile/frame_rate_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// Pembetulan 60 FPS (audit S0-S14, 22 Dis 2026). GTA mudah alih asal jalan 30 FPS; iOS kita 60 FPS. Beberapa bahagian fizik
// tambah / darab nilai setiap frame tanpa masa frame, jadi pada 60 FPS kesannya dua kali: kereta cepat perlahan bila lepas
// minyak, pusingan kenderaan cepat mati, burnout berpusing terlalu laju, dan pemain tak boleh berjalan masa membidik (arahan
// gerak direset setiap frame sebab belum sampai 0.1). Client Android lama betulkan yang sama dengan tampalan memori (cara
// JPatch, RusJJ, lesen MIT); di sini satu baris pintu di setiap tempat (source/doors/README.md). SA-MP OFF: GTA asal.
// Had FPS sendiri (S20): mc_samp_frame_wait ganti had 30 / 20 FPS GTA dengan fpslimit (source/samp/core/frame_limit.cpp).
#include "mc_doors.h"
#include "mc_samp.h"
#include "private_member.h"

#include "../core/frame_limit.h"

#include "Code/Core/ModelIds.h"
#include "Code/Core/Timer.h"
#include "Code/Effects/fxManager.h"
#include "Code/Effects/fxSystem.h"
#include "Code/Peds/PlayerPed.h"
#include "Code/Vehicles/Vehicle.h"

#include <cmath>
#include <cstdint>

namespace
{
constexpr float Step30 = 50.0f / 30.0f;  // CTimer::GetTimeStep pada 30 FPS

// senarai FX hidup ialah medan peribadi FxManager_c (private_member.h)
struct FxSystems
{
    typedef List_c FxManager_c::*type;
    friend type member_of(FxSystems);
};
template struct Grant<FxSystems, &FxManager_c::m_fxSystemList>;
}  // namespace

extern "C" void mc_samp_frame_wait(int *max_fps)
{
    if (!mc_samp_active())
        return;
    mcsamp::frame_limit_wait();
    *max_fps = 1000;  // semakan GTA selepas ni (1 / maxFPS sejak CTimer::Update) tak menahan lagi
}

extern "C" float mc_samp_fps(void)
{
    if (!mc_samp_active())
        return 1.0f;
    const float step = CTimer::GetTimeStep();
    if (!std::isfinite(step) || step <= 0.0f)
        return 1.0f;
    return step / Step30;
}

extern "C" int mc_samp_extra_frame(void)
{
    if (!mc_samp_active())
        return 0;
    const auto step = [](uint32 ms) { return (uint64_t)ms * 30 / 1000; };
    return step(CTimer::GetTimeInMilliseconds()) == step(CTimer::GetPreviousTimeInMilliseconds());
}

extern "C" int mc_samp_extra_frame60(void)
{
    // jam GTA membuang pecahan: satu frame 60 FPS = 16 ms, jadi setiap frame memulakan 16 ms yang baru
    return mc_samp_active() && CTimer::GetTimeInMilliseconds() / 16 == CTimer::GetPreviousTimeInMilliseconds() / 16;
}

extern "C" float mc_samp_fps60(void)
{
    return std::fmin(1.0f, 2.0f * mc_samp_fps());
}

// Pemeriksaan setiap 32 frame; terbalik penuh = 4 kali, separuh = 7 kali. Pada 60 FPS: 1.5 s dan 3 s selepas pemeriksaan pertama.
extern "C" int mc_samp_upside_down_long(float up)
{
    if (!mc_samp_active())
        return 1;
    const CVehicle *car = FindPlayerVehicle(-1, false);
    if (car && car->pDriver && car->pDriver != FindPlayerPed(-1))
        return 0;  // kita penumpang: telefon pemandu yang memutuskan bila kereta tu terbakar
    static uint32 Since, Last;
    const uint32 now = CTimer::GetTimeInMilliseconds();
    if (now - Last > 1500)  // pemeriksaan lepas bukan sebahagian daripada yang ni (30 FPS: 1.1 s antara dua pemeriksaan)
        Since = now;
    Last = now;
    return now - Since >= (up < -0.5f ? 1500u : 3000u);
}

// GTA naikkan laju rotor 0.001 setiap frame dan helikopter terbang selepas 150 frame: 5 s pada 30 FPS, 2.5 pada 60, 1.25 pada 120.
// Dikekalkan masa pada 60 FPS (SA-MP PC lalai 50 FPS = 3 s), bukan 5 s GTA 30 FPS.
extern "C" float mc_samp_rotor_step(int model)
{
    if (!mc_samp_active())
        return 0.0f;
    const float each_frame = model == MODEL_RCGOBLIN || model == MODEL_RCRAIDER ? 0.003f : 0.001f;
    return each_frame * (2.0f * mc_samp_fps() - 1.0f);
}

// GTA: pow(pow(turn, step) / (1 + speed * w * w), step), jadi redaman setiap saat ikut panjang frame. Kuasa yang dalam ditetapkan pada
// frame 30 FPS. Paksi tanpa speed guna resistance sekali sahaja setiap frame: dah betul.
extern "C" void mc_samp_turn_resistance(float *resistance, const float *turn, const float *speed)
{
    if (!mc_samp_active())
        return;
    for (int i = 0; i < 3; ++i)
        if (speed[i] > 0.0f)
            resistance[i] = std::pow(turn[i], Step30);
}

extern "C" float mc_samp_water_step(float time_step)
{
    return mc_samp_active() && time_step > 0.0f && time_step < Step30 ? Step30 - time_step : 0.0f;
}

extern "C" int mc_samp_fx_alive(void *fx_system)
{
    if (!fx_system || !mc_samp_active())
        return 1;
    List_c &list = g_fxMan.*member_of(FxSystems());
    for (ListItem_c *i = list.GetHead(); i; i = list.GetNext(i))
        if ((void *)(FxSystem_c *)i == fx_system)
            return 1;
    return 0;
}
