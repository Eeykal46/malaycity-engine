// C++, platform/ios/platform/mc_ios_fail.cpp, iOS arm64.
// Indeks fail data game. Game minta fail dengan ejaan huruf yang tak tetap ("DATA\SCRIPT\..."), dan di Android APK
// (FindFileName) serta OBB (ZIPFile::Find) dicari tanpa kira huruf besar/kecil. Sistem fail iPhone tak begitu, jadi
// semua fail diindeks sekali masa mula: kunci = laluan relatif huruf kecil, nilai = laluan sebenar.
// Dua tempat (mc_ios_fail.h): fail APK dalam MalayCity.app/assets/, dan fail lepas yang launcher muat turun ke
// Documents/. Indeks juga lapor ke log: bilangan dan saiz setiap tempat, folder yang diabaikan, fail sama nama (beza
// huruf sahaja), dan senarai penuh ke fail.txt.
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
    std::string sumber;  // "apk" atau "data"
    long long saiz;
};

typedef std::unordered_map<std::string, Fail> Indeks;

std::string FolderApk;   // .../MalayCity.app/assets/
std::string AkarApp;     // .../MalayCity.app/ (laluan log fail APK jadi "assets/...")
std::string FolderData;  // .../Documents/
Indeks AssetIndeks;
Indeks DataIndeks;

struct Ringkasan
{
    std::string sumber;
    unsigned int fail = 0;
    long long bait = 0;
};
std::vector<Ringkasan> Tempat;
std::vector<std::string> Diabaikan;
std::vector<std::string> SamaNama;  // "kunci | dipakai ... | diabai ..."
unsigned int BilanganSamaNama;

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

void Tambah(Indeks &indeks, const std::string &kunci, const Fail &fail)
{
    std::pair<Indeks::iterator, bool> added = indeks.emplace(kunci, fail);
    if (added.second)
        return;
    BilanganSamaNama++;
    if (SamaNama.size() < 200)
        SamaNama.push_back(added.first->first + " | dipakai " + added.first->second.laluan + " (" +
                           std::to_string(added.first->second.saiz) + " B) | diabai " + fail.laluan + " (" +
                           std::to_string(fail.saiz) + " B)");
}

// Masukkan setiap fail bawah folder (relatif = laluan dalam indeks). Kunci yang dah ada tak ditindih: yang diimbas dulu
// menang (susunan nama tetap), dan yang kalah dicatat.
void Imbas(const std::string &folder, const std::string &relatif, Indeks &indeks, Ringkasan &ringkas, int dalam = 0)
{
    if (dalam > 16)
        return;
    for (const Entri &e : Isi(folder))
    {
        if (e.folder)
        {
            Imbas(folder + e.nama + "/", relatif + e.nama + "/", indeks, ringkas, dalam + 1);
            continue;
        }
        ringkas.fail++;
        ringkas.bait += e.saiz;
        Fail fail = {folder + e.nama, ringkas.sumber, e.saiz};
        Tambah(indeks, HurufKecil(relatif + e.nama), fail);
    }
}

// Akar folder data: bukan data game
bool DiabaikanDiAkarData(const Entri &e)
{
    if (e.nama.empty() || e.nama[0] == '.')
        return true;  // .mc_index.json, .mc_manifest.json (launcher), .Trash
    std::string lower = HurufKecil(e.nama);
    return e.folder && (lower == "save" || lower == "gamedata" || lower == "inbox");
}

const char *Cari(const Indeks &indeks, const char *relatif)
{
    Indeks::const_iterator it = indeks.find(Kunci(relatif));
    return it == indeks.end() ? NULL : it->second.laluan.c_str();
}

void TulisSenarai(FILE *out, const Indeks &indeks)
{
    std::vector<const Indeks::value_type *> rows;
    for (const Indeks::value_type &row : indeks)
        rows.push_back(&row);
    std::sort(rows.begin(), rows.end(),
              [](const Indeks::value_type *a, const Indeks::value_type *b) { return a->first < b->first; });
    for (const Indeks::value_type *row : rows)
        fprintf(out, "%s\t%lld\t%s\n", row->second.sumber.c_str(), row->second.saiz,
                mc_ios_fail_relatif(row->second.laluan.c_str()));
}
}

extern "C" void mc_ios_fail_indeks(const char *folder_apk, const char *folder_data)
{
    FolderApk = folder_apk ? folder_apk : "";
    FolderData = folder_data ? folder_data : "";
    AkarApp.clear();
    if (FolderApk.size() > 1)
    {
        size_t slash = FolderApk.rfind('/', FolderApk.size() - 2);
        if (slash != std::string::npos)
            AkarApp = FolderApk.substr(0, slash + 1);
    }

    Ringkasan apk;
    apk.sumber = "apk";
    for (const Entri &e : Isi(FolderApk))
    {
        if (e.folder && HurufKecil(e.nama) == "launcher")
            continue;  // HTML launcher, bukan fail GTA
        if (e.folder)
        {
            Imbas(FolderApk + e.nama + "/", e.nama + "/", AssetIndeks, apk);
            continue;
        }
        apk.fail++;
        apk.bait += e.saiz;
        Fail fail = {FolderApk + e.nama, "apk", e.saiz};
        Tambah(AssetIndeks, HurufKecil(e.nama), fail);
    }
    Tempat.push_back(apk);

    Ringkasan data;
    data.sumber = "data";
    for (const Entri &e : Isi(FolderData))
    {
        if (DiabaikanDiAkarData(e))
        {
            Diabaikan.push_back(e.nama + (e.folder ? "/" : ""));
            continue;
        }
        if (e.folder)
        {
            Imbas(FolderData + e.nama + "/", e.nama + "/", DataIndeks, data);
            continue;
        }
        data.fail++;
        data.bait += e.saiz;
        Fail fail = {FolderData + e.nama, "data", e.saiz};
        Tambah(DataIndeks, HurufKecil(e.nama), fail);
    }
    Tempat.push_back(data);
}

extern "C" void mc_ios_fail_kosongkan(void)
{
    AssetIndeks.clear();
    DataIndeks.clear();
    Tempat.clear();
    Diabaikan.clear();
    SamaNama.clear();
    BilanganSamaNama = 0;
}

extern "C" void mc_ios_fail_lapor(const char *senarai)
{
    mc_ios_log("data: %u fail APK (dalam app), %u fail data (folder launcher)", (unsigned int)AssetIndeks.size(),
               (unsigned int)DataIndeks.size());
    for (const Ringkasan &r : Tempat)
        mc_ios_log("  %-6s %6u fail %9.1f MB", r.sumber.c_str(), r.fail, r.bait / 1048576.0);
    for (const std::string &nama : Diabaikan)
        mc_ios_log("  diabaikan (bukan data game): %s", nama.c_str());
    if (BilanganSamaNama)
    {
        mc_ios_log("fail sama nama (beza huruf besar/kecil sahaja): %u", BilanganSamaNama);
        for (const std::string &row : SamaNama)
            mc_ios_log("  sama: %s", row.c_str());
    }
    FILE *out = fopen(senarai, "w");
    if (out)
    {
        fprintf(out, "# sumber\tbait\tlaluan (assets/... = dalam app, lain-lain = relatif kepada Documents)\n");
        TulisSenarai(out, AssetIndeks);
        TulisSenarai(out, DataIndeks);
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
    if (!laluan)
        return "";
    size_t n = FolderData.size();
    if (n && !strncmp(laluan, FolderData.c_str(), n))
        return laluan + n;
    n = AkarApp.size();
    if (n && !strncmp(laluan, AkarApp.c_str(), n))
        return laluan + n;
    return laluan;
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
