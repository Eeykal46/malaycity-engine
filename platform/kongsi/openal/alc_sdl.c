/* C, platform/kongsi/openal/alc_sdl.c. Backend keluaran OpenAL Soft 1.15.1 game atas bunyi SDL2 (iOS sekarang, PC
 * kemudian). BUKAN dicompile sendiri: dimasukkan di hujung unity build openal_sdl.c, sebab ALc.c (patch War Drum)
 * isytihar alc_opensl_pause_player sebagai static.
 *
 * Ganti backend OpenSL Android (Alc/backends/opensl.c) dengan perangai yang SAMA:
 *  - reset: 44100 Hz, stereo, 16-bit bertanda, 2 penimbal, saiz kemas kini dengan formula opensl_reset_playback. Game
 *    minta ALC_FREQUENCY 22050 (AEAudioHardwarePC.cpp); backend Android pun paksa 44100. SDL tukar sendiri ke kadar
 *    perkakasan (iPhone biasanya 48000 Hz).
 *  - PauseOpenSLES (game jeda/sambung bila app ke latar belakang/depan: osw.cpp OSET_Pause/OSET_Resume) masuk ke
 *    alc_opensl_pause_player: jeda/sambung peranti SDL.
 * Slot "core" (HAVE_COREAUDIO, config.h) senarai backend ALc.c dipinjam: alc_ca_init, alc_ca_deinit, alc_ca_probe. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alMain.h"
#include "alu.h"
#include "mc_bunyi.h"

#include <SDL.h>

typedef struct
{
    SDL_AudioDeviceID id;
    ALuint frameSize;
} sdl_data;

static const ALCchar sdl_device[] = "SDL";

/* untuk mc_bunyi_status (baris status log platform) */
static SDL_atomic_t sdl_campur;          /* panggilan campur sejak status lepas */
static SDL_atomic_t sdl_puncak;          /* sampel paling kuat sejak status lepas, 0..32768 */
static SDL_atomic_t sdl_dijeda;          /* game jeda (PauseOpenSLES 1) */
static SDL_atomic_t sdl_campur_pertama;
static volatile SDL_AudioDeviceID sdl_id_aktif;

static void bunyi_log(const char *fmt, ...) PRINTF_STYLE(1, 2);
static void bunyi_log(const char *fmt, ...)
{
    char baris[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(baris, sizeof(baris), fmt, ap);
    va_end(ap);
    mc_bunyi_log(baris);
}

void mc_bunyi_android_log(int prio, const char *tag, const char *fmt, ...)
{
    char baris[512];
    size_t n;
    va_list ap;
    (void)prio;
    (void)tag;
    va_start(ap, fmt);
    vsnprintf(baris, sizeof(baris), fmt, ap);
    va_end(ap);
    n = strlen(baris);
    while(n > 0 && (baris[n-1] == '\n' || baris[n-1] == '\r'))
        baris[--n] = 0;
    mc_bunyi_log(baris);
}


/* Thread bunyi SDL: OpenAL campur terus ke penimbal SDL (macam opensl_callback Android campur ke penimbal OpenSL) */
static void SDLCALL sdl_callback(void *userdata, Uint8 *stream, int len)
{
    ALCdevice *device = userdata;
    sdl_data *data = device->ExtraData;
    const Sint16 *sampel = (const Sint16*)stream;
    int i, n = len / (int)sizeof(Sint16), puncak = 0;

    aluMixData(device, stream, len / data->frameSize);

    for(i = 0;i < n;i++)
    {
        int v = sampel[i] < 0 ? -(int)sampel[i] : sampel[i];
        if(v > puncak)
            puncak = v;
    }
    if(puncak > SDL_AtomicGet(&sdl_puncak))
        SDL_AtomicSet(&sdl_puncak, puncak);
    SDL_AtomicIncRef(&sdl_campur);
    if(SDL_AtomicCAS(&sdl_campur_pertama, 0, 1))
        bunyi_log("bunyi: campur pertama (thread bunyi SDL jalan), %d bait", len);
}


static ALCenum sdl_open_playback(ALCdevice *device, const ALCchar *deviceName)
{
    sdl_data *data;

    if(!deviceName)
        deviceName = sdl_device;
    else if(strcmp(deviceName, sdl_device) != 0)
        return ALC_INVALID_VALUE;

    if(!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
    {
        ERR("SDL_InitSubSystem(SDL_INIT_AUDIO): %s\n", SDL_GetError());
        bunyi_log("bunyi: SDL audio gagal dimulakan: %s", SDL_GetError());
        return ALC_INVALID_VALUE;
    }

    data = calloc(1, sizeof(*data));
    if(!data)
        return ALC_OUT_OF_MEMORY;

    device->DeviceName = strdup(deviceName);
    device->ExtraData = data;
    bunyi_log("bunyi: peranti OpenAL dibuka (OpenAL Soft %s game, backend SDL, pemandu %s)", ALSOFT_VERSION,
              SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
    return ALC_NO_ERROR;
}

static void sdl_close_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;

    if(data->id)
    {
        if(sdl_id_aktif == data->id)
            sdl_id_aktif = 0;
        SDL_CloseAudioDevice(data->id);
    }
    data->id = 0;
    free(data);
    device->ExtraData = NULL;
    bunyi_log("bunyi: peranti OpenAL ditutup");
}

static ALCboolean sdl_reset_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;
    SDL_AudioSpec want, have;
    ALuint asalFreq = device->Frequency;

    /* opensl_reset_playback (Android), sama tepat */
    device->UpdateSize = (ALuint64)device->UpdateSize * 44100 / device->Frequency;
    device->UpdateSize = device->UpdateSize * device->NumUpdates / 2;
    device->NumUpdates = 2;
    device->Frequency = 44100;
    device->FmtChans = DevFmtStereo;
    device->FmtType = DevFmtShort;
    SetDefaultWFXChannelOrder(device);

    if(data->id)
    {
        if(sdl_id_aktif == data->id)
            sdl_id_aktif = 0;
        SDL_CloseAudioDevice(data->id);
        data->id = 0;
    }

    SDL_zero(want);
    want.freq = device->Frequency;
    want.format = AUDIO_S16SYS;
    want.channels = ChannelsFromDevFmt(device->FmtChans);
    want.samples = device->UpdateSize;
    want.callback = sdl_callback;
    want.userdata = device;
    /* tiada perubahan dibenarkan: SDL tukar kadar/saluran sendiri, OpenAL kekal 44100 Hz stereo macam Android */
    data->id = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if(!data->id)
    {
        ERR("SDL_OpenAudioDevice: %s\n", SDL_GetError());
        bunyi_log("bunyi: SDL_OpenAudioDevice gagal: %s", SDL_GetError());
        return ALC_FALSE;
    }
    data->frameSize = FrameSizeFromDevFmt(device->FmtChans, device->FmtType);
    sdl_id_aktif = data->id;

    bunyi_log("bunyi: format OpenAL %u Hz (game minta %u), %s %s, %u x %u sampel (sama macam OpenSL Android); "
              "SDL %d Hz, %d saluran, %d sampel", device->Frequency, asalFreq,
              DevFmtChannelsString(device->FmtChans), DevFmtTypeString(device->FmtType), device->NumUpdates,
              device->UpdateSize, have.freq, have.channels, have.samples);
    mc_bunyi_peranti_dibuka();
    return ALC_TRUE;
}

static ALCboolean sdl_start_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;

    if(!data->id)
        return ALC_FALSE;
    SDL_PauseAudioDevice(data->id, 0);
    bunyi_log("bunyi: main");
    return ALC_TRUE;
}

static void sdl_stop_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;

    /* SDL kunci peranti: bila fungsi ni pulang, panggilan campur yang sedang jalan dah tamat */
    if(data->id)
        SDL_PauseAudioDevice(data->id, 1);
    bunyi_log("bunyi: berhenti");
}

/* War Drum: jeda (AL_TRUE) atau sambung pemain (PauseOpenSLES, ALc.c). Android: SLPlayItf PAUSED/PLAYING. */
static ALCboolean alc_opensl_pause_player(ALCdevice *Device, ALCboolean state)
{
    sdl_data *data = Device ? Device->ExtraData : NULL;

    if(!data || !data->id)
        return ALC_FALSE;
    SDL_AtomicSet(&sdl_dijeda, state == AL_TRUE);
    SDL_PauseAudioDevice(data->id, state == AL_TRUE);
    bunyi_log("bunyi: %s", state == AL_TRUE ? "dijeda (game jeda)" : "disambung (game sambung)");
    return ALC_TRUE;
}


static const BackendFuncs sdl_funcs = {
    sdl_open_playback,
    sdl_close_playback,
    sdl_reset_playback,
    sdl_start_playback,
    sdl_stop_playback,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    ALCdevice_LockDefault,
    ALCdevice_UnlockDefault,
    ALCdevice_GetLatencyDefault
};

ALCboolean alc_ca_init(BackendFuncs *func_list)
{
    *func_list = sdl_funcs;
    return ALC_TRUE;
}

void alc_ca_deinit(void)
{
}

void alc_ca_probe(enum DevProbe type)
{
    switch(type)
    {
        case ALL_DEVICE_PROBE:
            AppendAllDevicesList(sdl_device);
            break;
        case CAPTURE_DEVICE_PROBE:
            break;
    }
}


void mc_bunyi_sedia(void)
{
    /* al_print tulis ke LogFile (stderr) DAN __android_log_print: satu salinan cukup, dalam log app (dengan masa) */
#ifdef _WIN32
    _putenv("ALSOFT_LOGFILE=NUL");
    _putenv("ALSOFT_LOGLEVEL=3");
#else
    setenv("ALSOFT_LOGFILE", "/dev/null", 0);
    /* TRACE: backend, format peranti sebelum/selepas reset, HRTF. Cuma masa mula dan bila tetapan berubah. */
    setenv("ALSOFT_LOGLEVEL", "3", 0);
#endif
    if(!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        bunyi_log("bunyi: SDL audio gagal dimulakan: %s", SDL_GetError());
    else
        bunyi_log("bunyi: SDL audio sedia, pemandu %s",
                  SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
}

void mc_bunyi_status(char *buf, size_t size)
{
    SDL_AudioDeviceID id = sdl_id_aktif;
    int campur = SDL_AtomicSet(&sdl_campur, 0);
    int puncak = SDL_AtomicSet(&sdl_puncak, 0);

    if(!id)
        snprintf(buf, size, "belum dibuka");
    else if(SDL_AtomicGet(&sdl_dijeda))
        snprintf(buf, size, "dijeda");
    else
        snprintf(buf, size, "%s, %d campur, puncak %d%%",
                 SDL_GetAudioDeviceStatus(id) == SDL_AUDIO_PLAYING ? "main" : "berhenti", campur,
                 puncak * 100 / 32768);
}
