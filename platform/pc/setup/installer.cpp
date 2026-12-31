// C++17, platform/pc/setup/installer.cpp, Windows (PC). Lihat installer.h.
#include "installer.h"

#include "app_update.h"
#include "file_fetch.h"
#include "ini_file.h"
#include "mc_system.h"
#include "places.h"
#include "webview2_runtime.h"

#include <knownfolders.h>
#include <shlobj.h>
#include <wrl/client.h>

#include <algorithm>

using mcpc::AppUpdate;
using Microsoft::WRL::ComPtr;

namespace setup
{
const char *const Versions = "https://malaycity.com/pc_app/version.json";

namespace
{
constexpr DWORD GameFilesKb = 2 * 1024 * 1024;  // Settings > Apps: data game yang launcher muat turun masa pertama dibuka
constexpr DWORD FirstWindows11 = 22000;

const char *cpu_here()
{
    USHORT process = 0, machine = 0;
    using Which = BOOL(WINAPI *)(HANDLE, USHORT *, USHORT *);
    const auto which = (Which)(void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "IsWow64Process2");  // Windows 10 1709
    if (which && which(GetCurrentProcess(), &process, &machine))
    {
        // PC ARM: Windows 11 boleh menjalankan program x64, Windows 10 hanya x86
        OSVERSIONINFOW version;
        version.dwOSVersionInfoSize = sizeof(version);
        using Version = LONG(WINAPI *)(OSVERSIONINFOW *);
        const auto read = (Version)(void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
        return machine == IMAGE_FILE_MACHINE_AMD64 || (machine == IMAGE_FILE_MACHINE_ARM64 && read && !read(&version) && version.dwBuildNumber >= FirstWindows11) ? "x64" : "x86";
    }
    SYSTEM_INFO info;
    GetNativeSystemInfo(&info);
    return info.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? "x64" : "x86";
}

std::string own_file()
{
    wchar_t path[1024];
    const DWORD n = GetModuleFileNameW(nullptr, path, 1024);
    return narrow({path, n < 1024 ? n : 0});
}

bool make_link(const std::string &file, const std::string &folder)
{
    ComPtr<IShellLinkW> link;
    ComPtr<IPersistFile> out;
    const std::wstring program = wide(windows_path(folder + Program));
    const HRESULT r = CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link));
    const bool good = !file.empty() && SUCCEEDED(r) && SUCCEEDED(link->SetPath(program.c_str())) && SUCCEEDED(link->SetWorkingDirectory(wide(windows_path(folder)).c_str())) &&
                      SUCCEEDED(link->SetIconLocation(program.c_str(), 0)) && SUCCEEDED(link->SetDescription(L"MALAYCITY")) && SUCCEEDED(link.As(&out)) &&
                      SUCCEEDED(out->Save(wide(windows_path(file)).c_str(), TRUE));
    if (!good)
        mc_log("setup: the shortcut %s was not made", file.c_str());
    return good;
}

void register_app(const std::string &folder, int64_t app_bytes)
{
    const std::string where = windows_path(folder), remove = "\"" + where + "\\" + Uninstaller + "\" --uninstall";
    bool good = set_registry_text(UninstallKey, "DisplayName", "MALAYCITY");
    good &= set_registry_text(UninstallKey, "DisplayIcon", where + "\\" + Program);
    good &= set_registry_text(UninstallKey, "Publisher", "MALAYCITY");
    good &= set_registry_text(UninstallKey, "InstallLocation", where);
    good &= set_registry_text(UninstallKey, "UninstallString", remove);
    good &= set_registry_text(UninstallKey, "QuietUninstallString", remove);
    good &= set_registry_text(UninstallKey, "URLInfoAbout", "https://malaycity.com");
    good &= set_registry_number(UninstallKey, "EstimatedSize", (DWORD)(app_bytes / 1024) + GameFilesKb);
    good &= set_registry_number(UninstallKey, "NoModify", 1);
    good &= set_registry_number(UninstallKey, "NoRepair", 1);
    if (!good)
        mc_log("setup: Windows did not take the entry for Settings > Apps");
}

// samp://host:port dalam pelayar. SA-MP atau launcher open.mp yang dah memegangnya dibiarkan
void register_links(const std::string &folder)
{
    const std::string program = "\"" + windows_path(folder + Program) + "\"", key = LinkKey;
    for (const HKEY root : {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE})  // yang pertama menang dalam Windows
        if (const std::string now = registry_text(root, key + "\\shell\\open\\command", nullptr); !now.empty() && now.find(Program) == std::string::npos)
            return mc_log("setup: samp:// links stay with %s", now.c_str());
    set_registry_text(key, nullptr, "URL:SA-MP server");
    set_registry_text(key, "URL Protocol", "");
    set_registry_text(key + "\\DefaultIcon", nullptr, program + ",0");
    set_registry_text(key + "\\shell\\open\\command", nullptr, program + " \"%1\"");
}

int64_t installed_bytes(const std::string &folder)
{
    std::string list;
    int64_t sum = 0;
    mcpc::read_text(folder + AppUpdate::FileList, list);
    for (size_t at = 0, end; (end = list.find('\n', at)) != std::string::npos; at = end + 1)
        sum += std::max<int64_t>(0, mcpc::file_size(folder + list.substr(at, end - at)));
    return sum;
}

std::string base_name(const std::string &path)
{
    return path.substr(path.rfind('/') + 1);
}
}  // namespace

std::string usual_folder()
{
    const std::string there = slashes(registry_text(HKEY_CURRENT_USER, UninstallKey, "InstallLocation"));
    if (!there.empty() && holds_malaycity(there))
        return there;
    std::string programs = known_folder(FOLDERID_UserProgramFiles);
    if (programs.empty())
        programs = known_folder(FOLDERID_LocalAppData) + "Programs/";
    return programs + "MALAYCITY/";
}

std::string chosen_folder(const std::string &picked)
{
    const std::string folder = slashes(picked);
    if (folder.size() > 3 && (empty_folder(folder) || holds_malaycity(folder)))  // bukan akar cakera: "D:/" yang kosong pun dapat D:/MALAYCITY/
        return folder;
    std::string own = folder + "MALAYCITY/";
    for (int i = 2; i < 100 && !empty_folder(own) && !holds_malaycity(own); ++i)
        own = folder + "MALAYCITY " + std::to_string(i) + "/";
    return own;
}

void Installer::show(const std::string &what, double part)
{
    const std::lock_guard<std::mutex> hold(lock_);
    what_ = what;
    part_ = part;
}

void Installer::progress(std::string &what, double &part) const
{
    const std::lock_guard<std::mutex> hold(lock_);
    what = what_;
    part = part_;
}

void Installer::tidy()
{
    if (unfinished_.empty())
        return;
    AppUpdate::forget(unfinished_);
    if (!unfinished_existed_)
        RemoveDirectoryA(unfinished_.c_str());
    unfinished_.clear();
}

int64_t Installer::bytes(const std::string &folder) const
{
    AppUpdate app(folder, versions_, AppUpdate::Install, cpu_here());
    return app.check() == AppUpdate::State::Unknown ? -1 : app.bytes();
}

Installer::End Installer::run(const std::string &folder, bool desktop, std::string &error)
{
    stop_ = false;
    const std::string cpu = cpu_here(), probe = folder + ".mc_write_test";
    const bool fresh = !holds_malaycity(folder), existed = exists(folder), need_webview = webview2_version().empty();
    const double files_part = need_webview ? .6 : 1;
    show(Program, 0);
    mc_log("setup: %s app into %s%s, WebView2 %s", cpu.c_str(), folder.c_str(), fresh ? "" : " (there is one already)", need_webview ? "missing" : "is there");

    if (unfinished_ != folder)
        tidy();
    if (fresh && unfinished_.empty())
    {
        unfinished_ = folder;
        unfinished_existed_ = existed;
    }
    if (!mcpc::write_text(probe, "test"))
    {
        mc_log("setup: %s cannot be written", folder.c_str());
        return error = "MALAYCITY cannot be installed in this folder. Choose another one.", End::Failed;
    }
    DeleteFileA(probe.c_str());

    AppUpdate app(folder, versions_, AppUpdate::Install, cpu);
    app.stop = &stop_;
    int64_t done = 0;
    const AppUpdate::State state = app.check();
    const double all = (double)std::max<int64_t>(1, app.bytes());
    app.moved = [&](const std::string &file, int64_t bytes) {
        done += bytes;
        show(base_name(file), files_part * (double)done / all);
    };
    if (state == AppUpdate::State::Unknown)
        error = "malaycity.com did not answer. Check your internet connection and try again.";
    if (state == AppUpdate::State::Unknown || !app.run(error))
        return stop_ ? End::Cancelled : End::Failed;
    unfinished_.clear();
    AppUpdate::clean(folder);

    const std::string own = own_file(), copy = folder + Uninstaller;
    if (!CopyFileA(own.c_str(), copy.c_str(), FALSE) && _stricmp(slashes(own).c_str(), slashes(copy).c_str()))
        mc_log("setup: %s was not copied, Windows error %lu", Uninstaller, GetLastError());
    DeleteFileA((copy + ":Zone.Identifier").c_str());  // tanda "dari internet" pelayar ikut disalin: Windows akan memberi amaran sekali lagi semasa membuang
    make_link(menu_link(), folder);
    if (desktop)
        make_link(desktop_link(), folder);
    register_app(folder, installed_bytes(folder));
    register_links(folder);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);

    if (need_webview)
    {
        // Pemasang Microsoft tak memberitahu kemajuannya: bar mendekati hujung, tak pernah sampai sendiri
        const ULONGLONG begun = GetTickCount64();
        install_webview2(stop_, [&] {
            const double seconds = (double)(GetTickCount64() - begun) / 1000;
            show("Microsoft WebView2", files_part + (1 - files_part) * .98 * seconds / (seconds + 25));
        });
    }
    show(Program, 1);
    mc_log("setup: build %d is installed in %s", app.newest(), folder.c_str());
    return End::Done;
}
}  // namespace setup
