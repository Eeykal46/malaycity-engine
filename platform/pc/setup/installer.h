// C++17, platform/pc/setup/installer.h, Windows (PC). Memasang MALAYCITY, untuk pengguna ni sahaja (tanpa admin):
//  1. app 64-bit atau 32-bit dari hosting (pc_app/, senarai yang sama dengan kemas kini app: launcher/app_update.h), semuanya disahkan dahulu
//  2. salinan pemasang ni sebagai uninstall.exe, shortcut, Settings > Apps Windows, pautan samp:// kalau belum ada program lain memegangnya
//  3. Microsoft WebView2 kalau PC ni tiada. Gagal di sini tak membatalkan pemasangan: launcher sendiri menerangkannya
// Dipasang semula atas yang ada = dibaiki dan dikemas kini; data game, simpanan dan tetapan tak disentuh.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

namespace setup
{
extern const char *const Versions;  // alamat version.json di hosting

std::string usual_folder();                            // yang dah dipasang, atau %LOCALAPPDATA%/Programs/MALAYCITY/
std::string chosen_folder(const std::string &picked);  // folder yang berisi benda lain dapat folder kecil sendiri di dalamnya

class Installer
{
public:
    enum class End
    {
        Done,
        Cancelled,
        Failed
    };

    explicit Installer(std::string versions) : versions_(std::move(versions)) {}
    ~Installer() { tidy(); }

    int64_t bytes(const std::string &folder) const;  // yang akan dimuat turun sekarang; -1 = hosting tak menjawab
    // Menyekat. error: untuk pemain
    End run(const std::string &folder, bool desktop, std::string &error);
    void cancel() { stop_ = true; }
    void progress(std::string &what, double &part) const;  // mana-mana thread

private:
    void show(const std::string &what, double part);
    void tidy();  // muat turun yang tinggal selepas pemasangan baru gagal; disimpan sampai sini supaya INSTALL sekali lagi menyambungnya

    const std::string versions_;
    std::string unfinished_;  // folder
    bool unfinished_existed_ = false;
    std::atomic<bool> stop_{false};
    mutable std::mutex lock_;
    std::string what_;
    double part_ = 0;
};
}  // namespace setup
