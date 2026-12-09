// C, platform/ios/platform/mc_ios_launcher.c, iOS arm64.
// Simpanan hasil MAIN launcher (mc_ios_launcher.h). Ditulis sekali pada main thread sebelum thread game wujud, kemudian
// dibaca sahaja.
#include "mc_ios_launcher.h"

#include <string.h>

static char FolderData[1024];
static char Nama[64];
static char Host[256];
static int Port;
static char KataLaluan[256];
static char VersiServer[64];
static int Samp = 1;

static void Salin(char *dest, size_t size, const char *src)
{
    strlcpy(dest, src ? src : "", size);
}

void mc_launcher_simpan(const char *folder_data, const char *nama, const char *host, int port, const char *kata_laluan,
                        const char *versi_server, int samp)
{
    Salin(FolderData, sizeof(FolderData), folder_data);
    size_t n = strlen(FolderData);
    while (n > 1 && FolderData[n - 1] == '/')
        FolderData[--n] = 0;
    Salin(Nama, sizeof(Nama), nama);
    Salin(Host, sizeof(Host), host);
    Port = port;
    Salin(KataLaluan, sizeof(KataLaluan), kata_laluan);
    Salin(VersiServer, sizeof(VersiServer), versi_server);
    Samp = samp ? 1 : 0;
}

const char *mc_launcher_folder_data(void)
{
    return FolderData;
}

const char *mc_launcher_nama(void)
{
    return Nama;
}

const char *mc_launcher_host(void)
{
    return Host;
}

int mc_launcher_port(void)
{
    return Port;
}

const char *mc_launcher_kata_laluan(void)
{
    return KataLaluan;
}

const char *mc_launcher_versi_server(void)
{
    return VersiServer;
}

int mc_launcher_samp(void)
{
    return Samp;
}
