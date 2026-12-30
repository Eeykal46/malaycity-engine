// C/C++, platform/shared/ndk/android/log.h, iOS dan PC (Android guna header NDK sebenar).
// API log NDK. Asal: port/linux/include/android/log.h (Almamu, GPL-3: terus ke stderr). Di sini ke mc_log_android
// (platform/shared/system/mc_log.c): satu baris dengan masa dan nama thread, ke log.txt.
#pragma once

#include <stdio.h>

enum
{
    ANDROID_LOG_UNKNOWN,
    ANDROID_LOG_DEFAULT,
    ANDROID_LOG_VERBOSE,
    ANDROID_LOG_DEBUG,
    ANDROID_LOG_INFO,
    ANDROID_LOG_WARN,
    ANDROID_LOG_ERROR,
    ANDROID_LOG_FATAL,
};

#ifdef __cplusplus
extern "C" {
#endif
void mc_log_android(int prio, const char *tag, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
#ifdef __cplusplus
}
#endif

#define __android_log_print mc_log_android
