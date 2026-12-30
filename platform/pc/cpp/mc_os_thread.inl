// C++, platform/pc/cpp/mc_os_thread.inl, Windows (PC). Sebahagian daripada unity build OS wrapper (platform/shared/oswrapper/
// os_wrapper.inl).
// ANDThread.cpp asal atas winpthreads, tanpa ikatan CPU (macam Android dan iOS: sistem yang pilih teras) dan tanpa keutamaan thread:
// di telefon julat keutamaan SCHED_OTHER ialah 0 sampai 0, jadi OSTP_LOW ... OSTP_MAX semuanya sama. Di Windows julatnya IDLE sampai
// TIME_CRITICAL: thread "LOW" game akan kelaparan CPU dan thread "MAX" menahan seluruh PC.
#include "mc_pc.h"

#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <sys/syscall.h>
#include <unistd.h>

static inline long mc_pc_no_affinity(long, ...)
{
    errno = ENOSYS;
    return -1;
}

static inline int mc_pc_no_priority(...)
{
    return 0;
}

// Nama thread disimpan oleh winpthreads dan Windows sekali: laporan game beku (mc_pc_crash.c) baca nama thread lain dari Windows
static inline int mc_pc_pthread_setname(pthread_t thread, const char *name)
{
    mc_pc_name_thread(pthread_gethandle(thread), name);
    return pthread_setname_np(thread, name);
}

#define pthread_setname_np mc_pc_pthread_setname
#define syscall mc_pc_no_affinity
#define sched_get_priority_min mc_pc_no_priority
#define sched_get_priority_max mc_pc_no_priority
#define pthread_setschedparam mc_pc_no_priority
#define pthread_attr_setschedparam mc_pc_no_priority
#define pthread_attr_getschedparam(attr, param) ((param)->sched_priority = 0)
#include "OSWrapper/OS_AND/ANDThread.cpp"
#undef pthread_setname_np
#undef syscall
#undef sched_get_priority_min
#undef sched_get_priority_max
#undef pthread_setschedparam
#undef pthread_attr_getschedparam
// pthread_attr_setschedparam kekal kosong: os_thread.inl salin atribut yang sama
