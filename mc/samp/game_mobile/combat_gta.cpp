// mc/samp/game_mobile/combat_gta.cpp - jambatan S9 senjata + mati ke GTA mobile (dipanggil ikut nama, tiada hook).
// S9a: RPC 79 = skrip ADD_EXPLOSION_VARIABLE_SHAKE (client lama create_explosion_with_radius): CExplosion::AddExplosion
// tanpa pemilik, bunyi hidup, goncang kamera dari teras (nilai R5).
#include "../core/game.h"
#include "mc_samp.h"

#include "Code/Weapons/explosion.h"

namespace mcsamp
{
namespace game
{
void explosion(float x, float y, float z, uint32_t type, float camera_shake)
{
    CExplosion::AddExplosion(NULL, NULL, (eExplosionType)type, CVector(x, y, z), 0, true, camera_shake, false);
}
}  // namespace game
}  // namespace mcsamp
