// C++, platform/ios/platform/OSWrapperIOS.cpp, iOS arm64.
// Asal: port/linux/platform/OSWrapperLinux.cpp (Almamu, GPL-3). Unity build OS wrapper GTA: fail POSIX asal
// (main loop, fail, thread, masa, lapisan LIB_). Pengganti Code/Android/OSWrapperInt.cpp.
//
// Langkah 1 F1 (CI compile sahaja): belum ada SDL. Langkah 2 tambah #include "SDL_ios.cpp" di hujung, yang ganti
// nv_event, nv_apk_file, war_gamepad, war_media dan fail sentuhan/papan kekunci Android.
#include "OSWrapper/OS_AND/ANDDebug.cpp"
#include "OSWrapper/OS_AND/ANDFile.cpp"
#include "OSWrapper/OS_AND/ANDGamepad.cpp"
#include "OSWrapper/OS_AND/ANDLanguage.cpp"
#include "OSWrapper/OS_AND/ANDMain.cpp"
#include "OSWrapper/OS_AND/ANDMovie.cpp"
#include "OSWrapper/OS_AND/ANDSystem.cpp"

// ANDThread.cpp di iOS. Darwin tiada gettid, tiada syscall sched_{get,set}affinity (iOS tak benarkan thread dipin ke
// CPU), dan pthread_setname_np Darwin cuma boleh namakan thread sendiri. Header sistem dimuat dulu, kemudian tiga
// nama tu dialih ke fungsi di bawah untuk ANDThread.cpp sahaja (#undef selepas).
#include <errno.h>
#include <pthread.h>
#include <sys/syscall.h>
#include <unistd.h>

static inline pid_t mc_ios_gettid()
{
    return (pid_t)pthread_mach_thread_np(pthread_self());
}

// Cuma dua panggilan affinity AND_CurrentThreadAffinityMask sampai sini. Gagal dengan ENOSYS: getaffinity biar
// curMask asal (3), setaffinity jadi no-op, dan iOS sendiri atur thread ke CPU.
static inline long mc_ios_syscall(long, ...)
{
    errno = ENOSYS;
    return -1;
}

// Namakan thread hanya bila ia thread semasa (had Darwin) dan nama bukan NULL. Panggilan OS_ThreadLaunch dari thread
// induk di-skip; ANDRunThread namakan dirinya sendiri bila handle dah ditulis (nama untuk debug sahaja).
static inline int mc_ios_pthread_setname_np(pthread_t thread, const char *name)
{
    if (name && pthread_equal(thread, pthread_self()))
        return pthread_setname_np(name);
    return 0;
}

#define gettid mc_ios_gettid
#define syscall mc_ios_syscall
#define pthread_setname_np mc_ios_pthread_setname_np
#define __NR_sched_getaffinity 0 // tak dibaca: mc_ios_syscall abaikan nombor syscall
#define __NR_sched_setaffinity 0
#include "OSWrapper/OS_AND/ANDThread.cpp"
#undef gettid
#undef syscall
#undef pthread_setname_np
#undef __NR_sched_getaffinity
#undef __NR_sched_setaffinity

#include "OSWrapper/OS_AND/ANDTiming.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBZipFile.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBStringUtils.cpp"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.cpp"
