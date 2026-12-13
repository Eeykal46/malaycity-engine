// C++, mc/samp/game_mobile/remote_gta.h, semua platform mobile (source GTA 2.10)
// Antara muka dalaman jambatan game: ped pemain lain (remote_gta.cpp) untuk lukisan nametag (nametags_gta.cpp).
#pragma once

#include <cstdint>

class CPed;

namespace mcsamp
{
namespace game
{
CPed *remote_ped_of(uint16_t id);  // ped pemain lain dalam strim, NULL kalau tiada / dibuang GTA
void draw_nametags();              // pas 2D GTA (pintu mc_samp_draw_2d)
// S5b (special_gta.cpp): objek di tangan, kesan kencing, gari, jetpack ped ni dibersihkan sebelum ped dibuang
void special_remote_cleanup(uint16_t id, CPed *ped);
}  // namespace game
}  // namespace mcsamp
