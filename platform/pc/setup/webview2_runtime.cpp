// C++17, platform/pc/setup/webview2_runtime.cpp, Windows (PC). Lihat webview2_runtime.h.
#include "webview2_runtime.h"

#include "https.h"
#include "ini_file.h"
#include "mc_system.h"
#include "places.h"

#include <softpub.h>
#include <wintrust.h>

namespace setup
{
namespace
{
// Microsoft Learn, "Distribute your app and the WebView2 Runtime": alamat Evergreen Bootstrapper dan tempat versinya didaftar
const char *const Bootstrapper = "https://go.microsoft.com/fwlink/p/?LinkId=2124703";
const char *const ClientKey = "Software\\Microsoft\\EdgeUpdate\\Clients\\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";  // 32-bit: Windows sendiri guna WOW6432Node
constexpr int MostMinutes = 15;

bool signed_and_whole(const std::string &file)
{
    const std::wstring path = wide(windows_path(file));
    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    WINTRUST_FILE_INFO info;
    memset(&info, 0, sizeof(info));
    info.cbStruct = sizeof(info);
    info.pcwszFilePath = path.c_str();
    WINTRUST_DATA data;
    memset(&data, 0, sizeof(data));
    data.cbStruct = sizeof(data);
    data.dwUIChoice = WTD_UI_NONE;
    data.fdwRevocationChecks = WTD_REVOKE_NONE;
    data.dwUnionChoice = WTD_CHOICE_FILE;
    data.pFile = &info;
    data.dwStateAction = WTD_STATEACTION_VERIFY;
    const LONG result = WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &data);
    data.dwStateAction = WTD_STATEACTION_CLOSE;
    WinVerifyTrust((HWND)INVALID_HANDLE_VALUE, &action, &data);
    if (result != ERROR_SUCCESS)
        mc_log("WebView2: the file of Microsoft has no valid signature, error %#lx", result);
    return result == ERROR_SUCCESS;
}
}  // namespace

std::string webview2_version()
{
    for (const HKEY root : {HKEY_LOCAL_MACHINE, HKEY_CURRENT_USER})
    {
        const std::string version = registry_text(root, ClientKey, "pv");
        if (!version.empty() && version != "0.0.0.0")
            return version;
    }
    return "";
}

bool install_webview2(const std::atomic<bool> &stop, const std::function<void()> &waiting)
{
    const std::string file = temporary_file("MALAYCITY_WebView2Setup.exe");
    std::string whole, error;
    waiting();
    if (!mcpc::http_text(Bootstrapper, whole, error) || !mcpc::write_text(file, whole))
    {
        mc_log("WebView2: cannot be downloaded: %s", error.empty() ? "the disk cannot be written" : error.c_str());
        return false;
    }
    std::string line = "\"" + windows_path(file) + "\" /silent /install";
    STARTUPINFOA start;
    PROCESS_INFORMATION made;
    memset(&start, 0, sizeof(start));
    start.cb = sizeof(start);
    DWORD code = 1;
    if (stop || !signed_and_whole(file) || !CreateProcessA(nullptr, line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &start, &made))
        mc_log("WebView2: its installer was not started, Windows error %lu", GetLastError());
    else
    {
        for (int i = 0; i < MostMinutes * 600 && !stop && WaitForSingleObject(made.hProcess, 100) == WAIT_TIMEOUT; ++i)
            waiting();
        GetExitCodeProcess(made.hProcess, &code);
        CloseHandle(made.hThread);
        CloseHandle(made.hProcess);
    }
    DeleteFileA(file.c_str());
    const std::string version = webview2_version();
    mc_log("WebView2: the installer of Microsoft ended with %lu, version %s", code, version.empty() ? "none" : version.c_str());
    return !version.empty();
}
}  // namespace setup
