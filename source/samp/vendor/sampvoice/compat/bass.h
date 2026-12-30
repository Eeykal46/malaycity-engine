/* C, source/samp/vendor/sampvoice/compat/bass.h, semua platform. FAIL KITA, bukan fail BASS.
 * SampVoice Plus panggil pustaka bunyi lewat jadual fungsi (svplus/client/BassApi.hpp) yang ditaip dengan nama BASS. Projek ni tak
 * guna BASS (pustaka tertutup): fungsi dalam jadual tu ditulis sendiri (source/samp/core/voice_sound.cpp). Header ni cuma beri jenis,
 * nombor dan susunan struktur yang kod SampVoice sebut, supaya kod dia boleh dibina tanpa diubah. */
#ifndef MC_VOICE_BASS_COMPAT_H
#define MC_VOICE_BASS_COMPAT_H

#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#define WINAPI
#define CALLBACK
typedef uint32_t DWORD;
#ifdef __OBJC__
typedef int BOOL32;
#define BOOL BOOL32
#else
typedef int BOOL;
#endif
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#endif

typedef DWORD HSTREAM; /* satu suara yang dimainkan */
typedef DWORD HRECORD; /* rakaman mikrofon */
typedef DWORD HFX;     /* kesan pada satu suara */

typedef DWORD(CALLBACK STREAMPROC)(HSTREAM handle, void *buffer, DWORD length, void *user);
typedef BOOL(CALLBACK RECORDPROC)(HRECORD handle, const void *buffer, DWORD length, void *user);
#define STREAMPROC_PUSH ((STREAMPROC *)-1) /* data ditolak masuk oleh pemanggil */

typedef struct
{
    const char *name;
    const char *driver;
    DWORD flags;
} BASS_DEVICEINFO;
#define BASS_DEVICE_ENABLED 1
#define BASS_DEVICE_DEFAULT 2

enum
{
    BASS_OK = 0,
    BASS_ERROR_MEM = 1,
    BASS_ERROR_FILEOPEN = 2,
    BASS_ERROR_DRIVER = 3,
    BASS_ERROR_BUFLOST = 4,
    BASS_ERROR_HANDLE = 5,
    BASS_ERROR_FORMAT = 6,
    BASS_ERROR_POSITION = 7,
    BASS_ERROR_INIT = 8,
    BASS_ERROR_START = 9,
    BASS_ERROR_ALREADY = 14,
    BASS_ERROR_NOTAUDIO = 17,
    BASS_ERROR_NOCHAN = 18,
    BASS_ERROR_ILLTYPE = 19,
    BASS_ERROR_ILLPARAM = 20,
    BASS_ERROR_NO3D = 21,
    BASS_ERROR_NOEAX = 22,
    BASS_ERROR_DEVICE = 23,
    BASS_ERROR_NOPLAY = 24,
    BASS_ERROR_FREQ = 25,
    BASS_ERROR_NOTFILE = 27,
    BASS_ERROR_NOHW = 29,
    BASS_ERROR_EMPTY = 31,
    BASS_ERROR_NONET = 32,
    BASS_ERROR_CREATE = 33,
    BASS_ERROR_NOFX = 34,
    BASS_ERROR_NOTAVAIL = 37,
    BASS_ERROR_DECODE = 38,
    BASS_ERROR_DX = 39,
    BASS_ERROR_TIMEOUT = 40,
    BASS_ERROR_FILEFORM = 41,
    BASS_ERROR_SPEAKER = 42,
    BASS_ERROR_VERSION = 43,
    BASS_ERROR_CODEC = 44,
    BASS_ERROR_ENDED = 45,
    BASS_ERROR_BUSY = 46,
    BASS_ERROR_UNSTREAMABLE = 47,
    BASS_ERROR_PROTOCOL = 48,
    BASS_ERROR_UNKNOWN = -1
};

#define BASS_CONFIG_BUFFER 0
#define BASS_DATA_AVAILABLE 0 /* ChannelGetData: berapa bait menunggu */
#define BASS_SAMPLE_3D 8

#define BASS_ACTIVE_STOPPED 0
#define BASS_ACTIVE_PLAYING 1
#define BASS_ACTIVE_STALLED 2 /* sedang main tapi data habis */
#define BASS_ACTIVE_PAUSED 3

#define BASS_ATTRIB_FREQ 1
#define BASS_ATTRIB_VOL 2
#define BASS_ATTRIB_PAN 3
#define BASS_ATTRIB_SRC 8

/* Kesan (nombor dan susunan sama dengan paket SampVoice CreateEffect) */
enum
{
    BASS_FX_DX8_CHORUS = 0,
    BASS_FX_DX8_COMPRESSOR,
    BASS_FX_DX8_DISTORTION,
    BASS_FX_DX8_ECHO,
    BASS_FX_DX8_FLANGER,
    BASS_FX_DX8_GARGLE,
    BASS_FX_DX8_I3DL2REVERB,
    BASS_FX_DX8_PARAMEQ,
    BASS_FX_DX8_REVERB
};

typedef struct
{
    float fWetDryMix, fDepth, fFeedback, fFrequency;
    DWORD lWaveform;
    float fDelay;
    DWORD lPhase;
} BASS_DX8_CHORUS;
typedef BASS_DX8_CHORUS BASS_DX8_FLANGER;
typedef struct
{
    float fGain, fAttack, fRelease, fThreshold, fRatio, fPredelay;
} BASS_DX8_COMPRESSOR;
typedef struct
{
    float fGain, fEdge, fPostEQCenterFrequency, fPostEQBandwidth, fPreLowpassCutoff;
} BASS_DX8_DISTORTION;
typedef struct
{
    float fWetDryMix, fFeedback, fLeftDelay, fRightDelay;
    BOOL lPanDelay;
} BASS_DX8_ECHO;
typedef struct
{
    DWORD dwRateHz, dwWaveShape;
} BASS_DX8_GARGLE;
typedef struct
{
    int lRoom, lRoomHF;
    float flRoomRolloffFactor, flDecayTime, flDecayHFRatio;
    int lReflections;
    float flReflectionsDelay;
    int lReverb;
    float flReverbDelay, flDiffusion, flDensity, flHFReference;
} BASS_DX8_I3DL2REVERB;
typedef struct
{
    float fCenter, fBandwidth, fGain;
} BASS_DX8_PARAMEQ;
typedef struct
{
    float fInGain, fReverbMix, fReverbTime, fHighFreqRTRatio;
} BASS_DX8_REVERB;

#endif
