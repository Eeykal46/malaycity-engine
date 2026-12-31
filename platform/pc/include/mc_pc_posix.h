// C/C++, platform/pc/include/mc_pc_posix.h, Windows (PC). Force-include (-include) ke kod kita, RakNet dan lapisan OS wrapper
// (MC_PLATFORM_OWN_FLAGS dalam platform/shared/cmake/engine.cmake), bukan ke unit GTA.
// Kod kongsi (source/samp, platform/shared) ditulis untuk telefon, jadi ia guna fungsi POSIX. Yang Windows tiada, atau buat lain,
// diberi di sini dengan perangai POSIX, supaya kod kongsi tak perlu #ifdef.
#pragma once

#include <direct.h>
#include <errno.h>
#include <io.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#ifdef __cplusplus
extern "C" {
#endif

// platform/pc/cpp/mc_pc_system.c
int mc_pc_rename(const char *from, const char *to);            // nama baru yang dah wujud diganti (rename Windows gagal)
int mc_pc_usleep(unsigned int us);                             // tepat ~0.5 ms; Sleep Windows bundar ke tik jam (1 sampai 16 ms)
int mc_pc_gettimeofday(struct timeval *tv, void *zone);        // jam QPC: mikrosaat, tak melompat bila jam PC dibetulkan
long mc_pc_thread_id(void);
long mc_pc_sysconf(int name);                                  // _SC_PHYS_PAGES, _SC_PAGESIZE sahaja

static inline size_t strlcpy(char *out, const char *in, size_t size)
{
    const size_t n = strlen(in);
    if (size)
    {
        const size_t copy = n < size - 1 ? n : size - 1;
        memcpy(out, in, copy);
        out[copy] = 0;
    }
    return n;
}

// malloc Windows dah sejajar 8 bait (64-bit: 16), dan hasilnya boleh dilepaskan dengan free (_aligned_malloc tidak)
static inline int posix_memalign(void **out, size_t alignment, size_t size)
{
    if (alignment > 2 * sizeof(void *))
        return EINVAL;
    *out = malloc(size);
    return *out ? 0 : ENOMEM;
}

static inline int mc_pc_mkdir(const char *path, int mode)
{
    (void)mode;
    return _mkdir(path);
}

#ifdef __cplusplus
}
#endif

#define mkdir(path, mode) mc_pc_mkdir(path, mode)
#define rename mc_pc_rename
#define usleep mc_pc_usleep
#define gettimeofday(tv, zone) mc_pc_gettimeofday(tv, zone)
#define gettid mc_pc_thread_id
#define _SC_PHYS_PAGES 1
#define _SC_PAGESIZE 2
#define sysconf mc_pc_sysconf
#define lstat stat  // tiada pautan simbolik yang perlu dibezakan
