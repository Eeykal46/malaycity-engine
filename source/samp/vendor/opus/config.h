/* C, source/samp/vendor/opus/config.h, semua platform. FAIL KITA: tetapan opus untuk voice chat (dibina dengan -DHAVE_CONFIG_H).
 * Titik apungan, tanpa DNN / DRED, tanpa assembler: laju di telefon lama pun (satu suara ~1% satu teras), dan sama di setiap CPU. */
#ifndef MC_OPUS_CONFIG_H
#define MC_OPUS_CONFIG_H
#define OPUS_BUILD 1
#ifdef _MSC_VER
#define USE_ALLOCA 1
#else
#define VAR_ARRAYS 1
#endif
#define HAVE_LRINT 1
#define HAVE_LRINTF 1
#define PACKAGE_VERSION "1.5.2"
#endif
