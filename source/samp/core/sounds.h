// C++, source/samp/core/sounds.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// S17a: bunyi game yang server minta: RPC 16 PlayerPlaySound, RPC 112 PlayCrimeReport (radio polis). Peraturan julat ID
// = SA-MP PC. Bunyi internet (RPC 41 / 42): audio_stream.h.
#pragma once

class RakClientInterface;

#include <cstdint>

namespace mcsamp
{
void register_sounds_rpcs(RakClientInterface *k);
void sounds_process(uint32_t now);  // setiap frame bila bersambung: bunyi misi yang sedang dimuat
void sounds_reset();                // putus / gmx: semua bunyi dari server dihentikan
bool weather_sounds_muted();        // PlayerPlaySound 1: angin + bunyi bandar GTA senyap sampai PlayerPlaySound 0
}  // namespace mcsamp
