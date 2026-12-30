// C, platform/shared/system/mc_log.c, semua platform (iOS, Android armeabi-v7a + arm64-v8a).
// Fail log dan pengendali crash, ditulis sekali untuk semua platform. Pemain uji tanpa komputer: log.txt duduk dalam folder data
// app yang boleh dibuka terus dari telefon (iOS: app Files; Android: app Files / pemilih fail, "MALAYCITY"). Pengesan crash
// (16 Dis 2026): setiap crash juga ditambah ke crash.txt (tak dipadam bila app dibuka semula) dengan nama fungsi + konteks SA-MP
// (mc_samp_crash_report: fasa, rangkaian, peringkat bingkai, RPC / paket terakhir, log terakhir).
// Yang memang lain ikut platform (model, memori, daftar CPU, backtrace): fungsi mc_sys_* (mc_system.h).
#include "mc_system.h"
#include "mc_audio.h"
#include "mc_samp.h"

#include <fcntl.h>
#include <pthread.h>
#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

static int LogFd = STDERR_FILENO;
static char CrashPath[1024];   // <folder>/crash.txt (dibuka masa crash, O_APPEND)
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

static void LogLine(const char *tag, const char *fmt, va_list args)
{
    char line[2048];
    char thread[32];
    mc_sys_thread_name(thread, sizeof(thread));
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
    line[len] = 0;
    mc_sys_log_line(line);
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

void mc_log(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    LogLine(NULL, fmt, args);
    va_end(args);
}

void mc_log_android(int prio, const char *tag, const char *fmt, ...)
{
    (void)prio;
    va_list args;
    va_start(args, fmt);
    LogLine(tag, fmt, args);
    va_end(args);
}

void mc_log_text(const char *text)
{
    mc_log("%s", text ? text : "");
}

// Bunyi (platform/shared/openal): log OpenAL Soft + backend SDL
void mc_audio_log(const char *text)
{
    mc_log("%s", text ? text : "");
}

// SA-MP (source/samp): baris log "[SAMP] ..."
void mc_samp_platform_log(const char *line)
{
    mc_log("%s", line ? line : "");
}

void mc_write_fd(int fd, const char *text)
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

static const int CrashSignals[] = {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT, SIGTRAP};
#define MC_CRASH_SIGNALS (int)(sizeof(CrashSignals) / sizeof(CrashSignals[0]))
static struct sigaction OldActions[MC_CRASH_SIGNALS];

// Satu laporan crash ke fd (log.txt atau crash.txt), dua bahagian. Bahagian pertama (jenis, alamat, daftar CPU) tak baca tindanan
// langsung, jadi ia sentiasa sempat ditulis. Nama fungsi dari jadual simbol binari (binari dalam app tak dibuang simbol: nama C++
// bercampur, c++filt untuk baca), ofset dalam binari di sebelahnya.
static void crash_write_place(int fd, int sig, siginfo_t *info, void *context)
{
    char line[360], thread[32];
    mc_sys_thread_name(thread, sizeof(thread));
    snprintf(line, sizeof(line), "\n*** CRASH %s (%d), address %p, thread %s (%p), %.1f s after the app started (%s), build %s, %s\n",
             signal_name(sig), sig, info ? info->si_addr : NULL, thread, (void *)pthread_self(), SecondsSinceStart(), StartText,
             mc_sys_build(), mc_sys_model());
    mc_write_fd(fd, line);
    mc_sys_crash_registers(fd, context);
}

static void crash_write_functions(int fd, void **frames, int count)
{
    mc_write_fd(fd, "functions, newest first (the app's own are the ones with a function name):\n");
    mc_sys_write_frames(fd, frames, count);
    mc_samp_crash_report(fd);
    mc_write_fd(fd, "*** end of crash\n");
}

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
    void *frames[64];
    const int fd = CrashPath[0] ? open(CrashPath, O_WRONLY | O_CREAT | O_APPEND, 0644) : -1;
    crash_write_place(LogFd, sig, info, context);
    if (fd >= 0)
        crash_write_place(fd, sig, info, context);
    const int count = safe_backtrace(context, frames, 64);
    crash_write_functions(LogFd, frames, count);
    if (fd >= 0)
    {
        crash_write_functions(fd, frames, count);
        close(fd);
    }
    for (int i = 0; i < MC_CRASH_SIGNALS; i++)
        if (CrashSignals[i] == sig)
            sigaction(sig, &OldActions[i], NULL);
    if (sig == SIGABRT || sig == SIGTRAP)
        raise(sig);
}

static void crash_text_write(int fd, const char *text)
{
    char line[320];
    snprintf(line, sizeof(line), "\n*** CRASH outside C++, %.1f s after the app started (%s), build %s, %s\n", SecondsSinceStart(),
             StartText, mc_sys_build(), mc_sys_model());
    mc_write_fd(fd, line);
    mc_write_fd(fd, text);
    mc_write_fd(fd, "\n");
    mc_samp_crash_report(fd);
    mc_write_fd(fd, "*** end of crash\n");
}

void mc_log_crash_text(const char *text)
{
    crash_text_write(LogFd, text ? text : "?");
    const int fd = CrashPath[0] ? open(CrashPath, O_WRONLY | O_CREAT | O_APPEND, 0644) : -1;
    if (fd >= 0)
    {
        crash_text_write(fd, text ? text : "?");
        close(fd);
    }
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

// log run lepas: nombor 1 = log_previous.txt (run sebelum ni), 2 = log_previous_2.txt, ...
static void old_log_path(char *out, size_t size, const char *folder, int number)
{
    if (number <= 1)
        snprintf(out, size, "%s/log_previous.txt", folder);
    else
        snprintf(out, size, "%s/log_previous_%d.txt", folder, number);
}

void mc_log_start(const char *folder)
{
    clock_gettime(CLOCK_MONOTONIC, &LogStart);
    char path[1024], from[1024], to[1024];
    snprintf(path, sizeof(path), "%s/log.txt", folder);
    for (int i = MC_OLD_LOGS; i > 1; i--)  // yang paling lama ditindih
    {
        old_log_path(from, sizeof(from), folder, i - 1);
        old_log_path(to, sizeof(to), folder, i);
        rename(from, to);
    }
    old_log_path(to, sizeof(to), folder, 1);
    rename(path, to);
    if (freopen(path, "w", stderr))
    {
        setvbuf(stderr, NULL, _IONBF, 0);
#ifndef __ANDROID__  // sesetengah pemacu GPU Android tulis berpuluh baris ke stdout setiap shader
        dup2(fileno(stderr), STDOUT_FILENO);
        setvbuf(stdout, NULL, _IOLBF, 0);
#endif
        LogFd = fileno(stderr);
    }

    char time_text[64];
    time_t now = time(NULL);
    strftime(time_text, sizeof(time_text), "%Y-%m-%d %H:%M:%S %z", localtime(&now));
    snprintf(StartText, sizeof(StartText), "%s", time_text);
    fprintf(stderr, "MALAYCITY %s | %s | %s | %s %s | build %s\n", mc_sys_name(), time_text, mc_sys_model(), mc_sys_name(),
            mc_sys_os_version(), mc_sys_build());
    fprintf(stderr, "older logs in the same folder: log_previous.txt (last run), log_previous_2.txt ... log_previous_%d.txt\n",
            MC_OLD_LOGS);
    mc_sys_log_header(stderr);

    // pengesan crash: crash.txt sebelah log.txt, kekal antara run (> 512 KB = disimpan sebagai crash_old.txt)
    struct stat st;
    snprintf(CrashPath, sizeof(CrashPath), "%s/crash.txt", folder);
    if (stat(CrashPath, &st) == 0)
    {
        if (st.st_size > 512 * 1024)
        {
            snprintf(to, sizeof(to), "%s/crash_old.txt", folder);
            rename(CrashPath, to);
            fprintf(stderr, "crash.txt was %lld bytes: moved to crash_old.txt\n", (long long)st.st_size);
        }
        else
            fprintf(stderr, "crash.txt: %lld bytes from earlier crashes (send it together with log_previous.txt)\n",
                    (long long)st.st_size);
    }
    // nama fungsi dalam laporan: tepat kalau fungsi static pun dijumpai (jadual simbol penuh dalam binari)
    char name[128];
    if (mc_sys_symbols_exact((const void *)crash_handler, name, sizeof(name)))
        fprintf(stderr, "crash reports: function names exact (symbol table in the binary, test %s)\n", name);
    else
        fprintf(stderr, "crash reports: function names NOT exact (nearest exported symbol %s): send the build number\n", name);

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = crash_handler;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
    sigemptyset(&action.sa_mask);
    for (int i = 0; i < MC_CRASH_SIGNALS; i++)
        sigaction(CrashSignals[i], &action, &OldActions[i]);
    mc_catch_crash_thread();
}
