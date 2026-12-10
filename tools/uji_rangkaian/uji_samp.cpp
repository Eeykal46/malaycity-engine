// C++17, tools/uji_rangkaian/uji_samp.cpp, Linux (CI / mesin pembangun).
// Client ujian SA-MP tanpa GTA: mc/samp/core (rangkaian.cpp, pemain_saya.cpp, samp_teras.cpp, teks.cpp, cari_lan.cpp)
// + RakNet vendor + game palsu (game_palsu.cpp), sambung ke server sebenar (open.mp + mc/samp/uji/mc_uji.amx) untuk uji
// protokol fasa S1 + S2 tanpa telefon.
//
//   uji_samp <host|lan> <port> <nama> <saat> [semakan ...] [bot]      (lan = cari server dalam rangkaian setempat)
//   semakan S1: tersambung | gmx | join:<nama> | quit:<nama> | cek | skor:<n> | masa:<jam> | ditolak | tak_jawab
//               | notis:<teks> (notis pulau mcui "cst" yang mengandungi teks, contoh notis:Joining the game) | cari_lan
//   semakan S2: kelas:<kelas>:<skin> (jawapan RequestClass) | spawn:<n> (n kali spawn, RPC 52) | mati:<n> (RPC 53)
//               | skrin:<n> (skrin pilih kelas dibuka n kali) | spawn_ditolak | palsu:<teks> (arahan ke game palsu)
//               | log:<teks> (mana-mana baris log)
//   bot: tekan butang skrin pilih kelas macam pemain. Kali pertama: > > SPAWN (kelas 3, server tolak) < SPAWN;
//        kali seterusnya: SPAWN. Selang 1.5 s.
// Keluar 0 bila semua semakan jumpa dalam log; 1 kalau ada yang tiada.
#include "mc_samp.h"

#include "../../mc/samp/core/pemain_saya.h"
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

size_t kira(const std::string &cari)
{
    std::lock_guard<std::mutex> k(Kunci);
    size_t n = 0;
    for (const std::string &b : Log)
        n += b.find(cari) != std::string::npos ? 1 : 0;
    return n;
}

// Bot skrin pilih kelas: ikut "UI spawn {...}" dari pemain_saya.cpp
bool SkrinSpawn;
int BukaSkrin;
double MasaBuka;
size_t LangkahBot;

void bot(bool aktif)
{
    if (!aktif || !SkrinSpawn)
        return;
    static const char *const Pertama[] = {"sp_next", "sp_next", "sp_spawn", "sp_prev", "sp_spawn"};
    static const char *const Lain[] = {"sp_spawn"};
    const char *const *rancangan = BukaSkrin == 1 ? Pertama : Lain;
    const size_t n = BukaSkrin == 1 ? 5 : 1;
    if (LangkahBot >= n || saat() < MasaBuka + 1.5 * (double)(LangkahBot + 1))
        return;
    simpan(std::string("BOT tekan ") + rancangan[LangkahBot]);
    mc_ui_terima(rancangan[LangkahBot], "[]");
    LangkahBot++;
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
    if (s == "spawn_ditolak")
        return ada("RequestSpawn ditolak");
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
    if (jenis == "kelas")
    {
        const size_t u = nilai.find(':');
        if (u == std::string::npos)
            return false;
        return ada("RequestClass kelas " + nilai.substr(0, u) + ": boleh 1, skin " + nilai.substr(u + 1) + ",");
    }
    if (jenis == "spawn")
        return kira("; RPC 52 dihantar") >= (size_t)atoi(nilai.c_str());
    if (jenis == "mati")
        return kira(": RPC 53 dihantar") >= (size_t)atoi(nilai.c_str());
    if (jenis == "skrin")
        return kira("skrin pilih kelas dibuka #") >= (size_t)atoi(nilai.c_str());
    if (jenis == "palsu")
        return ada("PALSU " + nilai);
    if (jenis == "log")
        return ada(nilai);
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
    if (ev && json && !strcmp(ev, "spawn"))
    {
        const bool buka = strstr(json, "\"v\":1") != nullptr;
        if (buka && !SkrinSpawn)
        {
            BukaSkrin++;
            MasaBuka = saat();
            LangkahBot = 0;
        }
        SkrinSpawn = buka;
    }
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

    bool papan = false, guna_bot = false;
    for (int i = 5; i < argc; i++)
        guna_bot = guna_bot || !strcmp(argv[i], "bot");
    while (saat() < tempoh)
    {
        mcsamp::proses_ui();
        mcsamp::rangkaian_proses();
        mcsamp::pemain_saya_proses();
        bot(guna_bot);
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
        if (!strcmp(argv[i], "bot"))
            continue;
        const bool ok = semak(argv[i]);
        printf("SEMAK %-24s %s\n", argv[i], ok ? "LULUS" : "GAGAL");
        gagal += ok ? 0 : 1;
    }
    printf("%s: %d semakan gagal\n", argv[3], gagal);
    return gagal ? 1 : 0;
}
