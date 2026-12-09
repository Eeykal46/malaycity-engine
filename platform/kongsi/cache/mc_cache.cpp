// C++17, platform/kongsi/cache/mc_cache.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Cache muat GTA. GTA bina sekali bila fail tiada, lepas tu percaya selamanya:
//   MODELS\MINFO.BIN  CModelInfoAccelerator: ID model untuk setiap DFF dalam semua IMG, ikut susunan direktori IMG
//                     (CStreaming::LoadCdDirectory). Hash nama disemak, jadi cache salah = model TAK didaftar.
//   CINFO.BIN         CColAccel: kotak sempadan col setiap model, ColDef setiap slot col, IplDef, entiti IPL.
// Dua masalah dalam enjin ni:
//  1. SA-MP ON tambah TEXDB\SAMP.IMG + SAMPCOL.IMG dan IDE SA-MP, jadi cache mod OFF (GTA asal) salah untuk ON. Uji
//     iPhone 9 Dis 16:11: ON baca models/MINFO.BIN dari OFF, ~1550 DFF tak didaftar ("Too many objects without
//     modelinfo structures" x1001; direktori model tambahan cuma 550 slot). Jadi ON guna cache sendiri dalam
//     mc_cache/ (mc_cache_alih, baca + tulis lewat OS_FileOpen platform). OFF kekal di tempat asal GTA.
//  2. Data berubah (launcher muat turun fail baru): cache lapuk. Cop data (nama, saiz, masa ubah setiap fail .ide .ipl
//     .img .col .dat .txd .dff) disimpan untuk setiap mod; lain dari yang disimpan = cache mod tu dibuang dan GTA bina
//     semula (sekali, muat lambat sikit). Macam client Android lama (MC_Limits_ModelCaches, UJI16/UJI67), tapi ikut mod.
#include "mc_cache.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace
{
// Naikkan bila cara enjin bina cache berubah (contoh had ID model baru): semua cache dibina semula.
constexpr int VersiCache = 1;
constexpr const char *FolderCache = "mc_cache";

struct FailCache
{
    const char *asal;  // nama fail yang game buka (tanpa folder)
    const char *samp;  // laluan untuk SA-MP ON, relatif folder data
};
const FailCache Cache[] = {
    {"MINFO.BIN", "mc_cache/samp_minfo.bin"},  // game buka "MODELS\MINFO.BIN"
    {"CINFO.BIN", "mc_cache/samp_cinfo.bin"},  // game buka "CINFO.BIN"
};

int ModSamp = -1;  // suis SA-MP dari mc_cache_semak (-1 = belum dipanggil, tiada alihan)

char huruf_kecil(char c)
{
    return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
}

std::string kecil(std::string s)
{
    for (char &c : s)
        c = huruf_kecil(c);
    return s;
}

// Sama tanpa kira huruf; ruang di hujung a diabaikan (OS_FileOpen GTA buang ruang di hujung laluan).
bool sama_nama(const char *a, const char *b)
{
    size_t na = strlen(a);
    while (na && a[na - 1] == ' ')
        na--;
    if (na != strlen(b))
        return false;
    for (size_t i = 0; i < na; i++)
        if (huruf_kecil(a[i]) != huruf_kecil(b[i]))
            return false;
    return true;
}

bool dikira(const std::string &nama_kecil)
{
    static const char *const Sambungan[] = {".ide", ".ipl", ".img", ".col", ".dat", ".txd", ".dff"};
    const size_t titik = nama_kecil.rfind('.');
    if (titik == std::string::npos)
        return false;
    const std::string s = nama_kecil.substr(titik);
    for (const char *ok : Sambungan)
        if (s == ok)
            return true;
    return false;
}

struct Cop
{
    uint64_t hash = 1469598103934665603ull;  // FNV-1a 64
    unsigned fail = 0;

    void campur(const void *p, size_t n)
    {
        const unsigned char *b = (const unsigned char *)p;
        for (size_t i = 0; i < n; i++)
        {
            hash ^= b[i];
            hash *= 1099511628211ull;
        }
    }
};

// Cop semua fail data yang mempengaruhi cache, disusun ikut laluan (huruf kecil) supaya susunan folder tak penting.
Cop kira_cop(const fs::path &akar, int samp)
{
    struct Fail
    {
        std::string rel;
        uint64_t saiz;
        int64_t masa;
    };
    std::vector<Fail> senarai;
    std::error_code ec;
    const std::string asas = akar.generic_string();
    fs::recursive_directory_iterator it(akar, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator hujung;
    for (; !ec && it != hujung; it.increment(ec))
    {
        const fs::directory_entry &e = *it;
        const std::string nama = e.path().filename().string();
        std::error_code ec2;
        const bool folder = e.is_directory(ec2);
        // nama bermula '.' (indeks launcher, .Trash), folder cache kita, dan folder terlalu dalam tak dikira
        if (nama.empty() || nama[0] == '.' ||
            (folder && (it.depth() >= 5 || (it.depth() == 0 && sama_nama(nama.c_str(), FolderCache)))))
        {
            if (folder)
                it.disable_recursion_pending();
            continue;
        }
        if (folder || !e.is_regular_file(ec2))
            continue;
        std::string nama_kecil = kecil(nama);
        if (!dikira(nama_kecil))
            continue;
        std::string rel = e.path().generic_string();
        if (rel.compare(0, asas.size(), asas) == 0)
            rel.erase(0, asas.size());
        while (!rel.empty() && rel[0] == '/')
            rel.erase(0, 1);
        Fail f;
        f.rel = kecil(rel);
        f.saiz = (uint64_t)e.file_size(ec2);
        f.masa = (int64_t)e.last_write_time(ec2).time_since_epoch().count();
        senarai.push_back(std::move(f));
    }
    std::sort(senarai.begin(), senarai.end(), [](const Fail &a, const Fail &b) { return a.rel < b.rel; });

    Cop cop;
    char kepala[64];
    const int n = snprintf(kepala, sizeof(kepala), "mc_cache %d samp %d", VersiCache, samp);
    cop.campur(kepala, (size_t)n);
    for (const Fail &f : senarai)
    {
        cop.campur(f.rel.c_str(), f.rel.size() + 1);  // '\0' sebagai pemisah
        cop.campur(&f.saiz, sizeof(f.saiz));
        cop.campur(&f.masa, sizeof(f.masa));
        cop.fail++;
    }
    return cop;
}

// Folder anak bernama nama tanpa kira huruf ("models" / "MODELS"), atau induk/nama kalau tiada.
fs::path anak(const fs::path &induk, const char *nama)
{
    std::error_code ec;
    for (fs::directory_iterator it(induk, ec), hujung; !ec && it != hujung; it.increment(ec))
    {
        std::error_code ec2;
        if (it->is_directory(ec2) && sama_nama(it->path().filename().string().c_str(), nama))
            return it->path();
    }
    return induk / nama;
}

// Buang fail bernama nama (tanpa kira huruf) dalam folder. Pulang bilangan fail dibuang.
int buang(const fs::path &folder, const char *nama)
{
    std::vector<fs::path> calon;
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), hujung; !ec && it != hujung; it.increment(ec))
    {
        std::error_code ec2;
        if (it->is_regular_file(ec2) && sama_nama(it->path().filename().string().c_str(), nama))
            calon.push_back(it->path());
    }
    int n = 0;
    for (const fs::path &p : calon)
    {
        std::error_code ec3;
        if (fs::remove(p, ec3))
            n++;
    }
    return n;
}
}  // namespace

extern "C" void mc_cache_semak(const char *akar, int samp, char *laporan, size_t saiz)
{
    ModSamp = samp ? 1 : 0;
    char tiada[1];
    if (!laporan || !saiz)
    {
        laporan = tiada;
        saiz = sizeof(tiada);
    }
    laporan[0] = 0;
    if (!akar || !akar[0])
        return;

    const fs::path folder_data(akar);
    std::error_code ec;
    const fs::path folder_cache = folder_data / FolderCache;
    fs::create_directories(folder_cache, ec);  // ON tulis cache di sini; cop kedua-dua mod pun di sini

    const Cop cop = kira_cop(folder_data, ModSamp);
    char baru[48];
    snprintf(baru, sizeof(baru), "%016llx %u", (unsigned long long)cop.hash, cop.fail);
    const std::string fail_cop = (folder_cache / (ModSamp ? "cop_samp.txt" : "cop_gta.txt")).string();
    char lama[64] = {0};
    if (FILE *f = fopen(fail_cop.c_str(), "rb"))
    {
        const size_t n = fread(lama, 1, sizeof(lama) - 1, f);
        lama[n] = 0;
        fclose(f);
        for (size_t i = strlen(lama); i > 0 && (lama[i - 1] == '\n' || lama[i - 1] == '\r' || lama[i - 1] == ' '); i--)
            lama[i - 1] = 0;
    }

    const char *mod = ModSamp ? "SA-MP ON, mc_cache/samp_minfo.bin + samp_cinfo.bin"
                              : "SA-MP OFF, models/MINFO.BIN + CINFO.BIN";
    if (!strcmp(lama, baru))
    {
        snprintf(laporan, saiz, "cache muat GTA (%s): cop data sama (%u fail), cache dikekalkan", mod, cop.fail);
        return;
    }

    int dibuang = 0;
    if (ModSamp)
    {
        for (const FailCache &c : Cache)
        {
            std::error_code ec2;
            if (fs::remove(folder_data / c.samp, ec2))
                dibuang++;
        }
    }
    else
    {
        dibuang += buang(anak(folder_data, "models"), "MINFO.BIN");
        dibuang += buang(folder_data, "CINFO.BIN");
    }
    if (FILE *f = fopen(fail_cop.c_str(), "wb"))
    {
        fprintf(f, "%s\n", baru);
        fclose(f);
    }
    snprintf(laporan, saiz,
             "cache muat GTA (%s): cop data %s (%u fail), %d fail cache dibuang, GTA bina semula masa muat (sekali, "
             "lambat sikit)",
             mod, lama[0] ? "berubah" : "belum ada", cop.fail, dibuang);
}

extern "C" int mc_cache_alih(const char *nama, char *keluar, size_t saiz)
{
    if (ModSamp != 1 || !nama || !keluar || !saiz)
        return 0;
    const char *asas = nama;
    for (const char *c = nama; *c; c++)
        if (*c == '/' || *c == '\\')
            asas = c + 1;
    for (const FailCache &c : Cache)
        if (sama_nama(asas, c.asal))
        {
            snprintf(keluar, saiz, "%s", c.samp);
            return 1;
        }
    return 0;
}
