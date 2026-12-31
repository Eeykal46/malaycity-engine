// C++17, platform/pc/setup/places.h, Windows (PC). Yang dikongsi oleh pasang (installer.cpp) dan buang (uninstaller.cpp): folder, daftar Windows,
// shortcut. Laluan: UTF-8, '/' antara folder, folder berakhir dengan '/'. Semuanya untuk pengguna ni sahaja (HKCU), jadi tak perlu admin.
#pragma once

#include <windows.h>

#include <string>
#include <string_view>

namespace setup
{
extern const char *const Program;      // malaycity.exe
extern const char *const Uninstaller;  // uninstall.exe = salinan pemasang dalam folder app
extern const char *const UninstallKey, *const LinkKey;

std::wstring wide(std::string_view text);
std::string narrow(std::wstring_view text);
std::string windows_path(std::string path);  // C:\...\MALAYCITY, tanpa '\' di hujung
std::string slashes(std::string path);       // C:/.../MALAYCITY/

bool exists(const std::string &path);
bool empty_folder(const std::string &folder);  // atau tiada
bool holds_malaycity(const std::string &folder);

std::string known_folder(const GUID &id);  // "" = Windows tak tahu
std::string desktop_link();                // laluan penuh fail .lnk
std::string menu_link();
std::string local_folder();  // %LOCALAPPDATA%/MALAYCITY/: fail pelayar launcher (mc_pc_local_folder)
std::string temporary_file(const char *name);

std::string registry_text(HKEY root, const std::string &key, const char *name);  // "" = tiada
bool set_registry_text(const std::string &key, const char *name, const std::string &value);
bool set_registry_number(const std::string &key, const char *name, DWORD value);
}  // namespace setup
