/* C, platform/shared/microphone/mc_microphone_sdl.c, Android armeabi-v7a + arm64-v8a, PC. Lihat mc_microphone.h.
 * Peranti mikrofon lewat SDL2 (Android: OpenSL ES, sama dengan bunyi game). iPhone tak guna fail ni: SDL tutup sesi audio game setiap
 * kali mikrofon dibuka dan paksa fon kepala Bluetooth ke kualiti telefon (platform/ios/platform/MCMicrophone.swift). */
#include "mc_microphone.h"
#include "mc_system.h"

#include <SDL.h>

static SDL_AudioDeviceID device;
static char chosen[256];

static void SDLCALL recorded(void *user, Uint8 *stream, int length)
{
    (void)user;
    mc_microphone_samples((const short *)stream, length / (int)sizeof(short));
}

static int connected(const char *name)
{
    const int n = SDL_GetNumAudioDevices(1);
    for (int i = 0; i < n; ++i)
    {
        const char *found = SDL_GetAudioDeviceName(i, 1);
        if (found && !SDL_strcmp(found, name))
            return 1;
    }
    return 0;
}

void mc_microphone_choose(const char *name)
{
    SDL_strlcpy(chosen, name ? name : "", sizeof(chosen));
}

int mc_microphone_device_open(void)
{
    const char *name = NULL;
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = 48000;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 2048; /* 43 ms: OpenSL ES SDL cuma ada 2 penimbal, telefon perlahan perlu ruang */
    want.callback = recorded;
    if (chosen[0] && connected(chosen))
        name = chosen;
    else if (chosen[0])
        mc_log("microphone: \"%s\" is not connected, using the default one", chosen);
    device = SDL_OpenAudioDevice(name, 1, &want, &have, 0);
    if (!device)
    {
        mc_log("microphone: could not be opened: %s", SDL_GetError());
        return 0;
    }
    SDL_PauseAudioDevice(device, 0);
    mc_log("microphone: open, %s, %s, %d Hz, %d samples at a time", SDL_GetCurrentAudioDriver(), name ? name : "default device", have.freq,
           have.samples);
    return 1;
}

void mc_microphone_device_close(void)
{
    if (device)
        SDL_CloseAudioDevice(device);
    device = 0;
}
