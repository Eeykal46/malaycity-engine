// C++, platform/ios/platform/mc_ios_fail.cpp, iOS arm64.
// Indeks fail lepas dalam Documents/gamedata. Game minta fail dengan ejaan huruf yang tak tetap ("DATA\SCRIPT\..."),
// dan di Android OBB (ZIPFile::Find) serta APK (FindFileName) dicari tanpa kira huruf besar/kecil. Sistem fail iPhone
// tak begitu, jadi semua fail diindeks sekali masa mula: kunci = laluan relatif huruf kecil, nilai = laluan sebenar.
// Indeks juga lapor ke log: bilangan dan saiz setiap tempat, fail sama nama (yang mana dipakai), folder yang nampak
// macam salinan app Files ("data 2"), dan senarai penuh ke fail.txt.
#include "mc_ios_fail.h"
#include "mc_ios_sistem.h"

#include <ctype.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
struct Fail
{
    std::string laluan;  // penuh
    std::string sumber;  // "apk", "main:<folder>", "patch:<folder>", "akar"
    long long saiz;
};

typedef std::unordered_map<std::string, Fail> Indeks;

std::string Gamedata;
Indeks AssetIndeks;
Indeks DataIndeks;

struct Ringkasan
{
    std::string sumber;
    unsigned int fail = 0;
    long long bait = 0;
};
std::vector<Ringkasan> Tempat;
std::vector<std::string> SamaNama;  // "kunci | dipakai ... | diabai ..."
unsigned int BilanganSamaNama;
std::vector<std::string> NamaPelik;

std::unordered_set<std::string> SudahDilog;
pthread_mutex_t SudahDilogLock = PTHREAD_MUTEX_INITIALIZER;

std::string HurufKecil(const std::string &text)
{
    std::string out(text);
    for (char &c : out)
        c = (char)tolower((unsigned char)c);
    return out;
}

// "\" jadi "/", buang "./" dan "/" di depan, "//" jadi "/", ruang di hujung dibuang (macam ZIPFile::Find), huruf kecil
std::string Kunci(const char *relatif)
{
    std::string out;
    for (const char *c = relatif; *c; c++)
    {
        char ch = *c == '\\' ? '/' : *c;
        if (ch == '/' && (out.empty() || out.back() == '/'))
            continue;
        if (ch == '.' && out.empty() && (c[1] == '/' || c[1] == '\\'))
        {
            c++;
            continue;
        }
        out += (char)tolower((unsigned char)ch);
    }
    while (!out.empty() && out.back() == ' ')
        out.pop_back();
    return out;
}

struct Entri
{
    std::string nama;
    bool folder;
    long long saiz;
    bool operator<(const Entri &other) const { return nama < other.nama; }
};

// Isi satu folder, tersusun (susunan tetap walaupun ada nama sama beza huruf). Pautan simbolik diikut.
std::vector<Entri> Isi(const std::string &folder)
{
    std::vector<Entri> entries;
    DIR *dir = opendir(folder.c_str());
    if (!dir)
        return entries;
    while (struct dirent *entry = readdir(dir))
    {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        Entri e = {entry->d_name, false, 0};
        struct stat info;
        if (stat((folder + e.nama).c_str(), &info) == 0)
        {
            e.folder = S_ISDIR(info.st_mode);
            e.saiz = info.st_size;
        }
        entries.push_back(e);
    }
    closedir(dir);
    std::sort(entries.begin(), entries.end());
    return entries;
}

// Folder yang app Files cipta bila tampal nama yang dah ada dan pilih "Keep Both": "data 2", "texdb 3"
void SemakNamaPelik(const std::string &relatif, const std::string &nama)
{
    size_t space = nama.rfind(' ');
    if (space != std::string::npos && space + 1 < nama.size() &&
        std::all_of(nama.begin() + space + 1, nama.end(), [](char c) { return isdigit((unsigned char)c) != 0; }))
        NamaPelik.push_back(relatif + nama);
}

void Tambah(Indeks &indeks, const std::string &kunci, const Fail &fail)
{
    std::pair<Indeks::iterator, bool> added = indeks.emplace(kunci, fail);
    if (added.second)
        return;
    BilanganSamaNama++;
    if (SamaNama.size() < 200)
        SamaNama.push_back(added.first->first + " | dipakai " + added.first->second.sumber + " (" +
                           std::to_string(added.first->second.saiz) + " B) | diabai " + fail.sumber + " (" +
                           std::to_string(fail.saiz) + " B)");
}

// Masukkan setiap fail bawah folder (relatif = laluan dalam indeks). Kunci yang dah ada tak ditindih: yang diimbas dulu
// menang, dan yang kalah dicatat.
void Imbas(const std::string &folder, const std::string &relatif, Indeks &indeks, Ringkasan &ringkas, int dalam = 0)
{
    if (dalam > 16)
        return;
    for (const Entri &e : Isi(folder))
    {
        if (e.folder)
        {
            SemakNamaPelik(relatif, e.nama);
            Imbas(folder + e.nama + "/", relatif + e.nama + "/", indeks, ringkas, dalam + 1);
            continue;
        }
        ringkas.fail++;
        ringkas.bait += e.saiz;
        Fail fail = {folder + e.nama, ringkas.sumber, e.saiz};
        Tambah(indeks, HurufKecil(relatif + e.nama), fail);
    }
}

bool BermulaDengan(const std::string &lower, const char *prefix)
{
    size_t n = strlen(prefix);
    return lower == prefix || (lower.size() > n && lower.compare(0, n, prefix) == 0 && lower[n] == '.');
}

const char *Cari(const Indeks &indeks, const char *relatif)
{
    Indeks::const_iterator it = indeks.find(Kunci(relatif));
    return it == indeks.end() ? NULL : it->second.laluan.c_str();
}

void TulisSenarai(FILE *out, const char *jenis, const Indeks &indeks)
{
    std::vector<const Indeks::value_type *> rows;
    for (const Indeks::value_type &row : indeks)
        rows.push_back(&row);
    std::sort(rows.begin(), rows.end(),
              [](const Indeks::value_type *a, const Indeks::value_type *b) { return a->first < b->first; });
    for (const Indeks::value_type *row : rows)
        fprintf(out, "%s\t%s\t%lld\t%s\n", jenis, row->second.sumber.c_str(), row->second.saiz,
                mc_ios_fail_relatif(row->second.laluan.c_str()));
}
}

extern "C" void mc_ios_fail_indeks(const char *gamedata)
{
    Gamedata = gamedata;
    std::vector<Entri> mains, patches, others;
    for (const Entri &e : Isi(Gamedata))
    {
        std::string lower = HurufKecil(e.nama);
        if (e.folder)
            SemakNamaPelik("", e.nama);
        if (e.folder && lower == "assets")
        {
            Ringkasan ringkas;
            ringkas.sumber = "apk";
            Imbas(Gamedata + e.nama + "/", "", AssetIndeks, ringkas);
            Tempat.push_back(ringkas);
        }
        else if (e.folder && BermulaDengan(lower, "main"))
            mains.push_back(e);
        else if (e.folder && BermulaDengan(lower, "patch"))
            patches.push_back(e);
        else
            others.push_back(e);
    }
    for (const Entri &e : mains)
    {
        Ringkasan ringkas;
        ringkas.sumber = "main:" + e.nama;
        Imbas(Gamedata + e.nama + "/", "", DataIndeks, ringkas);
        Tempat.push_back(ringkas);
    }
    for (const Entri &e : patches)
    {
        Ringkasan ringkas;
        ringkas.sumber = "patch:" + e.nama;
        Imbas(Gamedata + e.nama + "/", "", DataIndeks, ringkas);
        Tempat.push_back(ringkas);
    }
    // isi OBB yang digabung terus dalam gamedata (fail dan folder lain di akar)
    Ringkasan akar;
    akar.sumber = "akar";
    for (const Entri &e : others)
    {
        if (e.folder)
        {
            Imbas(Gamedata + e.nama + "/", e.nama + "/", DataIndeks, akar);
            continue;
        }
        akar.fail++;
        akar.bait += e.saiz;
        Fail fail = {Gamedata + e.nama, "akar", e.saiz};
        Tambah(DataIndeks, HurufKecil(e.nama), fail);
    }
    if (akar.fail)
        Tempat.push_back(akar);
}

extern "C" void mc_ios_fail_lapor(const char *senarai)
{
    mc_ios_log("data: %u fail APK, %u fail OBB", (unsigned int)AssetIndeks.size(), (unsigned int)DataIndeks.size());
    for (const Ringkasan &r : Tempat)
        mc_ios_log("  %-40s %6u fail %9.1f MB", r.sumber.c_str(), r.fail, r.bait / 1048576.0);
    if (Tempat.empty())
        mc_ios_log("  (gamedata kosong)");
    for (const std::string &nama : NamaPelik)
        mc_ios_log("AMARAN folder macam salinan app Files (Keep Both): %s", nama.c_str());
    if (BilanganSamaNama)
    {
        mc_ios_log("fail sama nama dalam data: %u (yang dipakai ikut susunan main, patch, akar)", BilanganSamaNama);
        for (const std::string &row : SamaNama)
            mc_ios_log("  sama: %s", row.c_str());
    }
    FILE *out = fopen(senarai, "w");
    if (out)
    {
        fprintf(out, "# jenis\tsumber\tbait\tlaluan (relatif kepada gamedata)\n");
        TulisSenarai(out, "apk", AssetIndeks);
        TulisSenarai(out, "obb", DataIndeks);
        fclose(out);
        mc_ios_log("senarai penuh fail data: %s", senarai);
    }
}

extern "C" const char *mc_ios_fail_asset(const char *relatif)
{
    return Cari(AssetIndeks, relatif);
}

extern "C" const char *mc_ios_fail_data(const char *relatif)
{
    return Cari(DataIndeks, relatif);
}

extern "C" const char *mc_ios_fail_relatif(const char *laluan)
{
    size_t n = Gamedata.size();
    return n && !strncmp(laluan, Gamedata.c_str(), n) ? laluan + n : laluan;
}

extern "C" int mc_ios_fail_kali_pertama(const char *kunci)
{
    pthread_mutex_lock(&SudahDilogLock);
    bool first = SudahDilog.size() < 20000 && SudahDilog.insert(kunci).second;
    pthread_mutex_unlock(&SudahDilogLock);
    return first;
}

extern "C" unsigned int mc_ios_fail_bilangan_asset(void)
{
    return (unsigned int)AssetIndeks.size();
}

extern "C" unsigned int mc_ios_fail_bilangan_data(void)
{
    return (unsigned int)DataIndeks.size();
}
