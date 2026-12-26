// C, tools/gta_harness/far_heap.c, Linux 64-bit: malloc yang sengaja menyelerakkan memori, untuk jumpa alamat 64-bit yang dimampatkan jadi 32
// bit. Setiap blok datang dari salah satu 8 kawasan yang berjauhan 1 TB, bergilir, jadi dua blok berturutan (dan blok lama + baru
// realloc) hampir tak pernah dalam 4 GB yang sama. malloc Android 11+ (Scudo) buat benda yang sama ikut nasib: pertama kali dijumpai
// 27 Dis 2026, GTA crash masa mula di Android 14 (pintu #173, p2define.cpp). Blok baru dan blok yang dibuang diisi sampah tetap:
// data yang tak dimuatkan, atau dipakai selepas dibuang, gagal setiap kali, bukan kadang-kadang. run.sh memakainya untuk semua ujian:
//   gcc -O2 -shared -fPIC -o far_heap.so far_heap.c && LD_PRELOAD=$PWD/far_heap.so <ujian>
#define _GNU_SOURCE
#include <errno.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#define REGIONS 8
#define REGION_BYTES (64ull << 30)
#define REGION_STEP (1ull << 40)
#define CLASSES 48

typedef struct block
{
    size_t size;         // muatan
    uint32_t region, kind;
    struct block *next;  // senarai bebas
    void *padding;
} block;  // 32 bait: muatan sejajar 16

static char *Next[REGIONS], *End[REGIONS];
static block *Free[REGIONS][CLASSES];
static pthread_mutex_t Lock = PTHREAD_MUTEX_INITIALIZER;
static unsigned Turn;

static void start(void)
{
    for (int i = 0; i < REGIONS; i++)
    {
        void *want = (void *)(0x100000000000ull + REGION_STEP * (uint64_t)((i * 5) % REGIONS));
        void *got = mmap(want, REGION_BYTES, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
        if (got == MAP_FAILED)
            _exit(99);
        Next[i] = (char *)got;
        End[i] = Next[i] + REGION_BYTES;
    }
}

// kelas saiz: gandaan 2 dan 1.5 daripadanya
static size_t class_size(uint32_t kind)
{
    const size_t base = (size_t)32 << (kind / 2);
    return kind & 1 ? base + base / 2 : base;
}

static uint32_t class_of(size_t size)
{
    uint32_t kind = 0;
    while (class_size(kind) < size)
        kind++;
    return kind;
}

void *malloc(size_t size)
{
    const uint32_t kind = class_of(size ? size : 1);
    if (kind >= CLASSES)
    {
        errno = ENOMEM;
        return NULL;
    }
    pthread_mutex_lock(&Lock);
    if (!Next[0])
        start();
    const uint32_t region = Turn++ % REGIONS;
    block *b = Free[region][kind];
    if (b)
        Free[region][kind] = b->next;
    else
    {
        const size_t whole = sizeof(block) + class_size(kind);
        if (Next[region] + whole > End[region])
        {
            pthread_mutex_unlock(&Lock);
            errno = ENOMEM;
            return NULL;
        }
        b = (block *)Next[region];
        Next[region] += whole;
        b->region = region;
        b->kind = kind;
    }
    pthread_mutex_unlock(&Lock);
    b->size = size;
    return memset(b + 1, 0x5A, size);
}

// blok yang dijajarkan: penunjuk ke kepala asal disimpan sejurus sebelum muatan (region = 0xffffffff)
static block *head(void *p)
{
    block *b = (block *)p - 1;
    return b->region == 0xffffffff ? b->next : b;
}

void free(void *p)
{
    if (!p)
        return;
    block *b = head(p);
    memset(b + 1, 0xA5, b->size);
    pthread_mutex_lock(&Lock);
    b->next = Free[b->region][b->kind];
    Free[b->region][b->kind] = b;
    pthread_mutex_unlock(&Lock);
}

void *calloc(size_t n, size_t size)
{
    if (size && n > (size_t)-1 / size)
        return NULL;
    void *p = malloc(n * size);
    if (p)
        memset(p, 0, n * size);
    return p;
}

void *realloc(void *p, size_t size)
{
    if (!p)
        return malloc(size);
    if (!size)
    {
        free(p);
        return NULL;
    }
    const size_t old = ((block *)p - 1)->size;
    void *fresh = malloc(size);  // sentiasa pindah
    if (!fresh)
        return NULL;
    memcpy(fresh, p, old < size ? old : size);
    free(p);
    return fresh;
}

void *memalign(size_t align, size_t size)
{
    if (align <= 16)
        return malloc(size);
    char *raw = (char *)malloc(size + align + sizeof(block));
    if (!raw)
        return NULL;
    char *at = (char *)(((uintptr_t)raw + sizeof(block) + align - 1) & ~(uintptr_t)(align - 1));
    block *mark = (block *)at - 1;
    mark->size = size;
    mark->region = 0xffffffff;
    mark->next = (block *)raw - 1;
    return at;
}

void *aligned_alloc(size_t align, size_t size)
{
    return memalign(align, size);
}

int posix_memalign(void **out, size_t align, size_t size)
{
    void *p = memalign(align, size);
    if (!p)
        return ENOMEM;
    *out = p;
    return 0;
}

void *valloc(size_t size)
{
    return memalign((size_t)sysconf(_SC_PAGESIZE), size);
}

size_t malloc_usable_size(void *p)
{
    return p ? ((block *)p - 1)->size : 0;
}
