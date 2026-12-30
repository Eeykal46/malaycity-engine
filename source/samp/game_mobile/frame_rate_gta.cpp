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

#include "Code/Core/Timer.h"
#include "Code/Effects/fxManager.h"
#include "Code/Effects/fxSystem.h"

#include <cmath>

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
