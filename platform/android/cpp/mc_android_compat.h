// C/C++, platform/android/cpp/mc_android_compat.h, Android. Force-include (-include) ke setiap unit GTA.
// Log game (__android_log_print) masuk log.txt app dengan masa dan nama thread, macam iOS (include/android/log.h di sana), bukan
// logcat sahaja: mc_log_android dalam platform/shared/system/mc_log.c.
#pragma once

#include <android/log.h>

#ifdef __cplusplus
extern "C" {
#endif
void mc_log_android(int prio, const char *tag, const char *fmt, ...) __attribute__((format(printf, 3, 4)));
#ifdef __cplusplus
}
#endif

#define __android_log_print mc_log_android
