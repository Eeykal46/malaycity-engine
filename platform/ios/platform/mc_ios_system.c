// C, platform/ios/platform/mc_ios_system.c, iOS arm64.
// Folder rumah, model peranti, fail log dan pengendali crash. Pemain uji tanpa Mac: log dalam Documents boleh dibuka
// dan dikongsi terus dari app Files. Pengesan crash (16 Dis 2026): setiap crash juga ditambah ke Documents/crash.txt
// (tak dipadam bila app dibuka semula) dengan nama fungsi (jadual simbol binari, dladdr) + konteks SA-MP
// (mc_samp_crash_report: fasa, rangkaian, peringkat bingkai, RPC / paket terakhir, log terakhir).
#include "mc_ios_system.h"
#include "mc_audio.h"
#include "mc_samp.h"

#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <execinfo.h>
#include <fcntl.h>
#include <mach-o/dyld.h>
#include <mach/mach.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <os/proc.h>
#include <pthread.h>
#include <stdarg.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/sysctl.h>
#include <sys/ucontext.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

static int LogFd = STDERR_FILENO;
static char CrashPath[1024];   // Documents/crash.txt (dibuka masa crash, O_APPEND)
static char BuildText[32] = "?";   // CFBundleVersion = nombor run CI iOS
static char StartText[64] = "?";
static pthread_mutex_t LogLock = PTHREAD_MUTEX_INITIALIZER;
static struct timespec LogStart;
static unsigned long long LogBytes;
#define MC_LOG_MAX_BYTES (64ULL * 1024 * 1024)

static double SecondsSinceStart(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    return (double)(now.tv_sec - LogStart.tv_sec) + (now.tv_nsec - LogStart.tv_nsec) / 1e9;
}

static void ThreadName(char *out, size_t size)
{
    if (pthread_main_np())
    {
        snprintf(out, size, "main");
        return;
    }
    if (pthread_getname_np(pthread_self(), out, size) != 0 || !out[0])
    {
        uint64_t id = 0;
        pthread_threadid_np(NULL, &id);
        snprintf(out, size, "t%llu", (unsigned long long)id);
    }
}

static void LogLine(const char *tag, const char *fmt, va_list args)
{
    char line[2048];
    char thread[32];
    ThreadName(thread, sizeof(thread));
    int n = snprintf(line, sizeof(line), "[%9.3f %-12.12s] %s%s", SecondsSinceStart(), thread, tag ? tag : "",
                     tag ? ": " : "");
    if (n < 0 || n >= (int)sizeof(line))
        return;
    int m = vsnprintf(line + n, sizeof(line) - n, fmt, args);
    if (m < 0)
        return;
    size_t len = (size_t)n + (size_t)m;
    if (len > sizeof(line) - 2)
        len = sizeof(line) - 2;
    while (len && line[len - 1] == '\n')
        len--;
    line[len++] = '\n';
    pthread_mutex_lock(&LogLock);
    if (LogBytes < MC_LOG_MAX_BYTES)
    {
        LogBytes += len;
        if (LogBytes >= MC_LOG_MAX_BYTES)
        {
            static const char full_msg[] = "*** log full (64 MB), further lines are not written\n";
            write(LogFd, full_msg, sizeof(full_msg) - 1);
        }
        else
            write(LogFd, line, len);
    }
    pthread_mutex_unlock(&LogLock);
}

void mc_ios_log(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    LogLine(NULL, fmt, args);
    va_end(args);
}

void mc_ios_log_android(int prio, const char *tag, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    LogLine(tag, fmt, args);
    va_end(args);
}

void mc_ios_log_text(const char *text)
{
    mc_ios_log("%s", text ? text : "");
}

// Bunyi (platform/shared/openal): log OpenAL Soft + backend SDL
void mc_audio_log(const char *text)
{
    mc_ios_log("%s", text ? text : "");
}

// SA-MP (mc/samp): baris log "[SAMP] ..."
void mc_samp_platform_log(const char *line)
{
    mc_ios_log("%s", line ? line : "");
}

// SA-MP (mc/samp) /q /quit: tutup app macam butang keluar launcher (MCBridge exitApp). _exit: thread game, render dan
// audio masih jalan, jadi tiada pemusnah statik; log sudah ditulis terus (write) dan server sudah diberitahu.
void mc_samp_platform_quit(void)
{
    mc_ios_log("[SAMP] /quit: closing the app");
    _exit(0);
}

// SA-MP (mc/samp): fail dalam MalayCity.app/assets/ (contoh fon nametag mcui/f/LiberationSans-Bold.ttf)
void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    char full[1024];
    if (!path || !mc_ios_folder_app(full, sizeof(full)))
        return NULL;
    const size_t n = strlen(full);
    snprintf(full + n, sizeof(full) - n, "/assets/%s", path);
    FILE *f = fopen(full, "rb");
    if (!f)
        return NULL;
    void *buf = NULL;
    long len = 0;
    if (fseek(f, 0, SEEK_END) == 0 && (len = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0)
    {
        buf = malloc((size_t)len);
        if (buf && fread(buf, 1, (size_t)len, f) != (size_t)len)
        {
            free(buf);
            buf = NULL;
        }
    }
    fclose(f);
    if (buf && size)
        *size = (size_t)len;
    return buf;
}

unsigned int mc_ios_memory_mb(void)
{
    task_vm_info_data_t info;
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&info, &count) != KERN_SUCCESS)
        return 0;
    return (unsigned int)(info.phys_footprint / (1024 * 1024));
}

unsigned int mc_ios_memory_free_mb(void)
{
    return (unsigned int)(os_proc_available_memory() / (1024 * 1024));
}

int mc_ios_home_folder(char *buf, size_t size)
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

int mc_ios_folder_app(char *buf, size_t size)
{
    CFBundleRef bundle = CFBundleGetMainBundle();
    CFURLRef url = bundle ? CFBundleCopyResourcesDirectoryURL(bundle) : NULL;
    if (!url)
        return 0;
    Boolean ok = CFURLGetFileSystemRepresentation(url, true, (UInt8 *)buf, (CFIndex)size);
    CFRelease(url);
    return ok ? 1 : 0;
}

void mc_ios_on_main_thread(void (*call)(void *), void *argument)
{
    dispatch_async_f(dispatch_get_main_queue(), argument, call);
}

// fungsi @autoreleasepool dalam libobjc (tiada dalam header awam)
void *objc_autoreleasePoolPush(void);
void objc_autoreleasePoolPop(void *pool);

int mc_ios_present_after(unsigned int renderbuffer, double seconds)
{
    void *pool = objc_autoreleasePoolPush();
    id context = ((id (*)(id, SEL))objc_msgSend)((id)objc_getClass("EAGLContext"), sel_registerName("currentContext"));
    const int done = context && ((BOOL (*)(id, SEL, unsigned long, double))objc_msgSend)(
                                    context, sel_registerName("presentRenderbuffer:afterMinimumDuration:"), renderbuffer, seconds);
    objc_autoreleasePoolPop(pool);
    return done;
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

static void write_fd(int fd, const char *text)
{
    size_t len = strlen(text);
    while (len)
    {
        ssize_t n = write(fd, text, len);
        if (n <= 0)
            return;
        text += n;
        len -= (size_t)n;
    }
}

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

// Satu laporan crash ke fd (log.txt atau crash.txt). Fungsi: backtrace_symbols_fd = dladdr atas jadual simbol binari
// (binari dalam IPA tak dibuang simbol: nama C++ bercampur, c++filt untuk baca), "MalayCity + N" = ofset dalam app.
static void crash_write(int fd, int sig, siginfo_t *info, void *context, void **frames, int count)
{
    char line[320];
    snprintf(line, sizeof(line), "\n*** CRASH %s (%d), address %p, thread %p, %.1f s after the app started (%s), build %s, %s\n",
             signal_name(sig), sig, info ? info->si_addr : NULL, (void *)pthread_self(), SecondsSinceStart(), StartText,
             BuildText, mc_ios_model());
    write_fd(fd, line);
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
        snprintf(line, sizeof(line), "pc %#lx  lr %#lx  sp %#lx  (binary slide %#lx)\n", (unsigned long)pc,
                 (unsigned long)lr, (unsigned long)sp, (unsigned long)_dyld_get_image_vmaddr_slide(0));
        write_fd(fd, line);
    }
#else
    (void)context;
#endif
    write_fd(fd, "functions, newest first (MalayCity = this app):\n");
    backtrace_symbols_fd(frames, count, fd);
    mc_samp_crash_report(fd);
    write_fd(fd, "*** end of crash\n");
}

// SA_RESETHAND: isyarat kedua ikut tindakan asal, jadi app tetap mati macam biasa (iOS masih tulis laporan crashnya)
static void crash_handler(int sig, siginfo_t *info, void *context)
{
    void *frames[64];
    const int count = backtrace(frames, 64);
    crash_write(LogFd, sig, info, context, frames, count);
    const int fd = CrashPath[0] ? open(CrashPath, O_WRONLY | O_CREAT | O_APPEND, 0644) : -1;
    if (fd >= 0)
    {
        crash_write(fd, sig, info, context, frames, count);
        close(fd);
    }
    if (sig == SIGABRT || sig == SIGTRAP)
        raise(sig);
}

void mc_ios_catch_crash_thread(void)
{
    stack_t ss;
    ss.ss_size = SIGSTKSZ;
    ss.ss_sp = malloc(ss.ss_size);
    ss.ss_flags = 0;
    if (ss.ss_sp && sigaltstack(&ss, NULL) != 0)
        free(ss.ss_sp);
}

void mc_ios_log_start(const char *path, const char *previous_path)
{
    clock_gettime(CLOCK_MONOTONIC, &LogStart);
    rename(path, previous_path);
    if (freopen(path, "w", stderr))
    {
        setvbuf(stderr, NULL, _IONBF, 0);
        dup2(fileno(stderr), STDOUT_FILENO);
        setvbuf(stdout, NULL, _IOLBF, 0);
        LogFd = fileno(stderr);
    }

    char time_text[64];
    time_t now = time(NULL);
    strftime(time_text, sizeof(time_text), "%Y-%m-%d %H:%M:%S %z", localtime(&now));
    char version[32] = "?";
    size_t size = sizeof(version);
    if (sysctlbyname("kern.osproductversion", version, &size, NULL, 0) != 0)
        strcpy(version, "?");
    snprintf(StartText, sizeof(StartText), "%s", time_text);
    CFStringRef build = (CFStringRef)CFBundleGetValueForInfoDictionaryKey(CFBundleGetMainBundle(), CFSTR("CFBundleVersion"));
    if (!build || CFGetTypeID(build) != CFStringGetTypeID() ||
        !CFStringGetCString(build, BuildText, sizeof(BuildText), kCFStringEncodingUTF8))
        strcpy(BuildText, "?");
    fprintf(stderr, "MALAYCITY iOS | %s | %s | iOS %s | build %s\n", time_text, mc_ios_model(), version, BuildText);
    fprintf(stderr, "previous run log: %s\n", previous_path);
    // alamat muat binari: untuk tukar alamat dalam backtrace kepada nama fungsi (atos/llvm-symbolizer)
    fprintf(stderr, "binary %s loaded at %p (slide %#lx)\n", _dyld_get_image_name(0), (void *)_dyld_get_image_header(0),
            (unsigned long)_dyld_get_image_vmaddr_slide(0));
    fprintf(stderr, "app memory %u MB, free before the iOS limit %u MB\n", mc_ios_memory_mb(), mc_ios_memory_free_mb());

    // pengesan crash: Documents/crash.txt sebelah log.txt, kekal antara run (> 512 KB = disimpan sebagai crash_old.txt)
    const char *slash = strrchr(path, '/');
    const size_t dir = slash ? (size_t)(slash - path + 1) : 0;
    if (dir + sizeof("crash_old.txt") < sizeof(CrashPath))
    {
        memcpy(CrashPath, path, dir);
        strcpy(CrashPath + dir, "crash.txt");
        struct stat st;
        if (stat(CrashPath, &st) == 0)
        {
            if (st.st_size > 512 * 1024)
            {
                char old[sizeof(CrashPath)];
                memcpy(old, path, dir);
                strcpy(old + dir, "crash_old.txt");
                rename(CrashPath, old);
                fprintf(stderr, "crash.txt was %lld bytes: moved to crash_old.txt\n", (long long)st.st_size);
            }
            else
                fprintf(stderr, "crash.txt: %lld bytes from earlier crashes (send it together with log_sebelum.txt)\n",
                        (long long)st.st_size);
        }
    }
    // nama fungsi dalam laporan: tepat kalau dladdr jumpa fungsi static (jadual simbol penuh dalam binari)
    Dl_info di;
    memset(&di, 0, sizeof(di));
    if (dladdr((const void *)crash_handler, &di) && di.dli_sname && di.dli_saddr == (void *)crash_handler)
        fprintf(stderr, "crash reports: function names exact (symbol table in the binary, test %s)\n", di.dli_sname);
    else
        fprintf(stderr, "crash reports: function names NOT exact (nearest exported symbol %s): send the build number\n",
                di.dli_sname ? di.dli_sname : "none");

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = crash_handler;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&action.sa_mask);
    const int signals[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP};
    for (unsigned int i = 0; i < sizeof(signals) / sizeof(signals[0]); i++)
        sigaction(signals[i], &action, NULL);
    mc_ios_catch_crash_thread();
}
