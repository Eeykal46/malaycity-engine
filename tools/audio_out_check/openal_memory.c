/* C, tools/audio_out_check/openal_memory.c, Linux. OpenAL Soft 1.15.1 GAME (sama dengan platform/shared/openal/openal_sdl.c)
 * tanpa peranti: bunyi dicampur ke memori (ALC_SOFT_loopback), jadi ujian boleh ukur setiap sampel. */
#define AL_ALEXT_PROTOTYPES
#include "config.h"

#include "OpenAL32/alAuxEffectSlot.c"
#include "OpenAL32/alBuffer.c"
#include "Alc/ALc.c"
#include "Alc/alcConfig.c"
#include "Alc/alcEcho.c"
#include "Alc/alcModulator.c"
#include "Alc/alcReverb.c"
#include "Alc/alcRing.c"
#include "Alc/alcThread.c"
#include "OpenAL32/alEffect.c"
#include "OpenAL32/alError.c"
#include "OpenAL32/alExtension.c"
#include "OpenAL32/alFilter.c"
#include "OpenAL32/alListener.c"
#include "OpenAL32/alSource.c"
#include "OpenAL32/alState.c"
#include "OpenAL32/alThunk.c"
#include "Alc/ALu.c"
#include "Alc/bs2b.c"
#include "Alc/mixer.c"
#include "Alc/backends/null.c"
#include "Alc/panning.c"
#include "Alc/alcDedicated.c"
#include "Alc/mixer_c.c"
#include "Alc/mixer_inc.c"
#include "Alc/helpers.c"
#include "OAL/Soft/alConfigMob.c"
#include "Alc/hrtf.c"
#include "Alc/backends/loopback.c"

/* slot backend "core" (alc_sdl.c dalam app) */
static ALCboolean alc_opensl_pause_player(ALCdevice *Device, ALCboolean state) { return ALC_TRUE; }
ALCboolean alc_ca_init(BackendFuncs *func_list) { return ALC_FALSE; }
void alc_ca_deinit(void) {}
void alc_ca_probe(enum DevProbe type) {}
void mc_audio_android_log(int prio, const char *tag, const char *fmt, ...) {}
