/* C, platform/shared/microphone/mc_microphone_sdl.c, Android armeabi-v7a + arm64-v8a, PC. Lihat mc_microphone.h.
 * Peranti mikrofon lewat SDL2 (Android: OpenSL ES, sama dengan bunyi game). iPhone tak guna fail ni: SDL tutup sesi audio game setiap
 * kali mikrofon dibuka dan paksa fon kepala Bluetooth ke kualiti telefon (platform/ios/platform/MCMicrophone.swift). */
#include "mc_microphone.h"
#include "mc_system.h"

#include <SDL.h>

static SDL_AudioDeviceID device;

static void SDLCALL recorded(void *user, Uint8 *stream, int length)
{
    (void)user;
    mc_microphone_samples((const short *)stream, length / (int)sizeof(short));
}

int mc_microphone_device_open(void)
{
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = 48000;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 2048; /* 43 ms: OpenSL ES SDL cuma ada 2 penimbal, telefon perlahan perlu ruang */
    want.callback = recorded;
    device = SDL_OpenAudioDevice(NULL, 1, &want, &have, 0);
    if (!device)
    {
        mc_log("microphone: could not be opened: %s", SDL_GetError());
        return 0;
    }
    SDL_PauseAudioDevice(device, 0);
    mc_log("microphone: open, %s, %d Hz, %d samples at a time", SDL_GetCurrentAudioDriver(), have.freq, have.samples);
    return 1;
}

void mc_microphone_device_close(void)
{
    if (device)
        SDL_CloseAudioDevice(device);
    device = 0;
}
