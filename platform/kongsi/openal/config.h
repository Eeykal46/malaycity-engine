/* C, platform/kongsi/openal/config.h. config.h OpenAL Soft 1.15.1 untuk platform yang keluarkan bunyi lewat SDL2 (iOS
 * sekarang, PC kemudian). Asal: game/gtasa-android-matching/thirdparty/openal-soft-1.15.1/config.h (pilihan build
 * Android asal, dipulihkan dari kod asal). Folder ni didahulukan dalam senarai include, jadi setiap
 * #include "config.h" dalam sumber OpenAL Soft dapat fail ni, bukan yang Android.
 *
 * Beza dengan Android, keluaran sahaja (pencampur, HRTF, kesan dan tetapan War Drum sama):
 *  - backend OpenSL + AudioTrack (perlukan NDK/JNI) diganti backend SDL kita (alc_sdl.c), dalam slot "core"
 *    (HAVE_COREAUDIO) senarai backend ALc.c;
 *  - saiz long ikut sasaran (arm64: 8); tiada <malloc.h> di Darwin. */

/* API declaration export attribute */
#define AL_API  __attribute__((visibility("default")))
#define ALC_API __attribute__((visibility("default")))

/* Define to the library version */
#define ALSOFT_VERSION "1.15.1"

/* Define any available alignment declaration */
#define ALIGN(x) __attribute__((aligned(x)))

/* Define to the appropriate 'restrict' keyword */
#define RESTRICT __restrict

/* Backend SDL (alc_sdl.c: alc_ca_init, alc_ca_deinit, alc_ca_probe), ganti OpenSL/AudioTrack Android */
#define HAVE_COREAUDIO

/* Define if we have the stat function */
#define HAVE_STAT

/* Define if we have the strtof function */
#define HAVE_STRTOF

/* Define to the size of a long int type */
#if defined(__LP64__) || defined(_WIN64)
#define SIZEOF_LONG 8
#else
#define SIZEOF_LONG 4
#endif

/* Define to the size of a long long int type */
#define SIZEOF_LONG_LONG 8

/* Define if we have GCC's destructor attribute */
#define HAVE_GCC_DESTRUCTOR

/* Define if we have GCC's format attribute */
#define HAVE_GCC_FORMAT

/* Define if we have stdint.h */
#define HAVE_STDINT_H

/* Define if we have float.h */
#define HAVE_FLOAT_H

/* Define if we have fenv.h */
#define HAVE_FENV_H

/* Define if we have fesetround() */
#define HAVE_FESETROUND

/* Define if we have pthread_setschedparam() */
#define HAVE_PTHREAD_SETSCHEDPARAM

/* helpers.c (patch War Drum): al_print salin setiap baris log ke logcat Android. Di sini ke log app. */
#include "mc_bunyi.h"
#ifndef ANDROID_LOG_INFO
#define ANDROID_LOG_INFO 4
#endif
#define __android_log_print mc_bunyi_android_log
