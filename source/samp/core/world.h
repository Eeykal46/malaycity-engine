// C++, source/samp/core/world.h, semua platform.
// S11a: dunia + teks skrin ikut server: jam dunia (WorldTime 94, SetPlayerTime 29, TogglePlayerClock 30), cuaca
// (InitGame, SetPlayerWeather 152), skrin lebar (ToggleWidescreen 111), GameText (73). Teras sahaja: kerja GTA lewat
// game:: (game_mobile/world_gta.cpp), jam ditahan setiap frame oleh game_mobile/doors.cpp.
#pragma once

#include <cstdint>

class RakClientInterface;

namespace mcsamp
{
void register_world_rpcs(RakClientInterface *k);

// InitGame: jam server ditahan (jam HUD tersorok, macam SA-MP), cuaca terus.
void world_init_game(uint8_t hour, uint8_t weather);
// GameModeRestart (gmx): jam 12:00 ditahan, skrin lebar dimatikan (gamemode baru tetapkan semula).
void world_restart();
// Putus sambungan: skrin lebar dimatikan, jam HUD ikut GTA semula.
void world_reset();

uint8_t world_hour();
uint8_t world_minute();
bool hold_time();     // SA-MP: jam dunia tak bergerak kecuali TogglePlayerClock 1
bool clock_shown();   // jam HUD GTA: hanya bila TogglePlayerClock 1 (atau tak bersambung = GTA biasa)
}  // namespace mcsamp
