// C++, source/samp/core/sync_report.h, semua platform (tiada kod GTA).
// Mutu sync dalam log: satu baris setiap 10 saat bila ada pemain lain dalam strim. Berapa jauh orang dan kenderaan di skrin
// kita dari tempat yang paket mereka kata, berapa kali dilompatkan, berapa paket sampai dan senyap paling lama. Log telefon
// satu-satunya cara tahu apa yang pemain nampak di server sebenar.
#pragma once

#include <cstdint>

namespace mcsamp
{
// Diisi jambatan game setiap frame untuk setiap pemain lain, sebelum kedudukannya dibetulkan
struct SyncMeter
{
    float total = 0.0f, most = 0.0f;  // m
    unsigned frames = 0, jumps = 0;
    uint16_t most_id = 0xFFFF;
    uint32_t seen[1004 / 32 + 1] = {};
    bool off = false;  // game dijeda (menu, peta): fizik berhenti tapi paket terus sampai, jadi beza tu bukan mutu sync

    void add(uint16_t id, float away)
    {
        if (off)
            return;
        total += away;
        ++frames;
        if (away > most)
        {
            most = away;
            most_id = id;
        }
        if (id < 1004)
            seen[id / 32] |= 1u << (id % 32);
    }
    void jump()
    {
        jumps += !off;
    }
    unsigned players() const
    {
        unsigned n = 0;
        for (uint32_t bits : seen)
            for (; bits; bits &= bits - 1)
                ++n;
        return n;
    }
};
extern SyncMeter SyncOnFoot, SyncDriving;

void sync_report_received(uint8_t packet, uint32_t now);  // paket 200 .. 212
void sync_report_sent(uint8_t packet);
void sync_report_process(uint32_t now);  // setiap frame bila tersambung
void sync_report_reset();
}  // namespace mcsamp
