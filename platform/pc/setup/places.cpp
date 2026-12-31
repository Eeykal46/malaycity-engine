// C++17, platform/pc/setup/places.cpp, Windows (PC). Lihat places.h.
#include "places.h"

#include "app_update.h"

#include <initguid.h>  // FOLDERID_* dalam fail ni
#include <knownfolders.h>
#include <shlobj.h>

#include <algorithm>

namespace setup
{
const char *const Program = "malaycity.exe";
const char *const Uninstaller = "uninstall.exe";
const char *const UninstallKey = "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\MALAYCITY";
const char *const LinkKey = "Software\\Classes\\samp";

std::wstring wide(std::string_view text)
{
    std::wstring out((size_t)MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), out.data(), (int)out.size());
    return out;
}

std::string narrow(std::wstring_view text)
{
    std::string out((size_t)WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0, nullptr, nullptr), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), out.data(), (int)out.size(), nullptr, nullptr);
    return out;
}

std::string windows_path(std::string path)
{
    std::replace(path.begin(), path.end(), '/', '\\');
    if (path.size() > 3 && path.back() == '\\')
        path.pop_back();
    return path;
}

std::string slashes(std::string path)
{
    std::replace(path.begin(), path.end(), '\\', '/');
    if (!path.empty() && path.back() != '/')
        path += '/';
    return path;
}

bool exists(const std::string &path)
{
    return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

bool empty_folder(const std::string &folder)
{
    WIN32_FIND_DATAA f;
    const HANDLE h = FindFirstFileA((folder + "*").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return true;
    bool empty = true;
    do
        empty = !strcmp(f.cFileName, ".") || !strcmp(f.cFileName, "..");
    while (empty && FindNextFileA(h, &f));
    FindClose(h);
    return empty;
}

bool holds_malaycity(const std::string &folder)
{
    return exists(folder + Program) || exists(folder + mcpc::AppUpdate::FileList) || exists(folder + "data/.mc_index.json") || exists(folder + "data/SAMP");
}

std::string known_folder(const GUID &id)
{
    PWSTR path = nullptr;
    std::string out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_CREATE, nullptr, &path)))
        out = slashes(narrow(path));
    CoTaskMemFree(path);
    return out;
}

std::string desktop_link()
{
    const std::string folder = known_folder(FOLDERID_Desktop);
    return folder.empty() ? "" : folder + "MALAYCITY.lnk";
}

std::string menu_link()
{
    const std::string folder = known_folder(FOLDERID_Programs);
    return folder.empty() ? "" : folder + "MALAYCITY.lnk";
}

std::string local_folder()
{
    const std::string folder = known_folder(FOLDERID_LocalAppData);
    return folder.empty() ? "" : folder + "MALAYCITY/";
}

std::string temporary_file(const char *name)
{
    char folder[MAX_PATH + 1];
    const DWORD n = GetTempPathA(sizeof(folder), folder);
    return slashes(n && n < sizeof(folder) ? folder : ".") + name;
}

std::string registry_text(HKEY root, const std::string &key, const char *name)
{
    char text[2048];
    DWORD size = sizeof(text);
    return RegGetValueA(root, key.c_str(), name, RRF_RT_REG_SZ, nullptr, text, &size) == ERROR_SUCCESS ? text : "";
}

bool set_registry_text(const std::string &key, const char *name, const std::string &value)
{
    return RegSetKeyValueA(HKEY_CURRENT_USER, key.c_str(), name, REG_SZ, value.c_str(), (DWORD)value.size() + 1) == ERROR_SUCCESS;
}

bool set_registry_number(const std::string &key, const char *name, DWORD value)
{
    return RegSetKeyValueA(HKEY_CURRENT_USER, key.c_str(), name, REG_DWORD, &value, sizeof(value)) == ERROR_SUCCESS;
}
}  // namespace setup
