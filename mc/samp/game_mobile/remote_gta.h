// C++, mc/samp/game_mobile/remote_gta.h, semua platform mobile (source GTA 2.10)
// Antara muka dalaman jambatan game: ped pemain lain (remote_gta.cpp) untuk lukisan nametag (nametags_gta.cpp).
#pragma once

#include <cstdint>

class CPed;
class CVector;

namespace mcsamp
{
namespace game
{
CPed *remote_ped_of(uint16_t id);  // ped pemain lain dalam strim, NULL kalau tiada / dibuang GTA
void draw_nametags();              // pas 2D GTA (pintu mc_samp_draw_2d)
// S5b (special_gta.cpp): objek di tangan, kesan kencing, gari, jetpack ped ni dibersihkan sebelum ped dibuang
void special_remote_cleanup(uint16_t id, CPed *ped);
// S5c: id pemain lain untuk ped ni (sasaran kunci paket 204), -1 = bukan ped pemain lain
int32_t remote_id_of(const CPed *ped);
// S5c (weapon_gta.cpp): selepas gerak ped setiap frame: task bidik + arah + tembakan visual; dibersihkan bila ped dibuang
void weapon_remote_apply(uint16_t id, CPed *ped, uint32_t now);
void weapon_remote_cleanup(uint16_t id, CPed *ped);
// S5c: dipanggil move_remote sebelum task jalan. true = pemain ni sedang bidik: ped gerak ke goal dengan animasi strafe
// senjata (task jalan dibuang), muka ikut heading sync; move_remote berhenti di situ.
bool weapon_remote_strafe(uint16_t id, CPed *ped, const CVector &goal, float heading);
}  // namespace game
}  // namespace mcsamp
