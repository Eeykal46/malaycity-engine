// C++, platform/shared/ndk/rtpng_compat.h, iOS dan PC. Force-include ke rtpng.cpp sahaja.
// Asal: port/linux/include/rtpng_compat.h (Almamu, GPL-3). rtpng.cpp isytihar API libpng sendiri dengan longjmp bionic
// arm64 (jmp_buf = long[]); di Darwin dan Windows 32-bit jmp_buf = int[], jadi penunjuk longjmp tak sepadan jenis. libpng pulangkan
// jmp_buf yang sama, jadi jenis penunjuk sahaja yang berbeza.
#pragma once

#include <setjmp.h>

static inline void rtpng_longjmp(long int *env, int value)
{
    longjmp((int *)env, value);
}

#define longjmp rtpng_longjmp
