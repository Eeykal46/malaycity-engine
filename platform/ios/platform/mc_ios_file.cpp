// C++, platform/ios/platform/mc_ios_file.cpp, iOS arm64.
// Indeks fail data game. Game minta fail dengan ejaan huruf yang tak tetap ("DATA\SCRIPT\..."), dan di Android APK
// (FindFileName) serta OBB (ZIPFile::Find) dicari tanpa kira huruf besar/kecil. Sistem fail iPhone tak begitu, jadi
// semua fail diindeks sekali masa mula: kunci = laluan relatif huruf kecil, nilai = laluan sebenar.
// Dua tempat (mc_ios_file.h): fail APK dalam MalayCity.app/assets/, dan fail lepas yang launcher muat turun ke
// Documents/. Indeks juga lapor ke log: bilangan dan saiz setiap tempat, folder yang diabaikan, fail sama nama (beza
// huruf sahaja), dan senarai penuh ke files.txt.
#include "mc_ios_file.h"
#include "mc_ios_system.h"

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
struct FileInfo
{
    std::string path;  // penuh
    std::string source;  // "apk" atau "data"
    long long size;
};

typedef std::unordered_map<std::string, FileInfo> Index;

std::string FolderApk;   // .../MalayCity.app/assets/
std::string AppRoot;     // .../MalayCity.app/ (laluan log fail APK jadi "assets/...")
std::string FolderData;  // .../Documents/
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
        Entry e = {entry->d_name, false, 0};
        struct stat info;
        if (stat((folder + e.name).c_str(), &info) == 0)
        {
            e.folder = S_ISDIR(info.st_mode);
            e.size = info.st_size;
        }
        entries.push_back(e);
    }
    closedir(dir);
    std::sort(entries.begin(), entries.end());
    return entries;
}

void Add(Index &index, const std::string &key, const FileInfo &file)
{
    std::pair<Index::iterator, bool> added = index.emplace(key, file);
    if (added.second)
        return;
    SameNameCount++;
    if (SameName.size() < 200)
        SameName.push_back(added.first->first + " | used " + added.first->second.path + " (" +
                           std::to_string(added.first->second.size) + " B) | ignored " + file.path + " (" +
                           std::to_string(file.size) + " B)");
}

// Masukkan setiap fail bawah folder (relatif = laluan dalam indeks). Kunci yang dah ada tak ditindih: yang diimbas dulu
// menang (susunan nama tetap), dan yang kalah dicatat.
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
        FileInfo file = {folder + e.name, summary.source, e.size};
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
                mc_ios_file_relative(row->second.path.c_str()));
}
}

extern "C" void mc_ios_file_index(const char *apk_folder, const char *data_folder)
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
    for (const Entry &e : ListDir(FolderApk))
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
        FileInfo file = {FolderData + e.name, "data", e.size};
        Add(DataIndex, Lowercase(e.name), file);
    }
    Places.push_back(data);
}

extern "C" void mc_ios_file_clear(void)
{
    AssetIndex.clear();
    DataIndex.clear();
    Places.clear();
    Ignored.clear();
    SameName.clear();
    SameNameCount = 0;
}

extern "C" void mc_ios_file_report(const char *list)
{
    mc_ios_log("data: %u APK files (inside app), %u data files (launcher folder)", (unsigned int)AssetIndex.size(),
               (unsigned int)DataIndex.size());
    for (const Summary &r : Places)
        mc_ios_log("  %-6s %6u files %9.1f MB", r.source.c_str(), r.files, r.bytes / 1048576.0);
    for (const std::string &name : Ignored)
        mc_ios_log("  ignored (not game data): %s", name.c_str());
    if (SameNameCount)
    {
        mc_ios_log("files with the same name (differ only in upper/lower case): %u", SameNameCount);
        for (const std::string &row : SameName)
            mc_ios_log("  same: %s", row.c_str());
    }
    FILE *out = fopen(list, "w");
    if (out)
    {
        fprintf(out, "# source\tbytes\tpath (assets/... = inside app, others = relative to Documents)\n");
        WriteList(out, AssetIndex);
        WriteList(out, DataIndex);
        fclose(out);
        mc_ios_log("full data file list: %s", list);
    }
}

extern "C" const char *mc_ios_file_asset(const char *relative)
{
    return Find(AssetIndex, relative);
}

extern "C" const char *mc_ios_file_data(const char *relative)
{
    return Find(DataIndex, relative);
}

// SA-MP (mc/samp, S4 /save /rs): fail dalam folder data launcher (Documents/), folder induk dicipta
extern "C" int mc_samp_platform_data_path(const char *relative, char *out, size_t size)
{
    if (!relative || !out || !size || FolderData.empty() || strstr(relative, ".."))
        return 0;
    const int n = snprintf(out, size, "%s%s", FolderData.c_str(), relative);
    if (n <= 0 || (size_t)n >= size)
        return 0;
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

extern "C" const char *mc_ios_file_relative(const char *path)
{
    if (!path)
        return "";
    size_t n = FolderData.size();
    if (n && !strncmp(path, FolderData.c_str(), n))
        return path + n;
    n = AppRoot.size();
    if (n && !strncmp(path, AppRoot.c_str(), n))
        return path + n;
    return path;
}

extern "C" int mc_ios_file_first_time(const char *key)
{
    pthread_mutex_lock(&AlreadyLoggedLock);
    bool first = AlreadyLogged.size() < 20000 && AlreadyLogged.insert(key).second;
    pthread_mutex_unlock(&AlreadyLoggedLock);
    return first;
}

extern "C" unsigned int mc_ios_file_asset_count(void)
{
    return (unsigned int)AssetIndex.size();
}

extern "C" unsigned int mc_ios_file_data_count(void)
{
    return (unsigned int)DataIndex.size();
}
