// C, platform/android/cpp/mc_android_system.c, Android armeabi-v7a + arm64-v8a.
// Bahagian Android untuk log (platform/shared/system/mc_log.c, fungsi mc_sys_* dalam mc_system.h): nama telefon, versi Android,
// memori; dan fail dalam APK (AAssetManager). Log duduk dalam folder data app: dibuka lewat app Files ("MALAYCITY",
// FilesProvider.java) atau kabel USB. Setiap baris juga ke logcat (tag MALAYCITY).
#define _GNU_SOURCE  // funopen, gettid
#include "mc_android.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <android/asset_manager.h>
#include <android/log.h>
#include <dlfcn.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/system_properties.h>
#include <unistd.h>

#if defined(__aarch64__)
#define MC_ABI "arm64-v8a (64-bit)"
#elif defined(__arm__)
#define MC_ABI "armeabi-v7a (32-bit)"
#elif defined(__x86_64__)
#define MC_ABI "x86_64 (emulator)"
#else
#define MC_ABI "unknown"
#endif

static volatile pid_t GameThread;

void mc_android_name_game_thread(void)
{
    GameThread = gettid();
}

void mc_android_property(const char *name, char *out, size_t size)
{
    char value[PROP_VALUE_MAX] = "";
    __system_property_get(name, value);
    snprintf(out, size, "%s", value);
}

const char *mc_sys_name(void)
{
    return "Android";
}

const char *mc_sys_os_version(void)
{
    static char text[64];
    if (!text[0])
    {
        char version[32], api[16];
        mc_android_property("ro.build.version.release", version, sizeof(version));
        mc_android_property("ro.build.version.sdk", api, sizeof(api));
        snprintf(text, sizeof(text), "%s (API %s), %s", version[0] ? version : "?", api[0] ? api : "?", MC_ABI);
    }
    return text;
}

const char *mc_sys_build(void)
{
    return MC_BUILD;
}

const char *mc_sys_model(void)
{
    static char text[160];
    if (!text[0])
    {
        char maker[64], model[80];
        mc_android_property("ro.product.manufacturer", maker, sizeof(maker));
        mc_android_property("ro.product.model", model, sizeof(model));
        snprintf(text, sizeof(text), "%s %s", maker[0] ? maker : "?", model[0] ? model : "?");
    }
    return text;
}

void mc_sys_thread_name(char *out, size_t size)
{
    const pid_t id = gettid();
    char name[17] = "";
    if (id == GameThread)
        snprintf(out, size, "main");
    else if (id == getpid())
        snprintf(out, size, "ui");
    else if (prctl(PR_GET_NAME, (unsigned long)name, 0, 0, 0) == 0 && name[0])
        snprintf(out, size, "%s", name);
    else
        snprintf(out, size, "t%d", (int)id);
}

void mc_sys_log_line(const char *line)
{
    __android_log_write(ANDROID_LOG_INFO, "MALAYCITY", line);
}

static unsigned long long meminfo_kb(const char *key)
{
    unsigned long long value = 0;
    char line[128];
    FILE *f = fopen("/proc/meminfo", "r");
    if (!f)
        return 0;
    const size_t n = strlen(key);
    while (fgets(line, sizeof(line), f))
        if (!strncmp(line, key, n))
        {
            value = strtoull(line + n, NULL, 10);
            break;
        }
    fclose(f);
    return value;
}

// RSS (halaman yang benar-benar dalam RAM): cepat dibaca setiap 5 saat, PSS perlukan imbasan penuh
unsigned int mc_sys_memory_mb(void)
{
    unsigned long total = 0, resident = 0;
    FILE *f = fopen("/proc/self/statm", "r");
    if (!f)
        return 0;
    const int n = fscanf(f, "%lu %lu", &total, &resident);
    fclose(f);
    return n == 2 ? (unsigned int)((unsigned long long)resident * (unsigned long long)sysconf(_SC_PAGESIZE) / (1024 * 1024)) : 0;
}

unsigned int mc_sys_memory_free_mb(void)
{
    return (unsigned int)(meminfo_kb("MemAvailable:") / 1024);
}

void mc_sys_log_header(FILE *out)
{
    char board[64], hardware[64];
    mc_android_property("ro.board.platform", board, sizeof(board));
    mc_android_property("ro.hardware", hardware, sizeof(hardware));
    // alamat muat binari: untuk tukar alamat dalam backtrace kepada nama fungsi (tools/ci/android_symbolize.py)
    Dl_info info;
    memset(&info, 0, sizeof(info));
    dladdr((const void *)mc_sys_log_header, &info);
    fprintf(out, "binary %s loaded at %p, %s\n", info.dli_fname ? info.dli_fname : "?", info.dli_fbase, MC_ABI);
    fprintf(out, "chip %s (%s), phone memory %llu MB, free %u MB, app %u MB, memory page %ld bytes\n", board, hardware,
            meminfo_kb("MemTotal:") / 1024, mc_sys_memory_free_mb(), mc_sys_memory_mb(), sysconf(_SC_PAGESIZE));
}

// SA-MP (source/samp) /q /quit: tutup app macam butang keluar launcher
void mc_samp_platform_quit(void)
{
    mc_log("[SAMP] /quit: closing the app");
    mc_android_quit();
}

// Fail dalam APK. GTA buka fail APK dari beberapa thread: setiap satu dapat AAsset sendiri, AAssetManager selamat antara thread.
static AAssetManager *Assets;

void mc_android_set_assets(AAssetManager *manager)
{
    Assets = manager;
}

long long mc_android_asset_size(const char *path)
{
    AAsset *asset = Assets ? AAssetManager_open(Assets, path, AASSET_MODE_UNKNOWN) : NULL;
    if (!asset)
        return -1;
    const long long size = AAsset_getLength64(asset);
    AAsset_close(asset);
    return size;
}

static int asset_read(void *cookie, char *buf, int size)
{
    return AAsset_read((AAsset *)cookie, buf, (size_t)size);
}

static int asset_write(void *cookie, const char *buf, int size)
{
    (void)cookie;
    (void)buf;
    (void)size;
    errno = EACCES;
    return -1;
}

static fpos_t asset_seek(void *cookie, fpos_t offset, int whence)
{
    return AAsset_seek((AAsset *)cookie, offset, whence);
}

static int asset_close(void *cookie)
{
    AAsset_close((AAsset *)cookie);
    return 0;
}

FILE *mc_android_asset_open(const char *path)
{
    AAsset *asset = Assets ? AAssetManager_open(Assets, path, AASSET_MODE_RANDOM) : NULL;
    if (!asset)
        return NULL;
    FILE *file = funopen(asset, asset_read, asset_write, asset_seek, asset_close);
    if (!file)
        AAsset_close(asset);
    return file;
}

// SA-MP (source/samp): fail assets/ dalam APK (contoh fon nametag mcui/f/LiberationSans-Bold.ttf)
void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    AAsset *asset = Assets && path ? AAssetManager_open(Assets, path, AASSET_MODE_BUFFER) : NULL;
    if (!asset)
        return NULL;
    const size_t length = (size_t)AAsset_getLength64(asset);
    char *buf = length ? (char *)malloc(length) : NULL;
    size_t done = 0;
    while (buf && done < length)
    {
        const int n = AAsset_read(asset, buf + done, length - done);
        if (n <= 0)
            break;
        done += (size_t)n;
    }
    AAsset_close(asset);
    if (buf && done != length)
    {
        free(buf);
        buf = NULL;
    }
    if (buf && size)
        *size = length;
    return buf;
}

// Teks pada objek: tiada fon Windows di telefon, SA-MP guna fon app (source/samp/core/material_text.cpp)
void *mc_samp_platform_system_font(const char *face, int bold, size_t *size, int *start, char *chosen, size_t chosen_size)
{
    (void)face, (void)bold, (void)size, (void)start, (void)chosen, (void)chosen_size;
    return NULL;
}
