// C++, source/samp/core/world_bounds.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC; tiada kod GTA)
// S15c SetPlayerWorldBounds (RPC 17: 4 float maks x, min x, maks y, min y). Pemain (berjalan kaki atau memandu) yang
// keluar sempadan ditolak balik ke dalam + mesej SA-MP, kecuali dalam bangunan (interior bukan 0). InitGame = tiada
// sempadan (+-20000).
#pragma once

class RakClientInterface;

namespace mcsamp
{
struct WorldBounds
{
    float max_x = 20000.0f, min_x = -20000.0f, max_y = 20000.0f, min_y = -20000.0f;
};

void register_world_bounds_rpcs(RakClientInterface *k);
void world_bounds_reset();    // InitGame, putus, gmx
void world_bounds_process();  // setiap frame

// Peraturan SA-MP PC: false = di dalam sempadan. Di luar: laju pada paksi tu jadi 0.2 ke arah dalam dan laju ke atas 0.1,
// kalau badan bergerak pada paksi tu.
bool world_bounds_push(const WorldBounds &b, const float pos[3], float speed[3]);
}  // namespace mcsamp
