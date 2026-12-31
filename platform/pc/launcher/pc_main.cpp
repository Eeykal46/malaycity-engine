// C++17, platform/pc/launcher/pc_main.cpp, Windows (PC). Dari malaycity.exe dibuka sampai hasil PLAY (mc_launcher.h): tetingkap launcher
// (launcher.cpp), atau terus ke game bila baris arahan menyebut servernya.
//
// Pilihan baris arahan (menang atas malaycity.ini):
//   --offline | --server <host:port>   terus ke game, tanpa launcher (GTA tanpa SA-MP, atau server tu)
//   samp://host:port           pautan server: launcher dibuka, PLAY masuk ke server tu (sekali ni sahaja)
//   --name <nama>  --window <lebar>x<tinggi> (0x0 = seluruh skrin)
//   --data <folder>            folder data game, simpanan dan log (asal: folder "data" sebelah exe)
//   --download [--verify]      muat turun data yang kurang dalam konsol, kemudian keluar. --verify = semak semula semua fail
//   --update                   kemas kini app sendiri dalam konsol, kemudian keluar
//   --manifest <alamat>        senarai fail lain (ujian); launcher.json dicari di folder yang sama
//   --no-dialogs               mesej ke konsol sahaja (ujian automatik)
#include "app_update.h"
#include "downloader.h"
#include "ini_file.h"
#include "key_bindings.h"
#include "launcher.h"
#include "launcher_settings.h"
#include "mc_launcher.h"
#include "mc_pc.h"
#include "mc_system.h"
#include "pc_options.h"

#include <windows.h>

#include <shellapi.h>

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cmath>
#include <memory>
#include <string>
#include <utility>

namespace
{
using mcpc::AppUpdate;
using mcpc::Downloader;
using mcpc::Launcher;
using mcpc::Settings;
using mcpc::WindowSize;

// manifest.php (automatik, imbas folder files/ hosting) dulu, manifest.json lama kalau gagal: sama dengan LauncherConfig.java
const char *const ManifestUrl = "https://malaycity.com/mobile/manifest.php";
const char *const ManifestFallback = "https://malaycity.com/mobile/manifest.json";
const char *const WebViewUrl = "https://go.microsoft.com/fwlink/p/?LinkId=2124703";  // Microsoft: WebView2 Evergreen Bootstrapper
const char *const ClientVersion = "0.3.7";

struct Options
{
    bool download = false, verify = false, update = false, offline = false, no_dialogs = false, graphics_lost = false;
    std::string data, name, server, link, window, manifest, after;

    std::string manifest_url() const { return manifest.empty() ? ManifestUrl : manifest; }
    std::string fallback_url() const { return manifest.empty() ? ManifestFallback : ""; }
};
Options Opt;
std::string Data;  // dengan '/' di hujung
std::unique_ptr<Settings> Saved;
McPcOptions Options;
std::unique_ptr<Launcher> Window;
ULONGLONG Started;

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

// Sebelah exe, atau (exe dalam Program Files, tak boleh ditulis) dalam %LOCALAPPDATA%\MALAYCITY
std::string own_folder()
{
    return can_write(mc_pc_app_folder()) ? mc_pc_app_folder() : mc_pc_local_folder();
}

std::string data_folder(const std::string &asked)
{
    if (asked.empty())
        return own_folder() + "data/";
    char full[1024];
    const DWORD n = GetFullPathNameA(asked.c_str(), sizeof(full), full, nullptr);
    return with_slashes(n && n < sizeof(full) ? full : asked);
}

// --after: program yang membuka yang ni masih memegang log, simpanan dan kunci "satu sahaja" sampai ia betul-betul tamat
void wait_for_end(const std::string &process)
{
    const HANDLE old = OpenProcess(SYNCHRONIZE, FALSE, strtoul(process.c_str(), nullptr, 10));
    if (!old)
        return;
    WaitForSingleObject(old, 20000);
    CloseHandle(old);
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

// samp://host[:port][/...] -> host:port, "" = bukan pautan server
std::string link_address(const std::string &link)
{
    const size_t start = strlen("samp://"), end = std::min(link.find_first_of("/?#", start), link.size());
    const size_t colon = std::min(link.find(':', start), end);
    const std::string host = link.substr(start, colon - start), port = colon < end ? link.substr(colon + 1, end - colon - 1) : "7777";
    const bool good = !host.empty() && host.size() < 200 && !port.empty() && port.size() < 6 && port.find_first_not_of("0123456789") == std::string::npos &&
                      std::all_of(host.begin(), host.end(), [](unsigned char c) { return isalnum(c) || c == '.' || c == '-'; });
    return good && atoi(port.c_str()) > 0 && atoi(port.c_str()) < 65536 ? host + ":" + port : "";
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
            return out.find('"') == std::string::npos;  // baris arahan ditulis semula oleh start_again
        };
        bool good = true;
        if (a == "--download")
            Opt.download = true;
        else if (a == "--verify")
            Opt.download = Opt.verify = true;
        else if (a == "--update")
            Opt.update = true;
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
        else if (_strnicmp(a.c_str(), "samp://", 7) == 0)
        {
            Opt.link = link_address(a);
            if (Opt.link.empty())
                return mc_pc_message("This samp:// link is not a server address."), false;
        }
        else if (a == "--window")
            good = value(Opt.window);
        else if (a == "--manifest")
            good = value(Opt.manifest);
        else if (a == "--after")
            good = value(Opt.after);
        else if (a == "--graphics-lost")
            Opt.graphics_lost = true;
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

int download()
{
    say("MALAYCITY: checking the game data in %s\n", Data.c_str());
    Downloader d(Data, Opt.manifest_url(), Opt.fallback_url());
    const mcpc::CheckResult found = d.check();
    if (found.status != mcpc::CheckResult::Complete && found.status != mcpc::CheckResult::Need)
    {
        say("The file list could not be read: %s.\n", found.reason.c_str());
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

int update()
{
    AppUpdate app(mc_pc_app_folder(), AppUpdate::address(Opt.manifest_url()), atoi(mc_sys_build()));
    const AppUpdate::State state = app.check();
    if (state == AppUpdate::State::Current)
    {
        say("MALAYCITY build %s is the newest.\n", mc_sys_build());
        return 0;
    }
    if (state == AppUpdate::State::Unknown)
    {
        say("The update server does not answer.\n");
        return 3;
    }
    say("Build %d: %u files, %.1f MB\n", app.newest(), (unsigned)app.files(), (double)app.bytes() / 1048576.0);
    std::string error;
    if (!app.run(error))
    {
        say("%s\n", error.c_str());
        return 5;
    }
    say("MALAYCITY build %d is in place.\n", app.newest());
    return 0;
}

void no_webview()
{
    const char *const text = "MALAYCITY needs Microsoft Edge WebView2, and it is missing on this PC.\n\nOpen the download page of Microsoft now?";
    mc_log("message: %s", text);
    if (Opt.no_dialogs)
        mc_pc_message(text);
    else if (MessageBoxA(nullptr, text, "MALAYCITY", MB_YESNO | MB_ICONINFORMATION | MB_SETFOREGROUND) == IDYES)
        ShellExecuteA(nullptr, "open", WebViewUrl, nullptr, nullptr, SW_SHOWNORMAL);
}

bool direct()  // tanpa launcher
{
    return Opt.offline || !Opt.server.empty();
}

// Program yang sama sekali lagi. data = folder data yang diminta baris arahan; kosong = yang dalam malaycity.ini
void start_again(const std::string &data, const char *more)
{
    char exe[1024];
    GetModuleFileNameA(nullptr, exe, sizeof(exe));
    std::string line = std::string("\"") + exe + "\" --after " + std::to_string(GetCurrentProcessId()) + more;
    const std::pair<const char *, std::string> values[] = {{"--manifest", Opt.manifest}, {"--data", data}, {"--server", Opt.server},
                                                           {"--window", Opt.window}, {"--name", direct() ? Opt.name : ""}};  // launcher: dah disimpan
    for (const auto &[option, value] : values)
        if (!value.empty())
            line += std::string(" ") + option + " \"" + value + "\"";
    if (!Opt.link.empty())
        line += " samp://" + Opt.link;
    if (Opt.offline)
        line += " --offline";
    if (Opt.no_dialogs)
        line += " --no-dialogs";
    STARTUPINFOA start;
    PROCESS_INFORMATION made;
    memset(&start, 0, sizeof(start));
    start.cb = sizeof(start);
    if (CreateProcessA(nullptr, &line[0], nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &made))
    {
        CloseHandle(made.hThread);
        CloseHandle(made.hProcess);
    }
    else
        mc_log("the program could not be started again, Windows error %lu", GetLastError());
}

// "Resolution" GTA: 0 = gambar dunia selebar 640 piksel, 100 = selebar skrin (Idle, Main.cpp)
const int NarrowestPicture = 640;

int picture_percent(const WindowSize &picture)
{
    const int most = GetSystemMetrics(SM_CXSCREEN) - NarrowestPicture;
    return picture.width && most > 0 ? std::clamp((int)std::lround((picture.width - NarrowestPicture) * 100.0 / most), 0, 100) : 100;
}

WindowSize picture_size(int percent)
{
    const int screen = GetSystemMetrics(SM_CXSCREEN);
    if (percent >= 100 || screen <= NarrowestPicture)
        return WindowSize();
    const int width = (NarrowestPicture + (screen - NarrowestPicture) * percent / 100 + 1) & ~1;
    return {width, (width * GetSystemMetrics(SM_CYSCREEN) / screen + 1) & ~1};
}

// Hasil PLAY ke enjin. Alamat dan kata laluan server dari manifest kekal dalam memori, macam di telefon
void hand_over(const std::string &name, const std::string &address, bool samp, const mcpc::GameServer &server, const WindowSize &window)
{
    const WindowSize framed = window.width ? window : Saved->window;
    mc_pc_window_size(framed.width, framed.height, !window.width);
    mcpc::use_keys(Saved->keys);
    if (Saved->keys != mcpc::usual_keys())
        mc_log("controls: changed keys %s", mcpc::changed_keys_json().c_str());
    Options.mouse = Saved->mouse;
    Options.draw_distance = Saved->draw_distance;
    Options.picture = picture_percent(Saved->picture);
    Options.antialiasing = Saved->antialiasing;
    Options.fly_with_mouse = Saved->fly_with_mouse;
    Options.steer_with_mouse = Saved->steer_with_mouse;
    mc_log("game: mouse speed %d, draw distance %d %%, picture %d %%, smooth edges %dx, mouse flies %d, mouse steers %d", Options.mouse,
           Options.draw_distance, Options.picture, Options.antialiasing, Options.fly_with_mouse, Options.steer_with_mouse);
    mc_launcher_save(Data.c_str(), name.c_str(), server.host.c_str(), server.port, server.password.c_str(),
                     server.version.empty() ? ClientVersion : server.version.c_str(), samp);
    mc_launcher_save_address(address.c_str());
}

// Sampai pemain tekan PLAY. -1 = teruskan ke game, selain tu kod keluar
int wait_for_play()
{
    const Launcher::End end = Window->run();
    if (end == Launcher::End::Play)
    {
        WindowSize size = Saved->full_screen ? WindowSize() : Saved->window;
        WindowSize::parse(Opt.window, size);
        hand_over(Saved->name, Window->address(), Window->samp(), Window->server(), size);
        mc_log("PLAY: name %s, SA-MP %s%s, %s", Saved->name.c_str(), Window->samp() ? "ON" : "OFF", Opt.link.empty() ? "" : ", opened by a samp:// link", size.width ? size.text().c_str() : "full screen");
        return -1;
    }
    Window.reset();
    if (end == Launcher::End::NoPage)
        mc_pc_message("The launcher could not be opened: Microsoft Edge WebView2 did not start.\n\nRestart the PC and try again. "
                      "If it stays like this, send log.txt in the game folder.");
    if (end == Launcher::End::OtherFolder)
        start_again("", "");
    if (end == Launcher::End::Updated)
        start_again(Opt.data, "");
    return end == Launcher::End::NoPage ? 1 : 0;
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

extern "C" void mc_pc_start_again(int why)
{
    // tanpa launcher tiada sesiapa menekan PLAY: jangan berulang tanpa henti di PC yang GPU-nya sentiasa hilang
    if (direct() && Opt.graphics_lost && GetTickCount64() - Started < 60000)
        mc_pc_message("Windows restarted the graphics driver of this PC two times. Restart the PC, or update the graphics driver.");
    else
        start_again(Opt.data, why == MC_PC_AGAIN_GRAPHICS ? " --graphics-lost" : "");
    mc_pc_exit(1);
}

extern "C" const McPcOptions *mc_pc_options(void)
{
    return &Options;
}

extern "C" void mc_pc_options_changed(const McPcOptions *now)
{
    Saved->mouse = now->mouse;
    Saved->draw_distance = now->draw_distance;
    if (now->picture != Options.picture)
        Saved->picture = picture_size(now->picture);
    Options = *now;
    Saved->save();
}

extern "C" void mc_pc_window_changed(int w, int h, int full_screen)
{
    if (Saved->full_screen == (full_screen != 0) && Saved->window.width == w && Saved->window.height == h)
        return;
    Saved->full_screen = full_screen != 0;
    Saved->window = {w, h};
    Saved->save();
    mc_log("window: %s is kept for next time, %dx%d", full_screen ? "full screen" : "in a window", w, h);
}

extern "C" int mc_pc_launcher(int argc, char **argv)
{
    Started = GetTickCount64();
    if (!parse(argc, argv))
        return 1;
    if (!Opt.after.empty())
        wait_for_end(Opt.after);
    Saved.reset(new Settings(own_folder() + "malaycity.ini"));
    if (!Opt.name.empty())
        Saved->name = Opt.name;
    mc_pc_microphone_choose(Saved->microphone.c_str());

    Data = data_folder(!Opt.data.empty() ? Opt.data : Saved->data);
    if (!can_write(Data) && Opt.data.empty() && !Saved->data.empty())  // cakera luar dicabut: balik ke folder asal
        Data = data_folder("");
    if (!can_write(Data))
    {
        mc_pc_message(("The data folder cannot be written: " + Data).c_str());
        return 1;
    }
    if (!only_one(Data))
    {
        if (Opt.download || Opt.update)
            open_console();
        mc_pc_message("MALAYCITY is already running.");
        return 1;
    }
    mc_log_start(Data.substr(0, Data.size() - 1).c_str());
    AppUpdate::clean(mc_pc_app_folder());
    mc_pc_log_gpu();

    if (Opt.download || Opt.update)
    {
        open_console();
        return Opt.update ? update() : download();
    }
    if (direct())
    {
        WindowSize size = Saved->full_screen ? WindowSize() : Saved->window;
        if (!Opt.window.empty() && !WindowSize::parse(Opt.window, size))
            mc_log("window size \"%s\" is not <width>x<height>", Opt.window.c_str());
        std::string name = Saved->name;
        if (!Settings::valid_name(name))
        {
            if (!name.empty())
                mc_log("the name \"%s\" is not valid (3 to 20 letters, digits or _[]().$@=): using Player", name.c_str());
            name = "Player";
        }
        hand_over(name, Opt.server, !Opt.offline, mcpc::GameServer(), size);
        return -1;
    }

    const std::string version = mcpc::WebLayer::runtime_version();
    mc_log("launcher: WebView2 %s", version.empty() ? "is not installed" : version.c_str());
    if (version.empty())
        return no_webview(), 1;
    if (Saved->first_time())
        Saved->save();  // fail yang pemain boleh ubah sendiri
    Window.reset(new Launcher(*Saved, Data, Opt.manifest_url(), Opt.fallback_url()));
    if (!Opt.link.empty())
        Window->join(Opt.link);
    if (Opt.graphics_lost)
        Window->tell("Game Closed", "Windows restarted the graphics driver of this PC, and the game had to close. Press PLAY to continue.");
    if (!Window->open())
    {
        Window.reset();
        mc_pc_message("The launcher window could not be opened. Send log.txt in the game folder.");
        return 1;
    }
    return wait_for_play();
}

extern "C" int mc_pc_launcher_again(const char *why)
{
    if (!Window)
    {
        mc_pc_message(why);
        return 2;
    }
    Window->refused(why);
    return wait_for_play();
}

extern "C" void mc_pc_launcher_close(void)
{
    Window.reset();
}
