// C++, source/samp/game_mobile/touch_layout_gta.cpp, semua platform mobile.
// Butang sentuh GTA tak masuk takuk / pulau dinamik / kamera lubang (source/samp/core/touch_layout.h). Pintu #150: susun atur lalai
// GTA baru dibaca (data/TouchDefault*.cfg, telefon atau tablet ikut peranti). Kedudukan yang pemain simpan sendiri lewat
// "Adjust touch controls" (Adjustable.cfg) dibaca kemudian dan tak disentuh.
#include "mc_doors.h"
#include "mc_samp.h"

#include "../core/samp_core.h"
#include "../core/touch_layout.h"

extern "C" void mc_samp_fit_button(const char *position, float *place)
{
    if (!mc_samp_active() || !mcsamp::is_touch_button(position))
        return;
    static float Logged = -1.0f;
    const float inset = mc_samp_platform_side_inset(), shift = mcsamp::button_shift(inset);
    if (shift != Logged)
    {
        Logged = shift;
        mc_samp_log("touch buttons: the phone covers %.1f%% of the screen on each side, buttons moved in by %.1f of 640",
                    (double)(inset * 100.0f), (double)shift);
    }
    place[0] = mcsamp::moved_button(place[0], shift);
    if (mcsamp::behind_keys_opener(position))
        place[1] = mcsamp::BelowKeysOpener;
}
