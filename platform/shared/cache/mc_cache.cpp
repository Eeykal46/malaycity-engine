// C++17, platform/shared/cache/mc_cache.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Cache muat GTA. GTA bina sekali bila fail tiada, lepas tu percaya selamanya:
//   MODELS\MINFO.BIN  CModelInfoAccelerator: ID model untuk setiap DFF dalam semua IMG, ikut susunan direktori IMG
//                     (CStreaming::LoadCdDirectory). Hash nama disemak, jadi cache salah = model TAK didaftar.
//   CINFO.BIN         CColAccel: kotak sempadan col setiap model, ColDef setiap slot col, IplDef, entiti IPL.
// Dua masalah dalam enjin ni:
//  1. SA-MP ON tambah TEXDB\SAMP.IMG + SAMPCOL.IMG dan IDE SA-MP, jadi cache mod OFF (GTA asal) salah untuk ON. Uji
//     iPhone 9 Dis 16:11: ON baca models/MINFO.BIN dari OFF, ~1550 DFF tak didaftar ("Too many objects without
//     modelinfo structures" x1001; direktori model tambahan cuma 550 slot). Jadi ON guna cache sendiri dalam
//     mc_cache/ (mc_cache_redirect, baca + tulis lewat OS_FileOpen platform). OFF kekal di tempat asal GTA.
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
constexpr int CacheVersion = 1;
constexpr const char *FolderCache = "mc_cache";

struct CacheFile
{
    const char *original;  // nama fail yang game buka (tanpa folder)
    const char *samp;  // laluan untuk SA-MP ON, relatif folder data
};
const CacheFile Cache[] = {
    {"MINFO.BIN", "mc_cache/samp_minfo.bin"},  // game buka "MODELS\MINFO.BIN"
    {"CINFO.BIN", "mc_cache/samp_cinfo.bin"},  // game buka "CINFO.BIN"
};

int SampMode = -1;  // suis SA-MP dari mc_cache_check (-1 = belum dipanggil, tiada alihan)

char lower_char(char c)
{
    return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
}

std::string lowercase(std::string s)
{
    for (char &c : s)
        c = lower_char(c);
    return s;
}

// Sama tanpa kira huruf; ruang di hujung a diabaikan (OS_FileOpen GTA buang ruang di hujung laluan).
bool same_name(const char *a, const char *b)
{
    size_t na = strlen(a);
    while (na && a[na - 1] == ' ')
        na--;
    if (na != strlen(b))
        return false;
    for (size_t i = 0; i < na; i++)
        if (lower_char(a[i]) != lower_char(b[i]))
            return false;
    return true;
}

bool counted(const std::string &lower_name)
{
    static const char *const Extensions[] = {".ide", ".ipl", ".img", ".col", ".dat", ".txd", ".dff"};
    const size_t dot = lower_name.rfind('.');
    if (dot == std::string::npos)
        return false;
    const std::string s = lower_name.substr(dot);
    for (const char *ok : Extensions)
        if (s == ok)
            return true;
    return false;
}

struct Stamp
{
    uint64_t hash = 1469598103934665603ull;  // FNV-1a 64
    unsigned files = 0;

    void mix(const void *p, size_t n)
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
Stamp compute_stamp(const fs::path &root, int samp)
{
    struct FileInfo
    {
        std::string rel;
        uint64_t size;
        int64_t mtime;
    };
    std::vector<FileInfo> files;
    std::error_code ec;
    const std::string base = root.generic_string();
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator end;
    for (; !ec && it != end; it.increment(ec))
    {
        const fs::directory_entry &e = *it;
        const std::string name = e.path().filename().string();
        std::error_code ec2;
        const bool folder = e.is_directory(ec2);
        // nama bermula '.' (indeks launcher, .Trash), folder cache kita, dan folder terlalu dalam tak dikira
        if (name.empty() || name[0] == '.' ||
            (folder && (it.depth() >= 5 || (it.depth() == 0 && same_name(name.c_str(), FolderCache)))))
        {
            if (folder)
                it.disable_recursion_pending();
            continue;
        }
        if (folder || !e.is_regular_file(ec2))
            continue;
        std::string lower_name = lowercase(name);
        if (!counted(lower_name))
            continue;
        std::string rel = e.path().generic_string();
        if (rel.compare(0, base.size(), base) == 0)
            rel.erase(0, base.size());
        while (!rel.empty() && rel[0] == '/')
            rel.erase(0, 1);
        FileInfo f;
        f.rel = lowercase(rel);
        f.size = (uint64_t)e.file_size(ec2);
        f.mtime = (int64_t)e.last_write_time(ec2).time_since_epoch().count();
        files.push_back(std::move(f));
    }
    std::sort(files.begin(), files.end(), [](const FileInfo &a, const FileInfo &b) { return a.rel < b.rel; });

    Stamp stamp;
    char header[64];
    const int n = snprintf(header, sizeof(header), "mc_cache %d samp %d", CacheVersion, samp);
    stamp.mix(header, (size_t)n);
    for (const FileInfo &f : files)
    {
        stamp.mix(f.rel.c_str(), f.rel.size() + 1);  // '\0' sebagai pemisah
        stamp.mix(&f.size, sizeof(f.size));
        stamp.mix(&f.mtime, sizeof(f.mtime));
        stamp.files++;
    }
    return stamp;
}

// Folder anak bernama nama tanpa kira huruf ("models" / "MODELS"), atau induk/nama kalau tiada.
fs::path child(const fs::path &parent, const char *name)
{
    std::error_code ec;
    for (fs::directory_iterator it(parent, ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code ec2;
        if (it->is_directory(ec2) && same_name(it->path().filename().string().c_str(), name))
            return it->path();
    }
    return parent / name;
}

// Buang fail bernama nama (tanpa kira huruf) dalam folder. Pulang bilangan fail dibuang.
int remove_files(const fs::path &folder, const char *name)
{
    std::vector<fs::path> candidate;
    std::error_code ec;
    for (fs::directory_iterator it(folder, ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code ec2;
        if (it->is_regular_file(ec2) && same_name(it->path().filename().string().c_str(), name))
            candidate.push_back(it->path());
    }
    int n = 0;
    for (const fs::path &p : candidate)
    {
        std::error_code ec3;
        if (fs::remove(p, ec3))
            n++;
    }
    return n;
}
}  // namespace

extern "C" void mc_cache_check(const char *root, int samp, char *report, size_t size)
{
    SampMode = samp ? 1 : 0;
    char missing[1];
    if (!report || !size)
    {
        report = missing;
        size = sizeof(missing);
    }
    report[0] = 0;
    if (!root || !root[0])
        return;

    const fs::path data_folder(root);
    std::error_code ec;
    const fs::path folder_cache = data_folder / FolderCache;
    fs::create_directories(folder_cache, ec);  // ON tulis cache di sini; cop kedua-dua mod pun di sini

    const Stamp stamp = compute_stamp(data_folder, SampMode);
    char new_stamp[48];
    snprintf(new_stamp, sizeof(new_stamp), "%016llx %u", (unsigned long long)stamp.hash, stamp.files);
    const std::string stamp_file = (folder_cache / (SampMode ? "stamp_samp.txt" : "stamp_gta.txt")).string();
    char old_stamp[64] = {0};
    if (FILE *f = fopen(stamp_file.c_str(), "rb"))
    {
        const size_t n = fread(old_stamp, 1, sizeof(old_stamp) - 1, f);
        old_stamp[n] = 0;
        fclose(f);
        for (size_t i = strlen(old_stamp); i > 0 && (old_stamp[i - 1] == '\n' || old_stamp[i - 1] == '\r' || old_stamp[i - 1] == ' '); i--)
            old_stamp[i - 1] = 0;
    }

    const char *cache_desc = SampMode ? "SA-MP ON, mc_cache/samp_minfo.bin + samp_cinfo.bin"
                              : "SA-MP OFF, models/MINFO.BIN + CINFO.BIN";
    if (!strcmp(old_stamp, new_stamp))
    {
        snprintf(report, size, "GTA load cache (%s): data stamp unchanged (%u files), cache kept", cache_desc, stamp.files);
        return;
    }

    int removed = 0;
    if (SampMode)
    {
        for (const CacheFile &c : Cache)
        {
            std::error_code ec2;
            if (fs::remove(data_folder / c.samp, ec2))
                removed++;
        }
    }
    else
    {
        removed += remove_files(child(data_folder, "models"), "MINFO.BIN");
        removed += remove_files(data_folder, "CINFO.BIN");
    }
    if (FILE *f = fopen(stamp_file.c_str(), "wb"))
    {
        fprintf(f, "%s\n", new_stamp);
        fclose(f);
    }
    snprintf(report, size,
             "GTA load cache (%s): data stamp %s (%u files), %d cache files removed, GTA rebuilds them while loading (once, "
             "a bit slower)",
             cache_desc, old_stamp[0] ? "changed" : "not present yet", stamp.files, removed);
}

extern "C" int mc_cache_redirect(const char *name, char *out, size_t size)
{
    if (SampMode != 1 || !name || !out || !size)
        return 0;
    const char *base = name;
    for (const char *c = name; *c; c++)
        if (*c == '/' || *c == '\\')
            base = c + 1;
    for (const CacheFile &c : Cache)
        if (same_name(base, c.original))
        {
            snprintf(out, size, "%s", c.samp);
            return 1;
        }
    return 0;
}
