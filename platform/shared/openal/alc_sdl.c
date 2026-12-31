/* C, platform/shared/openal/alc_sdl.c. Backend keluaran OpenAL Soft 1.15.1 game atas bunyi SDL2 (iOS, Android, PC).
 * BUKAN dicompile sendiri: dimasukkan di hujung unity build openal_sdl.c, sebab ALc.c (patch War Drum)
 * isytihar alc_opensl_pause_player sebagai static.
 *
 * Ganti backend OpenSL Android (Alc/backends/opensl.c) dengan perangai yang SAMA:
 *  - reset: 44100 Hz, stereo, 16-bit bertanda, 2 penimbal, saiz kemas kini dengan formula opensl_reset_playback. Game
 *    minta ALC_FREQUENCY 22050 (AEAudioHardwarePC.cpp); backend Android pun paksa 44100. SDL tukar sendiri ke kadar
 *    perkakasan (iPhone biasanya 48000 Hz).
 *  - PauseOpenSLES (game jeda/sambung bila app ke latar belakang/depan: osw.cpp OSET_Pause/OSET_Resume) masuk ke
 *    alc_opensl_pause_player: jeda/sambung peranti SDL.
 * Tanpa pembesar suara (PC): thread sendiri menghabiskan bunyi ikut masa sebenar, jadi game terus jalan (senyap) dan bukan
 * menunggu bunyi yang tak pernah habis dimainkan. Sebaik satu dicucuk, bunyi sambung di situ (mc_audio_outputs_changed).
 * Slot "core" (HAVE_COREAUDIO, config.h) senarai backend ALc.c dipinjam: alc_ca_init, alc_ca_deinit, alc_ca_probe. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "alMain.h"
#include "alu.h"
#include "mc_audio.h"

#include <SDL.h>

typedef struct
{
    SDL_AudioDeviceID id;       /* 0 = tiada pembesar suara: thread silent */
    ALuint frameSize;
    SDL_AudioSpec want;
    SDL_bool playing;           /* OpenAL dah minta main (start_playback) */
    SDL_Thread *silent;
    SDL_atomic_t end_silent;
} sdl_data;

static const ALCchar sdl_device[] = "SDL";

/* untuk mc_audio_status (baris status log platform) */
static SDL_atomic_t sdl_mix_calls;          /* panggilan campur sejak status lepas */
static SDL_atomic_t sdl_peak;          /* sampel paling kuat sejak status lepas, 0..32768 */
static SDL_atomic_t sdl_paused;          /* game jeda (PauseOpenSLES 1) */
static SDL_atomic_t sdl_first_mix;
static volatile SDL_AudioDeviceID sdl_active_id;
static void *sdl_mixer;                /* mc_audio_mixer: suara pemain SA-MP */
static SDL_mutex *sdl_lock;            /* yang di bawah: thread game dan thread yang menyambung semula */
static ALCdevice *sdl_playing_device;
static unsigned sdl_format;            /* bertambah setiap kali OpenAL menetapkan formatnya */
static SDL_atomic_t sdl_reconnecting;

static void audio_log(const char *fmt, ...) PRINTF_STYLE(1, 2);
static void audio_log(const char *fmt, ...)
{
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    mc_audio_log(line);
}

void mc_audio_android_log(int prio, const char *tag, const char *fmt, ...)
{
    char line[512];
    size_t n;
    va_list ap;
    (void)prio;
    (void)tag;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    n = strlen(line);
    while(n > 0 && (line[n-1] == '\n' || line[n-1] == '\r'))
        line[--n] = 0;
    mc_audio_log(line);
}


/* Thread bunyi SDL: OpenAL campur terus ke penimbal SDL (macam opensl_callback Android campur ke penimbal OpenSL) */
static void SDLCALL sdl_callback(void *userdata, Uint8 *stream, int len)
{
    ALCdevice *device = userdata;
    sdl_data *data = device->ExtraData;
    const Sint16 *samples = (const Sint16*)stream;
    int i, n = len / (int)sizeof(Sint16), peak = 0;

    mc_audio_mixer mixer = (mc_audio_mixer)SDL_AtomicGetPtr(&sdl_mixer);

    aluMixData(device, stream, len / data->frameSize);
    if(mixer)
        mixer((short*)stream, len / (int)data->frameSize, (int)device->Frequency);

    for(i = 0;i < n;i++)
    {
        int v = samples[i] < 0 ? -(int)samples[i] : samples[i];
        if(v > peak)
            peak = v;
    }
    if(peak > SDL_AtomicGet(&sdl_peak))
        SDL_AtomicSet(&sdl_peak, peak);
    SDL_AtomicIncRef(&sdl_mix_calls);
    if(SDL_AtomicCAS(&sdl_first_mix, 0, 1))
        audio_log("audio: first mix (SDL audio thread running), %d bytes", len);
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
        audio_log("audio: SDL audio failed to start: %s", SDL_GetError());
        return ALC_INVALID_VALUE;
    }

    data = calloc(1, sizeof(*data));
    if(!sdl_lock)
        sdl_lock = SDL_CreateMutex();
    if(!data || !sdl_lock)
        return ALC_OUT_OF_MEMORY;

    device->DeviceName = strdup(deviceName);
    device->ExtraData = data;
    audio_log("audio: OpenAL device opened (game OpenAL Soft %s, SDL backend, driver %s)", ALSOFT_VERSION,
              SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
    return ALC_NO_ERROR;
}

/* ---- di bawah sdl_lock */

static int SDLCALL sdl_silent(void *userdata)
{
    ALCdevice *device = userdata;
    sdl_data *data = device->ExtraData;
    const int bytes = (int)(device->UpdateSize * data->frameSize);
    const double step = device->UpdateSize * 1000.0 / device->Frequency;
    double next = (double)SDL_GetTicks64();
    Uint8 *room = malloc(bytes);

    while(room && !SDL_AtomicGet(&data->end_silent))
    {
        const double now = (double)SDL_GetTicks64();
        if(next > now)
        {
            SDL_Delay((Uint32)(next - now) + 1);
            continue;
        }
        next = now - next > 2 * step ? now : next + step;  /* tersekat (PC baru bangun dari tidur): jangan kejar, macam peranti sebenar */
        if(!SDL_AtomicGet(&sdl_paused))
            sdl_callback(device, room, bytes);
    }
    free(room);
    return 0;
}

static void sdl_end_silent(sdl_data *data)
{
    if(!data->silent)
        return;
    SDL_AtomicSet(&data->end_silent, 1);
    SDL_WaitThread(data->silent, NULL);
    data->silent = NULL;
}

/* Bunyi mula atau sambung mengalir: ke peranti, atau ke thread senyap */
static void sdl_flow(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;

    if(!data->playing)
        return;
    if(data->id)
        SDL_PauseAudioDevice(data->id, SDL_AtomicGet(&sdl_paused));
    else if(!data->silent)
    {
        SDL_AtomicSet(&data->end_silent, 0);
        data->silent = SDL_CreateThread(sdl_silent, "Silent sound", device);
    }
}

static void sdl_disconnect(sdl_data *data)
{
    sdl_end_silent(data);
    if(!data->id)
        return;
    if(sdl_active_id == data->id)
        sdl_active_id = 0;
    SDL_CloseAudioDevice(data->id);
    data->id = 0;
}

/* ---- */

/* Peranti keluaran lalai, belum berbunyi. 0 = PC tanpa pembesar suara atau fon kepala. Boleh ambil masa beberapa saat */
static SDL_AudioDeviceID sdl_open_output(const SDL_AudioSpec *want)
{
    SDL_AudioSpec have;
    SDL_AudioDeviceID id = 0;

    if(SDL_GetNumAudioDevices(0) == 0)  /* jangan tunggu: WASAPI cuba 8 saat dulu */
        SDL_SetError("this device has no sound output now");
    else
        id = SDL_OpenAudioDevice(NULL, 0, want, &have, 0);
    if(id)
        audio_log("audio: sound output open, %d Hz, %d channels, %d samples", have.freq, have.channels, have.samples);
    else
        audio_log("audio: no sound output (%s), the game goes on without sound", SDL_GetError());
    return id;
}

static void sdl_close_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;

    SDL_LockMutex(sdl_lock);
    if(sdl_playing_device == device)
        sdl_playing_device = NULL;
    sdl_format++;
    sdl_disconnect(data);
    device->ExtraData = NULL;
    SDL_UnlockMutex(sdl_lock);
    free(data);
    audio_log("audio: OpenAL device closed");
}

static ALCboolean sdl_reset_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;
    ALuint originalFreq = device->Frequency;

    SDL_LockMutex(sdl_lock);
    sdl_disconnect(data);

    /* opensl_reset_playback (Android), sama tepat */
    device->UpdateSize = (ALuint64)device->UpdateSize * 44100 / device->Frequency;
    device->UpdateSize = device->UpdateSize * device->NumUpdates / 2;
    device->NumUpdates = 2;
    device->Frequency = 44100;
    device->FmtChans = DevFmtStereo;
    device->FmtType = DevFmtShort;
    SetDefaultWFXChannelOrder(device);

    SDL_zero(data->want);
    data->want.freq = device->Frequency;
    data->want.format = AUDIO_S16SYS;
    data->want.channels = ChannelsFromDevFmt(device->FmtChans);
    data->want.samples = device->UpdateSize;
    data->want.callback = sdl_callback;
    data->want.userdata = device;
    data->frameSize = FrameSizeFromDevFmt(device->FmtChans, device->FmtType);
    audio_log("audio: OpenAL format %u Hz (game asked %u), %s %s, %u x %u samples (same as OpenSL Android)", device->Frequency,
              originalFreq, DevFmtChannelsString(device->FmtChans), DevFmtTypeString(device->FmtType), device->NumUpdates,
              device->UpdateSize);
    /* tiada perubahan dibenarkan: SDL tukar kadar/saluran sendiri, OpenAL kekal 44100 Hz stereo macam Android */
    sdl_active_id = data->id = sdl_open_output(&data->want);
    sdl_playing_device = device;
    sdl_format++;
    SDL_UnlockMutex(sdl_lock);
    mc_audio_device_opened();
    return ALC_TRUE;
}

static ALCboolean sdl_start_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;

    SDL_LockMutex(sdl_lock);
    data->playing = SDL_TRUE;
    sdl_flow(device);
    SDL_UnlockMutex(sdl_lock);
    audio_log("audio: playing");
    return ALC_TRUE;
}

static void sdl_stop_playback(ALCdevice *device)
{
    sdl_data *data = device->ExtraData;

    SDL_LockMutex(sdl_lock);
    data->playing = SDL_FALSE;
    /* SDL kunci peranti: bila fungsi ni pulang, panggilan campur yang sedang jalan dah tamat */
    if(data->id)
        SDL_PauseAudioDevice(data->id, 1);
    sdl_end_silent(data);
    SDL_UnlockMutex(sdl_lock);
    audio_log("audio: stopped");
}

/* War Drum: jeda (AL_TRUE) atau sambung pemain (PauseOpenSLES, ALc.c). Android: SLPlayItf PAUSED/PLAYING. */
static ALCboolean alc_opensl_pause_player(ALCdevice *Device, ALCboolean state)
{
    sdl_data *data = Device ? Device->ExtraData : NULL;

    if(!data)
        return ALC_FALSE;
    SDL_LockMutex(sdl_lock);
    SDL_AtomicSet(&sdl_paused, state == AL_TRUE);
    sdl_flow(Device);
    SDL_UnlockMutex(sdl_lock);
    audio_log("audio: %s", state == AL_TRUE ? "paused (game paused)" : "resumed (game resumed)");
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


void mc_audio_setup(void)
{
    /* al_print tulis ke LogFile (stderr) DAN __android_log_print: satu salinan cukup, dalam log app (dengan masa) */
#ifdef MC_OPENAL_WINDOWS
    _putenv("ALSOFT_LOGFILE=NUL");
    _putenv("ALSOFT_LOGLEVEL=3");
#else
    setenv("ALSOFT_LOGFILE", "/dev/null", 0);
    /* TRACE: backend, format peranti sebelum/selepas reset, HRTF. Cuma masa mula dan bila tetapan berubah. */
    setenv("ALSOFT_LOGLEVEL", "3", 0);
#endif
    if(!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
        audio_log("audio: SDL audio failed to start: %s", SDL_GetError());
    else
        audio_log("audio: SDL audio ready, driver %s",
                  SDL_GetCurrentAudioDriver() ? SDL_GetCurrentAudioDriver() : "?");
}

static int SDLCALL sdl_reconnect(void *lost)
{
    ALCdevice *device;
    sdl_data *data;
    SDL_AudioSpec want;
    SDL_AudioDeviceID id;
    unsigned format;

    SDL_AtomicSet(&sdl_reconnecting, 0);  /* yang dicucuk selepas ini: sekali lagi */
    SDL_LockMutex(sdl_lock);
    device = sdl_playing_device;
    data = device ? device->ExtraData : NULL;
    if(data && data->id && data->id == (SDL_AudioDeviceID)(uintptr_t)lost)
    {
        audio_log("audio: the sound output is gone");
        sdl_disconnect(data);
        sdl_flow(device);
    }
    if(!data || data->id || SDL_GetNumAudioDevices(0) == 0)  /* yang hidup dibiarkan: SDL sendiri mengikut peranti lalai yang baru */
    {
        SDL_UnlockMutex(sdl_lock);
        return 0;
    }
    want = data->want;
    format = sdl_format;
    SDL_UnlockMutex(sdl_lock);

    id = sdl_open_output(&want);  /* tanpa kunci: thread senyap dan game jalan terus */
    if(!id)
        return 0;
    SDL_LockMutex(sdl_lock);
    if(format == sdl_format && !data->id)
    {
        sdl_end_silent(data);
        sdl_active_id = data->id = id;
        sdl_flow(device);
        id = 0;
    }
    SDL_UnlockMutex(sdl_lock);
    if(id)
        SDL_CloseAudioDevice(id);
    return 0;
}

void mc_audio_outputs_changed(unsigned int lost)
{
    SDL_Thread *thread;
    if(!sdl_lock || (!lost && !SDL_AtomicCAS(&sdl_reconnecting, 0, 1)))
        return;
    thread = SDL_CreateThread(sdl_reconnect, "Sound output", (void*)(uintptr_t)lost);
    if(thread)
        SDL_DetachThread(thread);
    else
        SDL_AtomicSet(&sdl_reconnecting, 0);
}

void mc_audio_set_mixer(mc_audio_mixer mix)
{
    SDL_AtomicSetPtr(&sdl_mixer, (void*)mix);
}

void mc_audio_status(char *buf, size_t size)
{
    SDL_AudioDeviceID id = sdl_active_id;
    int mix = SDL_AtomicSet(&sdl_mix_calls, 0);
    int peak = SDL_AtomicSet(&sdl_peak, 0);

    if(!id)
        snprintf(buf, size, sdl_playing_device ? "no sound output, %d mixes" : "not opened yet", mix);
    else if(SDL_AtomicGet(&sdl_paused))
        snprintf(buf, size, "paused");
    else
        snprintf(buf, size, "%s, %d mixes, peak %d%%",
                 SDL_GetAudioDeviceStatus(id) == SDL_AUDIO_PLAYING ? "playing" : "stopped", mix,
                 peak * 100 / 32768);
}
