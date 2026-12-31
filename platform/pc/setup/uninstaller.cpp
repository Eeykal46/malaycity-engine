// C++17, platform/pc/setup/uninstaller.cpp, Windows (PC). Lihat uninstaller.h.
#include "uninstaller.h"

#include "app_update.h"
#include "file_fetch.h"
#include "ini_file.h"
#include "json.h"
#include "mc_system.h"
#include "places.h"

#include <shlobj.h>
#include <tlhelp32.h>
#include <wrl/client.h>

#include <functional>
#include <vector>

using mcpc::AppUpdate;
using Microsoft::WRL::ComPtr;

namespace setup
{
namespace
{
const char *const DoneEvent = "MALAYCITY-removed-";  // + nombor proses uninstall.exe
constexpr DWORD MostWait = 5 * 60 * 1000;

std::string lower(std::string s)
{
    for (char &c : s)
        if (c >= 'A' && c <= 'Z')
            c += 32;
    return s;
}

bool starts(const std::string &s, const char *with) { return s.rfind(with, 0) == 0; }

bool ends(const std::string &s, const char *with)
{
    const size_t n = strlen(with);
    return s.size() >= n && !s.compare(s.size() - n, n, with);
}

bool remove_file(const std::string &file)
{
    for (int i = 0; i < 30; ++i)  // pelayar launcher dan pengimbas virus melepaskan failnya sekejap lagi
    {
        if (DeleteFileA(file.c_str()))
            return true;
        const DWORD why = GetLastError();
        if (why == ERROR_FILE_NOT_FOUND || why == ERROR_PATH_NOT_FOUND)
            return true;
        if (why == ERROR_ACCESS_DENIED && i == 0)
            SetFileAttributesA(file.c_str(), FILE_ATTRIBUTE_NORMAL);
        Sleep(100);
    }
    mc_log("remove: %s stays, Windows error %lu", file.c_str(), GetLastError());
    return false;
}

// Isi folder dan folder tu sendiri. keep menerima laluan dalam folder, huruf kecil; folder yang masih berisi kekal
void remove_tree(const std::string &folder, const std::function<bool(const std::string &)> &keep = {}, const std::string &inside = "")
{
    WIN32_FIND_DATAA f;
    const HANDLE h = FindFirstFileA((folder + inside + "*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do
    {
        const std::string name = f.cFileName, path = inside + name;
        if (name == "." || name == "..")
            continue;
        if (f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)  // pautan ke folder lain: pautannya sahaja, bukan isinya
            f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? RemoveDirectoryA((folder + path).c_str()) : DeleteFileA((folder + path).c_str());
        else if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            remove_tree(folder, keep, path + "/");
        else if (!keep || !keep(lower(path)))
            remove_file(folder + path);
    } while (FindNextFileA(h, &f));
    FindClose(h);
    RemoveDirectoryA((folder + inside).c_str());
}

void remove_folders_of(const std::string &folder, const std::string &file)  // folder yang jadi kosong, dari dalam ke luar
{
    for (size_t end = file.rfind('/'); end != std::string::npos && end; end = file.rfind('/', end - 1))
        if (!RemoveDirectoryA((folder + file.substr(0, end)).c_str()))
            return;
}

// ---- data game

bool belongs_to_the_player(const std::string &file)  // laluan dalam folder data, huruf kecil
{
    const std::string name = file.substr(file.rfind('/') + 1);
    return starts(file, "samp/screens/") || file == "samp/savedpositions.txt" || file == "samp/rawpositions.txt" || file == "samp/rawvehicles.txt" ||
           (starts(name, "gtasasf") && ends(name, ".b"));
}

// Folder data yang pemain pilih sendiri mungkin ada benda lain: hanya yang launcher muat turun (indeksnya) dan yang game tulis
void remove_chosen_data(const std::string &folder)
{
    std::string text;
    mcpc::Json index;
    if (mcpc::read_text(folder + ".mc_index.json", text) && mcpc::Json::parse(text, index))
        for (const auto &[path, hash] : index.members())
            if (mcpc::safe_path(path) && remove_file(folder + path))
                remove_folders_of(folder, path);
    remove_tree(folder + "mc_cache/");
    for (const char *const name : {"CINFO.BIN", "MODELS/MINFO.BIN", "gtasatelem.set", "SAMP/sa-mp.cfg", "SAMP/settings.ini", "crash.txt", "log.txt"})
        if (remove_file(folder + name))
            remove_folders_of(folder, name);
    WIN32_FIND_DATAA f;
    for (const char *const pattern : {"log_previous*.txt", ".mc_*"})
    {
        const HANDLE h = FindFirstFileA((folder + pattern).c_str(), &f);
        if (h == INVALID_HANDLE_VALUE)
            continue;
        do
            if (!(f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                remove_file(folder + f.cFileName);
        while (FindNextFileA(h, &f));
        FindClose(h);
    }
    RemoveDirectoryA(folder.c_str());
}

void remove_data(const std::string &own)  // own = folder yang ada malaycity.ini dan data/
{
    std::string text;
    if (mcpc::read_text(own + "malaycity.ini", text))
        if (const std::string chosen = slashes(mcpc::IniFile::parse(text).get("launcher", "data", "")); !chosen.empty() && exists(chosen + ".mc_index.json"))
            remove_chosen_data(chosen);
    remove_tree(own + "data/", belongs_to_the_player);
    remove_file(own + "malaycity.ini");
}

// ---- app

void remove_program(const std::string &folder)
{
    std::string list;
    mcpc::read_text(folder + AppUpdate::FileList, list);
    AppUpdate::forget(folder);
    for (size_t at = 0, end; (end = list.find('\n', at)) != std::string::npos; at = end + 1)
    {
        const std::string file = list.substr(at, end - at);
        if (mcpc::safe_path(file) && remove_file(folder + file))
            remove_folders_of(folder, file);
    }
    remove_file(folder + AppUpdate::FileList);
    // yang ditukar semasa program masih dibuka: <fail>.old
    WIN32_FIND_DATAA f;
    const HANDLE h = FindFirstFileA((folder + "*.old*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do
        if (const std::string old = f.cFileName; list.find(old.substr(0, old.rfind(".old")) + "\n") != std::string::npos)
            remove_file(folder + old);
    while (FindNextFileA(h, &f));
    FindClose(h);
}

void remove_link(const std::string &file, const std::string &folder)  // hanya yang menunjuk ke app ni
{
    ComPtr<IShellLinkW> link;
    ComPtr<IPersistFile> in;
    wchar_t target[MAX_PATH] = L"";
    if (file.empty() || !exists(file) || FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link))) || FAILED(link.As(&in)) ||
        FAILED(in->Load(wide(windows_path(file)).c_str(), STGM_READ)) || FAILED(link->GetPath(target, MAX_PATH, nullptr, SLGP_RAWPATH)))
        return;
    if (!_stricmp(narrow(target).c_str(), windows_path(folder + Program).c_str()))
        remove_file(file);
}

void remove_registry(const std::string &folder)
{
    const auto ours = [&](const std::string &text) { return lower(text).find(lower(windows_path(folder))) != std::string::npos; };
    if (ours(registry_text(HKEY_CURRENT_USER, std::string(LinkKey) + "\\shell\\open\\command", nullptr)))
        RegDeleteTreeA(HKEY_CURRENT_USER, LinkKey);
    if (ours(registry_text(HKEY_CURRENT_USER, UninstallKey, "InstallLocation") + "\\"))
        RegDeleteTreeA(HKEY_CURRENT_USER, UninstallKey);
}

// ---- program yang masih dibuka

std::vector<DWORD> running(const std::string &folder)
{
    std::vector<DWORD> out;
    const std::string program = lower(windows_path(folder + Program));
    const HANDLE all = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    PROCESSENTRY32W one;
    one.dwSize = sizeof(one);
    for (BOOL more = Process32FirstW(all, &one); more; more = Process32NextW(all, &one))
    {
        const HANDLE process = _wcsicmp(one.szExeFile, L"malaycity.exe") ? nullptr : OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, one.th32ProcessID);
        wchar_t path[1024];
        DWORD size = 1024;
        if (process && QueryFullProcessImageNameW(process, 0, path, &size) && lower(narrow({path, size})) == program)
            out.push_back(one.th32ProcessID);
        if (process)
            CloseHandle(process);
    }
    CloseHandle(all);
    return out;
}

BOOL CALLBACK ask_to_close(HWND window, LPARAM processes)
{
    DWORD owner = 0;
    GetWindowThreadProcessId(window, &owner);
    for (const DWORD id : *reinterpret_cast<const std::vector<DWORD> *>(processes))
        if (id == owner && IsWindowVisible(window))
            PostMessageW(window, WM_CLOSE, 0, 0);
    return TRUE;
}

bool close_program(const std::string &folder)
{
    std::vector<DWORD> open = running(folder);
    if (!open.empty())
        EnumWindows(ask_to_close, reinterpret_cast<LPARAM>(&open));
    for (int i = 0; i < 150 && !open.empty(); ++i)  // game memberitahu server dahulu
    {
        Sleep(100);
        open = running(folder);
    }
    return open.empty();
}
}  // namespace

int uninstall()
{
    wchar_t own[1024];
    const DWORD n = GetModuleFileNameW(nullptr, own, 1024);
    const std::string file = narrow({own, n < 1024 ? n : 0});
    std::string folder = file;
    for (char &c : folder)
        if (c == '\\')
            c = '/';
    folder.resize(folder.rfind('/') + 1);
    std::string copy;
    for (int i = 0; i < 20; ++i)  // salinan pemasangan dahulu mungkin masih jalan
        if (CopyFileA(file.c_str(), (copy = temporary_file(("MALAYCITY_remove" + (i ? std::to_string(i) : "") + ".exe").c_str())).c_str(), FALSE))
            break;

    const std::string id = std::to_string(GetCurrentProcessId());
    const HANDLE done = CreateEventA(nullptr, TRUE, FALSE, (DoneEvent + id).c_str());
    std::string line = "\"" + windows_path(copy) + "\" --remove \"" + windows_path(folder) + "\" --first " + id;
    STARTUPINFOA start;
    PROCESS_INFORMATION made;
    memset(&start, 0, sizeof(start));
    start.cb = sizeof(start);
    const std::string temporary = temporary_file("");
    if (!CreateProcessA(nullptr, line.data(), nullptr, nullptr, FALSE, 0, nullptr, temporary.c_str(), &start, &made))
    {
        mc_log("remove: %s was not started, Windows error %lu", copy.c_str(), GetLastError());
        return 1;
    }
    // Settings > Apps membaca senarainya semula bila proses ni tamat: tunggu sampai semuanya dah dibuang kecuali fail ni sendiri
    const HANDLE both[] = {done, made.hProcess};
    WaitForMultipleObjects(2, both, FALSE, MostWait);
    DWORD code = STILL_ACTIVE;
    GetExitCodeProcess(made.hProcess, &code);
    return code == STILL_ACTIVE ? 0 : (int)code;
}

int remove_app(const std::string &folder, DWORD first)
{
    if (!holds_malaycity(folder))
    {
        mc_log("remove: there is no MALAYCITY in %s", folder.c_str());
        return 1;
    }
    mc_log("remove: %s", folder.c_str());
    if (!close_program(folder))
    {
        mc_log("remove: MALAYCITY is still open");
        MessageBoxA(nullptr, "MALAYCITY is still open. Close it, then uninstall it again.", "MALAYCITY", MB_OK | MB_ICONWARNING | MB_SETFOREGROUND);
        return 1;
    }
    remove_link(desktop_link(), folder);
    remove_link(menu_link(), folder);
    remove_registry(folder);
    remove_data(folder);
    if (const std::string local = local_folder(); !local.empty() && _stricmp(local.c_str(), folder.c_str()))
    {
        remove_data(local);  // app dalam folder yang tak boleh ditulis menyimpan datanya di sini
        remove_tree(local + "browser/");
        RemoveDirectoryA(local.c_str());
    }
    remove_program(folder);
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);

    if (first)
    {
        const HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, first), done = OpenEventA(EVENT_MODIFY_STATE, FALSE, (DoneEvent + std::to_string(first)).c_str());
        if (done)
            SetEvent(done);
        if (process)
            WaitForSingleObject(process, 20000);
    }
    remove_file(folder + Uninstaller);
    RemoveDirectoryA(folder.c_str());
    mc_log("remove: done%s", exists(folder) ? ", the pictures and saves of the player stay" : "");
    return 0;
}
}  // namespace setup
