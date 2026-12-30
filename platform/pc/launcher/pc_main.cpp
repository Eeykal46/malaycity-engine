// C++17, platform/pc/launcher/pc_main.cpp, Windows (PC). Dari malaycity.exe dibuka sampai hasil PLAY (mc_launcher.h).
// Fasa P1: tiada launcher HTML lagi (P3, WebView2). Nama, suis SA-MP dan alamat server dibaca dari malaycity.ini sebelah exe, dan data
// game dimuat turun dengan "malaycity.exe --download" (download.bat). P3 guna Downloader dan IniFile yang sama di belakang halaman HTML.
//
// Pilihan baris arahan (menang atas malaycity.ini):
//   --download [--verify]      muat turun data yang kurang, kemudian keluar. --verify = semak semula semua fail
//   --data <folder>            folder data game, simpanan dan log (asal: folder "data" sebelah exe)
//   --name <nama>  --server <host:port>  --offline (GTA tanpa SA-MP)  --window <lebar>x<tinggi> (0x0 = seluruh skrin)
//   --manifest <alamat>        senarai fail lain (ujian)
//   --no-dialogs               mesej ke konsol sahaja (ujian automatik)
#include "downloader.h"
#include "ini_file.h"
#include "mc_launcher.h"
#include "mc_pc.h"
#include "mc_system.h"

#include <windows.h>

#include <cstdarg>
#include <string>

namespace
{
using mcpc::Downloader;
using mcpc::IniFile;

// manifest.php (automatik, imbas folder files/ hosting) dulu, manifest.json lama kalau gagal: sama dengan LauncherConfig.java
const char *const ManifestUrl = "https://malaycity.com/mobile/manifest.php";
const char *const ManifestFallback = "https://malaycity.com/mobile/manifest.json";

struct Options
{
    bool download = false, verify = false, offline = false, no_dialogs = false;
    std::string data, name, server, window, manifest;
};
Options Opt;

HANDLE Console = INVALID_HANDLE_VALUE;
bool ConsoleIsScreen;

// Program tetingkap tiada konsol sendiri: guna konsol yang memanggilnya (download.bat), yang dialih ke fail (CI), atau buka yang baru
void open_console()
{
    Console = GetStdHandle(STD_OUTPUT_HANDLE);
    if (!Console || Console == INVALID_HANDLE_VALUE || GetFileType(Console) == FILE_TYPE_UNKNOWN)
    {
        if (!AttachConsole(ATTACH_PARENT_PROCESS))
            AllocConsole();
        Console = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    }
    DWORD mode;
    ConsoleIsScreen = GetConsoleMode(Console, &mode) != 0;
}

void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
void say(const char *format, ...)
{
    if (Console == INVALID_HANDLE_VALUE)
        return;
    char text[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    DWORD written;
    WriteFile(Console, text, (DWORD)strlen(text), &written, nullptr);
}

bool valid_name(const std::string &name)  // sama dengan NICK_RE index.html
{
    if (name.size() < 3 || name.size() > 20)
        return false;
    for (const char c : name)
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || strchr("_[]().$@=", c)))
            return false;
    return true;
}

bool can_write(const std::string &folder)
{
    mcpc::make_folders(folder);
    const std::string probe = folder + ".mc_write_test";
    FILE *f = fopen(probe.c_str(), "wb");
    if (!f)
        return false;
    fclose(f);
    DeleteFileA(probe.c_str());
    return true;
}

std::string with_slashes(std::string path)
{
    for (char &c : path)
        if (c == '\\')
            c = '/';
    if (!path.empty() && path.back() != '/')
        path += '/';
    return path;
}

// Folder data: yang diminta, "data" sebelah exe, atau (exe dalam Program Files, tak boleh ditulis) %LOCALAPPDATA%\MALAYCITY\data
std::string data_folder(const std::string &asked)
{
    if (!asked.empty())
    {
        char full[1024];
        const DWORD n = GetFullPathNameA(asked.c_str(), sizeof(full), full, nullptr);
        return with_slashes(n && n < sizeof(full) ? full : asked);
    }
    const std::string beside = std::string(mc_pc_app_folder()) + "data/";
    if (can_write(beside))
        return beside;
    char local[512];
    const DWORD n = GetEnvironmentVariableA("LOCALAPPDATA", local, sizeof(local));
    return n && n < sizeof(local) ? with_slashes(local) + "MALAYCITY/data/" : beside;
}

// Dua malaycity.exe atas folder data yang sama akan menindih log dan simpanan masing-masing
bool only_one(const std::string &data)
{
    unsigned hash = 2166136261u;
    for (const char c : data)
        hash = (hash ^ (unsigned char)(c >= 'A' && c <= 'Z' ? c + 32 : c)) * 16777619u;
    char name[64];
    snprintf(name, sizeof(name), "MALAYCITY-%08x", hash);
    CreateMutexA(nullptr, FALSE, name);  // dipegang sampai proses tamat
    return GetLastError() != ERROR_ALREADY_EXISTS;
}

bool parse(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        const auto value = [&](std::string &out) {
            if (i + 1 >= argc)
                return false;
            out = argv[++i];
            return true;
        };
        bool good = true;
        if (a == "--download")
            Opt.download = true;
        else if (a == "--verify")
            Opt.download = Opt.verify = true;
        else if (a == "--offline")
            Opt.offline = true;
        else if (a == "--no-dialogs")
            Opt.no_dialogs = true;
        else if (a == "--data")
            good = value(Opt.data);
        else if (a == "--name")
            good = value(Opt.name);
        else if (a == "--server")
            good = value(Opt.server);
        else if (a == "--window")
            good = value(Opt.window);
        else if (a == "--manifest")
            good = value(Opt.manifest);
        else
            good = false;
        if (!good)
        {
            const std::string text = "Unknown option: " + a;
            mc_pc_message(text.c_str());
            return false;
        }
    }
    return true;
}

int download(const std::string &data)
{
    say("MALAYCITY: checking the game data in %s\n", data.c_str());
    Downloader d(data, Opt.manifest.empty() ? ManifestUrl : Opt.manifest, Opt.manifest.empty() ? ManifestFallback : "");
    std::string message;
    if (!d.check(message))
    {
        say("The file list could not be read: %s.\n", message.c_str());
        return 3;
    }
    int64_t needed, available;
    if (!d.enough_space(needed, available))
    {
        say("Not enough disk space: %.1f MB needed, %.1f MB free.\n", (double)needed / 1048576.0, (double)available / 1048576.0);
        return 4;
    }
    if (!Opt.verify)
    {
        if (!d.missing_files())
        {
            say("All %u files are here.\n", (unsigned)d.all_files());
            return 0;
        }
        say("%u of %u files to download, %.1f MB. You can close this window and continue later.\n", (unsigned)d.missing_files(),
            (unsigned)d.all_files(), (double)d.missing_bytes() / 1048576.0);
    }
    std::string error;
    int ticks = 0;
    const bool done = d.run(Opt.verify, [&](const mcpc::Progress &p) {
        if (!ConsoleIsScreen && ++ticks % 30)
            return;
        const double percent = p.total ? (double)p.done * 100.0 / (double)p.total : 100.0;
        say(ConsoleIsScreen ? "\r%5.1f%%  %8.1f / %.1f MB  %6.2f MB/s  %-8s  " : "%5.1f%%  %8.1f / %.1f MB  %6.2f MB/s  %s\n", percent,
            (double)p.done / 1048576.0, (double)p.total / 1048576.0, p.bytes_per_second / 1048576.0, p.verifying ? "checking" : "");
    }, error);
    if (ConsoleIsScreen)
        say("\n");
    if (!done)
    {
        say("The download stopped: %s.\nRun it again to continue from here.\n", error.c_str());
        return 5;
    }
    say("The game data is complete.\n");
    return 0;
}
}  // namespace

extern "C" void mc_pc_message(const char *text)
{
    mc_log("message: %s", text);
    if (Opt.no_dialogs)
    {
        if (Console == INVALID_HANDLE_VALUE)
            open_console();
        say("%s\n", text);
        return;
    }
    MessageBoxA(nullptr, text, "MALAYCITY", MB_OK | MB_ICONINFORMATION | MB_SETFOREGROUND);
}

extern "C" int mc_pc_launcher(int argc, char **argv)
{
    if (!parse(argc, argv))
        return 1;

    const std::string ini_path = std::string(mc_pc_app_folder()) + "malaycity.ini";
    std::string text;
    mcpc::read_text(ini_path, text);
    IniFile ini = IniFile::parse(text);
    const auto setting = [&](const std::string &option, const char *key, const char *missing) {
        return !option.empty() ? option : ini.get("launcher", key, missing);
    };

    const std::string data = data_folder(setting(Opt.data, "data", ""));
    if (!can_write(data))
    {
        mc_pc_message(("The data folder cannot be written: " + data).c_str());
        return 1;
    }
    if (!only_one(data))
    {
        if (Opt.download)
            open_console();
        mc_pc_message("MALAYCITY is already running.");
        return 1;
    }
    mc_log_start(data.substr(0, data.size() - 1).c_str());
    mc_pc_log_gpu();

    if (Opt.download)
    {
        open_console();
        return download(data);
    }

    std::string name = setting(Opt.name, "name", "");
    if (!valid_name(name))
    {
        if (!name.empty())
            mc_log("the name \"%s\" is not valid (3 to 20 letters, digits or _[]().$@=): using Player", name.c_str());
        name = "Player";
    }
    // P1 dan P2: SA-MP mati kecuali diminta. Tiada UI lagi, jadi pemain tak boleh pilih kelas dan spawn. P3 / P4 tukar asalnya kepada hidup
    const bool samp = !Opt.offline && (!Opt.server.empty() || ini.get("launcher", "samp", "0") != "0");
    int w = 0, h = 0;
    const std::string window = setting(Opt.window, "window", "");
    if (!window.empty() && (sscanf(window.c_str(), "%dx%d", &w, &h) != 2 || w < 0 || h < 0 || w > 16384 || h > 16384))
    {
        mc_log("window size \"%s\" is not <width>x<height>: full screen", window.c_str());
        w = h = 0;
    }
    mc_pc_window_size(w, h);

    if (text.empty())  // kali pertama: fail untuk pemain ubah
        mcpc::write_text(ini_path, "[launcher]\nname=" + name + "\nsamp=0\naddress=\nwindow=\n");

    // alamat server MALAYCITY sebenar (manifest) belum disambung: address kosong = cari server ujian dalam rangkaian yang sama
    mc_launcher_save(data.c_str(), name.c_str(), "", 0, "", "0.3.7", samp);
    mc_launcher_save_address(setting(Opt.server, "address", "").c_str());
    return -1;
}
