// C++, platform/ios/platform/mc_ios_symbols.cpp, iOS arm64.
// Telemetry.cpp (game) panggil dua fungsi CStats lewat label asm dengan nama simbol ELF ("_ZN6CStats..."), supaya
// baitnya sama dengan asal. Di Mach-O, nama C++ dapat satu garis bawah lagi ("__ZN6CStats..."), jadi label tu tak
// jumpa definisinya masa link. Dua fungsi di sini pakai label yang sama dan terus ke fungsi CStats sebenar.
#include "Code/Core/Stats.h"

float mc_ios_stats_percent() __asm__("_ZN6CStats21GetPercentageProgressEv");
uint8 mc_ios_stats_mission_attempts(UInt8 MissionNumber) __asm__("_ZN6CStats24GetTimesMissionAttemptedEh");

float mc_ios_stats_percent()
{
    return CStats::GetPercentageProgress();
}

uint8 mc_ios_stats_mission_attempts(UInt8 MissionNumber)
{
    return CStats::GetTimesMissionAttempted(MissionNumber);
}
