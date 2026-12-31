// C, platform/ios/platform/mc_ios_system.c, iOS arm64.
// Bahagian iOS untuk log + pengesan crash (platform/shared/system/mc_log.c, fungsi mc_sys_* dalam mc_system.h), folder rumah, model
// peranti dan memori. Log duduk dalam Documents: boleh dibuka dan dikongsi terus dari app Files.
#include "mc_ios_system.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <execinfo.h>
#include <mach-o/dyld.h>
#include <mach/mach.h>
#include <os/proc.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/sysctl.h>
#include <sys/ucontext.h>
#include <sys/utsname.h>
#include <unistd.h>

const char *mc_sys_name(void)
{
    return "iOS";
}

const char *mc_sys_os_version(void)
{
    static char version[32];
    size_t size = sizeof(version);
    if (!version[0] && sysctlbyname("kern.osproductversion", version, &size, NULL, 0) != 0)
        strcpy(version, "?");
    return version;
}

// CFBundleVersion = nombor run CI iOS
const char *mc_sys_build(void)
{
    static char text[32];
    if (!text[0])
    {
        CFStringRef build = (CFStringRef)CFBundleGetValueForInfoDictionaryKey(CFBundleGetMainBundle(), CFSTR("CFBundleVersion"));
        if (!build || CFGetTypeID(build) != CFStringGetTypeID() ||
            !CFStringGetCString(build, text, sizeof(text), kCFStringEncodingUTF8))
            strcpy(text, "?");
    }
    return text;
}

const char *mc_sys_model(void)
{
    static char model[64];
    if (!model[0])
    {
        struct utsname name;
        snprintf(model, sizeof(model), "%s", uname(&name) == 0 ? name.machine : "unknown");
    }
    return model;
}

void mc_sys_thread_name(char *out, size_t size)
{
    if (pthread_main_np())
    {
        snprintf(out, size, "main");
        return;
    }
    if (pthread_getname_np(pthread_self(), out, size) != 0 || !out[0])
    {
        uint64_t id = 0;
        pthread_threadid_np(NULL, &id);
        snprintf(out, size, "t%llu", (unsigned long long)id);
    }
}

void mc_sys_log_line(const char *line)
{
    (void)line;
}

void mc_sys_log_header(FILE *out)
{
    // alamat muat binari: untuk tukar alamat dalam backtrace kepada nama fungsi (atos/llvm-symbolizer)
    fprintf(out, "binary %s loaded at %p (slide %#lx)\n", _dyld_get_image_name(0), (void *)_dyld_get_image_header(0),
            (unsigned long)_dyld_get_image_vmaddr_slide(0));
    fprintf(out, "app memory %u MB, free before the iOS limit %u MB\n", mc_sys_memory_mb(), mc_sys_memory_free_mb());
}

unsigned int mc_sys_memory_mb(void)
{
    task_vm_info_data_t info;
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, (task_info_t)&info, &count) != KERN_SUCCESS)
        return 0;
    return (unsigned int)(info.phys_footprint / (1024 * 1024));
}

unsigned int mc_sys_memory_free_mb(void)
{
    return (unsigned int)(os_proc_available_memory() / (1024 * 1024));
}

int mc_sys_backtrace(void *context, void **frames, int max)
{
    (void)context;
    return backtrace(frames, max);
}

// backtrace_symbols_fd = dladdr atas jadual simbol binari (binari dalam IPA tak dibuang simbol), "MalayCity + N" = ofset dalam app
void mc_sys_write_frames(int fd, void *const *frames, int count)
{
    backtrace_symbols_fd(frames, count, fd);
}

void mc_sys_crash_registers(int fd, void *context)
{
#if defined(__arm64__)
    char line[320];
    ucontext_t *uc = (ucontext_t *)context;
    if (uc && uc->uc_mcontext)
    {
#if defined(__darwin_arm_thread_state64_get_pc)
        uintptr_t pc = (uintptr_t)__darwin_arm_thread_state64_get_pc(uc->uc_mcontext->__ss);
        uintptr_t lr = (uintptr_t)__darwin_arm_thread_state64_get_lr(uc->uc_mcontext->__ss);
        uintptr_t sp = (uintptr_t)__darwin_arm_thread_state64_get_sp(uc->uc_mcontext->__ss);
#else
        uintptr_t pc = (uintptr_t)uc->uc_mcontext->__ss.__pc;
        uintptr_t lr = (uintptr_t)uc->uc_mcontext->__ss.__lr;
        uintptr_t sp = (uintptr_t)uc->uc_mcontext->__ss.__sp;
#endif
        snprintf(line, sizeof(line), "pc %#lx  lr %#lx  sp %#lx  (binary slide %#lx)\n", (unsigned long)pc,
                 (unsigned long)lr, (unsigned long)sp, (unsigned long)_dyld_get_image_vmaddr_slide(0));
        mc_write_fd(fd, line);
    }
#else
    (void)fd;
    (void)context;
#endif
}

bool mc_sys_symbols_exact(const void *sample, char *name, size_t size)
{
    Dl_info di;
    memset(&di, 0, sizeof(di));
    const bool found = dladdr(sample, &di) && di.dli_sname;
    snprintf(name, size, "%s", found ? di.dli_sname : "none");
    return found && di.dli_saddr == sample;
}

// SA-MP (source/samp) /q /quit: tutup app macam butang keluar launcher (MCBridge exitApp). _exit: thread game, render dan
// audio masih jalan, jadi tiada pemusnah statik; log sudah ditulis terus (write) dan server sudah diberitahu.
void mc_samp_platform_quit(void)
{
    mc_log("[SAMP] /quit: closing the app");
    _exit(0);
}

// SA-MP (source/samp): fail dalam MalayCity.app/assets/ (contoh fon nametag mcui/f/LiberationSans-Bold.ttf)
void *mc_samp_platform_load_asset(const char *path, size_t *size)
{
    char full[1024];
    if (!path || !mc_ios_folder_app(full, sizeof(full)))
        return NULL;
    const size_t n = strlen(full);
    snprintf(full + n, sizeof(full) - n, "/assets/%s", path);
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

// Teks pada objek: tiada fon Windows di telefon, SA-MP guna fon app (source/samp/core/material_text.cpp)
void *mc_samp_platform_system_font(const char *face, int bold, size_t *size, int *start, char *chosen, size_t chosen_size)
{
    (void)face, (void)bold, (void)size, (void)start, (void)chosen, (void)chosen_size;
    return NULL;
}

int mc_ios_home_folder(char *buf, size_t size)
{
    CFURLRef url = CFCopyHomeDirectoryURL();
    if (url)
    {
        Boolean ok = CFURLGetFileSystemRepresentation(url, true, (UInt8 *)buf, (CFIndex)size);
        CFRelease(url);
        if (ok)
            return 1;
    }
    const char *home = getenv("HOME");
    if (!home || snprintf(buf, size, "%s", home) >= (int)size)
        return 0;
    return 1;
}

int mc_ios_folder_app(char *buf, size_t size)
{
    CFBundleRef bundle = CFBundleGetMainBundle();
    CFURLRef url = bundle ? CFBundleCopyResourcesDirectoryURL(bundle) : NULL;
    if (!url)
        return 0;
    Boolean ok = CFURLGetFileSystemRepresentation(url, true, (UInt8 *)buf, (CFIndex)size);
    CFRelease(url);
    return ok ? 1 : 0;
}

void mc_ios_on_main_thread(void (*call)(void *), void *argument)
{
    dispatch_async_f(dispatch_get_main_queue(), argument, call);
}
