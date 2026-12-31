// C, platform/pc/cpp/mc_pc_crash.c, Windows (PC). Pengendali crash Windows. Laporan sendiri ditulis oleh mc_log_crash (platform/shared/
// system/mc_log.c), sama dengan telefon: log.txt dan crash.txt dengan nama fungsi dan konteks SA-MP.
//   - crash biasa (alamat rosak, arahan salah, tindanan penuh): SetUnhandledExceptionFilter; 64-bit, dalam kod kita: terus (first_look)
//   - abort(), assert, exception C++ yang tiada siapa tangkap: isyarat SIGABRT UCRT (abort Windows tak lalu penapis di atas)
//   - integer dibahagi dengan sifar: bukan crash di telefon, jadi bukan crash di sini (division_like_arm)
//   - game beku (tiada frame baru): bukan crash, tapi log.txt dapat jejak setiap thread (watch_frames)
// Jejak fungsi: 32-bit ikut rantai EBP (seluruh app dibina dengan -fno-omit-frame-pointer), 64-bit ikut jadual .pdata setiap modul. Nama dari
// jadual simbol COFF malaycity.exe sendiri (CMake buang maklumat debug sahaja). Laporan ditulis oleh thread yang menunggu sejak app dibuka,
// dengan tindanannya sendiri: thread yang crash mungkin kehabisan tindanan. Tiada malloc, fail dibaca dengan ReadFile.
#include "mc_pc.h"
#include "mc_system.h"

#include <windows.h>

#include <psapi.h>
#include <signal.h>
#include <tlhelp32.h>
#include <stdint.h>
#include <stdlib.h>

#define SYMBOL_BYTES 18  // IMAGE_SYMBOL

// Daftar CPU: REG(ip) = Eip atau Rip
#ifdef _WIN64
#define REG(name) R##name
#else
#define REG(name) E##name
#endif

// ---- tindanan

static bool readable(uintptr_t address, size_t size)
{
    MEMORY_BASIC_INFORMATION m;
    if (address < 0x10000 || address + size < address || !VirtualQuery((const void *)address, &m, sizeof(m)))
        return false;
    if (m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    return address + size <= (uintptr_t)m.BaseAddress + m.RegionSize;
}

static bool is_code(uintptr_t address)
{
    MEMORY_BASIC_INFORMATION m;
    return address >= 0x10000 && VirtualQuery((const void *)address, &m, sizeof(m)) && m.State == MEM_COMMIT && m.Type == MEM_IMAGE &&
           (m.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY));
}

// Alamat yang betul-betul selepas arahan CALL: alamat pulang, bukan nombor yang kebetulan sama
static bool after_call(uintptr_t address)
{
    if (!is_code(address) || !readable(address - 7, 7))
        return false;
    const unsigned char *p = (const unsigned char *)address;
    if (p[-5] == 0xE8)
        return true;
    for (int n = 2; n <= 7; n++)  // FF /2: CALL lewat daftar atau memori
        if (p[-n] == 0xFF && (p[-n + 1] & 0x38) == 0x10)
            return true;
    return false;
}

static bool ours(uintptr_t address)
{
    const uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    return address - base < ((const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew))->OptionalHeader.SizeOfImage;
}

// Rantai putus terus (kod sistem atau pemacu GPU tanpa bingkai, tindanan rosak): cari alamat pulang dalam tindanan. Mungkin ada yang lama
static int search_stack(uintptr_t sp, void **frames, int n, int max)
{
    uintptr_t at = sp & ~(uintptr_t)(sizeof(void *) - 1);
    for (int i = 0; i < 4096 && n < max && n < 40 && readable(at, sizeof(void *)); i++, at += sizeof(void *))
    {
        const uintptr_t value = *(const uintptr_t *)at;
        if (after_call(value) && (void *)value != frames[n - 1])
            frames[n++] = (void *)value;
    }
    return n;
}

#ifdef _WIN64

// Tindanan yang rosak boleh membuat RtlVirtualUnwind membaca alamat yang tiada: first_look membawa thread ni balik ke titik yang disimpan
static volatile DWORD Walker;
static volatile LONG WalkFailed;
static CONTEXT WalkStart;

static bool walk_failed(EXCEPTION_POINTERS *info)
{
    if (!Walker || GetCurrentThreadId() != Walker || WalkFailed)
        return false;
    WalkFailed = 1;
    *info->ContextRecord = WalkStart;
    return true;
}

// Seperti RtlLookupFunctionEntry, tanpa kunci: thread yang dihentikan mungkin memegangnya
static RUNTIME_FUNCTION *function_at(uintptr_t pc, uintptr_t *base)
{
    MEMORY_BASIC_INFORMATION m;
    if (!VirtualQuery((const void *)pc, &m, sizeof(m)) || m.State != MEM_COMMIT || m.Type != MEM_IMAGE)
        return NULL;
    *base = (uintptr_t)m.AllocationBase;
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(*base + ((const IMAGE_DOS_HEADER *)*base)->e_lfanew);
    const IMAGE_DATA_DIRECTORY d = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    RUNTIME_FUNCTION *list = (RUNTIME_FUNCTION *)(*base + d.VirtualAddress);
    const DWORD at = (DWORD)(pc - *base);
    DWORD low = 0, high = d.VirtualAddress ? d.Size / sizeof(RUNTIME_FUNCTION) : 0;
    while (low < high)
    {
        const DWORD middle = (low + high) / 2;
        if (at < list[middle].BeginAddress)
            high = middle;
        else if (at >= list[middle].EndAddress)
            low = middle + 1;
        else
            return list[middle].UnwindData & 1 ? (RUNTIME_FUNCTION *)(*base + (list[middle].UnwindData & ~1u)) : &list[middle];
    }
    return NULL;
}

int mc_sys_backtrace(void *context, void **frames, int max)
{
    static LONG busy;
    static CONTEXT c;  // besar; satu jejak pada satu masa
    volatile int n = 0;
    if (!context || max < 1)
        return 0;
    while (InterlockedExchange(&busy, 1))
        Sleep(1);
    c = *(const CONTEXT *)context;
    const uintptr_t sp = c.Rsp;
    WalkFailed = 0;
    Walker = GetCurrentThreadId();
    RtlCaptureContext(&WalkStart);  // walk_failed: sambung dari sini
    while (!WalkFailed && n < max)
    {
        frames[n] = (void *)c.Rip;
        n = n + 1;
        uintptr_t base = 0;
        RUNTIME_FUNCTION *f = is_code(c.Rip) ? function_at(c.Rip, &base) : NULL;
        const uintptr_t before = c.Rsp;
        if (!readable(before, 8))
            break;
        if (f)
        {
            void *handler_data;
            DWORD64 frame;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, f, &c, &handler_data, &frame, NULL);
        }
        else  // fungsi tanpa bingkai, atau lompat ke alamat kosong: alamat pulang di atas tindanan
        {
            c.Rip = *(const DWORD64 *)before;
            c.Rsp = before + 8;
        }
        if (!is_code(c.Rip) || c.Rsp <= before)
            break;
    }
    Walker = 0;
    const int found = n < 3 ? search_stack(sp, frames, n, max) : n;
    InterlockedExchange(&busy, 0);
    return found;
}

#else

static bool walk_failed(EXCEPTION_POINTERS *info)
{
    (void)info;
    return false;
}

int mc_sys_backtrace(void *context, void **frames, int max)
{
    const CONTEXT *c = (const CONTEXT *)context;
    int n = 0;
    if (!c || max < 1)
        return 0;
    frames[n++] = (void *)(uintptr_t)c->Eip;
    // lompat ke alamat kosong, atau crash dalam fungsi DLL tanpa bingkai (memcpy): EBP masih milik pemanggilnya, jadi alamat pulang ke
    // dalam app yang paling dekat di atas tindanan ialah pemanggil tu
    if (!is_code(c->Eip) || !ours(c->Eip))
    {
        uintptr_t at = c->Esp & ~(uintptr_t)3;
        for (int i = 0; i < 256 && at < c->Ebp && readable(at, 4); i++, at += 4)
            if (ours(*(const uintptr_t *)at) && after_call(*(const uintptr_t *)at))
            {
                frames[n++] = (void *)*(const uintptr_t *)at;
                break;
            }
    }
    uintptr_t frame = c->Ebp, low = c->Esp;
    const int before = n;
    while (n < max && frame >= low && !(frame & 3) && readable(frame, 8))
    {
        const uintptr_t next = ((const uintptr_t *)frame)[0], back = ((const uintptr_t *)frame)[1];
        if (!is_code(back))
            break;
        frames[n++] = (void *)back;
        low = frame + 8;
        frame = next;
    }
    return n - before < 2 ? search_stack(c->Esp, frames, n, max) : n;
}

#endif

void mc_sys_crash_registers(int fd, void *context)
{
    const CONTEXT *c = (const CONTEXT *)context;
    char line[600];
    if (!c)
        return;
    int n = snprintf(line, sizeof(line), "pc %p  sp %p  (malaycity.exe at %p)\nax=%llx bx=%llx cx=%llx dx=%llx si=%llx di=%llx bp=%llx flags=%lx",
                     (void *)(uintptr_t)c->REG(ip), (void *)(uintptr_t)c->REG(sp), (void *)GetModuleHandleW(NULL), (long long)c->REG(ax),
                     (long long)c->REG(bx), (long long)c->REG(cx), (long long)c->REG(dx), (long long)c->REG(si), (long long)c->REG(di),
                     (long long)c->REG(bp), c->EFlags);
#ifdef _WIN64
    n += snprintf(line + n, sizeof(line) - (size_t)n, "\nr8=%llx r9=%llx r10=%llx r11=%llx r12=%llx r13=%llx r14=%llx r15=%llx", c->R8, c->R9, c->R10,
                  c->R11, c->R12, c->R13, c->R14, c->R15);
#endif
    snprintf(line + n, sizeof(line) - (size_t)n, "\n");
    mc_write_fd(fd, line);
}

// ---- nama fungsi dari jadual simbol COFF

typedef struct
{
    uint32_t want;   // alamat dalam exe (RVA)
    uint32_t start;  // simbol terdekat di bawahnya
    uint32_t text;   // ofset nama dalam jadual rentetan, 0 = nama pendek
    char name[9];
    bool found;
} lookup;

static bool read_at(HANDLE file, uint32_t at, void *out, DWORD size)
{
    OVERLAPPED where;
    memset(&where, 0, sizeof(where));
    where.Offset = at;
    DWORD done = 0;
    return ReadFile(file, out, size, &done, &where) && done == size;
}

static uint32_t u32(const unsigned char *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static HANDLE open_self(void)
{
    static wchar_t path[MAX_PATH * 2];
    if (!GetModuleFileNameW(NULL, path, MAX_PATH * 2))
        return INVALID_HANDLE_VALUE;
    return CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
}

// Satu laluan atas seluruh jadual untuk semua alamat. Pulang kedudukan jadual rentetan, 0 = tiada jadual simbol
static uint32_t find_symbols(HANDLE file, lookup *list, int count)
{
    static unsigned char block[SYMBOL_BYTES * 2048];
    unsigned char *base = (unsigned char *)GetModuleHandleW(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_SECTION_HEADER *sections = IMAGE_FIRST_SECTION(nt);
    const uint32_t table = nt->FileHeader.PointerToSymbolTable, total = nt->FileHeader.NumberOfSymbols;
    if (!table || !total)
        return 0;
    uint32_t skip = 0;
    for (uint32_t i = 0; i < total;)
    {
        const uint32_t many = total - i < 2048 ? total - i : 2048;
        if (!read_at(file, table + i * SYMBOL_BYTES, block, many * SYMBOL_BYTES))
            return 0;
        for (uint32_t k = 0; k < many; k++)
        {
            const unsigned char *s = block + k * SYMBOL_BYTES;
            if (skip)  // rekod tambahan simbol sebelumnya
            {
                skip--;
                continue;
            }
            skip = s[17];
            const int section = (int16_t)(s[12] | s[13] << 8);
            const int type = s[14] | s[15] << 8, storage = s[16];
            if (section < 1 || section > nt->FileHeader.NumberOfSections || (storage != 2 && storage != 3) ||
                !(sections[section - 1].Characteristics & IMAGE_SCN_CNT_CODE) || (type != 0x20 && s[0] == '.'))
                continue;
            const uint32_t at = sections[section - 1].VirtualAddress + u32(s + 8);
            for (int j = 0; j < count; j++)
            {
                if (at > list[j].want || (list[j].found && at < list[j].start))
                    continue;
                list[j].found = true;
                list[j].start = at;
                list[j].text = u32(s) ? 0 : u32(s + 4);
                memcpy(list[j].name, s, 8);
                list[j].name[8] = 0;
            }
        }
        i += many;
    }
    return table + total * SYMBOL_BYTES;
}

// Windows 32-bit: nama C dapat satu garis bawah di depan ("__ZN4CPed..." = "_ZN4CPed..."), dan "@8" di hujung nama stdcall
static void symbol_name(HANDLE file, uint32_t strings, const lookup *l, char *out, size_t size)
{
    static char text[512];
    const char *name = l->name;
    if (l->text)
    {
        DWORD done = 0;
        OVERLAPPED where;
        memset(&where, 0, sizeof(where));
        where.Offset = strings + l->text;
        if (!ReadFile(file, text, sizeof(text) - 1, &done, &where))
            done = 0;
        text[done] = 0;
        name = text;
    }
    snprintf(out, size, "%s", sizeof(void *) == 4 && name[0] == '_' ? name + 1 : name);
}

void mc_sys_write_frames(int fd, void *const *frames, int count)
{
    static lookup list[64];
    static LONG busy;
    if (count > 64)
        count = 64;
    while (InterlockedExchange(&busy, 1))
        Sleep(1);
    const uintptr_t base = (uintptr_t)GetModuleHandleW(NULL);
    const uint32_t size = ((const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew))->OptionalHeader.SizeOfImage;
    memset(list, 0, sizeof(list));
    for (int i = 0; i < count; i++)
        if ((uintptr_t)frames[i] - base < size)
            list[i].want = (uint32_t)((uintptr_t)frames[i] - base);
    const HANDLE file = open_self();
    const uint32_t strings = file == INVALID_HANDLE_VALUE ? 0 : find_symbols(file, list, count);
    for (int i = 0; i < count; i++)
    {
        char line[700], name[420] = "";
        if (list[i].want)
        {
            if (strings && list[i].found)
                symbol_name(file, strings, &list[i], name, sizeof(name));
            if (name[0])
                snprintf(line, sizeof(line), "#%02d malaycity.exe + %#x  %s + %u\n", i, list[i].want, name, list[i].want - list[i].start);
            else
                snprintf(line, sizeof(line), "#%02d malaycity.exe + %#x\n", i, list[i].want);
        }
        else
        {
            // DLL lain: nama fail lewat pemetaan memori, tanpa kunci pemuat (thread yang crash mungkin memegangnya)
            char path[MAX_PATH] = "";
            MEMORY_BASIC_INFORMATION m;
            const bool known = VirtualQuery(frames[i], &m, sizeof(m)) && m.Type == MEM_IMAGE &&
                               GetMappedFileNameA(GetCurrentProcess(), frames[i], path, sizeof(path));
            const char *slash = strrchr(path, '\\');
            if (known)
                snprintf(line, sizeof(line), "#%02d %s + %#lx\n", i, slash ? slash + 1 : path,
                         (unsigned long)((uintptr_t)frames[i] - (uintptr_t)m.AllocationBase));
            else
                snprintf(line, sizeof(line), "#%02d %p\n", i, frames[i]);
        }
        if (fd >= 0)
            mc_write_fd(fd, line);
        else
            mc_log("  %s", line);
    }
    if (file != INVALID_HANDLE_VALUE)
        CloseHandle(file);
    InterlockedExchange(&busy, 0);
}

bool mc_sys_symbols_exact(const void *sample, char *name, size_t size)
{
    lookup one;
    memset(&one, 0, sizeof(one));
    one.want = (uint32_t)((uintptr_t)sample - (uintptr_t)GetModuleHandleW(NULL));
    snprintf(name, size, "none");
    const HANDLE file = open_self();
    if (file == INVALID_HANDLE_VALUE)
        return false;
    const uint32_t strings = find_symbols(file, &one, 1);
    if (strings && one.found)
        symbol_name(file, strings, &one, name, size);
    CloseHandle(file);
    return strings && one.found && one.start == one.want;
}

// ---- bahagi integer dengan sifar

// Panjang arahan DIV atau IDIV di p, dan bait pendaftarnya (1, 2, 4 atau 8). 0 = arahan lain
static int division_at(const unsigned char *p, int *bytes)
{
    int n = 0;
    *bytes = 4;
    if (p[n] == 0x66)
    {
        *bytes = 2;
        n++;
    }
#ifdef _WIN64
    if ((p[n] & 0xF0) == 0x40)  // REX; bit W = 64-bit
    {
        if (p[n] & 8)
            *bytes = 8;
        n++;
    }
#endif
    if (p[n] == 0xF6)
        *bytes = 1;
    else if (p[n] != 0xF7)
        return 0;
    const int modrm = p[n + 1], mod = modrm >> 6, rm = modrm & 7;
    if ((modrm >> 3 & 7) < 6)  // /6 DIV, /7 IDIV
        return 0;
    n += 2;
    int base = rm;
    if (mod != 3 && rm == 4)
        base = p[n++] & 7;
    if (mod == 1)
        n += 1;
    else if (mod == 2 || (mod == 0 && base == 5))
        n += 4;
    return n;
}

// Cip telefon (ARM) tak crash bila integer dibahagi dengan sifar: hasil 0, baki = nombor asal. Cip PC beri exception. Kod mudah alih GTA
// hanya pernah jalan di ARM, jadi hasil yang sama diberi di sini dan game terus. Setiap tempat dicatat sekali dalam log.
static bool division_like_arm(DWORD code, CONTEXT *c)
{
    int bytes;
    if ((code != EXCEPTION_INT_DIVIDE_BY_ZERO && code != EXCEPTION_INT_OVERFLOW) || !ours(c->REG(ip)) || !readable(c->REG(ip), 12))
        return false;
    const uintptr_t at = c->REG(ip);
    const int size = division_at((const unsigned char *)at, &bytes);
    if (!size)
        return false;
    // nombor paling kecil / -1 (EXCEPTION_INT_OVERFLOW): ARM beri nombor yang sama, baki 0
    const uintptr_t number = c->REG(ax), result = code == EXCEPTION_INT_OVERFLOW ? number : 0, rest = code == EXCEPTION_INT_OVERFLOW ? 0 : number;
    if (bytes == 8)
    {
        c->REG(ax) = result;
        c->REG(dx) = rest;
    }
    else if (bytes == 4)  // 64-bit: hasil 32-bit mengosongkan separuh atas daftar
    {
        c->REG(ax) = (DWORD)result;
        c->REG(dx) = (DWORD)rest;
    }
    else if (bytes == 2)
    {
        c->REG(ax) = (c->REG(ax) & ~(uintptr_t)0xFFFF) | (result & 0xFFFF);
        c->REG(dx) = (c->REG(dx) & ~(uintptr_t)0xFFFF) | (rest & 0xFFFF);
    }
    else
        c->REG(ax) = (c->REG(ax) & ~(uintptr_t)0xFFFF) | (rest & 0xFF) << 8 | (result & 0xFF);
    c->REG(ip) += (DWORD)size;

    static volatile LONG seen[16];
    const LONG place = (LONG)(at - (uintptr_t)GetModuleHandleW(NULL));
    for (int i = 0; i < 16; i++)
    {
        const LONG before = InterlockedCompareExchange(&seen[i], place, 0);
        if (before == place)
            break;
        if (before)
            continue;
        void *frames[4];
        CONTEXT where = *c;
        where.REG(ip) = at;
        mc_log("integer division by zero (the game continues with 0, like on phones), at:");
        mc_sys_write_frames(-1, frames, mc_sys_backtrace(&where, frames, 4));
        break;
    }
    return true;
}

// ---- game beku

#define FROZEN_SECONDS 15         // tiada frame baru selama ni
#define FROZEN_START_SECONDS 180  // sebelum frame pertama: PC lama membina cache muat GTA dan shader
#define FROZEN_REPORTS 4

typedef struct
{
    DWORD id;
    int count;
    void *frames[24];
    char name[48];
} stopped_thread;

static volatile LONG Frames;
static DWORD MainThread;

void mc_pc_frame(void)
{
    InterlockedIncrement(&Frames);
}

// Satu langkah masa program dibuka (tetingkap, halaman UI)
#define SLOW_STEP_SECONDS 4
#define SLOW_STEP_REPORTS 3
static const char *volatile Step;
static volatile LONG StepNumber;

void mc_pc_step(const char *what)
{
    Step = what;
    InterlockedIncrement(&StepNumber);
}

// Setiap thread dihentikan sekejap dan tindanannya dibaca (VirtualQuery sahaja: tiada kunci yang thread tu mungkin pegang), kemudian ditulis
// bila semuanya dah jalan semula. Thread yang tiada kod kita (Windows, pemacu GPU) tak ditulis.
static void log_every_thread(void)
{
    static stopped_thread list[32];
    int n = 0;
    const HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (all == INVALID_HANDLE_VALUE)
        return;
    THREADENTRY32 t;
    t.dwSize = sizeof(t);
    for (BOOL more = Thread32First(all, &t); more && n < 32; more = Thread32Next(all, &t))
    {
        if (t.th32OwnerProcessID != GetCurrentProcessId() || t.th32ThreadID == GetCurrentThreadId())
            continue;
        const HANDLE thread = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_LIMITED_INFORMATION, FALSE, t.th32ThreadID);
        if (!thread)
            continue;
        stopped_thread *s = &list[n];
        s->id = t.th32ThreadID;
        s->count = 0;
        CONTEXT context;
        context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
        if (SuspendThread(thread) != (DWORD)-1)
        {
            if (GetThreadContext(thread, &context))
                s->count = mc_sys_backtrace(&context, s->frames, 24);
            ResumeThread(thread);
        }
        mc_pc_thread_name(thread, s->name, sizeof(s->name));
        CloseHandle(thread);
        for (int i = 0; i < s->count; i++)
            if (ours((uintptr_t)s->frames[i]))
            {
                n++;
                break;
            }
    }
    CloseHandle(all);
    for (int i = 0; i < n; i++)
    {
        mc_log("thread %s (%lu):", list[i].id == MainThread ? "main" : list[i].name[0] ? list[i].name : "?", list[i].id);
        mc_sys_write_frames(-1, list[i].frames, list[i].count);
    }
}

// Dipanggil setiap saat oleh thread laporan. slept = PC baru bangun dari tidur (laptop ditutup): masa tu bukan masa game tersekat
static void watch_step(bool slept)
{
    static LONG number;
    static ULONGLONG since;
    static int reports;
    const char *what = Step;
    if (!what || number != StepNumber || slept || IsDebuggerPresent())
    {
        number = StepNumber;
        since = GetTickCount64();
        reports = 0;
        return;
    }
    const ULONGLONG taken = GetTickCount64() - since;
    if (reports >= SLOW_STEP_REPORTS || taken < (reports + 1) * SLOW_STEP_SECONDS * 1000ULL)
        return;
    reports++;
    mc_log("*** SLOW: %s, %.0f s already. What every thread is doing:", what, (double)taken / 1000.0);
    log_every_thread();
    mc_log("*** end of the slow report");
}

static void watch_frames(bool slept)
{
    static LONG shown;
    static ULONGLONG since;
    static int reports;
    static bool frozen;
    const LONG now = Frames;
    const ULONGLONG time = GetTickCount64();
    if (!since || now != shown || slept || IsDebuggerPresent())
    {
        if (frozen && now != shown)
            mc_log("*** not frozen any more, after %.0f s", (double)(time - since) / 1000.0);
        frozen = false;
        shown = now;
        since = time;
        return;
    }
    if (frozen || reports >= FROZEN_REPORTS || time - since < (now ? FROZEN_SECONDS : FROZEN_START_SECONDS) * 1000ULL)
        return;
    frozen = true;
    reports++;
    mc_log("*** FROZEN: no new picture for %.0f s (%ld shown so far). What every thread is doing:", (double)(time - since) / 1000.0, now);
    log_every_thread();
    mc_log("*** end of the frozen report");
}

// ---- pengendali

static const char *exception_name(DWORD code)
{
    switch (code)
    {
    case EXCEPTION_ACCESS_VIOLATION: return "access violation";
    case EXCEPTION_IN_PAGE_ERROR: return "disk or memory page error";
    case EXCEPTION_STACK_OVERFLOW: return "stack overflow";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "illegal instruction";
    case EXCEPTION_PRIV_INSTRUCTION: return "privileged instruction";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "integer divide by zero";
    case EXCEPTION_DATATYPE_MISALIGNMENT: return "misaligned data";
    case EXCEPTION_BREAKPOINT: return "breakpoint";
    default: return "exception";
    }
}

static struct
{
    char kind[96], thread[48];
    const void *address;
    void *context;
} Crash;
static HANDLE CrashStart, CrashDone;
static DWORD Reporter;

const char *mc_pc_crashed_thread(void)
{
    return Reporter && GetCurrentThreadId() == Reporter ? Crash.thread[0] ? Crash.thread : "watch" : NULL;
}

static DWORD WINAPI reporter(LPVOID unused)
{
    (void)unused;
    ULONGLONG before = GetTickCount64();
    while (WaitForSingleObject(CrashStart, 1000) == WAIT_TIMEOUT)
    {
        const bool slept = GetTickCount64() - before > 5000;
        watch_step(slept);
        watch_frames(slept);
        before = GetTickCount64();
    }
    mc_log_crash(Crash.kind, Crash.address, Crash.context, mc_sys_backtrace);
    SetEvent(CrashDone);
    Sleep(INFINITE);
    return 0;
}

static void write_report(const char *kind, const void *address, void *context)
{
    static LONG busy;
    if (InterlockedExchange(&busy, 1))
        Sleep(5000);  // thread lain sedang menulis laporannya (jarang): jangan bercampur
    snprintf(Crash.kind, sizeof(Crash.kind), "%s", kind);
    mc_sys_thread_name(Crash.thread, sizeof(Crash.thread));
    Crash.address = address;
    Crash.context = context;
    SetEvent(CrashStart);
    WaitForSingleObject(CrashDone, 20000);
}

static LONG WINAPI crash_filter(EXCEPTION_POINTERS *info)
{
    const EXCEPTION_RECORD *r = info->ExceptionRecord;
    char kind[96];
    const void *address = r->ExceptionAddress;
    const char *how = "";
    if ((r->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || r->ExceptionCode == EXCEPTION_IN_PAGE_ERROR) && r->NumberParameters >= 2)
    {
        how = r->ExceptionInformation[0] == 1 ? " writing" : r->ExceptionInformation[0] == 8 ? " running" : " reading";
        address = (const void *)r->ExceptionInformation[1];
    }
    snprintf(kind, sizeof(kind), "%s (0x%08lX)%s", exception_name(r->ExceptionCode), r->ExceptionCode, how);
    write_report(kind, address, info->ContextRecord);
    mc_pc_shortcuts(0);
    TerminateProcess(GetCurrentProcess(), r->ExceptionCode);
    return EXCEPTION_EXECUTE_HANDLER;
}

// Setiap exception, sebelum sesiapa menangkapnya
static LONG CALLBACK first_look(EXCEPTION_POINTERS *info)
{
    const DWORD code = info->ExceptionRecord->ExceptionCode;
    if (walk_failed(info) || division_like_arm(code, info->ContextRecord))
        return EXCEPTION_CONTINUE_EXECUTION;
#ifdef _WIN64
    // Windows 64-bit mencari pengendali dengan berjalan atas tindanan. Tindanan atau RBP yang rosak: app hilang tanpa laporan. Crash dalam
    // panggilan balik tetingkap: ditelan, dan game terus rosak. Kod kita tak pernah menangkap exception ni, jadi ia terus dilaporkan.
    const uintptr_t at = info->ContextRecord->Rip;
    switch (code)
    {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_IN_PAGE_ERROR:
    case EXCEPTION_STACK_OVERFLOW:
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_PRIV_INSTRUCTION:
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
        if (ours(at) || !is_code(at))
            return crash_filter(info);
    }
#endif
    return EXCEPTION_CONTINUE_SEARCH;
}

static void abort_handler(int sig)
{
    (void)sig;
    CONTEXT context;
    RtlCaptureContext(&context);
    write_report("abort (SIGABRT)", NULL, &context);
    mc_pc_shortcuts(0);
    TerminateProcess(GetCurrentProcess(), 3);
}

// Setiap thread: simpan 64 KB tindanan untuk pengendali, supaya tindanan yang penuh pun sempat dilaporkan
void mc_catch_crash_thread(void)
{
    ULONG size = 64 * 1024;
    SetThreadStackGuarantee(&size);
}

void mc_crash_install(void)
{
    MainThread = GetCurrentThreadId();
    CrashStart = CreateEventW(NULL, FALSE, FALSE, NULL);
    CrashDone = CreateEventW(NULL, FALSE, FALSE, NULL);
    CloseHandle(CreateThread(NULL, 256 * 1024, reporter, NULL, STACK_SIZE_PARAM_IS_A_RESERVATION, &Reporter));
    AddVectoredExceptionHandler(1, first_look);
    SetUnhandledExceptionFilter(crash_filter);
    signal(SIGABRT, abort_handler);
    _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
}
