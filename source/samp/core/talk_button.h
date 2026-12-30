// C++, source/samp/core/talk_button.h, semua platform. Header sahaja, tanpa game atau rangkaian (ujian: tools/voice_check/voice_check.cpp).
// Perangai butang TALK client Android lama (voicebutton.h): tahan = bercakap, ketik dua kali cepat = kunci (bercakap tanpa tahan),
// ketik sekali lagi = buka kunci. Kunci tamat sendiri selepas 10 minit; jari yang hilang tanpa "angkat" dilepaskan selepas 90 saat.
#pragma once

#include <cstdint>

namespace mcsamp
{
struct TalkButton
{
    static constexpr uint32_t Tap = 300;         // ketik = ditekan kurang dari ni
    static constexpr uint32_t SecondTap = 350;   // ketik kedua dalam masa ni selepas yang pertama = kunci
    static constexpr uint32_t HoldLimit = 90000;
    static constexpr uint32_t LockLimit = 600000;

    bool talking() const { return Locked || Held; }
    bool locked() const { return Locked; }
    uint32_t locked_for(uint32_t now) const { return Locked ? now - Since : 0; }

    void down(uint32_t now)
    {
        if (Locked)
        {
            release();
            return;
        }
        if (Tapped && now - TapEnd < SecondTap)
        {
            release();
            Locked = true;
        }
        else
            Held = true;
        Since = now;
        Tapped = false;
    }

    void up(uint32_t now)  // jari yang sama diangkat, di mana-mana pun atas skrin
    {
        if (!Held)
            return;
        Held = false;
        Tapped = now - Since < Tap;
        TapEnd = now;
    }

    void release()  // buka kunci dan lepaskan: menu GTA, sambungan putus, mikrofon tak dibenarkan
    {
        Held = Locked = Tapped = false;
    }

    void tick(uint32_t now)
    {
        if ((Held && now - Since > HoldLimit) || (Locked && now - Since > LockLimit))
            release();
    }

private:
    bool Held = false, Locked = false, Tapped = false;
    uint32_t Since = 0, TapEnd = 0;
};
}  // namespace mcsamp
