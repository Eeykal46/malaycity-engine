// C++, source/samp/game_mobile/voice_gta.cpp, semua platform mobile (source GTA 2.10: iOS, Android armeabi-v7a + arm64-v8a)
// M4 jambatan voice chat (game.h bahagian M4): suara pemain dicampur ke atas bunyi game dalam thread bunyi SDL (platform/shared/openal/
// alc_sdl.c), jadi keluar dari peranti yang sama, tanpa kelewatan tambahan. Kedudukan ped pemain lain untuk jarak + arah. Mikrofon
// telefon (platform/shared/microphone) dan kebenarannya.
#include "../core/game.h"

#include "remote_gta.h"

#include "mc_audio.h"
#include "mc_microphone.h"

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

bool microphone_present()
{
    return mc_microphone_present() != 0;
}

bool microphone_start()
{
    return mc_microphone_start() != 0;
}

int microphone_read(int16_t *samples, int most)
{
    return mc_microphone_read(samples, most);
}

void microphone_stop()
{
    mc_microphone_stop();
}

MicrophonePermission microphone_permission()
{
    switch (mc_microphone_permission())
    {
    case MC_MICROPHONE_ALLOWED:
        return MicrophonePermission::Allowed;
    case MC_MICROPHONE_DENIED:
        return MicrophonePermission::Denied;
    }
    return MicrophonePermission::NotAsked;
}

void microphone_ask()
{
    mc_microphone_ask();
}
}  // namespace game
}  // namespace mcsamp
