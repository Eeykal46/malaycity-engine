// C11, tools/pc/samp_bot/windows.c, Windows: fungsi POSIX mc_pc_posix.h untuk samp_bot.exe (dalam malaycity.exe: platform/pc/cpp/mc_pc_system.c).
#include <windows.h>

#include <errno.h>
#include <sys/time.h>

int mc_pc_rename(const char *from, const char *to)
{
    if (MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING))
        return 0;
    errno = EACCES;
    return -1;
}

int mc_pc_usleep(unsigned int us)
{
    Sleep((us + 999) / 1000);
    return 0;
}

int mc_pc_gettimeofday(struct timeval *tv, void *zone)
{
    static LARGE_INTEGER frequency;
    LARGE_INTEGER now;
    (void)zone;
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&now);
    tv->tv_sec = (long)(now.QuadPart / frequency.QuadPart);
    tv->tv_usec = (long)(now.QuadPart % frequency.QuadPart * 1000000 / frequency.QuadPart);
    return 0;
}

long mc_pc_thread_id(void)
{
    return (long)GetCurrentThreadId();
}

long mc_pc_sysconf(int name)
{
    (void)name;
    return -1;
}
