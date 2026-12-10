// C++, mc/samp/core/samp_teras.cpp, semua platform.
// Teras client SA-MP tanpa kod GTA: suis ON/OFF, log [SAMP], senarai fail SAMP/, baris gilir mesej UI mcui.
// Rangkaian (RakNet, RPC): rangkaian.cpp.
#include "samp_teras.h"

#include "pemain_saya.h"
#include "rangkaian.h"

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>

namespace
{
std::atomic<int> Aktif{0};
char NamaPemain[32];

struct MesejUi
{
    std::string ev, args;
};
std::mutex KunciUi;
std::deque<MesejUi> BarisUi;
const size_t HadBarisUi = 256;

// Fail yang client Android lama alih ke SAMP/ (hooks.cpp, NvFOpen). nama_sahaja: banding nama fail tanpa folder.
struct Alih
{
    const char *dari;
    const char *ke;
    bool nama_sahaja;
};
const Alih SenaraiAlih[] = {
    {"mainv1.scm", "SAMP/main.scm", true},
    {"scriptv1.img", "SAMP/script.img", true},
    {"data/peds.ide", "SAMP/peds.ide", false},
    {"data/vehicles.ide", "SAMP/vehicles.ide", false},
    {"data/gta.dat", "SAMP/gta.dat", false},
    {"data/handling.cfg", "SAMP/handling.cfg", false},
    {"data/weapon.dat", "SAMP/weapon.dat", false},
};
}  // namespace

extern "C" void mc_samp_log(const char *fmt, ...)
{
    char baris[512] = "[SAMP] ";
    const size_t awalan = strlen(baris);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(baris + awalan, sizeof(baris) - awalan, fmt, ap);
    va_end(ap);
    mc_samp_platform_log(baris);
}

extern "C" void mc_samp_sedia(int aktif, const char *nama)
{
    Aktif.store(aktif ? 1 : 0);
    snprintf(NamaPemain, sizeof(NamaPemain), "%s", nama ? nama : "");
    mc_samp_log("client SA-MP MALAYCITY fasa %s: suis %s%s, nama pemain \"%s\"", MC_SAMP_FASA, aktif ? "ON" : "OFF",
                aktif ? "" : " (GTA asal, tiada SA-MP)", NamaPemain);
}

extern "C" int mc_samp_aktif(void)
{
    return Aktif.load(std::memory_order_relaxed);
}

extern "C" int mc_samp_data_dulu(void)
{
    return mc_samp_aktif();
}

extern "C" int mc_samp_alih_fail(const char *nama, char *keluar, size_t saiz)
{
    if (!mc_samp_aktif() || !nama || !keluar || saiz == 0)
        return 0;

    char kunci[256];
    size_t n = strlen(nama);
    if (n >= sizeof(kunci))
        return 0;
    for (size_t i = 0; i <= n; i++)
    {
        char c = nama[i];
        if (c == '\\')
            c = '/';
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        kunci[i] = c;
    }
    const char *mula = kunci;
    while (mula[0] == '.' && mula[1] == '/')
        mula += 2;
    while (mula[0] == '/')
        mula++;
    const char *garis = strrchr(mula, '/');
    const char *nama_fail = garis ? garis + 1 : mula;

    for (const Alih &a : SenaraiAlih)
    {
        if (strcmp(a.nama_sahaja ? nama_fail : mula, a.dari) != 0)
            continue;
        if (strlen(a.ke) >= saiz)
            return 0;
        strcpy(keluar, a.ke);
        return 1;
    }
    return 0;
}

extern "C" void mc_ui_terima(const char *ev, const char *args)
{
    if (!ev || !mc_samp_aktif())
        return;
    std::lock_guard<std::mutex> kunci(KunciUi);
    if (BarisUi.size() >= HadBarisUi)
        BarisUi.pop_front();
    BarisUi.push_back(MesejUi{ev, args ? args : "[]"});
}

namespace mcsamp
{
const char *nama_pemain()
{
    return NamaPemain;
}

void hantar_keadaan_ui()
{
    // kad "Menyambung ke server..." (host:port + status) atau pulau bilangan pemain bila tersambung (rangkaian.cpp)
    ui_keadaan();
}

void proses_ui()
{
    std::deque<MesejUi> baris;
    {
        std::lock_guard<std::mutex> kunci(KunciUi);
        if (BarisUi.empty())
            return;
        baris.swap(BarisUi);
    }
    for (const MesejUi &m : baris)
    {
        if (m.ev == "ready")
        {
            mc_samp_log("mcui sedia (WebView lutsinar), hantar keadaan: %s", nama_keadaan(keadaan()));
            hantar_keadaan_ui();
        }
        else if (m.ev == "sb_open" || m.ev == "sb_close")
            papan_skor(m.ev == "sb_open");  // senarai pemain + skor/ping (RPC 155) bila papan skor terbuka
        else if (m.ev == "sp_prev")
            pemain_saya_butang(ButangSpawn::Sebelum);  // skrin pilih kelas (S2)
        else if (m.ev == "sp_next")
            pemain_saya_butang(ButangSpawn::Seterus);
        else if (m.ev == "sp_spawn")
            pemain_saya_butang(ButangSpawn::Spawn);
        else
            mc_samp_log("mcui: %s %s (belum ada pengendali dalam fasa %s)", m.ev.c_str(), m.args.c_str(), MC_SAMP_FASA);
    }
}
}  // namespace mcsamp
