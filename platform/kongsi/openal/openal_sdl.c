/* C, platform/kongsi/openal/openal_sdl.c. OpenAL Soft 1.15.1 GAME (sama dengan yang dalam libGTASA Android) untuk
 * platform yang keluarkan bunyi lewat SDL2: iOS sekarang, PC kemudian.
 *
 * Unity build macam Code/Android/OpenALSoftInt.c asal (game/.../thirdparty/openal-soft-1.15.1/OpenALSoftInt.c):
 * sumber yang sama, susunan yang sama, dibaca terus dari game/ (tak diubah, tiada salinan). Beza:
 *  - backend Android (android.c, audiotrack.c: JNI AudioTrack; opensl.c: OpenSL ES) tak ikut. Backend SDL kita
 *    (alc_sdl.c) dimasukkan di hujung, dalam TU yang sama, sebab ALc.c isytihar alc_opensl_pause_player sebagai static;
 *  - config.h kita (folder ni, didahulukan dalam include): backend SDL dalam slot "core", tanpa -DANDROID;
 *  - __FILE__ asal (mesej assert) tak ditiru.
 * Pencampur, kesan, HRTF (alcDeviceEnableHrtfMOB: tetapan "Positional sound" game) dan tetapan War Drum
 * (alConfigMob.c, decompile dalam game/src) sama tepat dengan Android. */

/* the library build: the extensions' prototypes (upstream's CMakeLists.txt adds the same) */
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
/* Alc/backends/android.c: backend Android, tak ikut */
#include "Alc/bs2b.c"
#include "Alc/mixer.c"
#include "Alc/backends/null.c"
#include "Alc/panning.c"
/* Alc/backends/audiotrack.c: backend Android, tak ikut */
#include "Alc/alcDedicated.c"
#include "Alc/mixer_c.c"
/* sekali lagi tanpa SUFFIX, macam unity asal (MixDirect_Hrtf_SUFFIX asal) */
#include "Alc/mixer_inc.c"
#include "Alc/helpers.c"
#include "OAL/Soft/alConfigMob.c"
#include "Alc/hrtf.c"
#include "Alc/backends/loopback.c"
/* Alc/backends/opensl.c: diganti backend SDL di bawah */
#include "alc_sdl.c"
