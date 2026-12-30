// C++, platform/shared/files/mc_files.cpp, semua platform (iOS, Android armeabi-v7a + arm64-v8a, PC).
// Indeks fail data game. Game minta fail dengan ejaan huruf yang tak tetap ("DATA\SCRIPT\..."), dan dalam app Android asal APK
// (FindFileName) serta OBB (ZIPFile::Find) dicari tanpa kira huruf besar/kecil. Sistem fail iPhone tak begitu (dan ada telefon
// Android yang tak begitu juga), jadi semua fail diindeks sekali masa mula: kunci = laluan relatif huruf kecil, nilai = laluan
// sebenar. Dua tempat (mc_files.h): fail APK dalam app, dan fail lepas yang launcher muat turun ke folder data. Indeks juga lapor
// ke log: bilangan dan saiz setiap tempat, folder yang diabaikan, fail sama nama (beza huruf sahaja), dan senarai penuh ke
// files.txt.
#include "mc_files.h"
#include "mc_samp.h"
#include "mc_system.h"

#include <ctype.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <algorithm>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace
{
struct FileInfo
{
    std::string path;  // penuh
    std::string source;  // "apk" atau "data"
    long long size;
    long long changed;  // masa fail ditukar (saat), 0 untuk fail dalam pakej APK
};

typedef std::unordered_map<std::string, FileInfo> Index;

std::string FolderApk;   // iOS: .../MalayCity.app/assets/, Android: "apk:/"
std::string AppRoot;     // iOS: .../MalayCity.app/ (laluan log fail APK jadi "assets/...")
std::string FolderData;  // iOS: .../Documents/, Android: .../files/
mc_files_package Package;  // fail APK dalam pakej (Android); kosong = folder biasa
Index AssetIndex;
Index DataIndex;

struct Summary
{
    std::string source;
    unsigned int files = 0;
    long long bytes = 0;
};
std::vector<Summary> Places;
std::vector<std::string> Ignored;
std::vector<std::string> SameName;  // "kunci | dipakai ... | diabai ..."
unsigned int SameNameCount;

std::unordered_set<std::string> AlreadyLogged;
pthread_mutex_t AlreadyLoggedLock = PTHREAD_MUTEX_INITIALIZER;

std::string Lowercase(const std::string &text)
{
    std::string out(text);
    for (char &c : out)
        c = (char)tolower((unsigned char)c);
    return out;
}

// "\" jadi "/", buang "./" dan "/" di depan, "//" jadi "/", ruang di hujung dibuang (macam ZIPFile::Find), huruf kecil
std::string MakeKey(const char *relative)
{
    std::string out;
    for (const char *c = relative; *c; c++)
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

struct Entry
{
    std::string name;
    bool folder;
    long long size;
    long long changed;
    bool operator<(const Entry &other) const { return name < other.name; }
};

// Isi satu folder, tersusun (susunan tetap walaupun ada nama sama beza huruf). Pautan simbolik diikut.
std::vector<Entry> ListDir(const std::string &folder)
{
    std::vector<Entry> entries;
    DIR *dir = opendir(folder.c_str());
    if (!dir)
        return entries;
    while (struct dirent *entry = readdir(dir))
    {
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        Entry e = {entry->d_name, false, 0, 0};
        struct stat info;
        if (stat((folder + e.name).c_str(), &info) == 0)
        {
            e.folder = S_ISDIR(info.st_mode);
            e.size = info.st_size;
            e.changed = (long long)info.st_mtime;
        }
        entries.push_back(e);
    }
    closedir(dir);
    std::sort(entries.begin(), entries.end());
    return entries;
}

// Dua fail yang namanya beza huruf sahaja: yang TERBARU dipakai, yang kalah dicatat. Berlaku di iPhone bila huruf folder di hosting
// ditukar ("SAMP/" jadi "samp/"): launcher muat turun yang baru di sebelah yang lama.
void Add(Index &index, const std::string &key, const FileInfo &file)
{
    std::pair<Index::iterator, bool> added = index.emplace(key, file);
    if (added.second)
        return;
    FileInfo &used = added.first->second;
    FileInfo ignored = file;
    if (file.changed > used.changed)
        std::swap(used, ignored);
    SameNameCount++;
    if (SameName.size() < 200)
        SameName.push_back(key + " | used " + used.path + " (" + std::to_string(used.size) + " B) | ignored " +
                           ignored.path + " (" + std::to_string(ignored.size) + " B)");
}

// Masukkan setiap fail bawah folder (relatif = laluan dalam indeks).
void Scan(const std::string &folder, const std::string &relative, Index &index, Summary &summary, int depth = 0)
{
    if (depth > 16)
        return;
    for (const Entry &e : ListDir(folder))
    {
        if (e.folder)
        {
            Scan(folder + e.name + "/", relative + e.name + "/", index, summary, depth + 1);
            continue;
        }
        summary.files++;
        summary.bytes += e.size;
        FileInfo file = {folder + e.name, summary.source, e.size, e.changed};
        Add(index, Lowercase(relative + e.name), file);
    }
}

// Akar folder data: bukan data game
bool IgnoredAtDataRoot(const Entry &e)
{
    if (e.name.empty() || e.name[0] == '.')
        return true;  // .mc_index.json, .mc_manifest.json (launcher), .Trash
    std::string lower = Lowercase(e.name);
    return e.folder && (lower == "save" || lower == "gamedata" || lower == "inbox");
}

// Fail APK dalam pakej (Android): senarai dari assetfile.txt sendiri (baris pertama bilangan fail, kemudian satu laluan setiap baris),
// yang juga senarai yang game guna. AAssetManager tak boleh senaraikan folder dalam folder.
void AddPackageFiles(Summary &summary)
{
    size_t size = 0;
    char *text = Package.size ? (char *)mc_samp_platform_load_asset("assetfile.txt", &size) : NULL;
    if (!text)
        return;
    std::string list(text, size);
    free(text);
    std::unordered_set<std::string> seen;
    list = "assetfile.txt\n" + list;
    for (size_t start = 0; start < list.size();)
    {
        size_t end = list.find('\n', start);
        if (end == std::string::npos)
            end = list.size();
        std::string name = list.substr(start, end - start);
        start = end + 1;
        while (!name.empty() && isspace((unsigned char)name.back()))
            name.pop_back();
        if (name.empty() || name.find_first_not_of("0123456789") == std::string::npos || !seen.insert(name).second)
            continue;
        const long long bytes = Package.size(name.c_str());
        if (bytes < 0)
        {
            mc_log("  APK file listed but missing: %s", name.c_str());
            continue;
        }
        summary.files++;
        summary.bytes += bytes;
        FileInfo file = {MC_FILES_PACKAGE + name, "apk", bytes, 0};
        Add(AssetIndex, Lowercase(name), file);
    }
}

const char *Find(const Index &index, const char *relative)
{
    Index::const_iterator it = index.find(MakeKey(relative));
    return it == index.end() ? NULL : it->second.path.c_str();
}

void WriteList(FILE *out, const Index &index)
{
    std::vector<const Index::value_type *> rows;
    for (const Index::value_type &row : index)
        rows.push_back(&row);
    std::sort(rows.begin(), rows.end(),
              [](const Index::value_type *a, const Index::value_type *b) { return a->first < b->first; });
    for (const Index::value_type *row : rows)
        fprintf(out, "%s\t%lld\t%s\n", row->second.source.c_str(), row->second.size,
                mc_files_relative(row->second.path.c_str()));
}
}

extern "C" void mc_files_set_package(const mc_files_package *package)
{
    Package = package ? *package : mc_files_package();
}

extern "C" void mc_files_index(const char *apk_folder, const char *data_folder)
{
    FolderApk = apk_folder ? apk_folder : "";
    FolderData = data_folder ? data_folder : "";
    AppRoot.clear();
    if (FolderApk.size() > 1)
    {
        size_t slash = FolderApk.rfind('/', FolderApk.size() - 2);
        if (slash != std::string::npos)
            AppRoot = FolderApk.substr(0, slash + 1);
    }

    Summary apk;
    apk.source = "apk";
    if (FolderApk == MC_FILES_PACKAGE)
        AddPackageFiles(apk);
    for (const Entry &e : ListDir(FolderApk == MC_FILES_PACKAGE ? std::string() : FolderApk))
    {
        if (e.folder && Lowercase(e.name) == "launcher")
            continue;  // HTML launcher, bukan fail GTA
        if (e.folder)
        {
            Scan(FolderApk + e.name + "/", e.name + "/", AssetIndex, apk);
            continue;
        }
        apk.files++;
        apk.bytes += e.size;
        FileInfo file = {FolderApk + e.name, "apk", e.size};
        Add(AssetIndex, Lowercase(e.name), file);
    }
    Places.push_back(apk);

    Summary data;
    data.source = "data";
    for (const Entry &e : ListDir(FolderData))
    {
        if (IgnoredAtDataRoot(e))
        {
            Ignored.push_back(e.name + (e.folder ? "/" : ""));
            continue;
        }
        if (e.folder)
        {
            Scan(FolderData + e.name + "/", e.name + "/", DataIndex, data);
            continue;
        }
        data.files++;
        data.bytes += e.size;
        FileInfo file = {FolderData + e.name, "data", e.size, e.changed};
        Add(DataIndex, Lowercase(e.name), file);
    }
    Places.push_back(data);
}

extern "C" void mc_files_clear(void)
{
    AssetIndex.clear();
    DataIndex.clear();
    Places.clear();
    Ignored.clear();
    SameName.clear();
    SameNameCount = 0;
}

extern "C" void mc_files_report(const char *list)
{
    mc_log("data: %u APK files (inside app), %u data files (launcher folder)", (unsigned int)AssetIndex.size(),
               (unsigned int)DataIndex.size());
    for (const Summary &r : Places)
        mc_log("  %-6s %6u files %9.1f MB", r.source.c_str(), r.files, r.bytes / 1048576.0);
    for (const std::string &name : Ignored)
        mc_log("  ignored (not game data): %s", name.c_str());
    if (SameNameCount)
    {
        mc_log("files with the same name (differ only in upper/lower case): %u", SameNameCount);
        for (const std::string &row : SameName)
            mc_log("  same: %s", row.c_str());
    }
    FILE *out = fopen(list, "w");
    if (out)
    {
        fprintf(out, "# source\tbytes\tpath (assets/... = inside app, others = relative to the data folder)\n");
        WriteList(out, AssetIndex);
        WriteList(out, DataIndex);
        fclose(out);
        mc_log("full data file list: %s", list);
    }
}

extern "C" const char *mc_files_asset(const char *relative)
{
    return Find(AssetIndex, relative);
}

extern "C" const char *mc_files_data(const char *relative)
{
    return Find(DataIndex, relative);
}

// Pintu CutsceneMgr_overlay.cpp (source/doors/mc_doors.h)
extern "C" int mc_cutscene_files(void)
{
    const char *const files[][2] = {{"anim/cuts.img", "skipped"}, {"audio/streams/cutscene.osw", "silent"}};
    for (const auto &[file, without] : files)
    {
        if (mc_files_data(file))
            continue;
        if (mc_files_first_time(file))
            mc_log("story cutscenes are %s: %s is not in the game data", without, file);
        return 0;
    }
    return 1;
}

extern "C" FILE *mc_files_open(const char *path)
{
    if (!path)
        return NULL;
    const size_t n = sizeof(MC_FILES_PACKAGE) - 1;
    if (Package.open && !strncmp(path, MC_FILES_PACKAGE, n))
        return Package.open(path + n);
    return fopen(path, "rb");
}

// SA-MP (source/samp: /save, tetapan, chatlog, fon): fail dalam folder data launcher. Yang dah ada dipakai walaupun huruf besar / kecilnya
// lain (kod minta "SAMP/fonts/...", hosting boleh ada "samp/fonts/..."). Fail baru: folder induk dicipta.
extern "C" int mc_samp_platform_data_path(const char *relative, char *out, size_t size)
{
    if (!relative || !out || !size || FolderData.empty() || strstr(relative, ".."))
        return 0;
    const char *known = mc_files_data(relative);
    const int n = known ? snprintf(out, size, "%s", known) : snprintf(out, size, "%s%s", FolderData.c_str(), relative);
    if (n <= 0 || (size_t)n >= size)
        return 0;
    if (known)
        return 1;
    for (char *c = out + FolderData.size(); *c; ++c)
    {
        if (*c != '/')
            continue;
        *c = 0;
        mkdir(out, 0755);
        *c = '/';
    }
    return 1;
}

extern "C" const char *mc_files_relative(const char *path)
{
    static thread_local char asset[300];
    if (!path)
        return "";
    const size_t package = sizeof(MC_FILES_PACKAGE) - 1;
    if (!strncmp(path, MC_FILES_PACKAGE, package))
    {
        snprintf(asset, sizeof(asset), "assets/%s", path + package);
        return asset;
    }
    size_t n = FolderData.size();
    if (n && !strncmp(path, FolderData.c_str(), n))
        return path + n;
    n = AppRoot.size();
    if (n && !strncmp(path, AppRoot.c_str(), n))
        return path + n;
    return path;
}

extern "C" int mc_files_first_time(const char *key)
{
    pthread_mutex_lock(&AlreadyLoggedLock);
    bool first = AlreadyLogged.size() < 20000 && AlreadyLogged.insert(key).second;
    pthread_mutex_unlock(&AlreadyLoggedLock);
    return first;
}

extern "C" unsigned int mc_files_asset_count(void)
{
    return (unsigned int)AssetIndex.size();
}

extern "C" unsigned int mc_files_data_count(void)
{
    return (unsigned int)DataIndex.size();
}
