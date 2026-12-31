// C++17, platform/pc/launcher/app_update.cpp, Windows (PC). Lihat app_update.h.
#include "app_update.h"

#include "file_fetch.h"
#include "https.h"
#include "ini_file.h"
#include "json.h"
#include "mc_system.h"

#include <windows.h>

#include <algorithm>

namespace mcpc
{
namespace
{
const char *const Room = "update.tmp/";
const char *const OldFiles = "old_files.txt";  // yang perlu dibuang selepas program dibuka semula, satu setiap baris
constexpr int64_t SpaceMargin = 32ll * 1024 * 1024;
#ifdef _WIN64
const char *const Cpu = "x64";
#else
const char *const Cpu = "x86";
#endif

// Pengimbas virus dan Explorer kadang-kadang memegang fail sekejap
bool move_file(const std::string &from, const std::string &to)
{
    for (int i = 0; i < 30; ++i)
    {
        if (MoveFileExA(from.c_str(), to.c_str(), MOVEFILE_WRITE_THROUGH))
            return true;
        const DWORD why = GetLastError();
        if (why != ERROR_SHARING_VIOLATION && why != ERROR_ACCESS_DENIED && why != ERROR_LOCK_VIOLATION)
            break;
        Sleep(100);
    }
    return false;
}

std::string aside(const std::string &file)  // nama yang belum dipakai
{
    std::string name = file + ".old";
    for (int i = 2; file_size(name) >= 0 && !DeleteFileA(name.c_str()) && i < 100; ++i)
        name = file + ".old" + std::to_string(i);
    return name;
}

// Dengan '/' di hujung. files = false: folder yang masih berisi kekal
void remove_folders(const std::string &folder, bool files)
{
    WIN32_FIND_DATAA f;
    const HANDLE h = FindFirstFileA((folder + "*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do
    {
        const std::string name = f.cFileName;
        if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        {
            if (files)
                DeleteFileA((folder + name).c_str());
        }
        else if (name != "." && name != ".." && !(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            remove_folders(folder + name + "/", files);
    } while (FindNextFileA(h, &f));
    FindClose(h);
    RemoveDirectoryA(folder.c_str());
}
}  // namespace

std::string AppUpdate::address(const std::string &manifest)
{
    const size_t host = manifest.find('/', manifest.find("://") + 3);
    std::string folder = manifest.substr(0, manifest.rfind('/'));
    if (host != std::string::npos && folder.size() > host)
        folder.resize(folder.rfind('/'));
    return folder + "/pc_app/version.json";
}

const char *const AppUpdate::FileList = "app_files.txt";

AppUpdate::AppUpdate(std::string app, std::string version_url, int build, std::string cpu)
    : app_(std::move(app)), room_(app_ + Room), url_(std::move(version_url)), cpu_(cpu.empty() ? Cpu : std::move(cpu)), build_(build)
{
}

int64_t AppUpdate::bytes() const
{
    int64_t n = 0;
    for (const File &f : changed_)
        n += f.size;
    return n;
}

AppUpdate::State AppUpdate::check()
{
    changed_.clear();
    list_.clear();
    newest_ = 0;
    if (!build_)
        return State::Current;
    std::string text, error;
    Json v;
    if (!http_text(url_, text, error, 5000, 10000))
    {
        mc_log("app update: no version list (%s)", error.c_str());
        return State::Unknown;
    }
    if (!Json::parse(text, v) || !v["build"].number() || v[cpu_.c_str()].items().empty())
    {
        mc_log("app update: the version list is not valid");
        return State::Unknown;
    }
    newest_ = (int)v["build"].number();
    if (newest_ <= build_)
    {
        mc_log("app update: build %d is the newest (hosting: %d)", build_, newest_);
        return State::Current;
    }
    const std::string base = url_.substr(0, url_.rfind('/') + 1) + web_path(v["folder"].text()) + "/" + cpu_ + "/";
    for (const Json &f : v[cpu_.c_str()].items())
    {
        const File one = {f["path"].text(), base + web_path(f["path"].text()), f["sha256"].text(), f["size"].number(-1)};
        if (!safe_path(one.path) || one.sha256.size() != 64 || one.size < 0 || one.path.rfind(Room, 0) == 0)
        {
            mc_log("app update: a wrong line in the version list: %s", one.path.c_str());
            changed_.clear();
            return State::Unknown;
        }
        list_ += one.path + "\n";
        if (file_size(app_ + one.path) != one.size || file_hash(app_ + one.path, Hash::Sha256) != one.sha256)
            changed_.push_back(one);
    }
    // exe yang akhir: selagi ia belum bertukar, program lama masih boleh dibuka dan mengemas kini sekali lagi
    std::stable_partition(changed_.begin(), changed_.end(), [](const File &f) { return f.path != "malaycity.exe"; });
    const bool required = build_ < v["minimum"].number();
    mc_log("app update: build %d here, %d on the hosting%s: %u files for %s, %.1f MB", build_, newest_, required ? " (required)" : "",
           (unsigned)changed_.size(), cpu_.c_str(), (double)bytes() / 1048576.0);
    return changed_.empty() ? State::Current : required ? State::Required : State::Available;
}

bool AppUpdate::run(std::string &error)
{
    if (!write_text(room_ + "test", "test"))
    {
        mc_log("app update: %s cannot be written", app_.c_str());
        return error = "The MALAYCITY folder cannot be written. Install MALAYCITY again.", false;
    }
    DeleteFileA((room_ + "test").c_str());
    ULARGE_INTEGER free;
    if (GetDiskFreeSpaceExA(app_.c_str(), &free, nullptr, nullptr) && (int64_t)free.QuadPart < bytes() + SpaceMargin)
        return error = "Not enough disk space.", false;
    for (const File &f : changed_)
    {
        FileFetch one;
        one.url = f.url;
        one.target = room_ + f.path;
        one.hash = f.sha256;
        one.kind = Hash::Sha256;
        one.size = f.size;
        one.moved = [&](int64_t n) { moved(f.path, n); };
        one.stop = stop;
        std::string why;
        if (!one.run(why))
        {
            mc_log("app update: %s: %s", f.path.c_str(), why.c_str());
            return error = "The download stopped. Check your internet connection and try again.", false;
        }
    }
    if (!exchange(error))
        return false;
    if (!write_text(app_ + FileList, list_))
        mc_log("app update: %s cannot be written", FileList);
    mc_log("app update: build %d is in place, starting it", newest_);
    return true;
}

bool AppUpdate::exchange(std::string &error)
{
    struct Step
    {
        std::string file, old;  // old kosong = fail baru
    };
    std::vector<Step> steps, done;
    std::string list;
    for (const File &f : changed_)
    {
        const std::string file = app_ + f.path;
        steps.push_back({file, file_size(file) >= 0 ? aside(file) : ""});
        if (!steps.back().old.empty())
            list += steps.back().old + "\n";
    }
    write_text(room_ + OldFiles, list);  // dahulu: kalau PC mati di tengah, yang tinggal masih diketahui
    for (size_t i = 0; i < steps.size(); ++i)
    {
        const Step &s = steps[i];
        make_folders(s.file);
        const bool out = s.old.empty() || move_file(s.file, s.old);
        if (out && move_file(room_ + changed_[i].path, s.file))
        {
            done.push_back(s);
            continue;
        }
        mc_log("app update: %s cannot be replaced, Windows error %lu: putting everything back", s.file.c_str(), GetLastError());
        if (out && !s.old.empty())
            move_file(s.old, s.file);
        for (size_t k = done.size(); k--;)
        {
            move_file(done[k].file, room_ + changed_[k].path);  // tak perlu dimuat turun sekali lagi
            if (!done[k].old.empty())
                move_file(done[k].old, done[k].file);
        }
        DeleteFileA((room_ + OldFiles).c_str());
        return error = "A file of MALAYCITY is in use. Restart the PC and try again.", false;
    }
    return true;
}

void AppUpdate::clean(const std::string &app)
{
    const std::string room = app + Room, list = room + OldFiles;
    std::string text, left;
    if (!read_text(list, text))
        return;
    for (size_t at = 0, end; (end = text.find('\n', at)) != std::string::npos; at = end + 1)
    {
        const std::string old = text.substr(at, end - at);
        if (old.rfind(app, 0) == 0 && old.find(".old", old.size() > 6 ? old.size() - 6 : 0) != std::string::npos && file_size(old) >= 0 &&
            !DeleteFileA(old.c_str()))
            left += old + "\n";
    }
    if (!left.empty())
    {
        write_text(list, left);
        return;
    }
    DeleteFileA(list.c_str());
    remove_folders(room, false);
    mc_log("app update: the old files are gone");
}

void AppUpdate::forget(const std::string &app)
{
    remove_folders(app + Room, true);
}
}  // namespace mcpc
