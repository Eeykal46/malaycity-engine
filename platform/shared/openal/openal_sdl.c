/* C, platform/shared/openal/openal_sdl.c. OpenAL Soft 1.15.1 GAME (sama dengan yang dalam libGTASA Android) untuk
 * platform yang keluarkan bunyi lewat SDL2: iOS, Android dan PC.
 *
 * Unity build macam Code/Android/OpenALSoftInt.c asal (game/.../thirdparty/openal-soft-1.15.1/OpenALSoftInt.c):
 * sumber yang sama, susunan yang sama, dibaca terus dari game/ (tak diubah, tiada salinan). Beza:
 *  - backend Android (android.c, audiotrack.c: JNI AudioTrack; opensl.c: OpenSL ES) tak ikut. Backend SDL kita
 *    (alc_sdl.c) dimasukkan di hujung, dalam TU yang sama, sebab ALc.c isytihar alc_opensl_pause_player sebagai static;
 *  - config.h kita (folder ni, didahulukan dalam include): backend SDL dalam slot "core", tanpa -DANDROID;
 *  - __FILE__ asal (mesej assert) tak ditiru.
 * Pencampur, kesan, HRTF (alcDeviceEnableHrtfMOB: tetapan "Positional sound" game) dan tetapan War Drum
 * (alConfigMob.c, decompile dalam game/src) sama tepat dengan Android. */

/* Windows: laluan POSIX OpenAL Soft (thread, kunci dan simpanan thread lewat winpthreads), sama tepat dengan telefon. Laluan Windows
 * dia ialah untuk soft_oal.dll: mula lewat DllMain (tak pernah dipanggil dalam exe kita), fungsi global sendiri bernama
 * pthread_key_create, pthread_getspecific, ... (bertembung dengan thread GTA), dan baca %APPDATA%\alsoft.ini milik game lain. Header sistem
 * + SDL dibaca dulu dengan _WIN32, kemudian sumber OpenAL Soft tanpanya. */
#ifdef _WIN32
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <limits.h>
#include <malloc.h>
#include <math.h>
#include <pthread.h>
#include <sched.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <SDL.h>
#define MC_OPENAL_WINDOWS
#undef _WIN32
/* fungsi pembantu OpenAL Soft dengan nama fungsi Windows: nama sendiri supaya tiada siapa keliru masa memaut */
#define InitializeCriticalSection mc_al_lock_create
#define DeleteCriticalSection mc_al_lock_delete
#define EnterCriticalSection mc_al_lock
#define LeaveCriticalSection mc_al_unlock
#define timeGetTime mc_al_time
#define Sleep mc_al_sleep
/* fail log OpenAL Soft dibuka dengan mod "wat", yang pustaka C Windows tolak */
static FILE *mc_al_fopen(const char *path, const char *mode)
{
    return fopen(path, strcmp(mode, "wat") ? mode : "w");
}
#define fopen mc_al_fopen
#endif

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
