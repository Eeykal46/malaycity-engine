// C++, tools/gta_harness/clock.h, Linux x86_64. std::chrono::steady_clock palsu yang berjalan bersama jam game (CTimer) tapi dengan
// angka lain, macam telefon yang hidup lima hari: kod yang menolak masa satu jam dengan masa jam lain gagal di sini juga.
#pragma once
#include "Code/Core/Timer.h"

#include <chrono>

static int64_t BootAhead = 432000000;  // ms; bertambah semasa app di latar: jam telefon berjalan, permainan tidak

namespace std
{
namespace chrono
{
inline namespace _V2
{
steady_clock::time_point steady_clock::now() noexcept
{
    return time_point(duration((CTimer::m_snTimeInMilliseconds + BootAhead) * 1000000));
}
}  // namespace _V2
}  // namespace chrono
}  // namespace std
