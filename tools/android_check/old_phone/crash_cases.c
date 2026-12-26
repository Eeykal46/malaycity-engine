// C, tools/android_check/old_phone/crash_cases.c: cara crash yang berbeza, dengan pengendali crash SEBENAR (platform/shared/system/mc_log.c +
// platform/android/cpp/mc_android_crash.c). Dibina jadi libmalaycity.so kecil dan dimuat oleh main.c.
#define _GNU_SOURCE
#include "mc_samp.h"
#include "mc_system.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

// --- bahagian platform yang tak diuji di sini
const char *mc_sys_name(void) { return "Android"; }
const char *mc_sys_os_version(void) { return "5.0"; }
const char *mc_sys_build(void) { return "0"; }
const char *mc_sys_model(void) { return "qemu"; }
void mc_sys_thread_name(char *out, size_t size) { snprintf(out, size, "test"); }
void mc_sys_log_line(const char *line) { (void)line; }
unsigned int mc_sys_memory_mb(void) { return 0; }
unsigned int mc_sys_memory_free_mb(void) { return 0; }
void mc_sys_log_header(FILE *out) { (void)out; }
void mc_samp_crash_report(int fd) { mc_write_fd(fd, "SA-MP part of the report\n"); }

#define STEP static __attribute__((noinline)) int
static volatile int zero;  // supaya compiler tak ganti panggilan terakhir dengan lompatan

STEP read_bad(int *p) { return *p + 1; }
STEP middle_step(int n) { return read_bad((int *)(long)(0x10 + zero)) * n + zero; }
STEP outer_step(int n) { return middle_step(n + 1) + 3 + zero; }

typedef int (*function)(int);
STEP jumps_to_null(int n)
{
    function volatile f = 0;
    return f(n) + 7 + zero;
}

STEP gives_up(int n)
{
    if (n)
        abort();
    return zero;
}

STEP never_ends(int n)
{
    char room[4096];
    if (zero)
        return 0;
    memset(room, n, sizeof(room));
    return never_ends(n + 1) + room[n & 4095];
}

STEP breaks_the_stack(int n)
{
#if defined(__aarch64__)
    __asm__ volatile("mov x9, #0x40\n mov sp, x9\n ldr x0, [x9]\n" ::: "x9", "x0");
#else
    __asm__ volatile("mov r9, #0x40\n mov sp, r9\n ldr r0, [r9]\n" ::: "r9", "r0");
#endif
    return n + zero;
}

static void *other_thread(void *p)
{
    mc_catch_crash_thread();
    outer_step((int)(long)p);
    return 0;
}

__attribute__((visibility("default"))) void run_case(const char *folder, int kind)
{
    mc_log_start(folder);
    pthread_t thread;
    switch (kind)
    {
    case 0: outer_step(2); break;
    case 1: jumps_to_null(2); break;
    case 2: gives_up(1); break;
    case 3: never_ends(1); break;
    case 4:
        pthread_create(&thread, 0, other_thread, (void *)5);
        pthread_join(thread, 0);
        break;
    case 5: breaks_the_stack(4); break;
    }
}
