// C++17, platform/pc/launcher/file_fetch.h, Windows (PC). Satu fail dari hosting: bersambung (HTTP Range), dicuba beberapa kali, disahkan,
// baru ditukar nama. Dipakai oleh data game (downloader.h) dan app sendiri (app_update.h).
#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace mcpc
{
class Hash  // lewat Windows (bcrypt)
{
public:
    enum Kind
    {
        Md5,
        Sha256
    };
    explicit Hash(Kind kind) : kind_(kind) { reset(); }
    ~Hash();
    Hash(const Hash &) = delete;
    Hash &operator=(const Hash &) = delete;

    void reset();
    void add(const void *data, size_t size);
    std::string hex();  // sekali sahaja; huruf kecil

private:
    const Kind kind_;
    void *hash_ = nullptr;
};

extern const char *const PartExt;  // muat turun yang belum habis: <fail>.mcpart

int64_t file_size(const std::string &path);           // -1 = bukan fail biasa
std::string web_path(const std::string &path);        // laluan jadi sebahagian URL
bool safe_path(const std::string &path);              // senarai datang dari rangkaian: tolak laluan yang boleh keluar dari foldernya
std::string file_hash(const std::string &path, Hash::Kind kind);  // kosong = tak dapat dibaca

struct FileFetch
{
    std::string url, target, hash;  // hash kosong = saiz sahaja disemak
    int64_t size = 0;
    Hash::Kind kind = Hash::Md5;
    std::function<void(int64_t)> moved = [](int64_t) {};   // bait yang bertambah; negatif = dikira semula
    std::function<void(bool)> verifying = [](bool) {};     // sedang mengesahkan, atau memuat turun
    const std::atomic<bool> *stop = nullptr;

    bool run(std::string &error) const;

private:
    bool stopped() const { return stop && *stop; }
    int64_t read(const std::string &path, Hash &hash) const;
    bool once(int64_t &counted, std::string &error) const;
};
}  // namespace mcpc
