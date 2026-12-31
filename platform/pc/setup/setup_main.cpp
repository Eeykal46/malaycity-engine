// C++17, platform/pc/setup/setup_main.cpp, Windows (PC): MALAYCITY_Setup.exe, dan salinannya uninstall.exe dalam folder app.
//
// Pilihan baris arahan (untuk ujian dan pentadbir; pemain tak perlu):
//   --silent                tanpa tetingkap. Kod keluar 0 = dipasang, 1 = gagal
//   --folder <folder>       tempat pasang; yang berisi benda lain dapat folder MALAYCITY di dalamnya
//   --no-shortcut           tanpa shortcut di desktop (hanya dengan --silent)
//   --versions <alamat>     version.json lain (hosting ujian)
//   --uninstall             buang app dalam folder fail ni (Settings > Apps memanggilnya)
//   --remove <folder> [--first <proses>]   langkah kedua --uninstall, dari folder sementara
// Log: %TEMP%\MALAYCITY_Setup.log
#include "installer.h"
#include "mc_system.h"
#include "places.h"
#include "setup_window.h"
#include "uninstaller.h"

#include <windows.h>

#include <shellapi.h>

#include <cstdarg>
#include <cstdio>
#include <mutex>
#include <vector>

namespace
{
FILE *Log;
}

extern "C" void mc_log(const char *format, ...)
{
    static std::mutex lock;
    static const ULONGLONG started = GetTickCount64();
    char text[1500];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    const std::lock_guard<std::mutex> hold(lock);
    if (!Log)
        return;
    fprintf(Log, "[%8.3f] %s\n", (double)(GetTickCount64() - started) / 1000, text);
    fflush(Log);
}

extern "C" int mc_pc_rename(const char *from, const char *to)  // mc_pc_posix.h
{
    return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING) ? 0 : -1;
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    using namespace setup;
    bool silent = false, desktop = true, uninstalling = false;
    std::string folder, versions = Versions, removing;
    DWORD first = 0;
    int count = 0;
    LPWSTR *const words = CommandLineToArgvW(GetCommandLineW(), &count);
    for (int i = 1; i < count; ++i)
    {
        const std::string a = narrow(words[i]), value = i + 1 < count ? narrow(words[i + 1]) : "";
        if (a == "--silent")
            silent = true;
        else if (a == "--no-shortcut")
            desktop = false;
        else if (a == "--uninstall")
            uninstalling = true;
        else if (a == "--folder")
            folder = chosen_folder(value), ++i;
        else if (a == "--versions")
            versions = value, ++i;
        else if (a == "--remove")
            removing = slashes(value), ++i;
        else if (a == "--first")
            first = strtoul(value.c_str(), nullptr, 10), ++i;
    }
    LocalFree(words);
    // uninstall.exe dibuka dengan tangan: halaman Settings > Apps Windows, yang bertanya dahulu
    wchar_t own[1024] = L"";
    GetModuleFileNameW(nullptr, own, 1024);
    if (const std::string name = narrow(own); count < 2 && name.size() > strlen(Uninstaller) && !_stricmp(name.c_str() + name.size() - strlen(Uninstaller), Uninstaller))
        return (INT_PTR)ShellExecuteW(nullptr, L"open", L"ms-settings:appsfeatures", nullptr, nullptr, SW_SHOWNORMAL) > 32 ? 0 : 1;
    Log = fopen(temporary_file(uninstalling ? "MALAYCITY_Uninstall.log" : removing.empty() ? "MALAYCITY_Setup.log" : "MALAYCITY_Remove.log").c_str(), "w");

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (uninstalling)
        return uninstall();
    if (!removing.empty())
        return remove_app(removing, first);
    if (folder.empty())
        folder = usual_folder();
    if (silent)
    {
        Installer installer(versions);
        std::string error;
        const Installer::End end = installer.run(folder, desktop, error);
        if (end != Installer::End::Done)
            mc_log("setup: failed: %s", error.c_str());
        return end == Installer::End::Done ? 0 : 1;
    }

    // Dibuka dua kali: yang pertama ke depan
    CreateMutexW(nullptr, FALSE, L"MALAYCITY-setup");
    if (GetLastError() == ERROR_ALREADY_EXISTS)
        if (const HWND there = FindWindowW(L"MALAYCITY setup", nullptr))
        {
            ShowWindow(there, SW_SHOWNORMAL);
            SetForegroundWindow(there);
            return 0;
        }
    SetupWindow window(versions, folder);
    if (!window.open())
    {
        MessageBoxW(nullptr, L"MALAYCITY Setup cannot draw its window on this PC.", L"MALAYCITY Setup", MB_OK | MB_ICONERROR);
        return 1;
    }
    window.run();
    return 0;
}
