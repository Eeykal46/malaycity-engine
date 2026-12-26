// C++, platform/android/cpp/mc_os_thread.inl, Android. Sebahagian daripada unity build OS wrapper (platform/shared/oswrapper/
// os_wrapper.inl).
// ANDThread.cpp asal, tanpa pin CPU. Game asal (2013) ikat thread utama ke CPU 0, thread lukisan ke CPU 1, bunyi dan fail ke CPU 2
// dan 3. Dalam telefon sekarang CPU 0-3 ialah teras KECIL yang perlahan, jadi game tersekat di situ walaupun telefon laju. Macam
// iOS: Android sendiri pilih teras untuk setiap thread (sched_getaffinity / sched_setaffinity gagal dengan ENOSYS).
#include <errno.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <sys/syscall.h>
#include <unistd.h>

static inline long mc_android_no_affinity(long, ...)
{
    errno = ENOSYS;
    return -1;
}

#define syscall mc_android_no_affinity
#include "OSWrapper/OS_AND/ANDThread.cpp"
#undef syscall
