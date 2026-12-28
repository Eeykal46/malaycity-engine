// C++, mc/samp/game_mobile/voice_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// M4 jambatan voice chat (game.h bahagian M4): suara pemain dicampur ke atas bunyi game dalam thread bunyi SDL (platform/shared/openal/
// alc_sdl.c), jadi keluar dari peranti yang sama, tanpa kelewatan tambahan. Kedudukan ped pemain lain untuk jarak + arah.
#include "../core/game.h"

#include "remote_gta.h"

#include "mc_audio.h"

#include "Code/Peds/Ped.h"

namespace mcsamp
{
namespace game
{
void voice_output(SoundMixer mix)
{
    mc_audio_set_mixer(mix);
}

bool voice_player(uint16_t id, float pos[3])
{
    CPed *ped = remote_ped_of(id);
    if (!ped)
        return false;
    const CVector &v = ped->GetPosition();
    pos[0] = v.x;
    pos[1] = v.y;
    pos[2] = v.z;
    return true;
}

// Mikrofon telefon: M4b. Sekarang pemain boleh dengar sahaja.
bool microphone_present()
{
    return false;
}

bool microphone_start()
{
    return false;
}

int microphone_read(int16_t *, int)
{
    return -1;
}

void microphone_stop()
{
}
}  // namespace game
}  // namespace mcsamp
