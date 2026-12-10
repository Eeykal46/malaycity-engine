// C++17, tools/uji_rangkaian/uji_s1.cpp, Linux (CI / mesin pembangun).
// Client ujian SA-MP tanpa GTA: mc/samp/core (rangkaian.cpp, samp_teras.cpp, teks.cpp) + RakNet vendor, sambung ke
// server sebenar (open.mp + mc/samp/uji/mc_uji.amx) untuk uji protokol fasa S1 tanpa telefon.
//
//   uji_s1 <host|lan> <port> <nama> <saat> [semakan ...]      (lan = cari server dalam rangkaian setempat)
//   semakan: tersambung | gmx | join:<nama> | quit:<nama> | cek | skor:<n> | masa:<jam> | ditolak | tak_jawab
//            | notis:<teks> (notis pulau mcui "cst" yang mengandungi teks, contoh notis:Joining the game)
//            | cari_lan
// Keluar 0 bila semua semakan jumpa dalam log; 1 kalau ada yang tiada.
#include "mc_samp.h"

#include "../../mc/samp/core/rangkaian.h"
#include "../../mc/samp/core/samp_teras.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{
std::mutex Kunci;
std::vector<std::string> Log;
auto Mula = std::chrono::steady_clock::now();

double saat()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - Mula).count();
}

void simpan(const std::string &baris)
{
    std::lock_guard<std::mutex> k(Kunci);
    printf("[%7.3f] %s\n", saat(), baris.c_str());
    fflush(stdout);
    Log.push_back(baris);
}

bool ada(const std::string &cari, size_t dari = 0, size_t *di = nullptr)
{
    std::lock_guard<std::mutex> k(Kunci);
    for (size_t i = dari; i < Log.size(); i++)
        if (Log[i].find(cari) != std::string::npos)
        {
            if (di)
                *di = i;
            return true;
        }
    return false;
}

bool semak(const std::string &s)
{
    if (s == "tersambung")
        return ada("-> tersambung");
    if (s == "ditolak")
        return ada("-> ditolak");
    if (s == "tak_jawab")
        return ada("server tak jawab");
    if (s == "cari_lan")
        return ada("cari server WiFi: ");
    if (s == "cek")
        return ada("ClientCheck: jenis");
    if (s == "gmx")
    {
        size_t i = 0;
        return ada("-> server mula semula (gmx)", 0, &i) && ada("-> tersambung", i + 1);
    }
    const size_t t = s.find(':');
    if (t == std::string::npos)
        return false;
    const std::string jenis = s.substr(0, t), nilai = s.substr(t + 1);
    if (jenis == "join")
        return ada("ServerJoin: " + nilai + " (id");
    if (jenis == "quit")
        return ada("ServerQuit: " + nilai + " (id");
    if (jenis == "skor")
        return ada(": skor " + nilai + ",");
    if (jenis == "masa")
        return ada("WorldTime: jam dunia " + nilai) || ada(", jam " + nilai + ", cuaca");
    if (jenis == "notis")
        return ada("UI cst {\"k\":\"") && ada("\"t\":\"" + nilai);
    return false;
}
}  // namespace

extern "C" void mc_samp_platform_log(const char *baris)
{
    simpan(baris ? baris : "");
}

extern "C" void mc_ui_hantar(const char *ev, const char *json)
{
    simpan(std::string("UI ") + (ev ? ev : "") + " " + (json ? json : ""));
}

extern "C" void mc_ui_tunjuk(int nampak)
{
    simpan(std::string("UI tunjuk ") + (nampak ? "1" : "0"));
}

int main(int argc, char **argv)
{
    if (argc < 5)
    {
        fprintf(stderr, "guna: %s <host> <port> <nama> <saat> [semakan ...]\n", argv[0]);
        return 2;
    }
    const double tempoh = atof(argv[4]);
    mc_samp_sedia(1, argv[3]);
    if (!strcmp(argv[1], "lan"))
        mc_samp_server_lan(atoi(argv[2]), "0.3.7");
    else
        mc_samp_server(argv[1], atoi(argv[2]), "", "0.3.7");
    mc_ui_terima("ready", "[]");  // macam mcui baru dimuat

    bool papan = false;
    while (saat() < tempoh)
    {
        mcsamp::proses_ui();
        mcsamp::rangkaian_proses();
        if (!papan && mcsamp::keadaan() == mcsamp::Keadaan::Tersambung)
        {
            papan = true;
            mc_ui_terima("sb_open", "[]");  // papan skor: minta RPC 155 + senarai pemain ke UI
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
    mcsamp::rangkaian_tutup();

    int gagal = 0;
    for (int i = 5; i < argc; i++)
    {
        const bool ok = semak(argv[i]);
        printf("SEMAK %-24s %s\n", argv[i], ok ? "LULUS" : "GAGAL");
        gagal += ok ? 0 : 1;
    }
    printf("%s: %d semakan gagal\n", argv[3], gagal);
    return gagal ? 1 : 0;
}
