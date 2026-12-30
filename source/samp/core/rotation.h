// C++, source/samp/core/rotation.h, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC). Matematik tulen, tiada kod GTA.
// Putaran kapal terbang, helikopter dan bot pemain lain (jambatan: remote_vehicle_gta.cpp).
//
// SA-MP PC jalankan model penerbangan GTA untuk pemain lain, jadi pesawat dia terus berpusing antara dua paket. Kita tiada
// pad dia: tarikan 25% setiap frame ke putaran paket terakhir sahaja = pusingan tersentak ikut paket dan lewat (roll 200
// darjah sesaat: lewat 15 darjah). Di sini laju pusingan dikira dari paket berturut-turut dan disambung antara paket (lewat
// 3.6 darjah). Dipilih dengan simulasi: 30 / 50 / 100 ms sepaket, jitter, 2% paket hilang, 30 / 60 / 120 FPS.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace mcsamp
{
struct Vec
{
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
inline Vec operator+(const Vec &a, const Vec &b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}
inline Vec operator*(const Vec &a, float k)
{
    return {a.x * k, a.y * k, a.z * k};
}
inline float dot(const Vec &a, const Vec &b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline Vec cross(const Vec &a, const Vec &b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

struct Axes  // paksi badan dalam dunia (matriks GTA), ortonormal
{
    Vec right{1.0f, 0.0f, 0.0f}, forward{0.0f, 1.0f, 0.0f}, up{0.0f, 0.0f, 1.0f};
};

// Vektor pusingan dunia (radian, tangan kanan) dari a ke b. false = lebih kurang separuh pusingan, arahnya tak menentu
inline bool turn_between(const Axes &a, const Axes &b, Vec &turn)
{
    const Vec half = (cross(a.right, b.right) + cross(a.forward, b.forward) + cross(a.up, b.up)) * 0.5f;  // paksi * sin
    const float s = std::sqrt(dot(half, half));
    const float c = (dot(a.right, b.right) + dot(a.forward, b.forward) + dot(a.up, b.up) - 1.0f) * 0.5f;
    const float angle = std::atan2(s, c);
    if (angle > 3.0f)
        return false;
    turn = s > 1e-6f ? half * (angle / s) : half;
    return true;
}

inline Axes turned(const Axes &a, const Vec &turn)
{
    const float angle = std::sqrt(dot(turn, turn));
    if (angle < 1e-7f)
        return a;
    const Vec n = turn * (1.0f / angle);
    const float s = std::sin(angle), c = std::cos(angle);
    auto spin = [&](const Vec &v) { return v * c + cross(n, v) * s + n * (dot(n, v) * (1.0f - c)); };
    Axes o;
    o.forward = spin(a.forward);
    o.forward = o.forward * (1.0f / std::sqrt(std::max(dot(o.forward, o.forward), 1e-12f)));
    o.right = cross(o.forward, spin(a.up));
    o.right = o.right * (1.0f / std::sqrt(std::max(dot(o.right, o.right), 1e-12f)));
    o.up = cross(o.right, o.forward);
    return o;
}

class SpinFollow
{
public:
    // Paket baru sampai (ms)
    void packet(const Axes &at, uint32_t now)
    {
        const float wait = (float)(uint32_t)(now - arrived);
        Vec turn;
        if (!known || wait > PauseMs || !turn_between(last, at, turn) || dot(turn, turn) > JumpRadian * JumpRadian)
        {
            spin = Vec();
            interval = 0.0f;
        }
        else
        {
            const float gap = std::max(wait, 2.0f);
            if (interval == 0.0f)
                interval = gap;
            const float packets = std::max(1.0f, std::floor(gap / interval + 0.5f));  // > 1: ada yang hilang
            interval += (gap / packets - interval) * 0.1f;
            spin = spin + (turn * (1.0f / (packets * interval)) + spin * -1.0f) * 0.7f;
        }
        known = true;
        last = at;
        arrived = now;
    }

    // Laju pusingan sekarang (radian setiap ms, paksi dunia); 0 bila paket lambat
    Vec rate(uint32_t now) const
    {
        return known && (float)(uint32_t)(now - arrived) < interval * LeadPackets ? spin : Vec();
    }

    // Putaran dia sekarang, diramal dari paket terakhir
    Axes target(uint32_t now) const
    {
        return turned(last, spin * std::min((float)(uint32_t)(now - arrived), interval * LeadPackets));
    }

    void reset()
    {
        *this = SpinFollow();
    }

private:
    static constexpr float PauseMs = 400.0f;    // senyap lebih lama: laju lama tak dipakai lagi
    static constexpr float JumpRadian = 2.0f;   // terbalik dalam satu paket: diletak semula, bukan pusingan
    static constexpr float LeadPackets = 1.5f;

    Axes last;
    Vec spin;
    float interval = 0.0f;  // purata masa antara paket, ms
    uint32_t arrived = 0;
    bool known = false;
};
}  // namespace mcsamp
