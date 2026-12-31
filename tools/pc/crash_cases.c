// C, tools/pc/crash_cases.c, Windows: cara crash yang berbeza, dengan pengendali crash SEBENAR (platform/shared/system/mc_log.c +
// platform/pc/cpp/mc_pc_crash.c + mc_pc_system.c). Dibina jadi malaycity.exe kecil oleh crash_check.py. Padanan
// tools/android_check/old_phone/crash_cases.c.
//   malaycity.exe <folder log> <jenis>
#include "mc_pc.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <windows.h>

#include <assert.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

void mc_samp_crash_report(int fd) { mc_write_fd(fd, "SA-MP part of the report\n"); }

#define STEP static __attribute__((noinline)) int
static volatile int zero;  // supaya compiler tak ganti panggilan terakhir dengan lompatan

STEP read_bad(int *p) { return *p + 1; }
STEP middle_step(int n) { return read_bad((int *)(intptr_t)(0x10 + zero)) * n + zero; }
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

STEP fails_an_assert(int n)
{
    assert(n == 0);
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

// EBP rosak (kod sistem dan pemacu GPU guna EBP untuk benda lain): jejak mesti dicari dalam tindanan
STEP loses_the_frame(int n)
{
#ifdef _WIN64
    __asm__ volatile("movq $0x44, %%rbp\n movl (%%rbp), %%eax\n" ::: "eax");
#else
    __asm__ volatile("movl $0x44, %%ebp\n movl (%%ebp), %%eax\n" ::: "eax");
#endif
    return n + zero;
}
STEP before_the_loss(int n) { return loses_the_frame(n + 1) + 5 + zero; }

STEP copies_from_nothing(int n)  // crash dalam DLL sistem (ucrtbase.dll)
{
    char room[64];
    void *(*volatile copy)(void *, const void *, size_t) = (void *(*)(void *, const void *, size_t))(void *)GetProcAddress(
        GetModuleHandleA("ucrtbase.dll"), "memcpy");
    copy(room, (const void *)(intptr_t)(0x20 + zero), (size_t)(n + 40));
    return room[n] + zero;
}

static void *other_thread(void *p)
{
    mc_catch_crash_thread();
    outer_step((int)(intptr_t)p);
    return 0;
}

static void *thread_out_of_stack(void *p)
{
    mc_catch_crash_thread();
    never_ends((int)(intptr_t)p);
    return 0;
}

STEP refused_by_the_c_library(int n)  // bukan crash: dicatat, dan program terus
{
    setvbuf(stdout, NULL, _IOLBF, 1);
    return n + zero;
}

// Bukan crash di telefon (ARM), jadi bukan crash di sini: hasil 0, baki = nombor asal
STEP divides_by_zero(int n)
{
    volatile int by = zero, number = n;
    volatile short by_short = (short)zero, short_number = (short)n;
    volatile unsigned char by_byte = (unsigned char)zero, byte_number = (unsigned char)n;
    volatile long long by_long = zero, long_number = n;
    int memory[4] = {n, zero, zero, zero};
    volatile int where = 2;
    unsigned char quotient, rest;
    __asm__ volatile("movzbl %2, %%eax\n divb %3\n movb %%al, %0\n movb %%ah, %1" : "=m"(quotient), "=m"(rest) : "m"(byte_number), "m"(by_byte)
                     : "eax");
    volatile int lowest = -2147483647 - 1, minus = -1;
    mc_log("results: %d %d | %d %d | %u %u | %d | %d %d", number / by, number % by, short_number / by_short, short_number % by_short, quotient,
           rest, (int)(long_number / by_long), memory[0] / memory[where], memory[0] % memory[where + zero]);
    mc_log("smallest number: %d %d", lowest / minus, lowest % minus);
    return zero;
}

// Game beku: thread utama tersekat, thread lain menunggu. Log mesti ada jejak kedua-duanya, dan app tak ditutup
static volatile LONG Go;
STEP stuck_here(int seconds)
{
    const ULONGLONG end = GetTickCount64() + (ULONGLONG)seconds * 1000;
    volatile unsigned work = 0;
    while (GetTickCount64() < end)
        work++;
    return zero;
}

STEP waits_for_a_signal(HANDLE never)
{
    while (!Go)
        WaitForSingleObject(never, 500);
    return zero;
}

static void *waiting_thread(void *p)
{
    waits_for_a_signal(p);
    return 0;
}

int main(int count, char **arg)
{
    if (count < 3)
        return 1;
    mc_pc_start();
    mc_log_start(arg[1]);
    pthread_t thread;
    switch (atoi(arg[2]))
    {
    case 0: outer_step(2); break;
    case 1: jumps_to_null(2); break;
    case 2: gives_up(1); break;
    case 3: never_ends(1); break;
    case 4:
        pthread_create(&thread, 0, other_thread, (void *)5);
        pthread_join(thread, 0);
        break;
    case 5: before_the_loss(4); break;
    case 6: copies_from_nothing(3); break;
    case 7: fails_an_assert(1); break;
    case 8:
        pthread_create(&thread, 0, thread_out_of_stack, (void *)5);
        pthread_join(thread, 0);
        break;
    case 9:
        refused_by_the_c_library(1);
        mc_log("still running");
        break;
    case 10:
        for (int i = 0; i < 3; i++)
            divides_by_zero(70 + i);
        mc_log("still running");
        break;
    case 11:
        pthread_create(&thread, 0, waiting_thread, CreateEventW(NULL, FALSE, FALSE, NULL));
        mc_pc_name_thread(pthread_gethandle(thread), "Waiting");
        mc_pc_frame();
        stuck_here(18);
        mc_pc_frame();
        Sleep(2500);
        Go = 1;
        pthread_join(thread, 0);
        mc_log("still running");
        break;
    }
    return 0;
}
