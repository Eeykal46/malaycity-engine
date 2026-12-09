// C++, platform/ios/platform/OSWrapperIOS.cpp, iOS arm64.
// Asal: port/linux/platform/OSWrapperLinux.cpp (Almamu, GPL-3). Unity build OS wrapper GTA: fail POSIX asal
// (main loop, fail, thread, masa, sentuhan, lapisan LIB_). Pengganti Code/Android/OSWrapperInt.cpp.
// SDL_ios.cpp di hujung ganti nv_event, nv_apk_file, nv_thread, war_gamepad, war_media dan papan kekunci Android.
// Berbanding port Linux, ANDPointing.cpp asal ikut serta: iOS ada skrin sentuh.
#include "OSWrapper/OS_AND/ANDDebug.cpp"

// Log setiap fail yang game buka (sekali setiap fail + keputusan): OS_FileOpen asal (ANDFile.cpp) dinamakan semula,
// dan OS_FileOpen di bawah panggil ia lalu tulis ke log. NvAPKOpen (SDL_ios.cpp) isi McFailLaluan bila ia yang jumpa.
#include "mc_cache.h"
#include "mc_ios_fail.h"
#include "mc_ios_sistem.h"
static thread_local const char *McFailLaluan;

// Storan Android tak beza huruf besar/kecil: "MODELS\MINFO.BIN" ditulis ke folder models/ yang sedia ada. iOS beza
// huruf, jadi fopen dalam ANDFile.cpp (fail ditulis dan fail user) cari setiap folder dan nama fail ikut ejaan sebenar
// bila laluan asal tiada (ENOENT). Fail baca biasa lalu indeks data (mc_ios_fail.cpp), yang dah tak kira huruf.
#include <dirent.h>
#include <errno.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

// Laluan mutlak dengan setiap komponen yang tiada diganti ejaan sebenar dalam folder induknya (kalau ada). Benar kalau
// ada yang berubah.
static bool mc_ios_laluan_sebenar(const char *laluan, char *keluar, size_t saiz)
{
    if (!laluan || laluan[0] != '/' || strlen(laluan) >= saiz)
        return false;
    size_t n = 0;
    bool berubah = false;
    keluar[0] = 0;
    for (const char *p = laluan; *p;)
    {
        while (*p == '/')
            p++;
        if (!*p)
            break;
        const char *hujung = strchr(p, '/');
        size_t len = hujung ? (size_t)(hujung - p) : strlen(p);
        char nama[256];
        if (len >= sizeof(nama))
            return false;
        memcpy(nama, p, len);
        nama[len] = 0;
        p += len;

        char calon[1024];
        snprintf(calon, sizeof(calon), "%s/%s", keluar, nama);
        struct stat st;
        if (lstat(calon, &st) != 0)
        {
            DIR *d = opendir(n ? keluar : "/");
            if (d)
            {
                while (struct dirent *e = readdir(d))
                    if (!strcasecmp(e->d_name, nama))
                    {
                        berubah = berubah || strcmp(e->d_name, nama) != 0;
                        strlcpy(nama, e->d_name, sizeof(nama));
                        break;
                    }
                closedir(d);
            }
        }
        size_t panjang = strlen(nama);
        if (n + 1 + panjang >= saiz)
            return false;
        keluar[n++] = '/';
        memcpy(keluar + n, nama, panjang + 1);
        n += panjang;
    }
    return berubah;
}

static FILE *mc_ios_fopen(const char *laluan, const char *mod)
{
    FILE *f = fopen(laluan, mod);
    if (f || errno != ENOENT)
        return f;
    char sebenar[1024];
    if (!mc_ios_laluan_sebenar(laluan, sebenar, sizeof(sebenar)))
    {
        errno = ENOENT;
        return NULL;
    }
    return fopen(sebenar, mod);
}

#define OS_FileOpen mc_ios_OS_FileOpen_asal
#define fopen mc_ios_fopen
#include "OSWrapper/OS_AND/ANDFile.cpp"
#undef fopen
#undef OS_FileOpen

OSFileError OS_FileOpen(OSFileDataArea area, OSFile *intoFile, const char *filename, OSFileAccessType access)
{
    McFailLaluan = NULL;
    // SA-MP ON: cache muat GTA (MODELS\MINFO.BIN, CINFO.BIN) dibaca DAN ditulis dalam mc_cache/, berasingan dari cache
    // mod OFF (platform/kongsi/cache/mc_cache.cpp)
    char cache[96];
    const bool alih_cache = filename && mc_cache_alih(filename, cache, sizeof(cache));
    OSFileError err = mc_ios_OS_FileOpen_asal(area, intoFile, alih_cache ? cache : filename, access);
    const char *mode = access == OSFAT_Write       ? "tulis"
                       : access == OSFAT_ReadWrite ? "baca+tulis"
                       : access == OSFAT_ReadAsync ? "baca-async"
                                                   : "baca";
    // dari mana: indeks data ("assets/..." dalam app, lain-lain relatif kepada Documents), atau fopen asal dalam
    // StorageRootBuffer (fail user, fail ditulis, ejaan huruf tepat)
    const char *where = err != OSFE_NoError ? "TIADA"
                        : McFailLaluan      ? mc_ios_fail_relatif(McFailLaluan)
                                            : "Documents/ (fopen)";
    char key[700];
    snprintf(key, sizeof(key), "%s|%s|%s", mode, err == OSFE_NoError ? where : "TIADA", filename ? filename : "");
    if (mc_ios_fail_kali_pertama(key))
        mc_ios_log("fail %s%s %s%s%s -> %s", mode, area == OSFDA_User ? " (user)" : "", filename ? filename : "(null)",
                   alih_cache ? " (cache SA-MP: " : "", alih_cache ? cache : "", alih_cache ? ")" : "", where);
    return err;
}
#include "OSWrapper/OS_AND/ANDGamepad.cpp"
#include "OSWrapper/OS_AND/ANDLanguage.cpp"
#include "OSWrapper/OS_AND/ANDMain.cpp"
#include "OSWrapper/OS_AND/ANDMovie.cpp"
#include "OSWrapper/OS_AND/ANDPointing.cpp"
#include "OSWrapper/OS_AND/ANDSystem.cpp"

// ANDThread.cpp di iOS. Darwin tiada gettid, tiada syscall sched_{get,set}affinity (iOS tak benarkan thread dipin ke
// CPU), pthread_setname_np Darwin cuma boleh namakan thread sendiri, dan semafor POSIX tanpa nama tak disokong.
// Header sistem dimuat dulu, kemudian nama-nama tu dialih ke fungsi di bawah untuk ANDThread.cpp sahaja (#undef
// selepas).
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/syscall.h>
#include <unistd.h>

static inline pid_t mc_ios_gettid()
{
    return (pid_t)pthread_mach_thread_np(pthread_self());
}

// Cuma dua panggilan affinity AND_CurrentThreadAffinityMask sampai sini. Gagal dengan ENOSYS: getaffinity biar
// curMask asal (3), setaffinity jadi no-op, dan iOS sendiri atur thread ke CPU.
static inline long mc_ios_syscall(long, ...)
{
    errno = ENOSYS;
    return -1;
}

// Namakan thread hanya bila ia thread semasa (had Darwin) dan nama bukan NULL. Panggilan OS_ThreadLaunch dari thread
// induk di-skip; ANDRunThread namakan dirinya sendiri bila handle dah ditulis (nama untuk debug sahaja).
static inline int mc_ios_pthread_setname_np(pthread_t thread, const char *name)
{
    if (name && pthread_equal(thread, pthread_self()))
        return pthread_setname_np(name);
    return 0;
}

// Semafor: di Darwin sem_init pulang -1 (ENOSYS), dan sem_wait/sem_post pada semafor tu gagal tanpa menunggu. Tanpa
// ganti, RenderQueue::Flush/Finish langsung tak tunggu thread GL. Diganti semafor mutex + cond, dengan nilai (untuk
// sem_getvalue) dan EAGAIN untuk sem_trywait, macam bionic.
struct mc_ios_sem
{
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    unsigned int count;
};

static int mc_ios_sem_init(mc_ios_sem *sem, int pshared, unsigned int value)
{
    pthread_mutex_init(&sem->mutex, NULL);
    pthread_cond_init(&sem->cond, NULL);
    sem->count = value;
    return 0;
}

static int mc_ios_sem_destroy(mc_ios_sem *sem)
{
    pthread_cond_destroy(&sem->cond);
    pthread_mutex_destroy(&sem->mutex);
    return 0;
}

static int mc_ios_sem_post(mc_ios_sem *sem)
{
    pthread_mutex_lock(&sem->mutex);
    sem->count++;
    pthread_cond_signal(&sem->cond);
    pthread_mutex_unlock(&sem->mutex);
    return 0;
}

static int mc_ios_sem_wait(mc_ios_sem *sem)
{
    pthread_mutex_lock(&sem->mutex);
    while (sem->count == 0)
        pthread_cond_wait(&sem->cond, &sem->mutex);
    sem->count--;
    pthread_mutex_unlock(&sem->mutex);
    return 0;
}

static int mc_ios_sem_trywait(mc_ios_sem *sem)
{
    int ret = 0;
    pthread_mutex_lock(&sem->mutex);
    if (sem->count)
        sem->count--;
    else
    {
        errno = EAGAIN;
        ret = -1;
    }
    pthread_mutex_unlock(&sem->mutex);
    return ret;
}

static int mc_ios_sem_getvalue(mc_ios_sem *sem, int *value)
{
    pthread_mutex_lock(&sem->mutex);
    *value = (int)sem->count;
    pthread_mutex_unlock(&sem->mutex);
    return 0;
}

#define gettid mc_ios_gettid
#define syscall mc_ios_syscall
#define pthread_setname_np mc_ios_pthread_setname_np
#define __NR_sched_getaffinity 0 // tak dibaca: mc_ios_syscall abaikan nombor syscall
#define __NR_sched_setaffinity 0
#define sem_t mc_ios_sem
#define sem_init mc_ios_sem_init
#define sem_destroy mc_ios_sem_destroy
#define sem_post mc_ios_sem_post
#define sem_wait mc_ios_sem_wait
#define sem_trywait mc_ios_sem_trywait
#define sem_getvalue mc_ios_sem_getvalue
#include "OSWrapper/OS_AND/ANDThread.cpp"
#undef gettid
#undef syscall
#undef pthread_setname_np
#undef __NR_sched_getaffinity
#undef __NR_sched_setaffinity
#undef sem_t
#undef sem_init
#undef sem_destroy
#undef sem_post
#undef sem_wait
#undef sem_trywait
#undef sem_getvalue

#include "OSWrapper/OS_AND/ANDTiming.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBZipFile.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBInput.cpp"
#include "OSWrapper/OS_BASE/LIB/LIBStringUtils.cpp"
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_file/nv_file.cpp"

#include "SDL_ios.cpp"
