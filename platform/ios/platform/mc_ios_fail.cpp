// C++, platform/ios/platform/mc_ios_fail.cpp, iOS arm64.
// Indeks fail lepas dalam Documents/gamedata. Game minta fail dengan ejaan huruf yang tak tetap ("DATA\SCRIPT\..."),
// dan di Android OBB (ZIPFile::Find) serta APK (FindFileName) dicari tanpa kira huruf besar/kecil. Sistem fail iPhone
// tak begitu, jadi semua fail diindeks sekali masa mula: kunci = laluan relatif huruf kecil, nilai = laluan sebenar.
#include "mc_ios_fail.h"

#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <vector>

namespace
{
typedef std::unordered_map<std::string, std::string> Indeks;

Indeks AssetIndeks;
Indeks DataIndeks;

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
        Entri e = {entry->d_name, entry->d_type == DT_DIR};
        if (entry->d_type == DT_UNKNOWN || entry->d_type == DT_LNK)
        {
            struct stat info;
            e.folder = stat((folder + e.nama).c_str(), &info) == 0 && S_ISDIR(info.st_mode);
        }
        entries.push_back(e);
    }
    closedir(dir);
    std::sort(entries.begin(), entries.end());
    return entries;
}

// Masukkan setiap fail bawah folder (relatif = laluan dalam indeks). Kunci yang dah ada tak ditindih: yang diimbas dulu
// menang.
void Imbas(const std::string &folder, const std::string &relatif, Indeks &indeks, int dalam = 0)
{
    if (dalam > 16)
        return;
    for (const Entri &e : Isi(folder))
    {
        if (e.folder)
            Imbas(folder + e.nama + "/", relatif + e.nama + "/", indeks, dalam + 1);
        else
            indeks.emplace(HurufKecil(relatif + e.nama), folder + e.nama);
    }
}

bool BermulaDengan(const std::string &lower, const char *prefix)
{
    size_t n = strlen(prefix);
    return lower == prefix || (lower.size() > n && lower.compare(0, n, prefix) == 0 && lower[n] == '.');
}
}

extern "C" void mc_ios_fail_indeks(const char *gamedata)
{
    std::string root(gamedata);
    std::vector<Entri> mains, patches, others;
    for (const Entri &e : Isi(root))
    {
        std::string lower = HurufKecil(e.nama);
        if (e.folder && lower == "assets")
            Imbas(root + e.nama + "/", "", AssetIndeks);
        else if (e.folder && BermulaDengan(lower, "main"))
            mains.push_back(e);
        else if (e.folder && BermulaDengan(lower, "patch"))
            patches.push_back(e);
        else
            others.push_back(e);
    }
    for (const Entri &e : mains)
    {
        fprintf(stderr, "data main: %s/\n", e.nama.c_str());
        Imbas(root + e.nama + "/", "", DataIndeks);
    }
    for (const Entri &e : patches)
    {
        fprintf(stderr, "data patch: %s/\n", e.nama.c_str());
        Imbas(root + e.nama + "/", "", DataIndeks);
    }
    // isi OBB yang digabung terus dalam gamedata (fail dan folder lain di akar)
    for (const Entri &e : others)
    {
        if (e.folder)
            Imbas(root + e.nama + "/", e.nama + "/", DataIndeks);
        else
            DataIndeks.emplace(HurufKecil(e.nama), root + e.nama);
    }
}

extern "C" const char *mc_ios_fail_asset(const char *relatif)
{
    Indeks::const_iterator it = AssetIndeks.find(Kunci(relatif));
    return it == AssetIndeks.end() ? NULL : it->second.c_str();
}

extern "C" const char *mc_ios_fail_data(const char *relatif)
{
    Indeks::const_iterator it = DataIndeks.find(Kunci(relatif));
    return it == DataIndeks.end() ? NULL : it->second.c_str();
}

extern "C" unsigned int mc_ios_fail_bilangan_asset(void)
{
    return (unsigned int)AssetIndeks.size();
}

extern "C" unsigned int mc_ios_fail_bilangan_data(void)
{
    return (unsigned int)DataIndeks.size();
}
