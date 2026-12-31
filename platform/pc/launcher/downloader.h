// C++17, platform/pc/launcher/downloader.h, Windows (PC). Fail game dari hosting. Tingkah laku sama dengan Downloader.java (Android) dan
// MCDownloader.swift (iOS):
//  - manifest = senarai fail {path, size, md5, gpu?, keep?}
//  - fail yang dah disahkan dicatat dalam indeks (.mc_index.json: laluan -> md5:saiz), jadi semakan seterusnya tak perlu hash semula
//  - muat turun bersambung (HTTP Range) ke <fail>.mcpart, saiz + MD5 disahkan, baru ditukar nama
//  - tekstur: PC baca set DXT (ANGLE / Direct3D), jadi set ETC dan PVR tak dimuat turun; "menu" dan "player" sentiasa set .pvr.
//  - tiada internet: senarai fail yang lepas (.mc_manifest.json) dipakai, jadi game yang lengkap tetap boleh dibuka
//  - mod pembangun (suis + ID peranti dalam manifest "devDevices"): hanya fail yang TIADA dimuat turun, fail yang diubah dikekalkan
// Manifest juga ada alamat dan kata laluan server: hanya dalam memori, tak pernah ditulis ke fail atau log.
#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace mcpc
{
class Json;

struct GameFile
{
    std::string path, md5, url;
    int64_t size = 0;
    bool keep = false;  // fail tetapan pemain (contoh settings.ini): cukup wujud, jangan timpa

    std::string key() const { return md5 + ":" + std::to_string(size); }
    // Manifest datang dari rangkaian: tolak laluan yang boleh keluar dari folder data
    static bool safe_path(const std::string &path);
    // Tekstur yang game tak pernah buka, dan set GPU lain. gpu = "dxt" di PC
    static bool never_opened(const std::string &path);
    static bool wanted(const std::string &path, const std::string &declared, const std::string &gpu);
};

struct GameServer  // dari manifest
{
    std::string name, host, password, version;
    int port = 0;
};

struct CheckResult
{
    enum Status
    {
        Complete,
        Need,     // ada fail yang kurang atau lama
        Offline,  // hosting tak dapat dihubungi
        Error     // hosting menjawab, tapi bukan dengan senarai fail
    } status = Error;
    std::string reason;    // Offline dan Error
    bool can_play = false;  // Offline dan Error: semua fail dalam senarai yang lepas ada
};

struct Progress
{
    int64_t done = 0, total = 0;
    double bytes_per_second = 0;
    std::string file;
    bool verifying = false;
};

class Downloader
{
public:
    // root = folder data dengan '/' di hujung
    Downloader(std::string root, std::string manifest_url, std::string fallback_url);

    // Mod pembangun, berkuat kuasa pada check() seterusnya. id = 12 hex dari launcher
    void developer(const std::string &id, bool wanted);
    bool developer_allowed() const { return dev_allowed_; }
    bool developer_active() const { return dev_active_; }

    // Baca manifest dan bandingkan dengan folder data
    CheckResult check();
    GameServer server() const;                                  // mana-mana thread
    bool has_files_from_before() const { return updating_; }  // kemas kini, bukan pemasangan baru
    size_t missing_files() const { return need_.size(); }
    int64_t missing_bytes() const;
    size_t all_files() const { return files_.size(); }
    // Ruang cakera yang masih perlu, dan yang ada
    bool enough_space(int64_t &needed, int64_t &available) const;

    // Muat turun semua yang kurang. Pulang bila siap, gagal (error) atau dihentikan. verify_all = hash semula SEMUA fail
    bool run(bool verify_all, const std::function<void(const Progress &)> &report, std::string &error);
    void cancel() { cancelled_ = true; }

private:
    struct Shared;
    std::string full(const std::string &path) const { return root_ + path; }
    bool good(const GameFile &f);
    std::vector<GameFile> missing();
    void load_index();
    void save_index();
    void tidy(const Json &manifest);
    bool read_manifest(const Json &manifest, const std::string &base, std::string &error);
    void save_manifest(const std::string &base) const;
    bool fetch(const GameFile &f, Shared &s, std::string &error);
    bool fetch_once(const GameFile &f, Shared &s, int64_t &counted, std::string &error);

    std::string root_, url_, fallback_;
    std::vector<GameFile> files_, need_;
    std::map<std::string, std::string> index_;
    std::mutex index_lock_, save_lock_;
    mutable std::mutex server_lock_;
    GameServer server_;
    std::string dev_id_;
    std::vector<std::string> dev_devices_;
    bool dev_wanted_ = false;
    std::atomic<bool> dev_allowed_{false}, dev_active_{false}, updating_{false};
    std::atomic<bool> cancelled_{false};
};
}  // namespace mcpc
