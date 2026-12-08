// C, platform/ios/platform/mc_ios_sistem.c, iOS arm64.
// Folder rumah, model peranti, fail log dan pengendali crash. Pemain uji tanpa Mac: log dalam Documents boleh dibuka
// dan dikongsi terus dari app Files.
#include "mc_ios_sistem.h"

#include <CoreFoundation/CoreFoundation.h>
#include <execinfo.h>
#include <mach-o/dyld.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>
#include <sys/ucontext.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

static int LogFd = STDERR_FILENO;

int mc_ios_folder_rumah(char *buf, size_t size)
{
    CFURLRef url = CFCopyHomeDirectoryURL();
    if (url)
    {
        Boolean ok = CFURLGetFileSystemRepresentation(url, true, (UInt8 *)buf, (CFIndex)size);
        CFRelease(url);
        if (ok)
            return 1;
    }
    const char *home = getenv("HOME");
    if (!home || snprintf(buf, size, "%s", home) >= (int)size)
        return 0;
    return 1;
}

const char *mc_ios_model(void)
{
    static char model[64];
    if (!model[0])
    {
        struct utsname name;
        snprintf(model, sizeof(model), "%s", uname(&name) == 0 ? name.machine : "unknown");
    }
    return model;
}

static void tulis(const char *text)
{
    size_t len = strlen(text);
    while (len)
    {
        ssize_t n = write(LogFd, text, len);
        if (n <= 0)
            return;
        text += n;
        len -= (size_t)n;
    }
}

static const char *nama_isyarat(int sig)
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

// SA_RESETHAND: isyarat kedua ikut tindakan asal, jadi app tetap mati macam biasa (iOS masih tulis laporan crashnya)
static void pengendali_crash(int sig, siginfo_t *info, void *context)
{
    char line[256];
    snprintf(line, sizeof(line), "\n*** CRASH %s (%d), alamat %p, thread %p\n", nama_isyarat(sig), sig,
             info ? info->si_addr : NULL, (void *)pthread_self());
    tulis(line);
#if defined(__arm64__)
    ucontext_t *uc = (ucontext_t *)context;
    if (uc && uc->uc_mcontext)
    {
#if defined(__darwin_arm_thread_state64_get_pc)
        uintptr_t pc = (uintptr_t)__darwin_arm_thread_state64_get_pc(uc->uc_mcontext->__ss);
        uintptr_t lr = (uintptr_t)__darwin_arm_thread_state64_get_lr(uc->uc_mcontext->__ss);
        uintptr_t sp = (uintptr_t)__darwin_arm_thread_state64_get_sp(uc->uc_mcontext->__ss);
#else
        uintptr_t pc = (uintptr_t)uc->uc_mcontext->__ss.__pc;
        uintptr_t lr = (uintptr_t)uc->uc_mcontext->__ss.__lr;
        uintptr_t sp = (uintptr_t)uc->uc_mcontext->__ss.__sp;
#endif
        snprintf(line, sizeof(line), "pc %#lx  lr %#lx  sp %#lx\n", (unsigned long)pc, (unsigned long)lr,
                 (unsigned long)sp);
        tulis(line);
    }
#endif
    void *frames[64];
    int count = backtrace(frames, 64);
    backtrace_symbols_fd(frames, count, LogFd);
    tulis("*** tamat crash\n");
    if (sig == SIGABRT || sig == SIGTRAP)
        raise(sig);
}

void mc_ios_tangkap_crash_thread(void)
{
    stack_t ss;
    ss.ss_size = SIGSTKSZ;
    ss.ss_sp = malloc(ss.ss_size);
    ss.ss_flags = 0;
    if (ss.ss_sp && sigaltstack(&ss, NULL) != 0)
        free(ss.ss_sp);
}

void mc_ios_log_mula(const char *path)
{
    if (freopen(path, "w", stderr))
    {
        setvbuf(stderr, NULL, _IONBF, 0);
        dup2(fileno(stderr), STDOUT_FILENO);
        setvbuf(stdout, NULL, _IOLBF, 0);
        LogFd = fileno(stderr);
    }

    char masa[64];
    time_t now = time(NULL);
    strftime(masa, sizeof(masa), "%Y-%m-%d %H:%M:%S %z", localtime(&now));
    char versi[32] = "?";
    size_t size = sizeof(versi);
    if (sysctlbyname("kern.osproductversion", versi, &size, NULL, 0) != 0)
        strcpy(versi, "?");
    fprintf(stderr, "MALAYCITY iOS | %s | %s | iOS %s\n", masa, mc_ios_model(), versi);
    // alamat muat binari: untuk tukar alamat dalam backtrace kepada nama fungsi (atos/llvm-symbolizer)
    fprintf(stderr, "binari %s dimuat di %p (slide %#lx)\n", _dyld_get_image_name(0), (void *)_dyld_get_image_header(0),
            (unsigned long)_dyld_get_image_vmaddr_slide(0));

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = pengendali_crash;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&action.sa_mask);
    const int signals[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP};
    for (unsigned int i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
        sigaction(signals[i], &action, NULL);
    mc_ios_tangkap_crash_thread();
}
