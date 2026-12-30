// C++, platform/shared/oswrapper/os_files.inl, semua platform. Sebahagian daripada os_wrapper.inl (unity build).
// Fail game: ANDFile.cpp asal + log setiap fail yang game buka, dan apa yang nv_apk_file buat di Android asal (fail APK, kemudian
// fail data launcher), atas indeks platform/shared/files.

// Log setiap fail yang game buka (sekali setiap fail + keputusan): OS_FileOpen asal (ANDFile.cpp) dinamakan semula,
// dan OS_FileOpen di bawah panggil ia lalu tulis ke log. NvAPKOpen (di bawah) isi McFilePath bila ia yang jumpa.
#include "mc_cache.h"
#include "mc_files.h"
#include "mc_samp.h"
#include "mc_system.h"
static thread_local const char *McFilePath;

// Storan telefon Android biasanya tak beza huruf besar/kecil: "MODELS\MINFO.BIN" ditulis ke folder models/ yang sedia ada. iOS
// beza huruf, jadi fopen dalam ANDFile.cpp (fail ditulis dan fail user) cari setiap folder dan nama fail ikut ejaan sebenar
// bila laluan asal tiada (ENOENT). Fail baca biasa lalu indeks data (mc_files.cpp), yang dah tak kira huruf.
#include <dirent.h>
#include <errno.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

// Laluan mutlak dengan setiap komponen yang tiada diganti ejaan sebenar dalam folder induknya (kalau ada). Benar kalau
// ada yang berubah.
static bool mc_real_path(const char *path, char *out, size_t size)
{
    if (!path || path[0] != '/' || strlen(path) >= size)
        return false;
    size_t n = 0;
    bool changed = false;
    out[0] = 0;
    for (const char *p = path; *p;)
    {
        while (*p == '/')
            p++;
        if (!*p)
            break;
        const char *end = strchr(p, '/');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        char name[256];
        if (len >= sizeof(name))
            return false;
        memcpy(name, p, len);
        name[len] = 0;
        p += len;

        char candidate[1024];
        snprintf(candidate, sizeof(candidate), "%s/%s", out, name);
        struct stat st;
        if (lstat(candidate, &st) != 0)
        {
            DIR *d = opendir(n ? out : "/");
            if (d)
            {
                while (struct dirent *e = readdir(d))
                    if (!strcasecmp(e->d_name, name))
                    {
                        changed = changed || strcmp(e->d_name, name) != 0;
                        strlcpy(name, e->d_name, sizeof(name));
                        break;
                    }
                closedir(d);
            }
        }
        size_t length = strlen(name);
        if (n + 1 + length >= size)
            return false;
        out[n++] = '/';
        memcpy(out + n, name, length + 1);
        n += length;
    }
    return changed;
}

static FILE *mc_fopen_any_case(const char *path, const char *mode)
{
    FILE *f = fopen(path, mode);
    if (f || errno != ENOENT)
        return f;
    char real[1024];
    if (!mc_real_path(path, real, sizeof(real)))
    {
        errno = ENOENT;
        return NULL;
    }
    return fopen(real, mode);
}

#define OS_FileOpen mc_OS_FileOpen_original
#define fopen mc_fopen_any_case
#include "OSWrapper/OS_AND/ANDFile.cpp"
#undef fopen
#undef OS_FileOpen

OSFileError OS_FileOpen(OSFileDataArea area, OSFile *intoFile, const char *filename, OSFileAccessType access)
{
    McFilePath = NULL;
    // SA-MP ON: cache muat GTA (MODELS\MINFO.BIN, CINFO.BIN) dibaca DAN ditulis dalam mc_cache/, berasingan dari cache
    // mod OFF (platform/shared/cache/mc_cache.cpp)
    char cache[96];
    const bool redirect_cache = filename && mc_cache_redirect(filename, cache, sizeof(cache));
    OSFileError err = mc_OS_FileOpen_original(area, intoFile, redirect_cache ? cache : filename, access);
    const char *mode = access == OSFAT_Write       ? "write"
                       : access == OSFAT_ReadWrite ? "read+write"
                       : access == OSFAT_ReadAsync ? "read-async"
                                                   : "read";
    // dari mana: indeks data ("assets/..." dalam app, lain-lain relatif kepada folder data), atau fopen asal dalam
    // StorageRootBuffer (fail user, fail ditulis, ejaan huruf tepat)
    const char *where = err != OSFE_NoError ? "MISSING"
                        : McFilePath      ? mc_files_relative(McFilePath)
                                            : "data folder (fopen)";
    char key[700];
    snprintf(key, sizeof(key), "%s|%s|%s", mode, err == OSFE_NoError ? where : "MISSING", filename ? filename : "");
    if (mc_files_first_time(key))
        mc_log("file %s%s %s%s%s%s -> %s", mode, area == OSFDA_User ? " (user)" : "", filename ? filename : "(null)",
                   redirect_cache ? " (cache SA-MP: " : "", redirect_cache ? cache : "", redirect_cache ? ")" : "", where);
    return err;
}

// Fail (arahan user 8 Dis 2026: macam app Android): fail APK GTA dalam app (assets/), data lain fail lepas yang launcher muat
// turun ke folder data, tiada OBB. Susunan cari, sama macam Android: APK dulu, kemudian folder data, kemudian NvFOpen sendiri
// cuba folder simpanan. Semua tanpa kira huruf besar/kecil (mc_files.cpp).
#include "OSWrapper/OS_AND/BUILD/jnilibs/nv_apk_file/nv_apk_file.h"

char StorageRootBuffer[512];
char StorageBaseRootBuffer[512];

// Folder data launcher, dengan '/' di hujung: fail lepas yang dimuat turun ikut manifest (iOS Documents/, Android files/)
static char DataPath[512];

// assetfile.txt senaraikan assets: game minta ikut nama sahaja, tanpa folder ("AMERICAN.GXT" ialah Text/american.gxt),
// macam FindFileName nv_apk_file di Android
static OSArray<char *> AssetNames;

static void LoadAssetNames()
{
    FILE *list = mc_files_open(mc_files_asset("assetfile.txt"));
    if (!list)
        return;
    char line[512];
    while (fgets(line, sizeof(line), list))
    {
        line[strcspn(line, "\r\n")] = 0;
        if (line[0])
            AssetNames.Add(strdup(line));
    }
    fclose(list);
}

static const char *FindAsset(const char *path)
{
    for (unsigned int i = 0; i < AssetNames.n(); i++)
    {
        if (!strcasecmp(path, AssetNames[i]))
            return AssetNames[i];
    }
    for (unsigned int i = 0; i < AssetNames.n(); i++)
    {
        const char *name = strrchr(AssetNames[i], '/');
        if (name && !strcasecmp(path, name + 1))
            return AssetNames[i];
    }
    return path;
}

NvAPKFile *NvAPKOpen(const char *path)
{
    char normal[512];
    snprintf(normal, sizeof(normal), "%s", path);
    for (char *c = normal; *c; c++)
    {
        if (*c == '\\')
            *c = '/';
    }
    const char *name = normal[0] == '.' && normal[1] == '/' ? normal + 2 : normal;
    if (!name[0])
        return NULL;
    const char *full = NULL;
    // SA-MP ON (source/samp): fail yang SA-MP ganti dari SAMP/ (main.scm, script.img, gta.dat, ...), kemudian fail data
    // launcher dulu sebelum APK, macam client Android lama (NvFOpen dialih ke folder files/ sahaja)
    char samp[256];
    if (mc_samp_redirect_file(name, samp, sizeof(samp)))
    {
        full = mc_files_data(samp);
        if (full)
            mc_samp_log("file %s -> %s", name, samp);
        else
            mc_samp_log("file %s: %s MISSING from data, using the original file", name, samp);
    }
    if (!full && mc_samp_data_first())
        full = mc_files_data(name);
    // fail APK; assetfile.txt beri folder kepada nama tanpa folder, macam FindFileName Android
    if (!full)
        full = mc_files_asset(FindAsset(name));
    // fail data launcher: dalam app Android asal fail lepas dalam folder files/ (fopen lewat StorageRootBuffer dalam NvFOpen), ikut
    // laluan penuh sahaja
    if (!full)
        full = mc_files_data(name);
    if (!full)
        return NULL;
    McFilePath = full;
    return (NvAPKFile *)mc_files_open(full);
}

void NvAPKClose(NvAPKFile *file)
{
    fclose((FILE *)file);
}

int NvAPKGetc(NvAPKFile *stream)
{
    return fgetc((FILE *)stream);
}

char *NvAPKGets(char *s, int size, NvAPKFile *stream)
{
    return fgets(s, size, (FILE *)stream);
}

size_t NvAPKSize(NvAPKFile *stream)
{
    FILE *file = (FILE *)stream;
    long position = ftell(file);
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    fseek(file, position, SEEK_SET);
    return size;
}

long int NvAPKSeek(NvAPKFile *stream, long int offset, int type)
{
    return fseek((FILE *)stream, offset, type);
}

long int NvAPKTell(NvAPKFile *stream)
{
    return ftell((FILE *)stream);
}

size_t NvAPKRead(void *ptr, size_t size, size_t nmemb, NvAPKFile *stream)
{
    return fread(ptr, size, nmemb, (FILE *)stream);
}

int NvAPKEOF(NvAPKFile *stream)
{
    return feof((FILE *)stream);
}

int AND_FileDelete(const char *filename)
{
    return remove(filename) == 0;
}

int AND_FileRename(const char *oldFilename, const char *newFilename, int overWrite)
{
    if (!overWrite && access(newFilename, F_OK) == 0)
        return 0;
    return rename(oldFilename, newFilename) == 0;
}

// OBB tak digunakan (data = fail lepas dari launcher, macam app Android MALAYCITY). Laluan ni tak pernah wujud, jadi
// ZIP_FileCreate gagal dan CFileMgr::Initialise langkau kedua-dua arkib; setiap fail dicari lewat NvAPKOpen.
char *AND_FileGetArchiveName(OSFileArchive type)
{
    char *name = (char *)malloc(1024);
    snprintf(name, 1024, "%s.no-obb/%s", DataPath, type == OSFA_DataPatch ? "patch.obb" : "main.obb");
    return name;
}
