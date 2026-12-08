// C, platform/ios/include/mc_ios_tanpa_macklasik.h, iOS arm64. Force-include ke unit zlib 1.1.3 + libpng 1.6.34 sahaja.
// Dua pustaka lama ni baca TARGET_OS_MAC sebagai Mac OS Klasik: zlib tak typedef Byte, OS_CODE jadi 0x07 dan fdopen
// jadi NULL; libpng cari <fp.h>. Darwin takrif TARGET_OS_MAC di semua platform Apple, termasuk iOS. Header sistem
// yang dua pustaka ni guna dimuat dulu (dengan TARGET_OS_MAC asal), kemudian TARGET_OS_MAC dibuang supaya kod
// pustaka ikut laluan Unix, sama macam build Android asal. Fail dalam game/ tak diubah.
#pragma once

#include <TargetConditionals.h>
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#undef TARGET_OS_MAC
