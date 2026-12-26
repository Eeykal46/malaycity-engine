// C, platform/shared/launcher/mc_launcher.c, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Simpanan hasil PLAY launcher (mc_launcher.h). Ditulis sekali pada main thread sebelum thread game wujud, kemudian dibaca sahaja.
#include "mc_launcher.h"

#include <string.h>

static char FolderData[1024];
static char Name[64];
static char Host[256];
static int Port;
static char Password[256];
static char ServerVersion[64];
static int Samp = 1;
static char Address[256];

static void Copy(char *dest, size_t size, const char *src)
{
    strlcpy(dest, src ? src : "", size);
}

void mc_launcher_save(const char *data_folder, const char *name, const char *host, int port, const char *password,
                        const char *server_version, int samp)
{
    Copy(FolderData, sizeof(FolderData), data_folder);
    size_t n = strlen(FolderData);
    while (n > 1 && FolderData[n - 1] == '/')
        FolderData[--n] = 0;
    Copy(Name, sizeof(Name), name);
    Copy(Host, sizeof(Host), host);
    Port = port;
    Copy(Password, sizeof(Password), password);
    Copy(ServerVersion, sizeof(ServerVersion), server_version);
    Samp = samp ? 1 : 0;
}

void mc_launcher_save_address(const char *address)
{
    Copy(Address, sizeof(Address), address);
}

const char *mc_launcher_address(void)
{
    return Address;
}

const char *mc_launcher_folder_data(void)
{
    return FolderData;
}

const char *mc_launcher_name(void)
{
    return Name;
}

const char *mc_launcher_host(void)
{
    return Host;
}

int mc_launcher_port(void)
{
    return Port;
}

const char *mc_launcher_password(void)
{
    return Password;
}

const char *mc_launcher_server_version(void)
{
    return ServerVersion;
}

int mc_launcher_samp(void)
{
    return Samp;
}
