// C++17, platform/pc/launcher/ini_file.h, Windows (PC). INI kecil untuk SAMP/settings.ini dan malaycity.ini. Tingkah laku sama dengan
// IniFile.java (Android) dan MCIni.swift (iOS): tiada escape, "kunci=nilai" tanpa ruang, susunan fail pemain dikekalkan.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace mcpc
{
class IniFile
{
public:
    static IniFile parse(const std::string &text);
    std::string write() const;

    const std::string *get(const char *section, const char *key) const;
    std::string get(const char *section, const char *key, const char *missing) const;
    void put(const char *section, const char *key, const std::string &value);
    void remove(const char *section, const char *key);

private:
    struct Section
    {
        std::string name;
        std::vector<std::pair<std::string, std::string>> items;
    };
    std::vector<Section> sections_;
};

// Fail teks kecil UTF-8. read: false = tiada atau tak dapat dibaca. write: fail sementara dahulu, kemudian tukar nama, supaya program
// yang ditutup di tengah tak tinggalkan fail separuh; folder induk dicipta.
bool read_text(const std::string &path, std::string &out);
bool write_text(const std::string &path, const std::string &text);
// Cipta setiap folder dalam laluan fail ni
void make_folders(const std::string &file);
}  // namespace mcpc
