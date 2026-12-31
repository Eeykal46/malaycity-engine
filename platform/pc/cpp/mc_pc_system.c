// C, platform/pc/cpp/mc_pc_system.c, Windows (PC).
// Bahagian PC untuk log (platform/shared/system/mc_log.c, fungsi mc_sys_* dalam mc_system.h): nama PC, versi Windows, memori, GPU; folder
// app; fail dalam assets/; dan fungsi POSIX dalam include/mc_pc_posix.h yang Windows buat lain.
#include "mc_pc.h"
#include "mc_pc_random.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <winsock2.h>
#include <windows.h>

#include <cpuid.h>
#include <d3d9.h>
#include <fcntl.h>
#include <pthread.h>
#include <psapi.h>
#include <stdint.h>
#include <sys/time.h>
#include <timeapi.h>

#undef rename
#undef usleep
#undef gettimeofday
#undef gettid
#undef sysconf

#ifndef MC_BUILD
#define MC_BUILD "0"
#endif

static DWORD MainThread;
static LARGE_INTEGER ClockRate, ClockStart;
static int64_t ClockStartUs;  // masa Unix (mikrosaat) bila ClockStart dibaca

// ---- fungsi POSIX (mc_pc_posix.h)

int mc_pc_rename(const char *from, const char *to)
{
    if (MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING))
        return 0;
    const DWORD error = GetLastError();
    errno = error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? ENOENT : EACCES;
    return -1;
}

long mc_pc_thread_id(void)
{
    return (long)GetCurrentThreadId();
}

long mc_pc_sysconf(int name)
{
    if (name == _SC_PAGESIZE)
        return 4096;
    MEMORYSTATUSEX m;
    m.dwLength = sizeof(m);
    return name == _SC_PHYS_PAGES && GlobalMemoryStatusEx(&m) ? (long)(m.ullTotalPhys / 4096) : -1;
}

static int64_t clock_us(void)
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    const int64_t ticks = now.QuadPart - ClockStart.QuadPart;
    return ClockStartUs + ticks / ClockRate.QuadPart * 1000000 + ticks % ClockRate.QuadPart * 1000000 / ClockRate.QuadPart;
}

int mc_pc_gettimeofday(struct timeval *tv, void *zone)
{
    (void)zone;
    const int64_t us = clock_us();
    tv->tv_sec = (long)(us / 1000000);
    tv->tv_usec = (long)(us % 1000000);
    return 0;
}

// Pemasa resolusi tinggi (Windows 10 1803 ke atas). Yang lama: Sleep, tepat 1-2 ms sebab timeBeginPeriod(1).
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif

int mc_pc_usleep(unsigned int us)
{
    static __thread HANDLE timer;
    static __thread int tried;
    if (!us)
    {
        SwitchToThread();
        return 0;
    }
    if (!tried)
    {
        tried = 1;
        timer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    }
    LARGE_INTEGER due;
    due.QuadPart = -(LONGLONG)us * 10;
    if (timer && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE))
        WaitForSingleObject(timer, INFINITE);
    else
        Sleep(us < 1000 ? 1 : us / 1000);
    return 0;
}

// rand() 31 bit untuk game (mc_pc_random.h): lrand48 POSIX, satu keadaan untuk semua thread
static volatile LONGLONG RandomState = 0x1234ABCD330ELL;

void mc_pc_srand(unsigned int seed)
{
    InterlockedExchange64(&RandomState, (LONGLONG)seed << 16 | 0x330E);
}

int mc_pc_rand(void)
{
    LONGLONG before, after;
    do
    {
        before = RandomState;  // boleh terbaca separuh di 32-bit: tukar di bawah gagal, dan dibaca semula
        after = (LONGLONG)(((ULONGLONG)before * 0x5DEECE66DULL + 0xB) & 0xFFFFFFFFFFFFULL);
    } while (InterlockedCompareExchange64(&RandomState, after, before) != before);
    return (int)(after >> 17);
}

// ---- mula dan tamat

// Panggilan pustaka C dengan nilai yang UCRT tolak (contoh setvbuf saiz 0): pustaka C telefon pulangkan ralat, UCRT tutup app terus.
// Catat, kemudian biar fungsi tu pulangkan ralatnya.
static void invalid_parameter(const wchar_t *expression, const wchar_t *function, const wchar_t *file, unsigned int line, uintptr_t reserved)
{
    (void)expression;
    (void)function;
    (void)file;
    (void)line;
    (void)reserved;
    static LONG count;
    if (InterlockedIncrement(&count) > 5)
        return;
    void *caller[8];
    const int n = CaptureStackBackTrace(1, 8, caller, NULL);
    mc_log("C library: a call was refused (invalid parameter), from:");
    mc_sys_write_frames(-1, caller, n);
}

void mc_pc_start(void)
{
    MainThread = GetCurrentThreadId();
    _set_fmode(_O_BINARY);  // fail game dibaca tepat; tanpa ni fopen "r" tukar CR LF dan berhenti di bait 0x1A
    _set_invalid_parameter_handler(invalid_parameter);
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOOPENFILEERRORBOX);

    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    QueryPerformanceFrequency(&ClockRate);
    QueryPerformanceCounter(&ClockStart);
    ClockStartUs = (int64_t)((((uint64_t)now.dwHighDateTime << 32 | now.dwLowDateTime) - 116444736000000000ULL) / 10);

    WSADATA sockets;  // kod kongsi cari nama server (getaddrinfo) sebelum RakNet membuka soketnya
    WSAStartup(MAKEWORD(2, 2), &sockets);

    timeBeginPeriod(1);
    DisableProcessWindowsGhosting();  // GTA memuat dalam thread tetingkap: tanpa ni Windows tulis "Not Responding" selepas 5 saat
}

// Tetingkap "Sticky Keys" muncul bila SHIFT (lompat) ditekan lima kali. Hanya pintasannya dimatikan, dan hanya kalau pemain tak guna ciri
// tu; tak disimpan dalam Windows, jadi kalau program mati mengejut pun ia pulih bila log masuk semula.
void mc_pc_shortcuts(int game_in_front)
{
    static STICKYKEYS sticky;
    static TOGGLEKEYS toggle;
    static FILTERKEYS filter;
    static int off;
    if (off == !!game_in_front)
        return;
    off = !!game_in_front;
    if (off)
    {
        sticky.cbSize = sizeof(sticky);
        toggle.cbSize = sizeof(toggle);
        filter.cbSize = sizeof(filter);
        SystemParametersInfoW(SPI_GETSTICKYKEYS, sizeof(sticky), &sticky, 0);
        SystemParametersInfoW(SPI_GETTOGGLEKEYS, sizeof(toggle), &toggle, 0);
        SystemParametersInfoW(SPI_GETFILTERKEYS, sizeof(filter), &filter, 0);
    }
    STICKYKEYS s = sticky;
    TOGGLEKEYS t = toggle;
    FILTERKEYS f = filter;
    if (off && !(s.dwFlags & SKF_STICKYKEYSON))
        s.dwFlags &= ~(DWORD)(SKF_HOTKEYACTIVE | SKF_CONFIRMHOTKEY);
    if (off && !(t.dwFlags & TKF_TOGGLEKEYSON))
        t.dwFlags &= ~(DWORD)(TKF_HOTKEYACTIVE | TKF_CONFIRMHOTKEY);
    if (off && !(f.dwFlags & FKF_FILTERKEYSON))
        f.dwFlags &= ~(DWORD)(FKF_HOTKEYACTIVE | FKF_CONFIRMHOTKEY);
    SystemParametersInfoW(SPI_SETSTICKYKEYS, sizeof(s), &s, 0);
    SystemParametersInfoW(SPI_SETTOGGLEKEYS, sizeof(t), &t, 0);
    SystemParametersInfoW(SPI_SETFILTERKEYS, sizeof(f), &f, 0);
}

void mc_pc_exit(int code)
{
    fflush(NULL);
    mc_pc_shortcuts(0);
    timeEndPeriod(1);
    TerminateProcess(GetCurrentProcess(), (UINT)code);
    for (;;)
        Sleep(INFINITE);
}

void mc_samp_platform_quit(void)
{
    mc_log("[SAMP] /quit: closing the app");
    mc_pc_exit(0);
}

// ---- folder dan fail

static void app_folder(char *out, size_t size)
{
    wchar_t wide[MAX_PATH * 2];
    const DWORD n = GetModuleFileNameW(NULL, wide, MAX_PATH * 2);
    if (!n || n >= MAX_PATH * 2 || !WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, (int)size, NULL, NULL))
        snprintf(out, size, "./");
    for (char *c = out; *c; c++)
        if (*c == '\\')
            *c = '/';
    char *slash = strrchr(out, '/');
    if (slash)
        slash[1] = 0;
}

const char *mc_pc_app_folder(void)
{
    static char folder[1024];
    if (!folder[0])
        app_folder(folder, sizeof(folder));
    return folder;
}

const char *mc_pc_assets_folder(void)
{
    static char folder[1100];
    if (!folder[0])
        snprintf(folder, sizeof(folder), "%sassets/", mc_pc_app_folder());
    return folder;
}

const char *mc_pc_local_folder(void)
{
    static char folder[1100];
    if (!folder[0])
    {
        char local[1024];
        const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", local, sizeof(local));
        snprintf(folder, sizeof(folder), "%s/MALAYCITY/", n && n < sizeof(local) ? local : mc_pc_app_folder());
        for (char *c = folder; *c; c++)
            if (*c == '\\')
                *c = '/';
    }
    return folder;
}

const char *mc_pc_browser_folder(void)
{
    static char folder[1200];
    if (!folder[0])
        snprintf(folder, sizeof(folder), "%sbrowser", mc_pc_local_folder());
    return folder;
}

// SA-MP (source/samp): fail dalam assets/ sebelah exe (contoh fon nametag mcui/f/LiberationSans-Bold.ttf)
void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    char full[1400];
    if (!path || snprintf(full, sizeof(full), "%s%s", mc_pc_assets_folder(), path) >= (int)sizeof(full))
        return NULL;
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

// ---- maklumat untuk log

const char *mc_sys_name(void)
{
    return "Windows";
}

const char *mc_sys_os_version(void)
{
    static char text[96];
    if (!text[0])
    {
        // GetVersionEx tipu ikut manifest; RtlGetVersion tidak
        typedef LONG(WINAPI * get_version)(OSVERSIONINFOW *);
        OSVERSIONINFOW v;
        memset(&v, 0, sizeof(v));
        v.dwOSVersionInfoSize = sizeof(v);
        const get_version version = (get_version)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
        if (version)
            version(&v);
        const bool app = sizeof(void *) == 8;
        BOOL wow = FALSE;
        IsWow64Process(GetCurrentProcess(), &wow);
        snprintf(text, sizeof(text), "%s (%lu.%lu.%lu), %s Windows, %s app",
                 v.dwMajorVersion == 10 ? v.dwBuildNumber >= 22000 ? "11" : "10" : "older than 10", v.dwMajorVersion, v.dwMinorVersion,
                 v.dwBuildNumber, app || wow ? "64-bit" : "32-bit", app ? "64-bit" : "32-bit");
    }
    return text;
}

const char *mc_sys_build(void)
{
    return MC_BUILD;
}

static void registry_text(const char *name, char *out, DWORD size)
{
    out[0] = 0;
    if (RegGetValueA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\BIOS", name, RRF_RT_REG_SZ, NULL, out, &size) != ERROR_SUCCESS)
        out[0] = 0;
}

const char *mc_sys_model(void)
{
    static char text[200];
    if (!text[0])
    {
        char maker[64], product[96];
        registry_text("SystemManufacturer", maker, sizeof(maker));
        registry_text("SystemProductName", product, sizeof(product));
        snprintf(text, sizeof(text), "%s %s", maker[0] ? maker : "PC", product[0] ? product : "?");
    }
    return text;
}

typedef HRESULT(WINAPI * get_description)(HANDLE, PWSTR *);
typedef HRESULT(WINAPI * set_description)(HANDLE, PCWSTR);

// Windows 10 1607 ke atas
static void *thread_function(const char *name)
{
    return (void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), name);
}

void mc_pc_name_thread(void *thread, const char *name)
{
    static set_description set;
    static int looked;
    if (!looked)
    {
        set = (set_description)thread_function("SetThreadDescription");
        looked = 1;
    }
    wchar_t wide[64];
    if (set && thread && name && MultiByteToWideChar(CP_UTF8, 0, name, -1, wide, 64))
        set((HANDLE)thread, wide);
}

void mc_pc_thread_name(void *thread, char *out, size_t size)
{
    static get_description description;
    static int looked;
    if (!looked)
    {
        description = (get_description)thread_function("GetThreadDescription");
        looked = 1;
    }
    PWSTR wide = NULL;
    out[0] = 0;
    if (description && SUCCEEDED(description((HANDLE)thread, &wide)) && wide)
    {
        WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, (int)size, NULL, NULL);
        out[size - 1] = 0;
        LocalFree(wide);
    }
}

void mc_sys_thread_name(char *out, size_t size)
{
    const char *crashed = mc_pc_crashed_thread();
    if (crashed)
    {
        snprintf(out, size, "%s", crashed);
        return;
    }
    if (GetCurrentThreadId() == MainThread)
    {
        snprintf(out, size, "main");
        return;
    }
    // thread game (pthread, nama dari OS_ThreadLaunch) dulu, kemudian nama yang Windows simpan (thread SDL)
    if (pthread_getname_np(pthread_self(), out, size) == 0 && out[0])
        return;
    mc_pc_thread_name(GetCurrentThread(), out, size);
    if (!out[0])
        snprintf(out, size, "t%lu", GetCurrentThreadId());
}

void mc_sys_log_line(const char *line)
{
    if (IsDebuggerPresent())
    {
        OutputDebugStringA(line);
        OutputDebugStringA("\n");
    }
}

unsigned int mc_sys_memory_mb(void)
{
    PROCESS_MEMORY_COUNTERS_EX memory;
    memset(&memory, 0, sizeof(memory));
    if (!GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&memory, sizeof(memory)))
        return 0;
    return (unsigned int)(memory.PrivateUsage / (1024 * 1024));
}

// Baki yang mana habis dulu: RAM PC, atau ruang alamat app 32-bit (4 GB pada Windows 64-bit)
unsigned int mc_sys_memory_free_mb(void)
{
    MEMORYSTATUSEX m;
    m.dwLength = sizeof(m);
    if (!GlobalMemoryStatusEx(&m))
        return 0;
    const DWORDLONG least = m.ullAvailVirtual < m.ullAvailPhys ? m.ullAvailVirtual : m.ullAvailPhys;
    return (unsigned int)(least / (1024 * 1024));
}

static void cpu_name(char *out, size_t size)
{
    unsigned int r[12] = {0}, most = __get_cpuid_max(0x80000000u, NULL);
    if (most >= 0x80000004u)
        for (unsigned int i = 0; i < 3; i++)
            __get_cpuid(0x80000002u + i, &r[i * 4], &r[i * 4 + 1], &r[i * 4 + 2], &r[i * 4 + 3]);
    char text[49];
    memcpy(text, r, 48);
    text[48] = 0;
    const char *start = text;
    while (*start == ' ')
        start++;
    snprintf(out, size, "%s", *start ? start : "CPU ?");
}

void mc_sys_log_header(FILE *out)
{
    char cpu[64];
    cpu_name(cpu, sizeof(cpu));
    MEMORYSTATUSEX m;
    m.dwLength = sizeof(m);
    GlobalMemoryStatusEx(&m);
    SYSTEM_INFO info;
    GetNativeSystemInfo(&info);
    // alamat muat exe: untuk tukar alamat dalam laporan crash kepada nama fungsi (tools/ci/pc_symbolize.py)
    fprintf(out, "binary %smalaycity.exe loaded at %p\n", mc_pc_app_folder(), (void *)GetModuleHandleW(NULL));
    fprintf(out, "%s, %lu threads, PC memory %llu MB, free %llu MB, address space %llu MB, app %u MB\n", cpu, info.dwNumberOfProcessors,
            m.ullTotalPhys / (1024 * 1024), m.ullAvailPhys / (1024 * 1024), m.ullTotalVirtual / (1024 * 1024), mc_sys_memory_mb());
}

// Nama GPU dan versi pemacu lewat Direct3D 9: ada di setiap Windows, dan tak cipta peranti
void mc_pc_log_gpu(void)
{
    typedef IDirect3D9 *(WINAPI * create)(UINT);
    HMODULE dll = LoadLibraryExW(L"d3d9.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    const create make = dll ? (create)(void *)GetProcAddress(dll, "Direct3DCreate9") : NULL;
    IDirect3D9 *d3d = make ? make(D3D_SDK_VERSION) : NULL;
    if (!d3d)
    {
        mc_log("GPU: Direct3D 9 is not available on this PC");
        return;
    }
    const UINT count = IDirect3D9_GetAdapterCount(d3d);
    for (UINT i = 0; i < count; i++)
    {
        D3DADAPTER_IDENTIFIER9 id;
        if (FAILED(IDirect3D9_GetAdapterIdentifier(d3d, i, 0, &id)))
            continue;
        const DWORD high = id.DriverVersion.HighPart, low = id.DriverVersion.LowPart;
        mc_log("GPU %u: %s, driver %s %lu.%lu.%lu.%lu (vendor %04lX, device %04lX)", i, id.Description, id.Driver, high >> 16,
               high & 0xFFFF, low >> 16, low & 0xFFFF, id.VendorId, id.DeviceId);
    }
    IDirect3D9_Release(d3d);
}
