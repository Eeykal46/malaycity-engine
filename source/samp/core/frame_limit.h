// C++, source/samp/core/frame_limit.h, semua platform (tiada kod GTA)
// Had FPS (S20, fpslimit dalam sa-mp.cfg). GTA mudah alih berhenti pada 30 FPS (DoGameState); pintu ganti dengan had ni.
#pragma once

#include <cstdint>

namespace mcsamp
{
// Jadual masa frame. Setiap frame ada masa yang ditetapkan (bukan "sekurang-kurangnya X ms selepas frame lepas"), jadi tidur
// yang terlebih sikit tak terkumpul dan kadar purata tepat.
class FrameClock
{
public:
    // Mikrosaat lagi sampai frame seterusnya boleh mula, 0 = sekarang (frame dikira sudah mula). rate = frame sesaat
    int64_t wait(int64_t now_us, double rate);

private:
    int64_t due_ = 0;
};

// Sekali setiap frame, sebelum input dan CGame::Process: tidur sampai masa frame ni
void frame_limit_wait();
}  // namespace mcsamp
