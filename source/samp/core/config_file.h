// C++, source/samp/core/config_file.h, semua platform (tiada kod GTA)
// Fail tetapan SA-MP PC 0.3.7 (sa-mp.cfg, S20): satu "kunci=nilai" setiap baris, CR LF. Nilai "..." = teks, ada titik = float,
// selebihnya = nombor. Setiap kali satu nilai ditukar, seluruh fail ditulis semula. Kunci yang kita tak kenal dan nilainya
// dikekalkan tepat, jadi fail dari PC boleh dipakai di telefon dan sebaliknya.
#pragma once

#include <string>
#include <vector>

namespace mcsamp
{
class ConfigFile
{
public:
    bool load(const char *path);        // false = tiada fail / tak boleh dibaca (kosong)
    bool save(const char *path) const;  // fail lama kekal kalau gagal
    void parse(const std::string &text);
    std::string text() const;

    bool has(const char *key) const { return find(key) != nullptr; }
    int number(const char *key, int missing) const;  // teks atau float = 0 (PC GetIntVariable)
    std::string string(const char *key) const;       // tanpa petik; kosong kalau tiada atau bukan teks
    void set(const char *key, int value);

private:
    struct Entry
    {
        std::string key, value;  // nilai mentah selepas "="
    };
    const Entry *find(const char *key) const;
    void put(const std::string &key, const std::string &value);

    std::vector<Entry> entries_;
};
}  // namespace mcsamp
