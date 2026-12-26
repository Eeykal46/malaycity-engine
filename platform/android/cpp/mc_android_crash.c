// C, platform/android/cpp/mc_android_crash.c, Android armeabi-v7a + arm64-v8a.
// Bahagian Android untuk pengesan crash (platform/shared/system/mc_log.c): jejak fungsi dari daftar CPU masa crash, dan nama fungsi
// dari .symtab libmalaycity.so sendiri (CMake buang maklumat debug sahaja, jadi fungsi static pun ada nama, macam di iOS). Semua
// dipanggil dalam pengendali isyarat: tiada malloc, fail dibaca lewat mmap.
#define _GNU_SOURCE  // dladdr, nama daftar x86
#include "mc_system.h"

#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>
#include <link.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <ucontext.h>
#include <unistd.h>

// libunwind LLVM yang memang dipaut NDK (libunwind.a). Header dia tiada dalam NDK: hanya lima fungsi ni yang diguna.
// Konteks = daftar am dahulu, dalam susunan nombor daftar setiap CPU, kemudian daftar titik apung (tak diperlukan untuk berjalan).
typedef struct { uint64_t data[96]; } unw_context_t_;
typedef struct { uint64_t data[96]; } unw_cursor_t_;
extern int __unw_getcontext(unw_context_t_ *context);
extern int __unw_init_local(unw_cursor_t_ *cursor, unw_context_t_ *context);
extern int __unw_step(unw_cursor_t_ *cursor);
extern int __unw_get_reg(unw_cursor_t_ *cursor, int reg, uintptr_t *value);
#define MC_UNW_REG_IP (-1)

typedef struct
{
    uintptr_t pc, lr, sp;
} crash_cpu;

static bool cpu_from_signal(void *context, crash_cpu *cpu, unw_context_t_ *unw)
{
    const ucontext_t *uc = (const ucontext_t *)context;
    if (!uc)
        return false;
    const mcontext_t *m = &uc->uc_mcontext;
#if defined(__aarch64__)
    uint64_t *r = unw->data;  // x0-x28, fp, lr, sp, pc
    for (int i = 0; i < 31; i++)
        r[i] = m->regs[i];
    r[31] = m->sp;
    r[32] = m->pc;
    r[33] = 0;
    cpu->pc = m->pc;
    cpu->lr = m->regs[30];
    cpu->sp = m->sp;
#elif defined(__arm__)
    uint32_t *r = (uint32_t *)unw->data;  // r0-r12, sp, lr, pc
    const uint32_t regs[16] = {m->arm_r0, m->arm_r1, m->arm_r2, m->arm_r3, m->arm_r4, m->arm_r5, m->arm_r6, m->arm_r7,
                               m->arm_r8, m->arm_r9, m->arm_r10, m->arm_fp, m->arm_ip, m->arm_sp, m->arm_lr, m->arm_pc};
    memcpy(r, regs, sizeof(regs));
    cpu->pc = m->arm_pc;
    cpu->lr = m->arm_lr;
    cpu->sp = m->arm_sp;
#elif defined(__x86_64__)
    uint64_t *r = unw->data;  // rax rbx rcx rdx rdi rsi rbp rsp r8-r15 rip
    const int order[17] = {REG_RAX, REG_RBX, REG_RCX, REG_RDX, REG_RDI, REG_RSI, REG_RBP, REG_RSP, REG_R8,
                           REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15, REG_RIP};
    for (int i = 0; i < 17; i++)
        r[i] = (uint64_t)m->gregs[order[i]];
    cpu->pc = (uintptr_t)m->gregs[REG_RIP];
    cpu->sp = (uintptr_t)m->gregs[REG_RSP];
    cpu->lr = 0;
#else
#error "CPU not supported"
#endif
    return true;
}

int mc_sys_backtrace(void *context, void **frames, int max)
{
    // penanda masa: kalau laporan tersangkut (crash di tengah linker), app tetap ditutup lepas 10 saat
    signal(SIGALRM, SIG_DFL);
    alarm(10);

    unw_context_t_ unw;
    unw_cursor_t_ cursor;
    crash_cpu cpu = {0, 0, 0};
    memset(&unw, 0, sizeof(unw));
    if (__unw_getcontext(&unw) != 0 || !cpu_from_signal(context, &cpu, &unw))
        return 0;
    int count = 0;
    frames[count++] = (void *)cpu.pc;
    if (__unw_init_local(&cursor, &unw) == 0)
    {
        while (count < max && __unw_step(&cursor) > 0)
        {
            uintptr_t pc = 0;
            if (__unw_get_reg(&cursor, MC_UNW_REG_IP, &pc) != 0 || !pc)
                break;
            frames[count++] = (void *)pc;
        }
    }
    // alamat rosak (lompat ke NULL) tiada jadual jejak: sekurang-kurangnya siapa yang memanggil
    if (count == 1 && cpu.lr && count < max)
        frames[count++] = (void *)cpu.lr;
    return count;
}

void mc_sys_crash_registers(int fd, void *context)
{
    unw_context_t_ unw;
    crash_cpu cpu;
    if (!cpu_from_signal(context, &cpu, &unw))
        return;
    Dl_info info;
    memset(&info, 0, sizeof(info));
    dladdr((const void *)mc_sys_crash_registers, &info);
    char line[512];
    snprintf(line, sizeof(line), "pc %#lx  lr %#lx  sp %#lx  (libmalaycity.so at %p)\n", (unsigned long)cpu.pc,
             (unsigned long)cpu.lr, (unsigned long)cpu.sp, info.dli_fbase);
    mc_write_fd(fd, line);
#if defined(__aarch64__)
    const int registers = 30;
#elif defined(__arm__)
    const int registers = 13;
#else
    const int registers = 16;
#endif
    size_t n = 0;
    for (int i = 0; i < registers && n < sizeof(line); i++)
    {
#if defined(__arm__)
        const unsigned long value = ((const uint32_t *)unw.data)[i];
#else
        const unsigned long value = (unsigned long)unw.data[i];
#endif
        n += (size_t)snprintf(line + n, sizeof(line) - n, "%s%c%d=%lx", i % 8 ? " " : i ? "\n" : "",
#if defined(__aarch64__)
                              'x',
#else
                              'r',
#endif
                              i, value);
        if (i % 8 == 7 || i == registers - 1)
        {
            mc_write_fd(fd, line);
            n = 0;
        }
    }
    mc_write_fd(fd, "\n");
}

// .symtab libmalaycity.so: dipetakan dari fail bila perlu (crash, atau semakan masa mula)
typedef struct
{
    const uint8_t *file;
    size_t size;
    const ElfW(Sym) *symbols;
    size_t count;
    const char *names;
    size_t names_size;
} symbol_table;

static bool symbols_open(const char *path, symbol_table *t)
{
    memset(t, 0, sizeof(*t));
    const int fd = open(path, O_RDONLY | O_CLOEXEC);
    if (fd < 0)
        return false;
    struct stat st;
    void *map = MAP_FAILED;
    if (fstat(fd, &st) == 0 && st.st_size > (off_t)sizeof(ElfW(Ehdr)))
        map = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);
    if (map == MAP_FAILED)
        return false;
    t->file = (const uint8_t *)map;
    t->size = (size_t)st.st_size;
    const ElfW(Ehdr) *header = (const ElfW(Ehdr) *)t->file;
    if (memcmp(header->e_ident, ELFMAG, SELFMAG) != 0 || !header->e_shoff ||
        header->e_shoff + (size_t)header->e_shnum * sizeof(ElfW(Shdr)) > t->size)
        return false;
    const ElfW(Shdr) *sections = (const ElfW(Shdr) *)(t->file + header->e_shoff);
    for (int i = 0; i < header->e_shnum; i++)
    {
        const ElfW(Shdr) *s = &sections[i];
        if (s->sh_type != SHT_SYMTAB || s->sh_link >= header->e_shnum)
            continue;
        const ElfW(Shdr) *names = &sections[s->sh_link];
        if (s->sh_offset + s->sh_size > t->size || names->sh_offset + names->sh_size > t->size)
            return false;
        t->symbols = (const ElfW(Sym) *)(t->file + s->sh_offset);
        t->count = s->sh_size / sizeof(ElfW(Sym));
        t->names = (const char *)(t->file + names->sh_offset);
        t->names_size = names->sh_size;
        return true;
    }
    return false;
}

static void symbols_close(symbol_table *t)
{
    if (t->file)
        munmap((void *)t->file, t->size);
    t->file = NULL;
}

// Fungsi yang mengandungi ofset dalam binari; *from = berapa bait dari mula fungsi
static const char *symbols_find(const symbol_table *t, uintptr_t offset, uintptr_t *from)
{
    const ElfW(Sym) *best = NULL;
    uintptr_t best_start = 0;
    for (size_t i = 0; i < t->count; i++)
    {
        const ElfW(Sym) *s = &t->symbols[i];
        if ((s->st_info & 0xf) != STT_FUNC || s->st_shndx == SHN_UNDEF || s->st_name >= t->names_size)
            continue;
        uintptr_t start = s->st_value;
#if defined(__arm__)
        start &= ~(uintptr_t)1;  // bit 0 = Thumb
#endif
        if (start <= offset && (!best || start > best_start || (start == best_start && s->st_size > best->st_size)))
        {
            best = s;
            best_start = start;
        }
    }
    if (!best || (best->st_size && offset >= best_start + best->st_size + 64))
        return NULL;
    *from = offset - best_start;
    return t->names + best->st_name;
}

static bool self_library(Dl_info *info)
{
    memset(info, 0, sizeof(*info));
    return dladdr((const void *)self_library, info) && info->dli_fname && info->dli_fbase;
}

void mc_sys_write_frames(int fd, void *const *frames, int count)
{
    Dl_info self;
    symbol_table table;
    memset(&table, 0, sizeof(table));
    if (self_library(&self))
        symbols_open(self.dli_fname, &table);
    char line[600];
    for (int i = 0; i < count; i++)
    {
        uintptr_t pc = (uintptr_t)frames[i];
#if defined(__arm__)
        pc &= ~(uintptr_t)1;
#endif
        // alamat pulang menunjuk ke arahan SELEPAS panggilan: cari fungsi dari satu bait sebelumnya
        const uintptr_t look = i && pc ? pc - 1 : pc;
        Dl_info info;
        memset(&info, 0, sizeof(info));
        if (!dladdr((const void *)look, &info) || !info.dli_fname)
        {
            snprintf(line, sizeof(line), "#%02d %#lx ?\n", i, (unsigned long)pc);
            mc_write_fd(fd, line);
            continue;
        }
        const char *file = strrchr(info.dli_fname, '/');
        file = file ? file + 1 : info.dli_fname;
        const uintptr_t offset = pc - (uintptr_t)info.dli_fbase;
        uintptr_t from = 0;
        const char *name = NULL;
        if (table.symbols && info.dli_fbase == self.dli_fbase)
            name = symbols_find(&table, look - (uintptr_t)info.dli_fbase, &from);
        if (!name && info.dli_sname)
        {
            name = info.dli_sname;
            from = look - (uintptr_t)info.dli_saddr;
        }
        if (name)
            snprintf(line, sizeof(line), "#%02d %s + %#lx  %s + %lu\n", i, file, (unsigned long)offset, name, (unsigned long)from);
        else
            snprintf(line, sizeof(line), "#%02d %s + %#lx\n", i, file, (unsigned long)offset);
        mc_write_fd(fd, line);
    }
    symbols_close(&table);
}

bool mc_sys_symbols_exact(const void *sample, char *name, size_t size)
{
    Dl_info self;
    symbol_table table;
    bool exact = false;
    snprintf(name, size, "none");
    if (self_library(&self))
    {
        if (symbols_open(self.dli_fname, &table))
        {
            uintptr_t at = (uintptr_t)sample, from = 1;
#if defined(__arm__)
            at &= ~(uintptr_t)1;
#endif
            const char *found = symbols_find(&table, at - (uintptr_t)self.dli_fbase, &from);
            if (found)
                snprintf(name, size, "%s", found);
            exact = found && from == 0;
        }
        symbols_close(&table);
    }
    return exact;
}
