// C++, source/samp/core/numbers.h, semua platform (tiada kod GTA).
// Nombor dari server sebelum sampai ke GTA (dijumpai ujian fuzz tools/fuzz_check, 22 Dis 2026).
#pragma once

#include <cmath>
#include <initializer_list>

namespace mcsamp
{
// Skrip suka "sorok" objek / pickup di tempat sangat jauh. Had ni masih jauh di luar peta, dan gelung sektor dunia GTA
// (x / 50, CPhysical::Add) tak boleh melimpah int: kedudukan seperti 1e30 buat gelung tu tak tamat = game beku.
constexpr float WorldFar = 100000.0f;

inline bool world_axis(float &v)
{
    if (!std::isfinite(v))
        return false;
    v = v > WorldFar ? WorldFar : v < -WorldFar ? -WorldFar : v;
    return true;
}

// Kedudukan dunia: false = bukan nombor (abaikan RPC); terlalu jauh dihadkan ke WorldFar.
inline bool world_position(float &x, float &y, float &z)
{
    return world_axis(x) && world_axis(y) && world_axis(z);
}
inline bool world_position(float v[3])
{
    return world_position(v[0], v[1], v[2]);
}

// Laju dalam paket sync pemain lain (unit GTA: meter setiap 20 ms). GTA tambah laju pada kedudukan setiap frame, jadi laju
// seperti 1e15 dari client yang rosak / curang buat kedudukan bukan nombor lagi dan kenderaan tu hilang. Yang terlalu laju
// dipendekkan ke had (3600 km/j, jauh di atas kereta terbang server awam ~1000 km/j). false = bukan nombor.
constexpr float SpeedMax = 20.0f;
inline bool speed_value(float &x, float &y, float &z)
{
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        return false;
    const float most = std::fmax(std::fabs(x), std::fmax(std::fabs(y), std::fabs(z)));
    if (most > SpeedMax)
    {
        x *= SpeedMax / most;
        y *= SpeedMax / most;
        z *= SpeedMax / most;
    }
    return true;
}

// Laju pusingan 209 / 210: server open.mp terima -1 .. 1 sahaja. false = bukan nombor.
inline bool turn_value(float &x, float &y, float &z)
{
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        return false;
    for (float *v : {&x, &y, &z})
        *v = *v > 1.0f ? 1.0f : *v < -1.0f ? -1.0f : *v;
    return true;
}

// Arah dalam darjah: false = bukan nombor. Pusingan penuh dibuang: GTA potong arah ped pada 25 radian (1432 darjah), jadi
// skrip yang tambah sudut tanpa henti buat dia pandang arah lain.
inline bool angle_value(float &degrees)
{
    if (!std::isfinite(degrees))
        return false;
    degrees = std::fmod(degrees, 360.0f);
    return true;
}

// SetPlayerHealth / SetPlayerArmour / SetVehicleHealth: skrip "kebal" biasa hantar nombor sangat besar atau infiniti
// (Float:0x7F800000). SA-MP PC terima terus; di sini infiniti jadi 1e30 (rosak ditolak dari 1e30 = tetap 1e30) supaya
// sync kita tetap nombor sebenar. false = NaN.
inline bool health_value(float &h)
{
    if (std::isnan(h))
        return false;
    constexpr float Max = 1.0e30f;
    h = h > Max ? Max : h < -Max ? -Max : h;
    return true;
}
}  // namespace mcsamp
