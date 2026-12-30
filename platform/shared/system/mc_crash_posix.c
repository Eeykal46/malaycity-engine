// C, platform/shared/system/mc_crash_posix.c, iOS dan Android armeabi-v7a + arm64-v8a.
// Pengendali crash dengan isyarat POSIX. Laporan sendiri ditulis oleh mc_log_crash (mc_log.c), sama untuk semua platform. Windows tiada
// isyarat: platform/pc/cpp/mc_pc_crash.c.
#include "mc_system.h"

#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *signal_name(int sig)
{
    switch (sig)
    {
    case SIGSEGV: return "SIGSEGV";
    case SIGBUS: return "SIGBUS";
    case SIGILL: return "SIGILL";
    case SIGFPE: return "SIGFPE";
    case SIGABRT: return "SIGABRT";
    case SIGTRAP: return "SIGTRAP";
    default: return "?";
    }
}

static const int CrashSignals[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP};
#define MC_CRASH_SIGNALS (int)(sizeof(CrashSignals) / sizeof(CrashSignals[0]))
static struct sigaction OldActions[MC_CRASH_SIGNALS];

// Tindanan penuh atau rosak: pembaca jejak fungsi sendiri boleh crash, dan isyarat kedua dalam pengendali menamatkan app tanpa
// laporan. Jadi semasa ia membaca, isyarat kedua melompat balik ke sini dan laporan diteruskan dengan apa yang dah dijumpai.
static sigjmp_buf Rescue;

static void rescue_handler(int sig)
{
    (void)sig;
    siglongjmp(Rescue, 1);
}

static int safe_backtrace(void *context, void **frames, int max)
{
    struct sigaction rescue, old_segv, old_bus;
    sigset_t faults, before;
    memset(&rescue, 0, sizeof(rescue));
    rescue.sa_handler = rescue_handler;
    rescue.sa_flags = SA_ONSTACK | SA_NODEFER;
    sigemptyset(&rescue.sa_mask);
    sigaction(SIGSEGV, &rescue, &old_segv);
    sigaction(SIGBUS, &rescue, &old_bus);
    sigemptyset(&faults);
    sigaddset(&faults, SIGSEGV);
    sigaddset(&faults, SIGBUS);
    pthread_sigmask(SIG_UNBLOCK, &faults, &before);
    memset(frames, 0, sizeof(frames[0]) * (size_t)max);
    volatile int count = 0;
    if (sigsetjmp(Rescue, 0) == 0)
        count = mc_sys_backtrace(context, frames, max);
    else
        while (count < max && (count == 0 || frames[count]))
            count++;
    pthread_sigmask(SIG_SETMASK, &before, NULL);
    sigaction(SIGSEGV, &old_segv, NULL);
    sigaction(SIGBUS, &old_bus, NULL);
    return count;
}

// SA_RESETHAND: isyarat kedua ikut tindakan asal, jadi app tetap mati macam biasa (OS masih tulis laporan crashnya). Kalau sudah
// ada pengendali sebelum kita (Android: debuggerd + ART), ia dipasang semula supaya dia dapat giliran lepas kita.
static void crash_handler(int sig, siginfo_t *info, void *context)
{
    static volatile int busy;
    if (__sync_lock_test_and_set(&busy, 1))
        sleep(5);  // thread lain sedang menulis laporannya (jarang): jangan bercampur
    char kind[32];
    snprintf(kind, sizeof(kind), "%s (%d)", signal_name(sig), sig);
    mc_log_crash(kind, info ? info->si_addr : NULL, context, safe_backtrace);
    for (int i = 0; i < MC_CRASH_SIGNALS; i++)
        if (CrashSignals[i] == sig)
            sigaction(sig, &OldActions[i], NULL);
    if (sig == SIGABRT || sig == SIGTRAP)
        raise(sig);
}

void mc_catch_crash_thread(void)
{
    stack_t ss;
    memset(&ss, 0, sizeof(ss));
    ss.ss_size = SIGSTKSZ > 65536 ? SIGSTKSZ : 65536;  // SIGSTKSZ Android cuma 8-16 KiB, laporan crash perlu lebih
    ss.ss_sp = malloc(ss.ss_size);
    ss.ss_flags = 0;
    if (ss.ss_sp && sigaltstack(&ss, NULL) != 0)
        free(ss.ss_sp);
}

void mc_crash_install(void)
{
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = crash_handler;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&action.sa_mask);
    for (int i = 0; i < MC_CRASH_SIGNALS; i++)
        sigaction(CrashSignals[i], &action, &OldActions[i]);
}
