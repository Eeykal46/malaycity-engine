// C++, source/samp/core/sync_rate.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC). Tiada kod GTA.
// Bila paket sync pemain sendiri dihantar (200, 203, 207, 211, 212), sama di 30, 60 dan 120 FPS.
#pragma once
#include <cstdint>
#include <cstdlib>

namespace mcsamp
{
// Kadar server ialah purata. Paket cuma boleh keluar pada satu frame, jadi menunggu "41 ms sejak paket lepas" sebenarnya
// 50 ms di 60 FPS dan 66 ms di 30 FPS. Masa paket seterusnya dikira dari masa yang sepatutnya, jadi puratanya betul.
class SyncClock
{
public:
    bool due(uint32_t now) const
    {
        return !running || (int32_t)(now - next) >= 0;
    }
    // Awal (kekunci berubah) atau lewat lebih satu selang: jadual baru bermula di sini
    void sent(uint32_t now, uint32_t rate)
    {
        next = running && now - next < rate ? next + rate : now + rate;
        running = true;
    }
    void reset()
    {
        running = false;
    }

private:
    uint32_t next = 0;
    bool running = false;
};

// Paket sync boleh hilang (UDP), dan keadaan yang tak berubah cuma dihantar semula selepas 500 ms. Jadi selepas satu perubahan
// keadaan baru dihantar dua kali lagi ikut kadar biasa: orang yang berdiri lalu melepaskan butang tembak tak nampak terus
// menembak setengah saat hanya kerana satu paket hilang, dan satu tekan yang singkat tak hilang langsung.
class Repeat
{
public:
    bool wanted() const
    {
        return left > 0;
    }
    void sent(bool changed)
    {
        left = changed ? 2 : left > 0 ? left - 1 : 0;
    }
    void reset()
    {
        left = 0;
    }

private:
    int left = 0;
};

// Kekunci PC cuma tiga nilai, jadi client PC hantar setiap perubahan terus. Kayu bedik dan stereng sentuh berubah sedikit
// setiap frame: cara sama = satu paket setiap frame selagi ibu jari bergerak (60 sesaat, 120 di skrin 120 Hz). Hanya mula,
// berhenti dan belok tajam (lebih 45 darjah) dihantar terus; perubahan kecil ikut kadar biasa.
inline bool stick_jumped(uint16_t old_lr, uint16_t old_ud, uint16_t lr, uint16_t ud)
{
    const int ax = (int16_t)old_lr, ay = (int16_t)old_ud, bx = (int16_t)lr, by = (int16_t)ud;
    const int before = std::abs(ax) > std::abs(ay) ? std::abs(ax) : std::abs(ay);
    const int after = std::abs(bx) > std::abs(by) ? std::abs(bx) : std::abs(by);
    const bool was = before > 24, is = after > (was ? 16 : 40);
    if (was != is)
        return true;
    if (!is)
        return false;
    const float dot = (float)(ax * bx + ay * by);
    return dot <= 0.0f || 2.0f * dot * dot < (float)(ax * ax + ay * ay) * (float)(bx * bx + by * by);
}
}  // namespace mcsamp
